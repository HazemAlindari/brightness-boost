// watch SECONDS: sample the built-in controller's macOS level and DAC override every ~0.5 ms, report every change
#include <IOKit/IOKitLib.h>
#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
static long long get(io_service_t s, CFStringRef k){long long v=-1;CFTypeRef p=IORegistryEntryCreateCFProperty(s,k,0,0);if(p){if(CFGetTypeID(p)==CFNumberGetTypeID())CFNumberGetValue(p,kCFNumberSInt64Type,&v);CFRelease(p);}return v;}
int main(int c,char**v){io_iterator_t it;IOServiceGetMatchingServices(kIOMainPortDefault,IOServiceMatching("AppleCLCD2"),&it);io_service_t s,p=0;
 while((s=IOIteratorNext(it))){CFTypeRef cap=IORegistryEntryCreateCFProperty(s,CFSTR("BLNitsCap"),0,0);if(cap){p=s;CFRelease(cap);break;}}
 double dur=atof(v[1]);uint64_t t0=clock_gettime_nsec_np(CLOCK_UPTIME_RAW);long long ll=-1,li=-1;int nl=0,ni=0,n=0;long long lmin=1LL<<60,lmax=0,imin=1LL<<60,imax=0;
 for(;;){uint64_t t=clock_gettime_nsec_np(CLOCK_UPTIME_RAW);double e=(t-t0)/1e9;if(e>dur)break;
  long long l=get(p,CFSTR("IOMFBBrightnessLevel")),i=get(p,CFSTR("IOMFBBrightnessLevelIDAC"));n++;
  if(l!=ll){nl++;if(nl<=25)printf("%7.3fs  macOS level -> %.3f nits\n",e,l/65536.0);ll=l;}
  if(i!=li){ni++;li=i;}
  if(l<lmin)lmin=l;if(l>lmax)lmax=l;if(i<imin)imin=i;if(i>imax)imax=i;usleep(400);}
 printf("samples %d | macOS level changes: %d (range %.3f..%.3f nits) | DAC code changes: %d (range %lld..%lld)\n",n,nl-1,lmin/65536.0,lmax/65536.0,ni-1,imin,imax);return 0;}
