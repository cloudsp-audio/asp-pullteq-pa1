# Architecture

This repository holds one plugin. Everything the ASP plugins share comes from
[asp-framework](https://github.com/cloudsp-audio/asp-framework), a git submodule in `framework/`.

```
core/devices/pullteq-pa1/        the sound model (plain C++20, no JUCE)
plugins/devices/pullteq-pa1/     the plugin a DAW loads
  PluginProcessor.*                wrapper: parameters, state, oversampling, A/B, presets
  parameters/                      parameter list and factory preset order
  presets/                         factory presets (embedded in the plugin)
  ui/                              front panel
  artwork/                         front panel graphics (SVG)
  manual/                          user manual
tests/                           device tests (optional, ASP_BUILD_TESTS=ON)
framework/                       asp-framework (submodule)
```

## The sound model

`core/devices/pullteq-pa1/` follows the signal path of the circuit:

1. `InputTransformerStage` - the input transformer and source impedance.
2. `PassiveNetwork` - the passive equalizer network (inductor, capacitors and potentiometers),
   solved as a small circuit each sample.
3. `TubeFeedbackAmp` - the tube make-up amplifier that restores the network's loss and adds
   gentle saturation.

`PullteqPa1` joins the stages, smooths control changes and implements the framework's
`DeviceProcessor` interface. `PullteqParameters.h` lists the parameters.

## The plugin

`PluginProcessor` turns the model into a JUCE plugin. The framework adds trims, dry/wet mix,
oversampling (1x, 2x, 4x), A/B compare, presets and the top bar. Parameter IDs and the plugin
identity (codes, bundle and CLAP IDs) never change between versions, so saved sessions keep
working.

## Build

The top-level `CMakeLists.txt` points `ANALOG_FRAMEWORK_DIR` at `framework/`, gets JUCE and
clap-juce-extensions through `framework/cmake/AspDependencies.cmake`, adds the framework's core
library plus this repository's model sources, and then adds `plugins/devices/pullteq-pa1/`.
