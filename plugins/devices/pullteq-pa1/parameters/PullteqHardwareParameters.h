#pragma once

#include "components/DeviceProcessor.h"
#include "devices/pullteq-pa1/PullteqParameters.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>

namespace analog::pullteq_pa1::shell {

// JUCE version hint of every parameter in the first release; never changed afterwards.
constexpr int firstReleaseVersionHint = 1;
constexpr const char *bypassId = "x_bypass";

void addHardwareParameters(juce::AudioProcessorValueTreeState::ParameterLayout &layout);
void addBypassParameter(juce::AudioProcessorValueTreeState::ParameterLayout &layout);

// Reads the hardware parameters from the tree and hands them to a device in real units.
class HardwareBindings {
  public:
    void attach(juce::AudioProcessorValueTreeState &state);
    // Sends only values that changed since the last push (audio thread only).
    void push(DeviceProcessor &device) noexcept;
    // Makes the next push send every value; call from prepareToPlay.
    void forgetPushed() noexcept;

  private:
    struct Binding {
        std::atomic<float> *raw = nullptr;
        const double *choiceValues = nullptr;
    };
    std::array<Binding, parameterCount> bindings_{};
    std::array<float, parameterCount> lastPushedRaw_{};
    bool pushAll_ = true;
};

} // namespace analog::pullteq_pa1::shell
