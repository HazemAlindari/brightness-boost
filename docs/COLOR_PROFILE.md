# Colour profile for the matte screen protector

Separate, earlier work (December 2026) on the same MacBook. It is independent of the
backlight boost: this one changes pixel values, the boost changes LED current. The two stack.

## Why

A matte screen protector made the display look dimmer and flatter. Before the backlight
route was found, the remedy was a custom ColorSync display profile that lifts mid-tones.

## What is installed

| | |
|---|---|
| Profile name | Color LCD - Matte Vivid Neutral (gamma 1.6, sat 10%) |
| File | `MatteVividNeutral-1.6.icc` |
| Location | `~/Library/ColorSync/Profiles/`, as a real local file |
| Backup | A copy kept in the owner's cloud storage |

**The profile file is not in this repository.** It was derived from the
display's factory profile, which is Apple's, so it stays on the machine it
belongs to. macOS keeps custom, per-user display profiles in
`~/Library/ColorSync/Profiles/`; the factory profile it was built from is
the "Color LCD" entry under `/Library/ColorSync/Profiles/Displays/`. A
profile made for one panel is only approximately right on another, so it
would be of little use to anyone else in any case. The recipe below is
enough to make an equivalent one from your own factory profile.

What the profile does, relative to the factory "Color LCD" profile it was built from:

- **Gamma 1.6**: lifts mid-tones, so the picture looks brighter without more backlight.
  A 50% grey is sent at about 61%.
- **Saturation +10%**: offsets the washed-out look of the matte film.
- **Green -3%, red -1%**: removes a slight yellow-green cast that the mid-tone lift made
  visible, most noticeably in skin tones.

## Things learned

- **The profile must be a real local file.** When `~/Library/ColorSync/Profiles` was a link
  into a cloud-synced folder, macOS loaded colour profiles at startup before that folder was
  ready and fell back to the factory profile. A local copy fixes that. Whether it survives a
  restart was not confirmed afterwards.
- **The two copies do not sync.** If the profile is changed, update both the local file and
  the backup.
- **Screenshots cannot show a profile's effect.** They capture the image before the profile
  is applied. Judge by eye.
- **It is built from this panel's factory calibration.** On another display it would be
  close but not exact.
- **Variants that were tried and rejected:** gamma 2.0, 1.8 and 1.75 (too dark), saturation
  13% and 15% (skin too yellow-orange). They were moved to the Trash.
- True Tone and Night Shift both warm the picture and interact with how skin tones look.

## Relation to the backlight boost

The profile makes mid-tones brighter at any backlight level; the boost raises the backlight
ceiling. With the boost available, the gamma lift may be more than is needed, but that has
not been revisited.
