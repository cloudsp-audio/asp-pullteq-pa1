# ASP Pullteq P-A1

![ASP Pullteq P-A1 plugin window](plugins/devices/pullteq-pa1/manual/images/plugin.png)

**[Download](https://cloudsp.gumroad.com/l/pullteq-pa1)** · VST3 and CLAP · Windows, macOS, Linux

A passive program equalizer with a tube make-up stage, as a free audio plugin (VST3 and CLAP).
**Inspired by the Pultec EQP-1A.**

- **ASP** stands for **Analog Simulation Project**: a series of plugins by ClouDSP that model
  classic analog studio equipment from the circuit up, part by part.
- **Pullteq P-A1** is our model of that famous American passive tube program equalizer from the
  1950s. Engineers still reach for that design to add weight to the low end and air to the top
  without harshness, and it is known for the "low-end trick": boosting and cutting the same low
  frequency at once.
- The name is our own. The plugin is an independent model and is not made or endorsed by any
  hardware maker.

## What it does

- A low shelf that can boost and cut at the same frequency at the same time.
- A high boost with adjustable bandwidth, and a separate high cut.
- A tube stage that adds gentle warmth when you push it.
- Input and output trims, dry/wet mix, A/B compare and factory presets.
- Optional oversampling (1x, 2x or 4x), with separate settings for playback and rendering.

## How it was made

- **Published sources first.** We built the hardware spec from what we could find: official
  material from the original makers, plus articles, measurements, recordings and write-ups shared
  by audio engineers and enthusiasts.
- **Then our main software reference.** We fitted the model against UADx Pultec EQP-1A 1.2.16, so expect
  those two to lie close.
- **Then side by side.** We measured it next to UADx Pultec EQP-1A 1.2.16, Relic RF-EQ1-A 0.4.6 and
  Analog Obsession POORTEC 1.0.0.
- We do not claim how close it is to any particular unit. Old units also differ from each other.

## Measured next to other plugins

We measured ASP Pullteq P-A1 and other software models of the same kind of EQ at identical settings (48 kHz). Each graph lists the exact settings under its title, so you can check them on your own copy.

**1. What does a high boost at 10 kHz do?**

![High boost at 10 kHz](plugins/devices/pullteq-pa1/manual/images/comparison-1-simple-high-boost.png)

**2. What happens when you boost and cut the lows together at 60 Hz?**

![Low boost and cut together at 60 Hz](plugins/devices/pullteq-pa1/manual/images/comparison-2-simple-low-boost-and-cut.png)

**3. What does a big low boost with the most high cut do?**

![Big low boost with the maximum high cut](plugins/devices/pullteq-pa1/manual/images/comparison-3-strong-low-boost-high-cut.png)

**4. What do a big low boost and a big high boost do together?**

![Big low boost and big high boost](plugins/devices/pullteq-pa1/manual/images/comparison-4-strong-low-and-high-boost.png)

**5. How much distortion does it add as you push the level?**

![Distortion against input level](plugins/devices/pullteq-pa1/manual/images/comparison-5-distortion.png)

**6. Which harmonics does it add?**

![Added harmonics at 0 dBFS](plugins/devices/pullteq-pa1/manual/images/comparison-6-harmonics.png)

How to read these honestly:

- The other plugins in the graphs are UADx Pultec EQP-1A 1.2.16, Relic RF-EQ1-A 0.4.6 and Analog Obsession POORTEC 1.0.0. The graphs show plugins only, so they show how the plugins differ, not which one is closest to any real unit.
- UADx Pultec EQP-1A, Relic RF-EQ1-A and Analog Obsession POORTEC are trademarks of their respective owners. They are named only to say what was measured; their owners have not endorsed or reviewed this plugin.
- One of the other models has no high-boost bandwidth control, so it cannot be set exactly the same, and plugins set input level differently, which shifts the distortion curves.
- Dials run from 0 to 10; bandwidth runs from 0 (sharp) to 10 (broad).

Each graph is explained in the [user manual](plugins/devices/pullteq-pa1/manual/manual.md#10-how-it-measures).

Version: 1.1.0. User manual: [manual.md](plugins/devices/pullteq-pa1/manual/manual.md).

## Formats and platforms

| | Windows 10/11 (x64) | macOS 12+ | Linux (x64) |
|---|---|---|---|
| VST3 | yes | yes | yes |
| CLAP | yes | yes | yes |

## Download

Download the plugin from [Gumroad](https://cloudsp.gumroad.com/l/pullteq-pa1). It is free: enter 0,
or pay what you like.

The [Releases](https://github.com/cloudsp-audio/asp-pullteq-pa1/releases) page has the list of
changes and the PDF manual for each version.

### macOS: first start

The Mac builds are signed, but not yet with a paid Apple developer certificate, so macOS marks a
downloaded copy as "from an unidentified developer". After copying the plugin into your plugin
folder, clear that mark once in Terminal:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"ASP Pullteq P-A1.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/CLAP/"ASP Pullteq P-A1.clap"
```

A plugin you build yourself on your own Mac does not need this.

<details>
<summary><b>Build from source</b> (for developers)</summary>

You need:

- CMake 3.25 or newer and Git.
- A C++20 compiler: Visual Studio 2022 or newer (Windows), Xcode 14 or newer (macOS), GCC 11+ or
  Clang 14+ (Linux).
- Python 3 (optional, for `scripts/build.py`).

JUCE is downloaded automatically (version 9.0.5). If you already have JUCE, set the `JUCE_DIR`
environment variable to its folder to skip the download.

The shared code lives in a second repository,
[asp-framework](https://github.com/cloudsp-audio/asp-framework), included here as a git submodule
in `framework/`. Clone with `--recursive` so it comes along. If you cloned without it, run
`git submodule update --init --recursive`.

### Windows

Open "Developer PowerShell for VS" (or any terminal where `cmake` and `git` work), then:

```
git clone --recursive https://github.com/cloudsp-audio/asp-pullteq-pa1.git
cd asp-pullteq-pa1
cmake -B build
cmake --build build --config Release --parallel 4
```

### macOS

```
git clone --recursive https://github.com/cloudsp-audio/asp-pullteq-pa1.git
cd asp-pullteq-pa1
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
```

### Linux

Install the packages JUCE needs first (Ubuntu/Debian):

```
sudo apt-get update
sudo apt-get install -y build-essential cmake git libasound2-dev libjack-jackd2-dev \
  libcurl4-openssl-dev libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev \
  libxcursor-dev libxext-dev libxi-dev libxinerama-dev libxrandr-dev libxrender-dev \
  libglu1-mesa-dev mesa-common-dev
```

Then:

```
git clone --recursive https://github.com/cloudsp-audio/asp-pullteq-pa1.git
cd asp-pullteq-pa1
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
```

### Where the plugins end up

```
build/plugins/devices/pullteq-pa1/pullteq_pa1_plugin_artefacts/Release/VST3/ASP Pullteq P-A1.vst3
build/plugins/devices/pullteq-pa1/pullteq_pa1_plugin_artefacts/Release/CLAP/ASP Pullteq P-A1.clap
```

Copy them into your plugin folder:

| | VST3 | CLAP |
|---|---|---|
| Windows | `C:\Program Files\Common Files\VST3` | `C:\Program Files\Common Files\CLAP` |
| macOS | `~/Library/Audio/Plug-Ins/VST3` | `~/Library/Audio/Plug-Ins/CLAP` |
| Linux | `~/.vst3` | `~/.clap` |

### Options

| Option | Default | Meaning |
|---|---|---|
| `ASP_BUILD_TESTS` | `OFF` | Also build the device tests (downloads Catch2). Run them with `ctest --test-dir build -C Release`. |
| `JUCE_DIR` | empty | Path to a JUCE checkout. Empty means "download JUCE 9.0.5". |

Or use the script, which runs the same commands: `python scripts/build.py` (add `--tests` for the
tests).

</details>

## Contributing

Issues and pull requests are welcome. Please read [CONTRIBUTING.md](CONTRIBUTING.md) first.
`main` holds the released versions; `develop` holds the next one.

## Licence

GNU Affero General Public License version 3 (AGPL-3.0), see [LICENSE](LICENSE). Third-party code
and its licences are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Independence and trademarks

ASP Pullteq P-A1 is an independent work by ClouDSP. "Inspired by" names the hardware we studied. We studied publicly available information about how
the original hardware works, measured the output of existing software, and wrote our own model.

- It is not made, licensed, sponsored or endorsed by the maker of the original hardware or by any
  other company, and ClouDSP has no connection to them.
- It contains no code, artwork or other material from any hardware or plugin maker. The code, the
  graphics and the name are our own.
- It does not claim to be the original hardware or an official version of it.

Pultec and EQP-1A are trademarks of their owner, named here only to say which hardware inspired this plugin.
VST is a registered trademark of Steinberg Media Technologies GmbH.
