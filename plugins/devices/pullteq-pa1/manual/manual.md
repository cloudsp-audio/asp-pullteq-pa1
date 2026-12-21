# ASP Pullteq P-A1 User Manual

![ASP Pullteq P-A1](images/plugin.png)

ASP Pullteq P-A1 is a free equalizer plugin by ClouDSP. It is a model of a classic 1950s passive
tube program equalizer: a broad, smooth low shelf, an airy high boost, a gentle high cut and a
tube stage that adds warmth when you push it.

This manual explains every control, gives you some starting points, and answers common questions.
You do not need to know the original hardware to use it.

## Contents

1. [What it is](#1-what-it-is)
2. [Installing](#2-installing)
3. [Quick start](#3-quick-start)
4. [The front panel](#4-the-front-panel)
5. [The low-end trick: boost and cut together](#5-the-low-end-trick-boost-and-cut-together)
6. [The top bar](#6-the-top-bar)
7. [Presets](#7-presets)
8. [Mouse and keyboard](#8-mouse-and-keyboard)
9. [Starting points](#9-starting-points)
10. [How it measures](#10-how-it-measures)
11. [Troubleshooting and questions](#11-troubleshooting-and-questions)
12. [Licence and independence](#12-licence-and-independence)

---

## 1. What it is

A *program equalizer* is an EQ made for whole instruments, groups and full mixes, not for
surgical fixes. Its curves are wide and gentle, so it is hard to make things sound harsh with it.

### The original unit and how it is used

The unit that inspired this plugin is a passive program equalizer from the 1950s. "Passive" means
that the EQ part is made of coils, capacitors and resistors, and a tube amplifier makes up the lost
level afterwards. It is used on whole mixes, drum buses, bass, vocals and instruments, in three
ways:

- **Low boost and cut together**, to make a firm, deep low end without boom.
- **High boost for air**, to open up a dull sound without making it harsh.
- **A gentle high cut**, to soften a bright source.

Small settings already change the sound a lot. Engineers often keep the dials below 5.

ASP Pullteq P-A1 is our own software model of this kind of unit. It is not made by, or approved by,
any hardware maker.

What you get:

- A low shelf that can **boost and cut at the same frequency at the same time**.
- A high boost with adjustable width (Bandwidth), and a separate high cut.
- A tube stage that adds gentle warmth, more when you drive it harder.
- Input and output trims, a dry/wet Mix, A/B compare and factory presets.
- Optional oversampling (up to 4x), with separate settings for playback and for rendering.

### Our extra features (the top bar)

The strip above the panel holds tools the original did not have. Each is explained in
[The top bar](#6-the-top-bar).

| Feature | In one line |
|---|---|
| **Presets** | Factory settings sorted by use, plus your own. Load, save and browse them. |
| **A / B** | Two slots, to compare two settings at once. |
| **In and Out trims** | Set the level into and out of the plugin, -24 to +24 dB each. In also sets how hard the tube stage is driven. |
| **Link** | Moves In and Out in opposite directions, so the loudness stays about the same. |
| **Mix** | Blends the clean and processed sound, 0 to 100 %. |
| **Power (bypass)** | Switches the plugin off and on without clicks. |
| **Oversampling** | Runs the plugin at 2x or 4x for cleaner highs, at the cost of CPU. |
| **Menu** | Window size, graphics options, preset folder, help and About. |

Formats: VST3 and CLAP, for Windows, macOS and Linux. The plugin works on mono and stereo tracks.

---

## 2. Installing

Download the plugin from [Gumroad](https://cloudsp.gumroad.com/l/pullteq-pa1). It is free: enter 0,
or pay what you like. Then copy the plugin file into your plugin folder:

| System | VST3 folder | CLAP folder |
|---|---|---|
| Windows | `C:\Program Files\Common Files\VST3` | `C:\Program Files\Common Files\CLAP` |
| macOS | `~/Library/Audio/Plug-Ins/VST3` | `~/Library/Audio/Plug-Ins/CLAP` |
| Linux | `~/.vst3` | `~/.clap` |

The files are called `ASP Pullteq P-A1.vst3` and `ASP Pullteq P-A1.clap`. Start your DAW and let it
scan for new plugins. The plugin is listed under **ClouDSP**, usually in the effects or filter
group.

On Windows, the folders are inside `Program Files`, so copying into them needs administrator
rights.

### macOS: first start

The Mac builds are signed, but not yet with a paid Apple developer certificate, so macOS marks a
downloaded copy as "from an unidentified developer". After copying the plugin into your plugin
folder, clear that mark once in Terminal:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"ASP Pullteq P-A1.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/CLAP/"ASP Pullteq P-A1.clap"
```

A plugin you build yourself on your own Mac does not need this.

### Files the plugin makes

| What | Where |
|---|---|
| Your presets | `Documents/ClouDSP/ASP Pullteq P-A1/Presets` |
| Settings shared by all ClouDSP plugins | Windows: `%APPDATA%\ClouDSP\settings.json`<br>macOS: `~/Library/Application Support/ClouDSP/settings.json`<br>Linux: `~/.config/ClouDSP/settings.json` |

### Uninstalling

1. Close your DAW.
2. Delete the plugin files from the folders above.
3. If you also want to remove your presets and settings, delete the `ClouDSP` folders in
   Documents and in the settings location above. Copy your presets somewhere safe first.

---

## 3. Quick start

1. Put **ASP Pullteq P-A1** on a track or bus.
2. Pick a factory preset from the preset bar at the top (see [Presets](#7-presets)), or start from
   the flat **Default**.
3. For more low end: choose a **Low Frequency**, then turn up **Low Boost**.
4. For more air: choose a **High Frequency**, then turn up **High Boost**. Use **Bandwidth** to
   make the boost narrower or wider.
5. Click the power icon in the top bar to hear the track without the plugin, and again to bring it
   back.
6. If the plugin made the track louder, turn the **Out** trim down until the level matches. Louder
   almost always sounds "better", so compare at equal loudness.
7. Save your sound with **Save…** in the preset menu.

---

## 4. The front panel

![The front panel, numbered](images/overview-numbered.png)

| # | Control | What it does | Range |
|---|---|---|---|
| 1 | **Low Frequency** | Chooses the frequency of the low band. Boost and cut both use it. | 20, 30, 60, 100 Hz |
| 2 | **Low Boost** | Raises the low end. | 0 to 10 |
| 3 | **Low Atten** | Lowers the low end ("atten" means attenuate, cut). | 0 to 10 |
| 4 | **High Frequency** | Chooses the centre of the high boost. | 3, 4, 5, 8, 10, 12, 16 kHz |
| 5 | **High Boost** | Raises the highs around the chosen frequency. | 0 to 10 |
| 6 | **Bandwidth** | Sets how wide the high boost is. | 0 (sharp) to 10 (broad) |
| 7 | **High Atten** | Lowers the top end. Atten Sel chooses where. | 0 to 10 |
| 8 | **Atten Sel** | Chooses the frequency of the high cut. | 5, 10, 20 kHz |
| 9 | **In/Out switch** | IN: the EQ is working. OUT: the EQ is flat, but the sound still passes through the tube stage. | IN, OUT |
| 10 | **Power switch** | ON: the plugin is working. OFF: the plugin is bypassed. | ON, OFF |
| 11 | **Power lamp** | Lit while the plugin is on. Click it to switch power on or off. | |

**Reading the dials.** The 0 to 10 scales are dial positions, as on the hardware, not decibels.
Small numbers already make a clear difference; you rarely need more than 5. "CPS" on the panel
means cycles per second (Hz), and "KCS" means kilocycles per second (kHz).

**Hearing a value.** Hover the mouse over any control to see its exact value.

**Built-in starting values:** Low Frequency 30 Hz, High Frequency 8 kHz, Atten Sel 10 kHz, every
amount and Bandwidth at 0, and the In/Out switch on IN. With these settings the EQ is flat.

### Low band

![Low band](images/section-low.png)

Choose a **Low Frequency** first. It sets where the low shelf works:

- **20 and 30 Hz**: deep sub-bass, felt more than heard. Good on mixes and electronic music.
- **60 Hz**: the body of a kick drum and bass guitar.
- **100 Hz**: warmth and weight on bass, guitars and vocals. Too much sounds boomy.

**Low Boost** lifts everything below the chosen frequency in a broad, smooth curve. **Low Atten**
lowers it. You can use both at once; see [the low-end trick](#5-the-low-end-trick-boost-and-cut-together).

The IN switch, on the far left of the panel, belongs to the whole EQ, not only to the low band.

### High boost

![High boost](images/section-high.png)

- **High Frequency** chooses where the boost is centred. 3 to 5 kHz adds presence and bite. 8 to
  16 kHz adds air and sparkle.
- **High Boost** sets how much.
- **Bandwidth** sets how wide the boost is. Near 0 (sharp), the boost is narrow and focused, and
  sounds forward. Near 10 (broad), it is wide and smooth, and sounds like open air.

### High cut and power

![High cut and power](images/section-cut-and-power.png)

- **High Atten** lowers the top end. Use it to soften harsh or bright sources, or to tame a high
  boost.
- **Atten Sel** chooses where the cut works: 5 kHz is a strong darkening, 10 kHz a softer one,
  20 kHz only the very top.
- The **Power** switch and the lamp turn the whole plugin on and off. This is the same control as
  the power icon in the top bar and the bypass button of your DAW. Switching makes a short, smooth
  fade, so it does not click.

**In/Out switch or Power?** The In/Out switch flattens the EQ but keeps the tube stage, so you
can hear what the EQ curves do on their own. Power OFF bypasses the whole plugin.

---

## 5. The low-end trick: boost and cut together

The best-known way to use this kind of equalizer is to turn **Low Boost** and **Low Atten** up at
the same time.

You might expect them to cancel each other. They do not. The boost and the cut have different
shapes, so together they make a curve that neither can make alone: a firm, deep low end with
less boom and muddiness just above it. It is a favourite on kick drums and bass.

Try it:

1. Set **Low Frequency** to 60 Hz.
2. Turn **Low Boost** to about 4.
3. Slowly turn **Low Atten** up from 0 and listen. The low end gets tighter and cleaner.
4. Stop when it sounds right. If the low end gets thin, back the cut off again.

The balance between the two knobs matters: more boost than cut keeps the weight, more cut than
boost makes the low end leaner. The factory presets **Kick Tight** and **Bass Girth** use this
trick.

---

## 6. The top bar

The strip above the panel holds the tools the original hardware did not have.

![The top bar, numbered](images/top-bar-numbered.png)

| # | Control | What it does |
|---|---|---|
| 1 | **Previous / Next** | Loads the previous or next preset in the same folder. |
| 2 | **Preset name** | Shows the loaded preset. Click it to open the preset browser. |
| 3 | **A / B** | Two slots for comparing two settings. |
| 4 | **In** | Input trim, -24 to +24 dB. |
| 5 | **Link** | Links the In and Out trims. |
| 6 | **Out** | Output trim, -24 to +24 dB. |
| 7 | **Mix** | Blends the original (dry) and processed (wet) sound, 0 to 100%. |
| 8 | **Power** | Turns the plugin on and off (bypass). Lit means on. |
| 9 | **Oversampling** | Shows and sets the oversampling, for example "2x LP". |
| 10 | **Menu** | Settings, preset folder, help and information. |

### In, Out and Link

- **In** changes the level going into the equalizer. More input drives the tube stage harder,
  which adds warmth and, at high levels, audible distortion.
- **Out** changes the level of the processed sound. Use it to match loudness when you compare
  with the plugin off.
- **Link** (the chain icon): when it is lit, In and Out move in opposite directions. Turn In up by
  3 dB and Out goes down by 3 dB, so you can change the drive without changing the loudness much.
  When you switch Link on, Out jumps to the opposite of In.

Both trims start at 0 dB, and Link starts off. Changes are smoothed, so they do not click.

### Mix

**Mix** blends the original sound with the processed sound. 100% (the start value) is fully
processed; 0% is the original sound only. Lower values are a quick way to make any setting more
subtle. The In and Out trims work on the processed sound only, before the Mix.

### Power

The power icon turns the whole plugin on (lit) or off. It is the same control as the Power switch
on the panel and the bypass button of your DAW. Switching fades quickly (10 ms), so it does not
click.

### A/B compare

A/B lets you try a change and compare it with what you had.

1. Start on **A** with a sound you like.
2. Click **B** and change something. A keeps the settings you had.
3. Click **A** and **B** to switch between the two.

**Copy A to B** in the menu makes B the same as A again. The A/B slots are saved with your project.
They are not part of presets.

### Oversampling

Oversampling runs the plugin internally at a higher sample rate. This reduces aliasing (harsh,
false high tones that distortion can create), at the cost of more CPU. Oversampling matters most
when you drive the tube stage hard.

Click the oversampling button (9) to open its menu:

| Row | Choices | Starts at |
|---|---|---|
| **Real-time** (playback and recording) | 1x, 2x, 4x | 2x |
| Phase for real-time | Zero latency, Linear phase | Linear phase |
| **Offline** (render and export) | 1x, 2x, 4x | 4x |
| Phase for offline | Zero latency, Linear phase | Zero latency |

- **Real-time** is used while you play and record. Keep it low to save CPU.
- **Offline** is used when your DAW renders or exports. It can be higher, because nothing has to
  run live.
- **Zero latency** (shown as ZL) has the lowest delay, but changes the phase slightly.
- **Linear phase** (shown as LP) keeps the phase untouched, but adds a small delay. Your DAW
  compensates for it.

The button shows the real-time setting. At first it reads "2x LP"; after you change it, it might
read "1x ZL". The bottom of the menu
always shows the real-time latency in samples and milliseconds, whatever mode your DAW is in. After
an export, it also shows how long the last offline render took and at which oversampling.

### The menu

Click the three-line icon (10) to open the menu.

| Item | What it does |
|---|---|
| **Settings > UI Scale** | Sets the window size: 75%, 85%, 100%, 150% or 200%. |
| **Settings > GPU Acceleration** | Draws the window with your graphics card (ticked) or in software (not ticked). Only shown when your system offers both. |
| **Settings > Animations** | When ticked, knobs and switches glide smoothly to new values, for example when a preset loads. Untick it to make them jump at once. |
| **Settings > Save Settings as Default…** | Saves the current oversampling, UI scale, GPU acceleration and animation settings for new instances of every ClouDSP plugin. It asks first. |
| **Copy A to B** | See [A/B compare](#ab-compare). |
| **Open Preset Folder** | Shows your preset folder in your file manager. |
| **Change Preset Folder…** | Chooses another folder for your presets. Your old presets stay where they are. |
| **Manual** | Opens this manual. |
| **Report a Problem…** | Opens a new issue page on GitHub with details about your system filled in, and copies the same details to the clipboard. You need a free GitHub account to send it. |
| **About** | Shows the version, build date, plugin format, system and DAW. **Check for Updates** (or a click on the version) asks GitHub whether a newer version exists and offers to open its release page, which links to the download on Gumroad. **GitHub** opens the plugin's page on GitHub, **Copy Info** copies the details, and **Licences & Credits** lists the open-source software inside the plugin. |
| **Support Development…** | Opens a page about supporting the project. |

**Privacy.** The plugin only goes online when you click **Check for Updates**, **Report a
Problem**, **GitHub**, **Support Development**, or a link in the About box. Nothing is sent when
the plugin loads, and nothing is checked in the background.

**Where the window settings are kept.** Oversampling, UI Scale, GPU Acceleration and Animations
are settings for your computer, not for a song. They are not saved in projects or presets. Each new
instance of the plugin starts with the settings saved by **Save Settings as Default** (or the
built-in ones), and a project you open later uses them too. To keep a change for the future, use
**Save Settings as Default**.

---

## 7. Presets

![The preset browser](images/preset-browser.png)

Click the preset name to open the preset browser. Folders open to the side when you point at them.
A tick marks the preset that is loaded. Point at a preset to read its notes, if it has any.

- When no preset is loaded, the bar shows **-init-**.
- A `*` and an underline after the name mean you have changed something since loading it.
- The arrows left of the name load the previous or next preset in the same folder.

At the bottom of the browser:

- **Initialize Preset** sets every control to its built-in starting value (a flat EQ) and clears
  the preset name.
- **Save…** opens a form with a **Name**, optional **Notes** and a **Folder**. New presets go to
  the `User` folder unless you pick another. If the name already exists, you are asked before it
  is replaced.
- **Delete** deletes the loaded preset, after asking. The file goes to the Recycle Bin (Windows)
  or the Trash (macOS).

### What a preset holds

A preset holds the eight equalizer controls, the In/Out switch, the In and Out trims, Link and Mix.
It does not hold Power, A/B, oversampling, or the window settings.

### The Default preset

A new instance of the plugin loads the preset called **Default** from the top of your preset
folder. To start every new instance your own way, save a preset named "Default" in the top
folder (not in a subfolder) and replace the old one. If there is no Default preset, the plugin
starts with the built-in values.

A project you saved earlier always restores its own settings. It never loads Default.

### Your preset folder

Presets are ordinary files ending in `.aspreset`, in `Documents/ClouDSP/ASP Pullteq P-A1/Presets`.
You can copy them to another computer, share them, and sort them into your own folders. The
browser lists up to 1000 presets, in folders up to 10 levels deep.

The factory presets are copied into the folder when the plugin starts and finds no `Default`
preset there. Existing files are never overwritten. To get back factory presets you deleted, move
or rename `Default.aspreset` and open the plugin again.

### Factory presets

**Default** is a flat starting point. The others are grouped by what they are for. Treat them as
starting points and adjust to your material.

**Bass**: weight, warmth and definition for bass guitar, synth bass and sub-bass.
Bass Simple, Bass Girth, Bass DI Warmth, Bass Fingers, Bass Dark Sub, Bass Defined,
Bass Round Top, Sub Loop, Bass Dub Dark, Sub Thin Top.

**Drums**: kick, snare, overheads and room microphones.
Kick Tight, Kick Driven, Kick Click, Snare Fat, Overheads Shine, Overheads Tight, Room Clean.

**Bus**: gentle shaping for a drum bus or a full mix.
Drum Bus Earth and Air, Drum Bus Excite, Mix Low and Air, Mix Air and Weight, Mix Air,
Gentle Polish.

**Vocals**: presence and air for lead and backing vocals.
Vocal Forward, Vocal Lift, Vocal Sheen.

**Guitar**: acoustic and electric guitar.
Electric Bite, Acoustic Presence.

**Tone**: general brightening and clean-up for any source.
Simple Air, Bright Lift, Sample Cleaner.

The factory presets also appear in your DAW's own preset (program) list, in the order above. Your
own presets do not.

---

## 8. Mouse and keyboard

| Action | What happens |
|---|---|
| **Drag up or down** | Turns a knob. Up turns it clockwise. |
| **Mouse wheel** | Turns a knob. On the panel, one step is 0.1 on a 0 to 10 dial, or one position on a frequency selector. |
| **Hover** | Shows the exact value of a control. |
| **Double-click** | Opens a box where you type a value. Press Enter to apply. Press Esc, or click elsewhere, to cancel. Works on all knobs and selectors, not on switches. |
| **Alt + click** | Resets a knob or selector to its built-in starting value. Holding Alt during a drag holds the starting value. |
| **Ctrl + drag** (Cmd on a Mac) | Fine adjustment, at one tenth of the speed. On the 0 to 10 dials and the top bar knobs. |
| **Shift + drag** | Snaps to round values: whole numbers on the 0 to 10 dials, 1 dB steps on In and Out, 10% steps on Mix. |
| **Right-click** | Opens your DAW's own menu for that control (for automation and similar), where the DAW offers one. Some DAWs have none; then nothing happens. |

Switches (In/Out and Power) change with a click. You can also drag them: drag the In/Out switch
up for IN and down for OUT; drag the Power switch up for OFF and down for ON, as the knob turns.

You can press or release Shift, Ctrl and Alt in the middle of a drag; the knob does not jump. If
you hold more than one, the one you pressed last counts.

### Typing values

The type-in box understands units and simple maths:

- A plain number: `4.5`.
- A unit: `3 dB`, `50%`, `60 Hz`, `10 kHz` or `10k`. Units are optional.
- For the frequency selectors, type the number on the panel: `60` means 60 Hz and `8` means
  8 kHz. The selector jumps to the nearest position.
- Sums: `3+1.5`, `12/2`, with `+ - * /` and brackets.
- A change to the current value: start with a doubled sign. `++1` adds 1, `--1` takes 1 away,
  `**2` doubles, `//2` halves.

Values outside a control's range are set to the nearest allowed value.

---

## 9. Starting points

These are places to start, not rules. Every recording is different: listen, then adjust. Always
compare with the plugin off at equal loudness (use the Out trim).

**Kick drum: deep and tight**

- Low Frequency 60 Hz, Low Boost about 3, Low Atten about 5.
- For more beater click: High Frequency 4 kHz, High Boost about 2, Bandwidth about 3.
- Preset: **Kick Tight**.

**Bass: more weight, softer top**

- Low Frequency 60 Hz (or 100 Hz for a warmer, fuller sound), Low Boost about 4.
- If the bass sounds too clanky, add High Atten at 5 kHz, about 3 to 5.
- Presets: **Bass Simple**, **Bass Round Top**.

**Vocal: air and presence**

- High Frequency 10 or 16 kHz, High Boost about 4, Bandwidth high (8 to 10) for a smooth, open
  top.
- To clear low rumble, Low Frequency 100 Hz with Low Atten about 3.
- Presets: **Vocal Lift**, **Vocal Sheen**.

**Mix bus: gentle weight and air**

- Low Frequency 30 Hz, Low Boost about 2 to 3.
- High Frequency 12 or 16 kHz, High Boost about 2, Bandwidth about 3, Atten Sel at 20 kHz.
- Keep it subtle. If in doubt, lower the Mix.
- Presets: **Mix Low and Air**, **Gentle Polish**.

---

## 10. How it measures

These graphs come from our own test signals, run through the finished plugin at 48 kHz with every
trim at 0 dB. They show what the plugin does, so you know what to expect. Each graph answers one
question, and the text under it says how to read it. The knob settings are printed under each title
(dial numbers 0 to 10, as on the panel), so you can set the same on your own copy.

UADx Pultec EQP-1A, Relic RF-EQ1-A and Analog Obsession POORTEC are trademarks of their respective
owners. They are named only to say what was measured; their owners have not endorsed or reviewed
this plugin.

The graphs also show three other plugins at the same settings, only so you can see how the lines
compare: UADx Pultec EQP-1A 1.2.16, Relic RF-EQ1-A 0.4.6 and Analog Obsession POORTEC 1.0.0. We
make no claim about which is best or closest to any hardware. The graphs show plugins only; our model itself is
built from the hardware's circuit and published measurements of real units. During
development UADx Pultec EQP-1A 1.2.16 (the dashed green line) was used as a reference, so ASP lying
close to it is by design.

### What does a high boost at 10 kHz do?

![High boost at 10 kHz](images/comparison-1-simple-high-boost.png)

Each line shows how much louder (above 0 dB) or quieter (below 0 dB) each frequency comes out, with
the High Boost at about 5 on 10 kHz. The hump on the right is the added "air".

### What happens when you boost and cut the lows together at 60 Hz?

![Low boost and cut together at 60 Hz](images/comparison-2-simple-low-boost-and-cut.png)

With Low Atten (5) turned up further than Low Boost (3) at 60 Hz, the cut wins, so the line sits
about 3 dB lower through the bass. The small High Boost at 4 kHz adds about 2 dB of presence on the
right.

### What does a big low boost with the most high cut do?

![Big low boost with the maximum high cut](images/comparison-3-strong-low-boost-high-cut.png)

A big Low Boost at 60 Hz with High Atten at full on 5 kHz tilts the whole sound: up to about 16 dB
more deep bass on the left, and much darker treble on the right.

### What do a big low boost and a big high boost do together?

![Big low boost and big high boost](images/comparison-4-strong-low-and-high-boost.png)

A big Low Boost at 100 Hz and a big High Boost at 3 kHz together lift both ends of the sound: about
+14 dB in the deep bass and about +10 dB near 3 kHz, with a smaller lift of about +5 dB around
1 kHz.

### How much distortion does it add as you push the level?

![Distortion against input level](images/comparison-5-distortion.png)

The higher a line, the more distortion (THD, in percent) the plugin adds at that input level. This
is a 100 Hz sine with every EQ control at 0. ASP stays very clean until the level is very high: 0.004 %
at -20 dBFS in, 0.065 % at 0 dBFS in, and 0.5 % at +10 dBFS in. The dotted blue line marks where
ASP reaches 1 %, at +14 dBFS. Above that it rises steeply (2.3 % at +20 dBFS, 8.4 % at +24 dBFS).
Normal music levels sit far below this. The Relic RF-EQ1-A and Analog Obsession POORTEC lines stop at
+12 dBFS, the highest level we measured them at.

### Which harmonics does it add?

![Added harmonics at 0 dBFS](images/comparison-6-harmonics.png)

Each bar shows how loud one added overtone (a harmonic) is compared with the note itself. Closer to
0 dB is louder. This is a 100 Hz sine at 0 dBFS with every EQ control at 0. For ASP, the 2nd
harmonic is about 66 dB below the note and the 3rd about 67 dB below. Higher ones are quieter still.
This is the gentle warmth of the tube stage. Push the In trim up for more.

- Method: 48 kHz, the same settings on every plugin, frequency response measured with a quiet
  impulse (-40 dBFS), distortion measured with steady sines from -40 to +24 dBFS.
- These are measurements of plugins only. They show how the plugins differ from each other, not
  which one is closest to the hardware.

More graphs are on the project's [GitHub page](https://github.com/cloudsp-audio/asp-pullteq-pa1).

---

## 11. Troubleshooting and questions

**The plugin does not show up in my DAW.**
Check that the file is in the right folder (see [Installing](#2-installing)), then rescan plugins
in your DAW or restart it. Make sure your DAW supports the format you installed (VST3 or CLAP).

**macOS will not open the plugin, or warns about an unidentified developer.**
Run the Terminal commands in [macOS: first start](#macos-first-start).

**The window is too small or too big.**
Open the menu and choose another **UI Scale**. To keep it for new instances, use **Save Settings
as Default**.

**The window looks wrong, flickers or feels slow.**
Open the menu and switch **GPU Acceleration** off (or on). If the window still feels slow, untick
**Animations**.

**The plugin uses too much CPU.**
Set the **Real-time** oversampling to 1x. You can keep **Offline** higher for a clean export.

**The sound is delayed.**
Linear-phase oversampling adds a small delay. The menu shows the exact latency, and your DAW
should compensate. Choose **Zero latency** if you need no delay at all, for example while
recording.

**My level jumps when I turn the plugin on.**
The EQ changes the level. Match it with the **Out** trim.

**My saved project opens with different oversampling or window size.**
These are computer settings, not project settings (see [The menu](#the-menu)). Set them as you like
and use **Save Settings as Default**.

**Right-click does nothing.**
Right-click opens your DAW's own menu for a control, and some DAWs have none. Use double-click to
type a value and Alt + click to reset.

**My factory presets are gone.**
See [Your preset folder](#your-preset-folder) for how to get them back.

**Does the plugin go online?**
Only when you click an item that needs the internet, such as **Check for Updates**. See
[The menu](#the-menu).

**How do I report a problem or ask for a feature?**
Use **Report a Problem…** in the menu, or open an issue on the
[GitHub page](https://github.com/cloudsp-audio/asp-pullteq-pa1/issues). Please describe what you
did, what happened and what you expected.

---

## 12. Licence and independence

ASP Pullteq P-A1 is made by ClouDSP and is free software under the GNU Affero General Public
License version 3 (AGPL-3.0). The source code is on
[GitHub](https://github.com/cloudsp-audio/asp-pullteq-pa1). The open-source software it uses, with
each licence, is listed in the plugin under **About > Licences & Credits**.

ASP Pullteq P-A1 is an independent software model. ClouDSP has no connection to any maker of the
hardware that inspired it, and the plugin is not made, licensed or endorsed by them. The name,
graphics and code are our own.

VST is a registered trademark of Steinberg Media Technologies GmbH.

© 2026 ClouDSP.
