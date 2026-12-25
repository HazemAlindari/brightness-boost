// boost: drive the built-in MacBook display backlight past the stock maximum.
//
// The display controller (AppleCLCD2 for disp0) exposes a diagnostic property,
// IOMFBBrightnessLevelIDAC, that sets the backlight LED driver's DAC code directly
// and bypasses the 500-nit clamp applied to the normal nits path.
// On this MacBook Air (Mac14,15) ~54000 equals the stock 500-nit maximum and
// 65535 is DAC full scale (about 17.5 mA per string, roughly 600 nits).
//
//   boost on          full scale (65535)
//   boost <0-100>     percent of the headroom between stock max and full scale
//   boost raw <code>  explicit DAC code, 0-65535
//   boost follow [s]  track macOS's own brightness level and re-express it on a stretched
//                     scale (default: the largest scale that fits, about 1.23, so slider 100% = DAC full scale).
//                     The slider, brightness keys, auto-brightness and True Tone keep working.
//                     Also switches off macOS's dim-room limit on the slider maximum.
//   boost off         clear the override and hand control back to macOS
//   boost status
//
// Any brightness update from macOS (brightness keys, auto-brightness, a True Tone
// colour ramp) silently cancels the override, and rewriting the same code does not
// reliably bring it back. So both modes leave a helper process running that keeps
// re-asserting, alternating between a code and its neighbour so every write counts:
//   "on"     keeper, once a second, fixed code (macOS changes show as brief dips)
//   "follow" follower, about 1300 times a second, code derived from macOS's level
// "off" stops the helper. Helpers pause while the display sleeps.
// See docs/FINDINGS.md for how all of this was established.
// Build: make   (or: clang -O2 -framework IOKit -framework CoreFoundation -framework CoreGraphics -lobjc -o boost boost.c)
#include <IOKit/IOKitLib.h>
#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <math.h>
#include <time.h>
#include <mach-o/dyld.h>
#include <CoreGraphics/CoreGraphics.h>
#include <dlfcn.h>
#include <pthread.h>
#include <pthread/qos.h>
#include <objc/runtime.h>
#include <objc/message.h>

#define PIDFILE "/tmp/brightness-boost.pid"

#define STOCK_MAX_CODE 54000
#define FULL_SCALE 65535

static io_service_t panel(void) {
    io_iterator_t it;
    if (IOServiceGetMatchingServices(kIOMainPortDefault, IOServiceMatching("AppleCLCD2"), &it)) return 0;
    io_service_t s;
    while ((s = IOIteratorNext(it))) {
        CFTypeRef ext = IORegistryEntryCreateCFProperty(s, CFSTR("external"), 0, 0);
        CFTypeRef cap = IORegistryEntryCreateCFProperty(s, CFSTR("BLNitsCap"), 0, 0);
        int ok = (!ext || ext == kCFBooleanFalse) && cap;
        if (ext) CFRelease(ext);
        if (cap) CFRelease(cap);
        if (ok) return s;
        IOObjectRelease(s);
    }
    return 0;
}
static long long get(io_service_t s, CFStringRef k) {
    long long v = -1;
    CFTypeRef p = IORegistryEntryCreateCFProperty(s, k, 0, 0);
    if (p) { if (CFGetTypeID(p) == CFNumberGetTypeID()) CFNumberGetValue(p, kCFNumberSInt64Type, &v); CFRelease(p); }
    return v;
}
static kern_return_t set(io_service_t s, CFStringRef k, long long v) {
    CFNumberRef n = CFNumberCreate(0, kCFNumberSInt64Type, &v);
    kern_return_t kr = IORegistryEntrySetCFProperty(s, k, n);
    CFRelease(n);
    return kr;
}
static pid_t keeper_pid(void) {
    FILE *f = fopen(PIDFILE, "r"); if (!f) return 0;
    int p = 0; fscanf(f, "%d", &p); fclose(f);
    return (p > 1 && kill(p, 0) == 0) ? p : 0;
}
static void stop_keeper(void) { pid_t p = keeper_pid(); if (p) { kill(p, SIGTERM); usleep(200000); } unlink(PIDFILE); }
static void keep(io_service_t s, long long code) {      // runs in its own exec'd process
    FILE *f = fopen(PIDFILE, "w"); if (f) { fprintf(f, "%d\n", getpid()); fclose(f); }
    for (int i = 0;; i++) {
        sleep(1);
        if (CGDisplayIsAsleep(CGMainDisplayID())) continue;
        set(s, CFSTR("IOMFBBrightnessLevelIDAC"), (i & 1) ? code : code - 1);
    }
}
// The brightness daemon scales the slider maximum down in dim rooms ("dynamic slider":
// 0.8 at ~220 lux, so 100% asks for 420 nits, not 500). Switching it off does not survive
// a reboot, so the follower does it itself and re-checks now and then; "off" turns it
// back on. The daemon is reached through its private client class, called from C.
static id cb_client(void) {
    static id c;
    if (!c) {
        dlopen("/System/Library/PrivateFrameworks/CoreBrightness.framework/CoreBrightness", RTLD_NOW);
        Class k = objc_getClass("BrightnessSystemClient");
        if (k) c = ((id (*)(id, SEL))objc_msgSend)((id)k, sel_registerName("new"));
    }
    return c;
}
static int dynamic_slider_get(void) {            // 1 on, 0 off, -1 unknown
    id c = cb_client(); if (!c) return -1;
    CFTypeRef v = (CFTypeRef)((id (*)(id, SEL, CFStringRef))objc_msgSend)(c, sel_registerName("copyPropertyForKey:"), CFSTR("DynamicSliderEnable"));
    int r = -1;
    if (v) {
        if (CFGetTypeID(v) == CFBooleanGetTypeID()) r = CFBooleanGetValue((CFBooleanRef)v);
        else if (CFGetTypeID(v) == CFNumberGetTypeID()) { int n = 0; CFNumberGetValue((CFNumberRef)v, kCFNumberIntType, &n); r = n != 0; }
        CFRelease(v);
    }
    return r;
}
static void dynamic_slider_set(int on) {
    id c = cb_client(); if (!c) return;
    ((BOOL (*)(id, SEL, CFTypeRef, CFStringRef))objc_msgSend)(c, sel_registerName("setProperty:forKey:"), on ? kCFBooleanTrue : kCFBooleanFalse, CFSTR("DynamicSliderEnable"));
}
// nits -> LED current uses Apple's own calibration polynomial from this panel's device tree
// (mA = c0 + c1*x + c2*x^2, x = nits/500); current -> DAC code is linear, with 500 nits
// (13.93 mA) measured at about code 52600-54000.
#define C0 0.018997
#define C1 13.279602
#define C2 0.628113
#define CODES_PER_MA (52600.0 / (C0 + C1 + C2))
static long long code_for_nits(double nits, double scale) {
    double x = nits * scale / 500.0;
    long long c = (long long)((C0 + C1 * x + C2 * x * x) * CODES_PER_MA + 0.5);
    if (c < 1) c = 1;
    if (c > FULL_SCALE) c = FULL_SCALE;
    return c;
}
static void follow(io_service_t s, double scale) {     // runs in its own exec'd process
    FILE *f = fopen(PIDFILE, "w"); if (f) { fprintf(f, "%d\n", getpid()); fclose(f); }
    // The loop has to wake every 0.7 ms on time. At login the machine is busy and a
    // default-priority thread is woken late, which leaves gaps macOS's updates show
    // through as flicker. Ask for the highest ordinary scheduling class.
    pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
    long long last_lvl = -1, last_code = -1; int active = 0;
    uint64_t hot_until = 0, last_assert = 0, last_sleepcheck = 0, last_dyncheck = 0; int asleep = 0;
    for (;;) {
        uint64_t now = clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
        // at start (the daemon may not be up yet right after login) and every 20 s after
        if (!last_dyncheck || now - last_dyncheck > 20000000000ull) {
            if (dynamic_slider_get() == 1) dynamic_slider_set(0);
            last_dyncheck = now;
        }
        int hot = now < hot_until;
        // macOS's value is applied with a later frame, i.e. after a correction written right behind
        // it, so reacting quickly is not enough: the scaled value has to be rewritten continuously.
        // 0.7 ms between writes was the slowest rate tested that showed no flicker with
        // auto-brightness on (3 ms still showed a little). "hot" is kept for future rate tuning.
        usleep(700);
        if (now - last_sleepcheck > 500000000ull) { asleep = CGDisplayIsAsleep(CGMainDisplayID()); last_sleepcheck = now; }
        if (asleep) {
            if (active) { set(s, CFSTR("IOMFBBrightnessLevelIDAC"), -1); active = 0; last_lvl = -1; }
            usleep(200000); continue;
        }
        long long lvl = get(s, CFSTR("IOMFBBrightnessLevel"));
        if (lvl <= 0) continue;
        int changed = lvl != last_lvl;
        if (changed) hot_until = now + 1500000000ull;
        // re-assert even when the level is unchanged: auto-brightness commits updates that
        // leave the level number alone yet still cancel the override
        if (changed || hot || now - last_assert > 600000ull) {
            long long code = code_for_nits(lvl / 65536.0, scale);
            if (code == last_code) code += (code < FULL_SCALE) ? 1 : -1;   // identical rewrites are ignored
            set(s, CFSTR("IOMFBBrightnessLevelIDAC"), code);
            last_code = code; last_lvl = lvl; active = 1; last_assert = now;
        }
    }
}
static void start_helper(const char *mode, const char *arg) {
    // Mach ports do not survive fork(), so re-exec this binary in keeper mode.
    char path[4096]; uint32_t n = sizeof path; if (_NSGetExecutablePath(path, &n)) return;
    pid_t p = fork();
    if (p != 0) return;
    setsid(); fclose(stdin); fclose(stdout); fclose(stderr);
    execl(path, path, mode, arg, (char *)0);
    _exit(1);
}
static double max_scale(void) {     // the scale at which 500 nits lands exactly on DAC full scale
    double ma = FULL_SCALE / CODES_PER_MA;
    return (-C1 + sqrt(C1 * C1 - 4 * C2 * (C0 - ma))) / (2 * C2);
}
int main(int argc, char **argv) {
    io_service_t s = panel();
    if (!s) { fprintf(stderr, "built-in display controller not found\n"); return 1; }
    const char *cmd = argc > 1 ? argv[1] : "status";
    long long code = -2;
    if (!strcmp(cmd, "status")) {
        long long idac = get(s, CFSTR("IOMFBBrightnessLevelIDAC")), lvl = get(s, CFSTR("IOMFBBrightnessLevel"));
        if (idac < 0 || idac > FULL_SCALE) printf("boost off; macOS level %.0f nits\n", lvl / 65536.0);
        else printf("boost ON; DAC code %lld (%.0f%% of stock-max current); %s\n", idac, 100.0 * idac / STOCK_MAX_CODE, keeper_pid() ? "helper running" : "helper NOT running, boost may have been cancelled");
        return 0;
    } else if (!strcmp(cmd, "off")) {
        stop_keeper();
        dynamic_slider_set(1);                  // hand the room-lighting limit back to macOS too
        long long lvl = get(s, CFSTR("IOMFBBrightnessLevel"));
        set(s, CFSTR("IOMFBBrightnessLevelIDAC"), -1);
        // the controller only re-applies the nits level when it changes, so nudge it
        if (lvl > 2 * 65536) { set(s, CFSTR("IOMFBBrightnessLevel"), lvl - 65536); usleep(300000); set(s, CFSTR("IOMFBBrightnessLevel"), lvl); }
        printf("boost off\n");
        return 0;
    } else if (!strcmp(cmd, "_keep") && argc > 2) { keep(s, atoll(argv[2])); return 0;
    } else if (!strcmp(cmd, "_follow") && argc > 2) {      // foreground; also what the login item runs
        stop_keeper();
        follow(s, !strcmp(argv[2], "max") ? max_scale() : atof(argv[2])); return 0;
    } else if (!strcmp(cmd, "follow")) {
        double smax = max_scale();
        double sc = argc > 2 ? atof(argv[2]) : smax;
        if (sc < 0.5 || sc > smax + 0.001) { fprintf(stderr, "scale must be 0.5-%.3f\n", smax); return 2; }
        stop_keeper();
        char arg[32]; snprintf(arg, sizeof arg, "%.4f", sc);
        printf("following macOS brightness at scale %.2f (slider 100%% = about %.0f nits)\n", sc, 500 * sc);
        fflush(stdout);
        start_helper("_follow", arg);
        return 0;
    } else if (!strcmp(cmd, "on")) code = FULL_SCALE;
    else if (!strcmp(cmd, "raw") && argc > 2) code = atoll(argv[2]);
    else { char *e; double pct = strtod(cmd, &e); if (*e || pct < 0 || pct > 100) { fprintf(stderr, "usage: boost on|off|follow [scale]|status|<0-100>|raw <code>\n"); return 2; }
           code = STOCK_MAX_CODE + (long long)((FULL_SCALE - STOCK_MAX_CODE) * pct / 100.0); }
    if (code < 1 || code > FULL_SCALE) { fprintf(stderr, "code must be 1-%d\n", FULL_SCALE); return 2; }
    stop_keeper();
    set(s, CFSTR("IOMFBBrightnessLevelIDAC"), code - 1);
    kern_return_t kr = set(s, CFSTR("IOMFBBrightnessLevelIDAC"), code);
    if (kr) { fprintf(stderr, "failed: 0x%x\n", kr); return 1; }
    printf("boost on: DAC code %lld (%.0f%% of stock-max current), keeper holding it\n", code, 100.0 * code / STOCK_MAX_CODE);
    fflush(stdout);
    char arg[32]; snprintf(arg, sizeof arg, "%lld", code);
    start_helper("_keep", arg);
    return 0;
}
