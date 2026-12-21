#pragma once

#include "components/DeviceProcessor.h"
#include "devices/pullteq-pa1/PassiveNetwork.h"
#include "devices/pullteq-pa1/PullteqConfig.h"
#include "devices/pullteq-pa1/PullteqParameters.h"
#include "devices/pullteq-pa1/TubeFeedbackAmp.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <string_view>

namespace analog::pullteq_pa1 {

// The modelled hardware (see the spec, §2): the S1+S2+S3 passive network and the S4-S6
// amplifier block, which contains the S6 output transformer (TubeFeedbackAmp.h). Mono device:
// every channel is processed identically with its own state (spec §5).
class PullteqPa1 final : public analog::DeviceProcessor {
  public:
    // Config is fixed per instance. Throws std::invalid_argument if it is out of range.
    explicit PullteqPa1(const PullteqConfig &config = {});

    // sampleRate 44100..12288000 (up to 16x oversampling at 768 kHz; plan
    // shared-online-offline-oversampling T11), maxBlockSize >= 1, numChannels 1..2.
    // Every stage is valid across that range: the network is double-precision nodal
    // analysis on physical branch states, the amplifier block is prewarped trapezoidal in
    // double, and smoothing and the tail are set in seconds.
    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() noexcept override;
    // numSamples 0..maxBlockSize; numChannels <= the prepared count.
    void process(float *const *io, int numChannels, int numSamples) noexcept override;
    // IDs and units: PullteqParameters.h. Values are clamped. Safe from any thread.
    bool setParameter(std::string_view id, double value) noexcept override;

    [[nodiscard]] int getLatencySamples() const noexcept override;
    [[nodiscard]] int getTailSamples() const noexcept override;
    // The S6 low corner's discrete pole decaying by 120 dB (the slowest mode), or the
    // network's ring-down if that is longer.
    [[nodiscard]] int getSettleSamples() const noexcept override;
    // Network resets plus the amplifier block's own resets.
    [[nodiscard]] std::uint64_t getStageResetCount() const noexcept override;

  private:
    static constexpr int maxChannels = 2;
    static constexpr std::size_t dialCount = 5;

    struct ChannelChain {
        NetworkState network{};
        // State of the outgoing network while a selector crossfade runs.
        NetworkState fadingNetwork{};
        TubeFeedbackAmp amp;
    };

    [[nodiscard]] NetworkControls readControls(bool smooth) noexcept;
    void applyControls(NetworkControls controls) noexcept;
    void startSelectorFade() noexcept;
    [[nodiscard]] bool isFading() const noexcept { return fadeIndex_ < fadeLength_; }
    // Crossfades up to numSamples while a selector fade runs; returns the samples it used.
    int processFading(float *const *io, int numChannels, int offset, int numSamples) noexcept;
    void processChannel(ChannelChain &chain, float *samples, int numSamples) noexcept;
    void processChannelPair(float *left, float *right, int numSamples) noexcept;
    [[nodiscard]] double processAfterNetwork(ChannelChain &chain, double networkVolts) noexcept;
    [[nodiscard]] float checkedSample(ChannelChain &chain, double outputVolts) noexcept;

    PullteqConfig config_;
    PassiveNetwork network_;
    // The outgoing selector setting during a crossfade; unused (not run) otherwise.
    PassiveNetwork fadingNetwork_;
    std::array<ChannelChain, maxChannels> chains_{};
    std::array<std::atomic<double>, parameterCount> targets_;
    std::array<double, dialCount> smoothedDials_{};
    // The last readControls result and the targets it came from; reused while nothing moves.
    std::array<double, parameterCount> readTargets_{};
    NetworkControls readControls_;
    bool dialsSettled_ = false;
    NetworkControls appliedControls_;
    NetworkControls fadingControls_;
    int fadeLength_ = 1;
    int fadeIndex_ = 1; // samples of the incoming network faded in; == fadeLength_ when idle
    double fadeStep_ = 1.0;
    double smoothingStep_ = 1.0;
    double sampleRate_ = 48000.0;
    int maxBlockSize_ = 0;
    int numChannels_ = 0;
    std::uint64_t stageResetCount_ = 0;
};

} // namespace analog::pullteq_pa1
