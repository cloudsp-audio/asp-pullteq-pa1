#pragma once

#include "devices/pullteq-pa1/PullteqPa1.h"
#include "devices/pullteq-pa1/PullteqParameters.h"
#include "dsp/DryWetMix.h"
#include "dsp/GainTrim.h"
#include "dsp/LatencyPad.h"
#include "dsp/oversampling/OversampledDevice.h"
#include "dsp/oversampling/OversamplingController.h"

#include "AbCompare.h"
#include "PresetManager.h"
#include "PullteqHardwareParameters.h"
#include "oversampling/OversamplingState.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <memory>

struct PullteqEditorResources;

// Thin host wrapper: parameters, state and block chunking. All sound lives in
// core/.
class PullteqPa1Processor final : public juce::AudioProcessor,
                                  private juce::AudioProcessorValueTreeState::Listener,
                                  private juce::ValueTree::Listener,
                                  private juce::Timer {
  public:
    PullteqPa1Processor();
    ~PullteqPa1Processor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    juce::AudioProcessorParameter *getBypassParameter() const override { return bypassParameter_; }
    // Also called by the VST3 wrapper from the audio thread: never reports from there.
    void setNonRealtime(bool isNonRealtime) noexcept override;
    void processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &) override;
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }

    // For the editor: lock-free oversampling status. The processor outlives its editor.
    const analog::shared::OversamplingStatus &oversamplingStatus() const noexcept {
        return controller_.status();
    }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    // Any thread; 0 before the first prepareToPlay.
    double getTailLengthSeconds() const override { return tailSeconds_.load(); }

    analog::presets::PresetManager &presetManager() noexcept { return presets_; }
    analog::abcompare::AbCompare &abCompare() noexcept { return abCompare_; }

    // Writes the current oversampling factors and phases, UI scale, GPU and animations options
    // to the global settings file shared by all plugins; every instance created or state loaded
    // later uses them. Message thread only.
    void saveStartupDefaults();

    // Host program menu: the embedded factory presets (message thread).
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String &) override {}

    void getStateInformation(juce::MemoryBlock &destination) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

  private:
    void parameterChanged(const juce::String &id, float) override;
    void valueTreePropertyChanged(juce::ValueTree &tree, const juce::Identifier &property) override;
    void refreshTrimLinkFlag();
    // Copies the oversampling state properties into the audio-thread atomics; an invalid value
    // reads as its built-in default. Message thread only.
    void readOversamplingState();
    void loadDefaultPreset();
    // Both return true if they had something to do.
    bool mirrorLinkedTrims();
    bool reportPendingLatency();
    void timerCallback() override;
    // Back to the fast poll; message thread only (no-op elsewhere).
    void wakeTimer();
    void pushParametersToDevice() noexcept;
    void pushExtrasToCore() noexcept;
    analog::shared::OversamplingFactor realtimeFactor() const noexcept;
    analog::shared::OversamplingFactor offlineFactor() const noexcept;
    analog::shared::OversamplingPhase realtimePhase() const noexcept;
    analog::shared::OversamplingPhase offlinePhase() const noexcept;
    // The phase of the mode in use; pass the same nonRealtime flag the controller gets.
    analog::shared::OversamplingPhase activePhase(bool nonRealtime) const noexcept;
    int activeLatency() const noexcept;
    void processChunk(juce::AudioBuffer<float> &buffer, int start, int count, int channels,
                      bool skipDevice) noexcept;

    juce::AudioProcessorValueTreeState parameters_;
    analog::presets::PresetManager presets_;
    analog::abcompare::AbCompare abCompare_;
    std::atomic<float> *bypassRaw_ = nullptr;
    juce::AudioProcessorParameter *bypassParameter_ = nullptr;
    juce::SmoothedValue<float> wetGain_{1.0f};
    juce::AudioBuffer<float> dryBuffer_;
    juce::AudioBuffer<float> alignedDry_;
    bool dryAlignerRunning_ = false;
    bool wasBypassed_ = false;
    std::atomic<analog::shared::OversamplingFactor> realtimeFactor_{
        analog::oversampling::defaultRealtimeFactor};
    std::atomic<analog::shared::OversamplingFactor> offlineFactor_{
        analog::oversampling::defaultOfflineFactor};
    std::atomic<analog::shared::OversamplingPhase> realtimePhase_{
        analog::oversampling::defaultPhase};
    std::atomic<analog::shared::OversamplingPhase> offlinePhase_{
        analog::oversampling::defaultOfflinePhase};
    std::atomic<float> *inTrimRaw_ = nullptr;
    std::atomic<float> *outTrimRaw_ = nullptr;
    std::atomic<float> *mixRaw_ = nullptr;
    analog::shared::GainTrim inTrim_;
    analog::shared::GainTrim outTrim_;
    analog::shared::DryWetMix mix_;
    std::atomic<bool> latencyDirty_{false};
    std::atomic<bool> trimLinked_{false};
    std::atomic<bool> inTrimTouched_{false};
    std::atomic<bool> outTrimTouched_{false};
    std::atomic<bool> prepared_{false};
    // Core tail plus the oversampling part of the setting in use at prepareToPlay.
    std::atomic<double> tailSeconds_{0.0};
    analog::shared::OversampledDevice device_;
    // D2: the dry signal for Mix below 100 %, through the same resampling as device_.
    analog::shared::OversampledDevice dryAligner_;
    analog::shared::OversamplingController controller_;
    analog::shared::LatencyPad dryPad_;
    analog::pullteq_pa1::shell::HardwareBindings hardware_;
    int maxBlockSize_ = 512;
    int currentProgram_ = 0;
    // Created at the first editor open; message thread only.
    std::unique_ptr<PullteqEditorResources> editorResources_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PullteqPa1Processor)
};
