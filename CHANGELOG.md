# Changelog

All notable changes to this project are listed here. Versions follow
[Semantic Versioning](https://semver.org/).

## [1.1.0] - 2026-12-21

- Sound refitted: the whole equalizer network (low boost and cut, high boost, bandwidth, high cut)
  was measured against another software model of the same kind of unit and adjusted, so the curves
  follow it much more closely.
- The tube make-up stage limits the two sides of a loud wave unevenly, as a real tube does, and the bass
  and network harmonics were refitted.
- Dial curves run on to 10.
- Linear-phase oversampling is the default, and the default real-time oversampling is 2x.
- Factory presets rebuilt: 48 presets in 7 folders, plus Default, with no duplicates.
- Uses 22 to 31 % less CPU, and silence costs far less.
- New PDF manual with graphs of the equalizer curves, more explanation of the unit and its features.
- Factory presets are updated on the first start after the update. Presets you edited are never touched.
- The type-in box keeps the value when you press Enter without changing the text.
- The oversampling menu shows each plugin's real latency, and the same number goes to the host.
- VST3 and CLAP only. No standalone app is shipped.

## [1.0.0] - 2026-12-12

First public version.

- Passive program equalizer model: low boost and cut, high boost with bandwidth, high cut,
  tube make-up stage.
- Input and output trims, dry/wet mix, A/B compare, factory presets.
- Oversampling 1x, 2x or 4x, zero-latency or linear-phase, with separate settings for playback
  and rendering.
- VST3 and CLAP on Windows, macOS and Linux.
