# CLAUDE.md

Guidance for working in this repository. Everything known about the
hardware path, and how each point is known, is
[docs/FINDINGS.md](docs/FINDINGS.md); read it before changing behaviour, and
change it in the same commit when a finding changes.

## What this is

`boost`, a single-file C tool that drives the built-in display of one
MacBook Air 15" M2 (`Mac14,15`) past its stock 500-nit maximum by writing
the backlight DAC code directly through an undocumented `AppleCLCD2`
property. Its `follow` mode tracks the level macOS wants and re-expresses
it on a stretched scale, so the slider, auto-brightness and True Tone keep
working. `tools/` holds the diagnostics the investigation was done with.
[docs/COLOR_PROFILE.md](docs/COLOR_PROFILE.md) is a separate, pixel-level
adjustment for the matte screen protector; the two stack.

## Rules

- **`boost status` saying "ON" proves nothing.** Every macOS brightness
  update cancels the override while the property still reads as set. Only a
  power reading (`tools/bin/smc get PSTR`) or the owner's eyes show whether
  the backlight is boosted.
- **Identical rewrites are ignored.** A re-assert alternates between a code
  and its neighbour.
- **Reacting fast is not enough.** The value macOS sends lands with a later
  frame, after a correction written right behind it. The follower rewrites
  continuously; the rates that do and do not flicker are in FINDINGS 5.
- **Mach ports do not survive `fork()`.** A forked child that keeps using
  the parent's `io_service_t` silently does nothing. Helpers are started by
  re-exec (`start_helper`).
- **Find the panel by its properties, never by a registry ID.** IDs change
  across boots. The built-in `AppleCLCD2` has no `external` and has
  `BLNitsCap`. `tools/ioset.c` takes an ID as an argument: look it up fresh.
- **`AppleARMBacklight` is stale.** Brightness is not read from it.
- **Clean conditions before measuring.** Auto-brightness off, True Tone
  off, slider at a known value, boost in a known state. A heat run was
  wasted because auto-brightness had the "stock" phase at 54 nits.
- **Every setting changed is restored, and named.** Auto-brightness, True
  Tone, the slider, boost mode. The owner normally has auto-brightness and
  True Tone on.
- **A baseline reading comes before any toggle** the owner wants to compare
  by eye. The "before" state often cannot be recreated.
- **The owner's test procedure is followed literally.** "Immediately" means
  no pause. A better procedure is proposed first, not substituted.
- **No wait the measurement does not need.** About 2.5 s after a brightness
  change is enough for `PSTR`; alternate conditions and take medians.
- **Brightness changes are announced before they happen.** The owner is
  usually looking at the screen. Flicker can only be judged by them: one
  variable at a time, then ask.
- **Nothing persistent on the panel.** `IOMobileFramebufferCalibrationBegin`
  and any calibration write need the owner's explicit go-ahead. So does
  anything past DAC code 65,535 or the driver's 17.5 mA limit.
- **A nit value above 500 is an estimate, and says so.** 500 is Apple's
  figure; the boosted figures come from power and Apple's calibration curve.
- **Ask, never guess.** What is not known goes into
  [docs/OPEN_QUESTIONS.md](docs/OPEN_QUESTIONS.md) with what would close it.
  FINDINGS marks each statement measured, seen by eye, inferred or untested,
  and a statement that stops being true is removed.
- **Nothing of Apple's is committed.** No Apple code, firmware, profile or
  dump of a framework's contents; names and values read from the device are
  cited as facts. [docs/LEGAL.md](docs/LEGAL.md) says how the information was
  obtained, and stays true.
- **The follower owns `DynamicSliderEnable`.** It switches the dim-room
  limit off at start and every 20 s, because a reboot turns it back on;
  `boost off` switches it back on.
- **One C file, system frameworks only.** A comment says why a workaround
  exists and names the finding behind it.
- **Commits**: declarative subject, body says why. No `Co-Authored-By` or
  other AI-attribution line; the owner is the sole author.

## Build and verify

```
make                  # ./boost; must build without warnings
make tools            # diagnostics into tools/bin/
```

After a rebuild, run `make install-agent`. Starting the new binary through
the old login-item registration (`launchctl kickstart`) gets it killed at
launch with "Code Signature Invalid" (FINDINGS 11); it looks like a crash
and is not one. A helper that is already running keeps the old code until
restarted.

```
./boost follow                 # day-to-day mode
./boost status
tools/bin/smc get PSTR PHPC    # is it really applied? reference points: FINDINGS 9
tools/bin/watch 5              # what macOS asks for, what the follower writes
```

The login item (`make install-agent`) runs `boost _follow max` from this
directory, so moving the repository means running it again. The shell here
is zsh: arrays are 1-indexed.
