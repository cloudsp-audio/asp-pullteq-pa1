#include "PullteqHardwareParameters.h"

#include "devices/pullteq-pa1/NetworkValues.h"
#include "parameters/ParameterText.h"
#include "parameters/ShortNamedParameter.h"

#include <algorithm>
#include <vector>

namespace analog::pullteq_pa1::shell {

namespace {

using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;
using analog::parameters::ShortNamed;
using analog::parameters::ShortNames;

struct Names {
    const char *full;
    ShortNames shortNames;
};

juce::String idOf(Parameter parameter) {
    return juce::String(parameterInfo[parameter].id.data(),
                        static_cast<size_t>(parameterInfo[parameter].id.size()));
}

template <std::size_t N>
void addChoice(Layout &layout, Parameter parameter, const Names &names,
               const std::array<double, N> &positionsHz) {
    const std::vector<double> positions(positionsHz.begin(), positionsHz.end());
    const auto defaultIndex = static_cast<int>(
        std::find(positions.begin(), positions.end(), parameterInfo[parameter].defaultValue) -
        positions.begin());
    layout.add(std::make_unique<ShortNamed<juce::AudioParameterChoice>>(
        names.shortNames, juce::ParameterID{idOf(parameter), firstReleaseVersionHint}, names.full,
        analog::parameters::frequencyLabels(positions), defaultIndex,
        analog::parameters::frequencyChoiceAttributes(positions, defaultIndex)));
}

void addDial(Layout &layout, Parameter parameter, const Names &names) {
    const auto maximum = static_cast<float>(dialMaximum);
    const auto defaultValue = static_cast<float>(parameterInfo[parameter].defaultValue);
    layout.add(std::make_unique<ShortNamed<juce::AudioParameterFloat>>(
        names.shortNames, juce::ParameterID{idOf(parameter), firstReleaseVersionHint}, names.full,
        juce::NormalisableRange<float>(0.0f, maximum, 0.01f), defaultValue,
        analog::parameters::dialAttributes(0.0f, maximum, defaultValue)));
}

const double *choiceTableOf(std::size_t parameter) {
    switch (parameter) {
    case lfFreq: return network_values::lfPositionsHz.data();
    case hfBoostFreq: return network_values::hfBoostPositionsHz.data();
    case hfAttenFreq: return network_values::hfAttenPositionsHz.data();
    default: return nullptr;
    }
}

} // namespace

void addHardwareParameters(Layout &layout) {
    addChoice(layout, lfFreq, {"Low Freq", {"Lo Freq", "LFrq"}}, network_values::lfPositionsHz);
    addDial(layout, lfBoost, {"Low Boost", {"Lo Boost", "LBst"}});
    addDial(layout, lfAtten, {"Low Atten", {"Lo Atten", "LAtn"}});
    addChoice(layout, hfBoostFreq, {"High Boost Freq", {"Hi BFreq", "HBFr"}},
              network_values::hfBoostPositionsHz);
    addDial(layout, hfBoost, {"High Boost", {"Hi Boost", "HBst"}});
    addDial(layout, hfBandwidth, {"High Bandwidth", {"Hi Bandw", "HBW"}});
    addDial(layout, hfAtten, {"High Atten", {"Hi Atten", "HAtn"}});
    addChoice(layout, hfAttenFreq, {"High Atten Freq", {"Hi AFreq", "HAFr"}},
              network_values::hfAttenPositionsHz);
    const bool eqInDefault = parameterInfo[eqIn].defaultValue >= 0.5;
    layout.add(std::make_unique<ShortNamed<juce::AudioParameterBool>>(
        ShortNames{"EQ In", "EQIn"}, juce::ParameterID{idOf(eqIn), firstReleaseVersionHint},
        "EQ In", eqInDefault, analog::parameters::switchAttributes("In", "Out", eqInDefault)));
}

// Extras catalog "Bypass". The panel's Power control is its inverse.
void addBypassParameter(Layout &layout) {
    layout.add(std::make_unique<ShortNamed<juce::AudioParameterBool>>(
        ShortNames{"Bypass", "Byp"}, juce::ParameterID{bypassId, firstReleaseVersionHint},
        "Bypass", false, analog::parameters::switchAttributes("Bypassed", "Active", false)));
}

void HardwareBindings::attach(juce::AudioProcessorValueTreeState &state) {
    for (std::size_t i = 0; i < parameterCount; ++i)
        bindings_[i] = {state.getRawParameterValue(idOf(static_cast<Parameter>(i))),
                        choiceTableOf(i)};
}

void HardwareBindings::forgetPushed() noexcept { pushAll_ = true; }

void HardwareBindings::push(DeviceProcessor &device) noexcept {
    for (std::size_t i = 0; i < parameterCount; ++i) {
        const float rawFloat = bindings_[i].raw->load();
        if (!pushAll_ && rawFloat == lastPushedRaw_[i])
            continue;
        lastPushedRaw_[i] = rawFloat;
        const double raw = static_cast<double>(rawFloat);
        const double value = bindings_[i].choiceValues != nullptr
                                 ? bindings_[i].choiceValues[static_cast<int>(raw)]
                                 : raw;
        device.setParameter(parameterInfo[i].id, value);
    }
    pushAll_ = false;
}

} // namespace analog::pullteq_pa1::shell
