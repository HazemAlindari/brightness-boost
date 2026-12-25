# Findings

What was established about the built-in display brightness path of one MacBook Air 15" M2,
and how. Status as of 2026-12-25.

Every statement is marked by how it is known:

- **Measured**: observed directly (a registry value, a power reading).
- **Seen by eye**: reported by the owner looking at the screen.
- **Inferred**: a conclusion drawn from measurements, not itself measured.
- **Untested**: not checked.

## 1. Machine

| | |
|---|---|
| Model | MacBook Air 15" M2, `Mac14,15` |
| macOS | 27.3 (26C62) |
| Display | Built-in Liquid Retina, 2880 x 1864, LED-backlit LCD (not mini-LED) |
| SIP | Enabled throughout. Nothing here needs it off. |
| Battery | About 66 Wh design |

## 2. The brightness path

```
corebrightnessd  (CoreBrightness.framework: slider, auto-brightness, True Tone)
      |  "set N nits"
      v
AppleCLCD2       (kernel driver for disp0, the IOMobileFramebuffer service)
      |
      v
DCP              (display coprocessor, its own signed firmware)
      |  nits -> mA -> DAC, using calibration from the device tree
      v
LED driver       (backlight)
```

- There are two `AppleCLCD2` services. The built-in panel is the one **without**
  `"external" = Yes` and **with** a `BLNitsCap` property (`IONameMatched = disp0,t8112`).
  Registry entry IDs change across boots, so match on those properties.
- `AppleARMBacklight` also exists, but its `IODisplayParameters` are stale boot-time values.
  The device tree marks this as a "dcp-brightness-node": the DCP owns the backlight.
  (Measured: the values did not move when brightness changed.)

## 3. Factory calibration (device tree `backlight` node, read-only)

Values are 16.16 fixed point unless noted.

| Property | Value | Meaning |
|---|---|---|
| `LmaxProduct` / `LmidProduct` / `LminProduct` | 500 / 140 / 2 nits | Marketed range |
| `calibratedMaxCurrent` | 13.8 mA | Current for 500 nits on this panel |
| `calibratedMidCurrent` | 3.2 mA | Current for 140 nits |
| `milliAmps2DACPart2MaxCurrent`, `hardware-max-current-limit` | 17.5 mA | LED driver full scale |
| `nits2mAmps{0th,1st,2nd}OrderCoef` | 0.018997, 13.279602, 0.628113 | mA = c0 + c1 x + c2 x^2, with x = nits / 500 |
| Daemon's `MaxNitsPanel` / `DisplayBrightnessMax` | 524.7 nits | This panel's measured maximum at calibration current |

So Apple stops at 13.8 / 17.5 = 79% of the driver's rated current. Solving the polynomial
for 17.5 mA gives x = 1.24, i.e. about 620 nits by Apple's own model (**inferred**).

`tools/tables.py` decodes these tables.

## 4. Properties on the built-in `AppleCLCD2`

All writable by an unprivileged process via `IORegistryEntrySetCFProperty`, unless noted.

| Property | Behaviour | Status |
|---|---|---|
| `IOMFBBrightnessLevel` | Level in nits, 16.16. Tracks the slider exactly (139.4 at 50%, 270.4 at 75%, 500 at 100%). Values above 500 are accepted but power stays flat from 500 to 700. | Measured |
| `BLNitsCap` | 500 by default. Raising it to 650-750 has no effect. | Measured |
| `IOMFBBrightnessLevelIDAC` | **Direct DAC code. This is the one that works.** `-1` (all ones) means unset. See section 5. | Measured |
| `IOMFBBrightnessLevelMA` | Unset (`-1`). Looks like the same thing in mA. | Untested |
| `IOMFBTestBacklightDimValue` | A **readout**: current level / panel maximum (0.953 at 500 nits, 0.102 at 54 nits). Rewritten by the daemon on every update. Writing it does nothing. | Measured |
| `brightnessCorrection` | 1.0. Writes above 1.0 are silently clamped to 1.0. 0.8 sticks but does not reduce backlight power. | Measured |
| `Brightness_Scale` | Varies with level (1.08 at 200 nits, 1.10 at 500). Purpose unknown. | Measured, not understood |

## 5. The DAC override

### Scale

Measured with boost off as baseline, using backlight power as the meter (section 9):

| DAC code | System power | Equivalent by backlight power |
|---|---|---|
| 28,768 | 8.36 W | ~261 nits |
| 40,000 | 10.03 W | ~363 nits |
| 50,000 | 11.60 W | ~460 nits |
| 54,000 | 12.21 W | ~498 nits |
| 57,000 | 12.70 W | ~528 nits |
| 60,000 | 13.24 W | ~561 nits |
| 63,000 | 13.68 W | ~588 nits |
| 65,535 | 14.04 W | ~611 nits |

- Linear in current, 16-bit. (Measured.)
- 500 nits sits at about code 52,600-54,000. `boost.c` uses 52,600, chosen so that the
  follower at scale 1.0 reproduces native power at 12.5, 139 and 500 nits to within a few
  percent. (Measured.)
- 65,535 is roughly 17 mA, consistent with the 17.5 mA driver limit. (Inferred.)
- Codes above 65,535 were not tried. (Untested.)
- Real luminance at full scale is probably 590-620 nits. Never measured with a light meter.

### Semantics

These took the longest to find and matter most:

1. **Any nits-path update cancels the override.** A brightness key, an auto-brightness
   adjustment or a True Tone colour ramp each knock the backlight back to macOS's level while
   the property still reads as set. (Measured.)
2. **Rewriting the identical code is unreliable.** It re-applied once and failed once. Writing
   a *different* code always re-applies. Hence the alternation between a code and its
   neighbour. (Measured.)
3. **Clearing needs a nudge.** Writing `-1` clears the property but the backlight stays put
   until the nits level actually changes; writing the same level again is ignored.
   `boost off` therefore writes level - 1 nit, then the level. (Measured.)
4. **macOS's value lands after a correction written right behind it.** Reacting to a level
   change within 0.1 ms did not reduce flicker at all; continuous rewriting did. So the
   macOS value is evidently applied with a later frame. (Inferred from the flicker tests.)
5. **Some macOS updates leave the level number unchanged yet still cancel the override.**
   Auto-brightness does this. So change detection is not enough. (Inferred from the flicker
   tests.)

### Flicker versus re-assert rate (seen by eye)

| Auto-brightness | Re-assert rate | Result |
|---|---|---|
| On | 4 / s, plus fast reaction to level changes | Tiny flicker at steady brightness; heavy flicker during ramps |
| On | ~1,000 / s during changes only, 4 / s idle | Ramps clean; tiny flicker at steady brightness |
| Off | 230 / s | No flicker |
| On | 230 / s | Less, not gone |
| On | ~1,300 / s always | **No flicker** |

The writes themselves are invisible: each alternation is 1 part in 65,535 of the current.
What is visible is the gap between a macOS update landing and the next re-assert.

### Cost

- CPU: about 7.6% of one core continuously at ~1,300 / s; about 1.8% at 3 ms idle polling
  (which flickers slightly with auto-brightness on).
- Power: 13.15 W with the follower against 12.98 W with the 1 Hz keeper at the same
  backlight, so about 0.15 W. Readings scatter by about +/- 0.3 W. (Measured.)
- The slowest rate that is still flicker-free lies somewhere between 230 / s and 1,300 / s.
  Not yet narrowed down.

## 6. Brightness daemon settings

Set and read through the private `BrightnessSystemClient` class (`tools/cb.m`).

| Key | Effect | Status |
|---|---|---|
| `DynamicSliderEnable` | When on, the slider maximum is scaled by ambient light. At ~220 lux the scaler was 0.8, so "100%" gave 420 nits. Off gives a true 500. **Does not survive a reboot**: it was back on after a restart. The follower therefore switches it off when it starts and re-checks every 20 s; `boost off` switches it back on. | Measured |
| `CBAutoBrightnessEnabled` | Turns auto-brightness on and off. (`DisplayBrightnessAuto` reads the state but writing it does nothing.) | Measured |
| `ColorAdaptationEnabled` | True Tone. | Measured |
| `CBDisplayPresetLockBrightnessUpdates` | Stops the daemon writing to the display, but also blocks the slider entirely. | Measured |
| `FullBrightnessRangeOverrideEnabled`, `OverrideBrightnessWithFixedNits`, `ClientBrightnessOverrideNits`, `ClientBrightnessOverrideEnable`, `FreezeBrightness`, `FreezeBrightnessEnable` | Inert from an ordinary process. Writes report success, read back nil, and nothing changes, even for an in-range value (fixed 400 nits). | Measured |

Readable: `NitsPhysical` (current level), `DisplayBrightnessCap` (500),
`DisplayBrightnessMax` (524.7).

The daemon has no preferences file on this machine (`com.apple.CoreBrightness` not found),
so none of this is a `defaults write` away.

Setting the slider programmatically while auto-brightness is on may shift the level
auto-brightness picks for that ambient light. Turn auto-brightness off first when testing.

## 7. Routes that do not work

| Route | Result |
|---|---|
| Ask for more nits (`IOMFBBrightnessLevel` > 500) | Accepted, clamped. Power flat 500-700. |
| Raise `BLNitsCap` | No effect. |
| `IOMFBTestBacklightDimValue` | Only a readout. |
| `brightnessCorrection` > 1.0 | Clamped to 1.0. |
| Daemon overrides | Inert. |
| Lifting the daemon's 500 cap | Not pursued: the nits path is clamped below the daemon anyway, so the best case is the panel's 524.7 nits. |
| EDR / HDR headroom (what Vivid, BrightIntosh, Lunar etc. use) as a way past 500 nits | This display reports `HDRMax` = 500, the same as the slider maximum. EDR only has room when the slider is below maximum. Useful on XDR MacBook Pros, not here. How EDR behaves together with the follower is section 12. |
| True Tone off | With True Tone on, white is sent as R 1.00, G 0.82, B 0.66 (at the ambient light during the test), about 15% less computed luminance. With it off the matrix is identity. By eye it looked only bluer, not brighter. |

### Panel calibration rewrite (unconfirmed, do not touch casually)

`IOMobileFramebuffer.framework` contains internal user-calibration functions that read,
write and erase calibration data in an "EAN" storage area on the internal SSD. The only
exported entry points are `IOMobileFramebufferCalibrationBegin` and
`IOMobileFramebufferCalibrationToolboxCommand`.

- `CalibrationBegin` puts the display into a calibration mode. **It has not been called.**
- The commands are gated on a panel type the code calls "HILO". Which side this panel is on
  is unknown.
- The storage's user client is held by `suhelperd` (software update helper).
- Any write there is persistent on the hardware and may be hard to undo.
- Even a successful rewrite would probably hit the same clamp in the DCP. (Inferred.)

Other things noticed and not explored: an outdoor-boost feature in CoreBrightness called
"Aurora" (inactive here, `AuroraFactor` = 1), and exported functions
`IOMobileFrameBufferSwapSetUserLuminanceAdjustment` and
`IOMobileFrameBufferGetAutoLuminanceBoost`.

## 8. The follower's mapping

```
x    = macOS_nits * scale / 500
mA   = 0.018997 + 13.279602 x + 0.628113 x^2      (Apple's polynomial for this panel)
code = mA * 52600 / 13.9267                        (clamped to 1..65535)
```

The default scale is the largest for which 500 nits lands exactly on 65,535: about 1.234.

Validation, system power in watts (boost off / follower at 1.0 / follower stretched):

| Slider | macOS level | Native | Follower 1.0 | Stretched |
|---|---|---|---|---|
| 25% | 12.5 nits | 3.40 | 3.39 | 3.61 |
| 50% | 139 nits | 5.50 | 5.55 | 6.56 |
| 100% | 500 nits | 10.40 | 10.68 | 12.50 |

Those validation runs used a provisional constant of 54,200, which overshot by about 3%;
it was then lowered to 52,600. The mapping has not been re-validated since, and nothing
below 12.5 nits was checked.

## 9. How to measure

Brightness cannot be read back from the hardware, so power is the meter.

| Source | Use |
|---|---|
| SMC key `PSTR` | Total system power in watts. Responds within 1-3 s. **The meter to use.** |
| SMC key `PHPC` | Tracks chip load (about 0.5 W idle, 1-4 W busy). Subtract it from `PSTR` to remove noise from normal use. |
| SMC key `PDTR` | Adapter input. Includes battery charging, so noisy. |
| SMC keys `TDBP`, `TDeL`, `TVMC` | The three temperature sensors that track the backlight. |
| `AppleSmartBattery` `PowerTelemetryData.SystemLoad` | Updates only every 20-30 s. Too slow. |
| IOReport `DCP / bright stats` | Did not update when the level was written through the registry. Not usable. |

Reference points with the machine idle: about 4.1 W at 2 nits, 10.1 W at 500 nits, 12.4 W
at full boost. Backlight power is linear in nits on the native path, about 1.45 W per
100 nits. With the Mac in use, readings scatter by several tenths of a watt: alternate
conditions several times and take medians.

Flicker cannot be measured with any of this. It needs a person looking at the screen.

## 10. Heat test

`data/heat_test_boost_vs_500nits.jsonl`: 10 minutes at full boost, then 10 minutes at a
true 500 nits, machine idle, auto-brightness and True Tone off, sampled every 30 s.

| | Full boost | Stock 500 nits |
|---|---|---|
| System power | 12.4 W | 10.1 W |
| `TDBP` at end of phase | 31.4 C | 29.5 C |
| `TDeL` | 28.5 C | 27.0 C |
| `TVMC` | 30.2 C | 28.5 C |

The display sensors levelled off within about three minutes. Battery, palm-rest and chassis
sensors did not respond. The boost held for the whole phase.

`data/invalid/` holds two earlier runs that are **not** valid comparisons: in one the boost
had silently dropped out, in the other auto-brightness had the "stock" phase at 54 nits.

## 11. Sleep, wake and reboot

Tested 2026-12-25 with the follower running, auto-brightness and True Tone
off, slider at 100%. Power is system power minus chip power, in watts.
(Measured.)

| State | Power |
|---|---|
| Boost off | 9.5 - 9.8 |
| Follower on | 11.3 - 12.4 |
| After full sleep (`pmset sleepnow`, 12 s asleep, woken by key press) | 11.5 - 12.1 |
| After display sleep (`pmset displaysleepnow`, 10 s), at 6 / 10 / 14 s after wake | 12.1 / 11.9 / 11.7 |
| After closing the lid for 54 s ("Clamshell Sleep" in the power log), on battery | 12.0 - 12.5 |

- The follower recovers from all three without help. The same process survives
  (its PID is unchanged) and resumes writing codes 65534..65535.
- While the display is asleep the follower clears the override (the
  property reads as unset) and macOS's level reads 0.
- A reading taken within about 4 s of a display wake is misleadingly low,
  because the screen is still coming back and `PSTR` lags. Wait 6 s.

The lid test had its own controls taken straight afterwards: 9.9 W with
boost off, 11.9 W with the follower restarted.

### Reboot

Tested 2026-12-25. After a restart the login item had started the follower
once (`runs = 1`, never exited) and it was writing a steady scaled code; the
owner confirmed by eye that the boost was working. (Measured and seen by
eye.)

The restart also brought `DynamicSliderEnable` back on, so slider 100% asked
for 420 nits and the follower's output was only about 101% of stock current.
With the follower now switching that setting off itself, a start through the
login item gives level 500 and codes 65534..65535. That was checked by
restarting the follower through the login item, not by a second reboot.

A second real reboot, with the follower switching the setting off itself,
confirmed it: two minutes after boot `DynamicSliderEnable` read 0, the login
item showed `runs = 1`, and the follower was tracking auto-brightness.
(Measured.)

At login the owner sees the brightness flicker briefly and then settle.
(Seen by eye.) The cause is not established. Two things happen in those
seconds: macOS fades the level up when the dim-room limit is switched off,
and auto-brightness settles; and the machine is busy, so the follower's
0.7 ms wake-ups may be served late. The follower now asks for the
user-interactive scheduling class to cover the second. At the one login
since that change the owner saw no flicker. (Seen by eye, one login; not
a controlled comparison, so the cause remains unconfirmed.)

### A build trap found on the way

After `boost` was rebuilt, starting it through the already-registered login
item (`launchctl kickstart`) got the new binary killed at launch, twice:
`SIGKILL (Code Signature Invalid)`, termination reason "Launch Constraint
Violation". There was no fault in the code; the same binary ran normally
when started by hand. It happened once after the file was overwritten in
place and once after it was deleted and rebuilt, so the file identity is not
the whole story. What works every time so far is registering the login item
again (`make install-agent`, which does `bootout` then `bootstrap`), and a
reboot. (Measured: two crash reports, three clean starts after
re-registering or rebooting. The mechanism is inferred.)

## 12. HDR content (EDR) with the follower

Tested 2026-12-25, auto-brightness and True Tone off, with a test window
showing SDR white (1.0) beside HDR white (4.0, clipped by macOS to the
headroom it grants). Power is system power minus chip power, in watts.

- macOS reports a potential EDR headroom of 2.0 for this display
  (`NSScreen.maximumPotentialExtendedDynamicRangeColorComponentValue`). At
  slider 100% the current headroom is 1.0: HDR white equals SDR white.
  (Measured.)
- At slider 50% the headroom goes to 2.0 while HDR content is on screen, and
  macOS raises `IOMFBBrightnessLevel` from 139.4 to 278.6 nits, i.e. slider
  level x headroom, while the daemon's `NitsPhysical` stays at 139.4.
  (Measured.)
- The headroom is held for more than 9 s after the HDR content is gone, then
  ramps down. A "no HDR" reading taken sooner is still at the raised level.
  (Measured.)
- The follower tracks the raised level, so its stretch carries into HDR
  highlights. (Measured:)

| Slider 50% | macOS level | DAC code | Power, no HDR | Power, HDR shown |
|---|---|---|---|---|
| Boost off | 139.4 -> 278.6 nits | unset | 4.6 - 4.8 | 6.7 - 6.9 |
| Follower, max scale | 139.4 -> 278.6 nits | 17,595 -> 35,655 | 4.9 | 8.0 - 8.1 |

- By the follower's mapping that is SDR white at about 172 nits and HDR
  white at about 344 nits, against 139 and 279 stock. (Estimate.)
- The ratio of HDR white to SDR white is still macOS's headroom; the follower
  does not change it. The largest highlight, about 617 nits by the mapping,
  would be reached with the slider at or below 250 nits. (Inferred; only
  slider 50% and 100% were tested.)
- The HDR half was brighter than the SDR half. (Seen by eye.)
- With the two halves touching, the border between them appeared to
  vibrate during the hold. It did so with boost off as well, and more when
  the window drew once and stayed static than when it redrew twice a
  second. The brightness itself was not described as flickering. (Seen by
  eye.) Over 8 s of the hold with boost off, macOS did not change the level
  once. (Measured.) So this is an effect of the test pattern's hard edge,
  not of the boost. (Inferred.)
- With a black gap between the halves and the window left open for the
  owner to judge at leisure, the HDR half was steady with boost off ("I
  guess steady") and steady with the follower on. (Seen by eye.)
- A real HDR video, played by the owner at slider 50% with the follower on:
  macOS raised the level from 139.4 to 278.5 nits for as long as it played
  and the follower wrote DAC code 35,645 - 35,646, the same as with the test
  window. (Measured, one reading every 2 s; `watch` was not running.) The
  owner saw no flicker. (Seen by eye.) Power during playback swung between
  about 5 and 14 W with the video decoding and says nothing about the
  backlight.

## 13. Open questions

Kept in [OPEN_QUESTIONS.md](OPEN_QUESTIONS.md), each with what would close it.
