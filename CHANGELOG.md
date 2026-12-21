# Changelog

All notable changes to this project are listed here. Versions follow
[Semantic Versioning](https://semver.org/).

## [1.1.0] - 2026-12-21

**Sound**
- The model is still built from the original hardware: its circuit and published measurements of
  real units. In 1.1.0 we added UADx Pultec EQP-1A 1.2.16 as a main reference beside that hardware data and
  refitted the sound to it at the same knob positions.
- Equalizer network refitted: low boost, low cut, high boost, bandwidth and high cut. Of 223 tested
  dial settings, 140 were more than 0.5 dB away from the reference somewhere in the curve in 1.0.0;
  none are now. 40 random settings that were not used for the fit are within 0.34 dB.
- Dial laws refitted so the dials keep acting up to 10 (the low boost and low cut pots used to reach
  full value before the end of the turn).
- The tube make-up stage now limits the two sides of a loud wave unevenly, as a real tube does. Loud
  bass is no longer squashed: a 60 Hz tone at +18 dBFS with low boost 5 comes out at 25.9 dBFS (1.0.0:
  18.8, reference: 26.0), and 50 Hz distortion at low boost 10 and +6 dBFS is 4.4 % (1.0.0: 23.9 %,
  reference: 4.1 %). Measured after the first refit of this version.
- Bass and network harmonics refitted.
- Real-time oversampling now starts at 2x (was 1x). A 10 kHz tone at +6 dBFS makes false tones of
  -145 dBc (1.0.0: -59 dBc, reference: -143 dBc).
- Linear-phase oversampling is now the default (was zero latency). It keeps the treble phase of the
  reference. The default adds 85 samples of latency (1.8 ms at 48 kHz) and the host is told, so it
  compensates. Zero latency is still in the oversampling menu. Settings you saved as default are kept.
- Known: with every dial at 10 and a loud tone near 15 to 16 kHz, false tones reach -62 dBc
  (reference: -92 dBc or lower).

**Interface**
- The preset menu rows shrink (down to 75 %) when a folder is too tall for the window, and scrolling
  moves by whole rows.
- The oversampling menu shows the plugin's own exact latency to one decimal (a dash until the host
  has prepared the plugin). It matches the number sent to the host.

**Presets**
- Factory presets rebuilt: 48 presets in 7 folders, plus Default (1.0.0: 31 in 6 folders). New
  folder: Keys. No duplicates.
- Factory presets are updated on the first start after the update. Presets you edited are never
  touched. A factory preset you deleted comes back once.

**Performance**
- Same sound, less work, tested in our Windows host at 2x against the build just before the
  speed-up: music uses 13 % less CPU at the default settings, 31 % less with a typical EQ setting and
  31 % less with five instances together. Silence with the window closed costs 53 % less. Output is
  bit-identical to the build before.
- RAM per extra instance is 0.02 MB higher (1.18 to 1.20 MB).
- The new 2x default uses more CPU than the old 1x default. Set Real-time oversampling to 1x to save
  CPU.

**Fixes**
- The type-in box keeps the value when you press Enter without changing the text.

**Manual**
- New PDF manual with graphs of the equalizer curves, distortion against level and added harmonics,
  with a plain explanation under each, a short section on how the original kind of unit is used, and
  a table of the extra features.
- The graphs also show UADx Pultec EQP-1A 1.2.16, Relic RF-EQ1-A 0.4.6 and Analog Obsession
  POORTEC 1.0.0 at the same settings.
  UADx Pultec EQP-1A, Relic RF-EQ1-A and Analog Obsession POORTEC are trademarks of their respective
  owners. They are named only to say what was measured; their owners have not endorsed or reviewed
  this plugin.

VST3 and CLAP only. No standalone app is shipped.

## [1.0.0] - 2026-12-12

First public version.

- Passive program equalizer model: low boost and cut, high boost with bandwidth, high cut,
  tube make-up stage.
- Input and output trims, dry/wet mix, A/B compare, factory presets.
- Oversampling 1x, 2x or 4x, zero-latency or linear-phase, with separate settings for playback
  and rendering.
- VST3 and CLAP on Windows, macOS and Linux.
