# brightness-boost

Drives the built-in display of a MacBook Air 15" (M2, `Mac14,15`) about 20% past its stock
500-nit maximum, with the normal brightness slider, brightness keys, auto-brightness and
True Tone all still working.

No kernel extension, no root, SIP stays on. It uses an undocumented diagnostic property on
the display controller that sets the backlight LED current directly.

> ## Disclaimer: read before using
>
> **This can damage your display.** It runs the backlight LEDs at about 27% more current
> than Apple calibrated them for. That may shorten their life, age them unevenly or cause
> other damage. Nobody has tested what it does over months or years.
>
> **It may cost you your warranty cover.** Apple could treat running the display beyond its
> specification as grounds to refuse warranty or AppleCare service for it. Publishing or
> using this does not change that. If that matters to you, do not use it.
>
> **It was built for one machine.** Everything here was established on a single MacBook Air
> 15" M2 (`Mac14,15`), macOS 27.3 (26C62), in December 2026. The constants in `boost.c` come
> from that one panel's factory calibration. On any other Mac the numbers are wrong, and the
> effect is unknown.
>
> **It relies on undocumented behaviour.** It may stop working, or behave differently, after
> any macOS update.
>
> **No warranty, no liability.** The software is provided "as is" under the
> [MIT licence](LICENSE). You use it entirely at your own risk and you alone are responsible
> for any damage, data loss, loss of warranty or other consequence.
>
> **Unofficial.** This project is not affiliated with, authorised or endorsed by Apple Inc.
> Apple, MacBook Air, macOS and True Tone are trademarks of Apple Inc. The repository
> contains no Apple code, firmware or files. See [docs/LEGAL.md](docs/LEGAL.md).

## What it does

| Mode | Command | Behaviour |
|---|---|---|
| Follower | `boost follow` | Tracks whatever level macOS wants and re-expresses it on a stretched scale. Slider 100% = LED driver full scale. Also switches off macOS's dim-room limit on the slider maximum. Runs as a background process. This is the mode to use day to day. |
| Fixed | `boost on` | Pins the backlight at full scale regardless of the slider. macOS changes show up as brief dips. |
| Off | `boost off` | Stops the background process, clears the override, switches the dim-room limit back on and hands control back to macOS. |
| Status | `boost status` | Shows the override and whether a helper is running. |

Also: `boost <0-100>` (percent of the headroom above stock maximum), `boost raw <code>`
(explicit DAC code) and `boost follow <scale>` (0.5 up to about 1.23).

## Build

```bash
make                  # builds ./boost
./boost follow        # start the follower now
make install-agent    # start the follower at every login
make uninstall-agent  # remove the login item
make tools            # build the diagnostic tools into tools/bin/
```

Needs the Xcode Command Line Tools (`clang`). A helper that is already running keeps the old
code until it is restarted. After rebuilding, run `./boost off` and then `make install-agent`
if you use the login item, or `./boost follow` if you don't.

## How much brighter

| | Stock | Boosted |
|---|---|---|
| LED current at slider 100% | 13.8 mA | about 17 mA (driver full scale is 17.5 mA) |
| System power at slider 100%, idle | 10.1 W | 12.4 W |
| Brightness at slider 100% | 500 nits | roughly 600 nits |

The 600-nit figure is **an estimate**, derived from backlight power and from Apple's own
nits-to-current calibration curve for this panel. It was never measured with a light meter.
By eye the difference is noticeable but not dramatic.

## Costs and risks

- **Battery.** The follower itself draws about 0.15 W (about 7.6% of one CPU core,
  continuously). The brighter backlight draws about 2.3 W more at slider 100% and roughly
  0.5 W more at 50%. Net: about 18% less battery life at full brightness, about 10% at half.
  If you lower the slider to get the brightness you had before, only the follower's 1-3%
  remains.
- **Heat.** A 10-minute idle run at full boost against a true 500 nits showed the three
  display-area sensors 1.5-2 C warmer, peaking at 31.5 C. Not a concern.
- **Ageing.** Unknown. The LEDs run at 27% more current than Apple calibrated for. No test
  here can say what that does over months or years.
- **Warranty.** Apple could refuse display service on the grounds that the panel was run
  beyond its specification. See the disclaimer above.
- **Fragility.** The property is undocumented. A macOS update could remove it and the tool
  would simply stop working.
- **Tested.** Display sleep, full sleep, closing the lid and a reboot with the login item:
  the follower comes back after each. What is still open is in
  [docs/OPEN_QUESTIONS.md](docs/OPEN_QUESTIONS.md).

## How it works, in short

1. The normal brightness path (macOS asks for *N* nits) is clamped at 500 somewhere below
   the brightness daemon. Asking for more is accepted and ignored.
2. The built-in display's controller (`AppleCLCD2`) has a property
   `IOMFBBrightnessLevelIDAC` that sets the LED driver's DAC code directly. Any normal
   process can write it. It is linear and 16-bit: about 52,600-54,000 equals stock 500 nits,
   65,535 is the ceiling.
3. Every brightness update macOS sends cancels that override. So a helper keeps re-writing
   it, about 1,300 times a second, with the code computed from the level macOS currently
   wants. Slower rates flicker whenever auto-brightness is active.

The full investigation, including every route that did not work, is in
[docs/FINDINGS.md](docs/FINDINGS.md).

## Layout

| Path | What |
|---|---|
| `boost.c` | The tool: fixed mode, follower mode, helpers. |
| `Makefile` | Build, tools, login item. |
| `launchd/` | Login item template. |
| `tools/` | Diagnostic tools used during the investigation. See [tools/README.md](tools/README.md). |
| `data/` | Heat-test log (full boost against 500 nits). `data/invalid/` holds two earlier runs that are **not** valid comparisons, kept for the record. |
| `docs/FINDINGS.md` | Everything learned about this display's brightness path. |
| `docs/OPEN_QUESTIONS.md` | What is not known yet, and what would close each question. |
| `brightness-boost.code-workspace` | VS Code workspace. |
| `docs/COLOR_PROFILE.md` | The separate colour-profile work for the matte screen protector. The profile itself is not included. |
| `docs/LEGAL.md` | What this repository contains, how the information was obtained, trademarks. |
| `LICENSE` | MIT. |
| `CLAUDE.md` | Working notes for AI-assisted sessions on this project. |
