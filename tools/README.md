# Diagnostic tools

Small single-purpose programs written during the investigation. Build with `make tools`
from the repository root; binaries go to `tools/bin/`.

They use private frameworks and undocumented interfaces. They were written for one machine
(MacBook Air 15" M2, macOS 27.3) and are kept as they were used, not polished.

| Tool | Usage | What it does |
|---|---|---|
| `smc` | `smc get PSTR PHPC` / `smc dump PT` | Reads SMC sensors. `dump` lists numeric keys whose first letter is in the given set (`P` power, `T` temperature, `I` current). `PSTR` (system power) is the brightness meter. |
| `watch` | `watch 5` | Samples the built-in panel's `IOMFBBrightnessLevel` and `IOMFBBrightnessLevelIDAC` every ~0.5 ms for N seconds and reports every change. Shows what macOS and the follower are each doing. Read-only. |
| `cb` | `cb get KEY...` / `cb set KEY b|i|f|s VALUE` | Reads and writes brightness-daemon properties through `BrightnessSystemClient`. Keys that matter are listed in `docs/FINDINGS.md` section 6. |
| `ds` | `ds` / `ds 0.75` | Reads or sets the macOS brightness slider (0-1) through `DisplayServices`. |
| `ioset` | `ioset REGISTRY_ID_HEX KEY INT` | Writes an integer property on a registry entry. The ID changes every boot: find the built-in `AppleCLCD2` with `ioreg -r -c AppleCLCD2 -l -w0` (the one without `"external" = Yes`). |
| `ior` | `ior backlight "bright stats"` | Samples IOReport channels whose group/subgroup/name contains any of the given substrings. |
| `dumpstr` | `dumpstr /System/Library/PrivateFrameworks/X.framework/X` | Dumps the C strings of a framework that lives only in the dyld shared cache, by loading it and walking its sections in memory. How the property and key names were found. |
| `tables.py` | `python3 tools/tables.py` | Decodes the backlight calibration tables from the device tree and prints the nits -> mA -> DAC model. |

Apple's own `/usr/libexec/corebrightnessdiag status-info` prints the daemon's full state as
a property list and needs no building.

## Typical checks

Is the boost really applied? Compare against the reference points in
`docs/FINDINGS.md` section 9:

```bash
tools/bin/smc get PSTR PHPC
```

What is macOS asking for, and is the follower keeping up?

```bash
tools/bin/watch 5
```

Clean conditions for a measurement, and back again:

```bash
tools/bin/cb set CBAutoBrightnessEnabled b 0
tools/bin/cb set ColorAdaptationEnabled b 0
# ... measure ...
tools/bin/cb set CBAutoBrightnessEnabled b 1
tools/bin/cb set ColorAdaptationEnabled b 1
```
