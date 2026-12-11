# ASP Pullteq P-A1 User Manual

By ClouDSP. First draft, 2026-11-26. Version 0.1.0.

---

## 1. Welcome

Thank you for using ASP Pullteq P-A1.

A tube program equaliser modelled on the circuit of the classic 1950s passive design: broad low-end boost and cut, airy highs and real tube warmth, with oversampling, A/B compare and dry/wet mix.

What you get:

- The classic low shelf, with boost and cut at the same frequency.
- A high boost with adjustable bandwidth, and a separate high cut.
- A tube stage that adds gentle warmth when you push it.
- Input and Output trims, a Mix knob, A/B compare and presets.
- Oversampling for cleaner highs, if you want it.

**Independence note.** ASP Pullteq P-A1 is an independent software model. ClouDSP has no connection to any maker of the hardware that inspired it.

© 2026 ClouDSP. Free software under the GNU AGPL v3.

---

## 2. Install and uninstall

### Windows

Put the plugin files in your plugin folders.

| Format | File | Folder |
|---|---|---|
| VST3 | `ASP Pullteq P-A1.vst3` | `C:\Program Files\Common Files\VST3` |
| CLAP | `ASP Pullteq P-A1.clap` | `C:\Program Files\Common Files\CLAP` |

Then start your DAW and let it scan for new plugins. See [Troubleshooting](#9-troubleshooting-and-faq) if it does not show up.

### macOS and Linux

Coming later.

### Folders the plugin uses

| What | Where |
|---|---|
| Presets | `Documents/ClouDSP/ASP Pullteq P-A1/Presets` |
| Settings file | `settings.json` in `ClouDSP` inside your user app-data folder. On Windows this is `%APPDATA%\ClouDSP\settings.json`. |

The plugin makes the preset folder by itself if it is missing. The settings file is shared by all ClouDSP plugins.

### Uninstall

1. Close your DAW.
2. Delete the plugin file from the folder in the table above.
3. If you also want to remove your own data, delete the `ClouDSP` folders in Documents and in your app-data folder. This removes your presets. Copy them somewhere safe first.

---

## 3. Quick start

1. Add **ASP Pullteq P-A1** to a track or bus. You will find it under ClouDSP, in the Filter or EQ group of your DAW.
2. Pick a starting point from the preset bar at the top. Try one of the factory presets (see [Presets](#7-presets)).
3. Check the power knob and the **In/Out** switch. The plugin only changes the sound when the power is On and the switch is on In.
4. Turn the knobs. Low end: choose a frequency, then turn **Low Boost** up. High end: choose a frequency, then turn **High Boost** up.
5. Click **A**, then **B**, to compare two settings. Click the power icon to hear the sound without the plugin.
6. If the level changed, use the **Out** trim to match it to the original. Honest comparisons need equal loudness.
7. Save your settings with **Save…** in the preset menu.

---

## 4. The hardware controls

The faceplate follows the hardware. It has no text labels, so the names below are the hardware names. Hover tooltips do not exist in this plugin.

Most amount knobs run from **0 to 10**. This is a dial position, as on the hardware, not a number in dB.

### Low section

| Control | What it does | Range or positions |
|---|---|---|
| **Low Frequency** | Chooses the corner of the low shelf. One selector serves both boost and cut. | 20 Hz, 30 Hz, 60 Hz, 100 Hz. Starts at 30 Hz. |
| **Low Boost** | Raises the low end. | 0 to 10. Starts at 0. |
| **Low Atten** | Lowers the low end. | 0 to 10. Starts at 0. |

### High section

| Control | What it does | Range or positions |
|---|---|---|
| **High Frequency** | Chooses the frequency of the high boost. | 3 kHz, 4 kHz, 5 kHz, 8 kHz, 10 kHz, 12 kHz, 16 kHz. Starts at 8 kHz. |
| **High Boost** | Raises the highs around the chosen frequency. | 0 to 10. Starts at 0. |
| **Bandwidth** | Sets how wide the high boost is. | 0 is sharp. 10 is broad. Starts at 0. |
| **High Atten** | Lowers the highs. | 0 to 10. Starts at 0. |
| **Atten Sel** | Chooses the frequency of the high cut. | 5 kHz, 10 kHz, 20 kHz. Starts at 10 kHz. |

### Power and In/Out

| Control | What it does |
|---|---|
| **Power** (knob and lamp) | ON means the plugin is working. OFF means it is bypassed. The lamp follows the knob, and you can click the lamp to switch. This is the same as the Bypass of your DAW. |
| **In/Out** | IN puts the equaliser in the signal path. OUT takes it out. |

### The low-end trick: boost and cut together

Turn **Low Boost** and **Low Atten** up at the same time, on the same Low Frequency.

You might expect them to cancel. They do not. The boost is a broad hump, and the cut is a steeper dip just above it. The result is a tight, deep bass with no mud. This is why the design is loved on kick drums and bass.

Try it:

1. Set **Low Frequency** to 60 Hz.
2. Turn **Low Boost** to about 4.
3. Slowly add **Low Atten**, from 0 up to about 3.
4. Listen to the low end become firm and clean.

### The high boost and Bandwidth

- Low **Bandwidth** (near 0) makes a narrow, pointed boost. It sounds present and forward.
- High **Bandwidth** (near 10) makes a wide, smooth boost. It sounds like air.

Use **High Atten** with **Atten Sel** to soften the top if the boost is too bright.

### How the controls turn

There are three kinds of control.

- **Free knobs** turn smoothly.
- **Stepped knobs** (the frequency selectors) click between positions.
- **Switches** jump between two states.

Every control turns clockwise when you drag up, and counterclockwise when you drag down. The power switch turns toward OFF when you drag up. The In/Out switch is the one exception: drag up for In, drag down for Out.

---

## 5. The top bar

The strip above the faceplate holds the tools that the original hardware did not have.

| Control | What it does | Range |
|---|---|---|
| **In** | Input trim. Changes the level going into the equaliser, and so how hard the tubes are driven. | -24 to +24 dB. Starts at 0 dB. |
| **Out** | Output trim. Changes the level leaving the plugin. | -24 to +24 dB. Starts at 0 dB. |
| **Link** (chain icon) | When lit, Out always moves the opposite way to In. Turn In up by 3 dB and Out goes down by 3 dB. | Off at start. |
| **Mix** | Blends the dry signal with the processed signal. | 0 to 100%. Starts at 100%. |
| **Power** (power icon) | Switches the plugin on or off. Lit means on. The change is a quick 10 ms fade, so there is no click. | |
| **A / B** | Two memory slots to compare settings. | |
| **Oversampling** | Opens the oversampling menu. | |
| Three-line icon | Opens the main menu (see [Settings](#8-settings)). | |

Changes to the trims and Mix are smoothed, so they do not click.

### A/B compare

- A and B start linked. A change on one slot also goes to the other, until you make B different from A.
- Switching from A to B and back, with no change, does not start a comparison.
- **Copy A to B** (in the main menu) makes B the same as A and links them again.
- The A/B choice is saved with your project. It is not saved in presets.

### Oversampling

Oversampling runs the plugin at a higher internal sample rate. This reduces aliasing, which is harsh, fake high tones. The price is more CPU.

Click the oversampling button to open the menu. The button shows the real-time factor and the phase, for example "2x ZL".

The menu has three rows.

| Row | Choices | Starts at |
|---|---|---|
| **Real-time** (playback and recording) | 1x, 2x, 4x, 8x, 16x | 1x (off) |
| **Offline** (render and export) | 1x, 2x, 4x, 8x, 16x | 4x |
| **Oversampling phase** | Zero latency, Linear phase | Zero latency |

- **Real-time** is used while you play or record. Keep it low to save CPU.
- **Offline** is used when your DAW bounces or exports. It can be high, because nothing has to run live.
- **Zero latency** (short form ZL) has the lowest delay. It changes the phase slightly.
- **Linear phase** (short form LP) keeps the phase untouched, but adds delay.

The footer of the menu shows the current latency in samples and milliseconds, and tells you when your DAW is rendering offline. At 1x, the plugin has no latency from oversampling. Your DAW compensates for the reported latency.

Higher factors use more CPU.

The oversampling settings are saved with your project. They are not in presets and not in A/B.

---

## 6. Mouse and keyboard

| Action | What happens |
|---|---|
| **Drag** a knob | Changes the value. Up turns clockwise. |
| **Double-click** a knob | Opens a box where you can type a value. Press Enter to apply. Press Esc, or click elsewhere, to cancel. |
| **Alt+click** or **Alt+drag** | Resets the knob to its starting value. |
| **Ctrl+drag** (Cmd on a Mac) | Fine adjust, about one tenth of the speed. Free knobs only. |
| **Shift+drag** | Snaps to whole numbers, 0 to 10. For the 0 to 10 knobs on the faceplate. |
| **Right-click** a knob | Opens your DAW's own parameter menu, where your DAW offers one. If it has none, nothing happens. |

### Typing a value

The type-in box understands simple maths. You can type:

- A plain number: `4.5`.
- A unit after it: `10k`, `3 dB`, `50%`. Units are optional. The units are dB, %, Hz, kHz and k. `k` means times 1000, so `10k` is 10 kHz.
- A sum: `3+1.5` or `12/2`. You can use `+ - * /` and brackets.
- A change to the current value: a doubled sign at the start works on the current value. `--1` means "current minus 1". `++1` means "current plus 1".

Values outside the range are limited to the nearest allowed value. Frequency selectors snap to the nearest position. Switches have no type-in box.

### Using the keys together

You can press or release Shift, Ctrl or Alt in the middle of a drag. It works at once and the knob does not jump. For example, drag to 7.1, then hold Ctrl and move gently to 7.0, all in one drag.

If you hold more than one key, only the one you pressed last counts. When you let it go, the earlier one takes over again.

---

## 7. Presets

The preset bar shows the name of the loaded preset. Click the name, or the down arrow, to open the preset menu. Use the left and right arrows to go to the previous or next preset in the folder.

- If nothing is loaded, the bar shows **-init-**.
- A `*` and an underline after the name mean you changed the preset since you loaded it.
- Hover over a preset in the menu to read its notes.

### Default and Initialize Preset

These are two different things.

| | What it is |
|---|---|
| **Default** | A preset, like any other. A new plugin loads it when you add it to a track. You can edit it, and you can replace it by saving a preset named "Default". |
| **Initialize Preset** | A menu command. It sets every control to the built-in starting values and clears the preset name (the bar shows -init-). It never uses the Default preset. |

Built-in starting values: Low Frequency 30 Hz, High Frequency 8 kHz, Atten Sel 10 kHz, all amounts and Bandwidth at 0, trims at 0 dB, Mix 100%, trim link off, In/Out on In.

### Startup rule

- A new plugin loads the preset called "Default". If there is no such file, it uses the built-in starting values.
- A project you saved earlier restores its own saved settings exactly. It never loads Default, even if you have changed Default since.

### The preset menu

- **Initialize Preset**: see above.
- **Save…**: opens a form with a Name, optional Notes and a Folder. New presets go to the `User` folder unless you choose another. If the name already exists, you are asked "Replace?". Choose **No** to go back to the form with your entries kept.
- **Delete**: deletes the loaded preset. You are asked first. The file goes to the Recycle Bin on Windows.

Folders in the preset folder appear as folders in the menu, and they open to the side.

### Your own presets

Presets are ordinary files that end in `.aspreset`, in `Documents/ClouDSP/ASP Pullteq P-A1/Presets`. You can:

- Copy them to another computer or share them.
- Make folders to sort them.
- Delete any of them, including the factory ones. The factory presets are copied out again if a file with that name is missing the next time the plugin starts. To get rid of one for good, you must delete it again.

Presets saved by another plugin cannot be loaded here. The plugin tells you.

A preset holds the nine hardware controls, the In and Out trims, Mix and the trim link. It does not hold power or bypass, A/B, oversampling, UI Scale or GPU Acceleration.

Main menu items for presets:

- **Open Preset Folder** shows the folder in your file manager.
- **Change Preset Folder…** picks another folder. Your old presets stay where they are. The plugin does not move any files.

The plugin lists up to 1000 presets, in folders up to 10 levels deep.

### Factory presets

The factory presets are listed here in the order they appear. **Default** comes first, followed by 25 more in five folders.

**Bass**

1. Bass Simple
2. Bass Girth
3. Bass DI Warmth
4. Bass Fingers
5. Bass Dark Sub
6. Bass Defined
7. Bass Round Top
8. Sub Loop
9. Bass Dub Dark
10. Sub Thin Top

**Bus**

11. Drum Bus Earth and Air
12. Drum Bus Excite
13. Mix Low and Air
14. Mix Air and Weight
15. Mix Air
16. Gentle Polish

**Shine**

17. Overheads Shine
18. Overheads Tight
19. Simple Air
20. Bright Lift
21. Kick Click

**Clean**

22. Room Clean
23. Sample Cleaner

**Top score**

24. Kick Tight
25. Vocal Forward

### Presets in your DAW's own list

The factory presets also appear in your DAW's own program or preset list, in the same order. Your own presets do not. Some DAWs, such as FL Studio and Reaper, show previous and next arrows for them. Others may not show them at all.

---

## 8. Settings

Open the main menu with the three-line icon.

| Item | What it does |
|---|---|
| **UI Scale** | Sets the window size: 75%, 85%, 100%, 150% or 200%. A tick marks the current choice. The default is 100%. It is saved with your project. |
| **GPU Acceleration** | Switches between the graphics card (on) and the software drawing mode (off). The change applies at once. Default is on. The item is hidden if only one drawing mode is available. |
| **Save Settings as Default** | Asks "Save oversampling, UI scale and GPU acceleration as default?" and, if you answer Yes, remembers your current choices for new plugins. |
| **Copy A to B** | See [A/B compare](#ab-compare). |
| **Open Preset Folder** | See [Presets](#7-presets). |
| **Change Preset Folder…** | See [Presets](#7-presets). |
| **About**, **Donate** | Not active yet. |
| **Version** | Shows the plugin version. |

### What Save Settings as Default saves

- Real-time oversampling.
- Offline oversampling.
- Oversampling phase (Zero latency or Linear phase).
- UI Scale.
- GPU Acceleration.

These apply to new plugin instances of every ClouDSP plugin. Projects you saved before keep their own settings. The choices are written to the `settings.json` file described in [Install and uninstall](#folders-the-plugin-uses).

If that file ever cannot be read, the plugin keeps a backup copy, starts with its built-in settings and tells you once.

---

## 9. Troubleshooting and FAQ

**The plugin does not show up in my DAW.**
Rescan plugins in your DAW. Check that the file is in the right folder (see [Install and uninstall](#2-install-and-uninstall)). Close and reopen the DAW. Make sure your DAW supports the format you installed.

**I cannot install the CLAP file.**
The CLAP folder is in `Program Files`, which needs permission to write. Run the copy as administrator. Or ask your DAW to scan another folder, and put the file there.

**The window looks blurry or feels slow.**
Open the main menu and try switching **GPU Acceleration**. Then try a different **UI Scale**. A 100% scale is the lightest.

**The plugin uses too much CPU.**
Lower the Real-time oversampling factor in the oversampling menu. 1x is the lightest. You can keep Offline high, for a clean export.

**The sound seems delayed.**
Oversampling above 1x adds a few samples of latency, and more with Linear phase. The menu footer shows the exact number. Your DAW should compensate.

**My level jumps when I turn the plugin on.**
The equaliser changes the level. Use the **Out** trim to match it. Turn on **Link** if you want Out to follow In in the opposite direction.

**My old project sounds different or opens with different settings.**
A saved project restores the state it was saved in. It never loads the Default preset. Settings saved with **Save Settings as Default** only apply to new plugins.

**A preset does not load.**
The plugin shows a message. It might be made for another plugin, damaged, or saved by a newer version of this plugin. Update the plugin in the last case.

**The right-click menu does nothing.**
Right-click opens your DAW's own parameter menu. Some DAWs, such as Ableton Live and Logic, do not offer one. Use double-click to type a value, and Alt+click to reset.

**I want to report a problem.**
Use **Report a Problem**. It copies your system information so you can paste it into your message. Send it to us through the support page (coming soon).

**Where do I find help and news?**
Website: (coming soon). Support: (coming soon).

---

## 10. Credits and licences

ASP Pullteq P-A1 is made by ClouDSP.

The plugin uses open-source and third-party software. The full list, with each licence, is in the plugin under **Licences & Credits**.

VST is a trademark of Steinberg Media Technologies GmbH.

ClouDSP has no connection to any maker of the hardware that inspired this plugin.

© 2026 ClouDSP. Free software under the GNU AGPL v3.
