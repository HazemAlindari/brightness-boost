# Open questions

What is not known, and what would close each one. Nothing here is to be
filled in with a plausible guess: an answer goes into
[FINDINGS.md](FINDINGS.md) only once it is measured or seen, and the entry
is then removed from this list.

| # | Question | What would close it |
|---|---|---|
| 1 | Real luminance at DAC full scale. The ~600 nits is an estimate from power and Apple's calibration curve. | A reading with a light meter or colorimeter at slider 100%, boost off and on. |
| 2 | Long-term LED ageing at 27% over the calibrated current. | Nothing short of months of use; compare brightness uniformity and maximum against a reading taken now. |
| 3 | Does the follower recover after display sleep and lid close? | Sleep and wake the Mac with the follower running, then `tools/bin/smc get PSTR` at slider 100%. |
| 4 | Does the login item start the follower after a reboot? | Reboot, then `./boost status`. |
| 5 | Does `DynamicSliderEnable` = off survive a reboot? | Reboot, then `tools/bin/cb get DynamicSliderEnable`. |
| 6 | The slowest flicker-free re-assert rate. Known: 230 / s flickers slightly with auto-brightness on, about 1,300 / s does not. | Step the follower's sleep between 0.7 ms and 4 ms with auto-brightness on, judged by eye. |
| 7 | Mapping accuracy below 12.5 nits, and with the current 52,600 constant. | Repeat the native / follower-at-1.0 power comparison at several slider positions, machine idle. |
| 8 | What `IOMFBBrightnessLevelMA` does. | One write of a below-maximum value with a power reading, as was done for the DAC property. |
| 9 | Whether DAC codes above 65,535 wrap, clamp or go further. | Not to be tried without discussing it first: it is past the driver's rated range. |
| 10 | The "Aurora" outdoor-boost feature in CoreBrightness. | Reading how its capabilities are loaded; it is inactive on this display. |
| 11 | The panel calibration interface (`IOMobileFramebufferCalibrationBegin`). | Calling it, which changes display state. Needs the owner's explicit go-ahead. |
| 12 | Does the colour profile still load after a restart now that it is a local file? | Restart and check the active profile in Displays settings. |
