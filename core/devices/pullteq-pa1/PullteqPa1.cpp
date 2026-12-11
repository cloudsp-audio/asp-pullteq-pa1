// spec §2 signal flow, §3 controls, §4 S1-S6 first build, §5 channel differences.
#include "devices/pullteq-pa1/PullteqPa1.h"

#include "components/realtime/ScopedDenormalFlush.h"
#include "devices/pullteq-pa1/AmpValues.h"
#include "devices/pullteq-pa1/AudioTaper.h"
#include "devices/pullteq-pa1/InputTransformerStage.h"
#include "devices/pullteq-pa1/NetworkValues.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace analog::pullteq_pa1 {

namespace {

// Controls are re-read and the network matrix rebuilt once per this many samples.
constexpr int controlInterval = 16;
constexpr double smoothingSeconds = 0.02;
constexpr double settledDialDistance = 1.0e-4;
// spec §3 stepped selectors: a new position is crossfaded in over this time (see applyControls).
constexpr double selectorFadeSeconds = 0.015;
// Measured ring-down of the S1-S3 network at the most extreme settings, with margin.
constexpr double networkTailSeconds = 0.25;
// -120 dB relative = ln(10^6) nepers.
constexpr double settleDecayNepers = 13.815510557964274;

// The five pots, in the order of smoothedDials_.
constexpr std::array<Parameter, 5> dialParameters{lfBoost, lfAtten, hfBoost, hfBandwidth, hfAtten};
enum Dial : std::size_t { lfBoostDial, lfAttenDial, hfBoostDial, bandwidthDial, hfAttenDial };

bool isValidConfig(const PullteqConfig &config) noexcept {
    return std::isfinite(config.fullScaleVolts) && config.fullScaleVolts > 0.0 &&
           analog::transformer::isValid(analog::transformer::TransformerSourceParams{
               config.generatorOhms, inputTurnsRatio, inputTerminationOhms});
}

// Spec §2 first build: the make-up gain that restores the flat insertion loss of the network.
double flatMakeupGain(const PullteqConfig &config) noexcept {
    PassiveNetwork network;
    network.prepare(makeLineLevelSource(config), config.hfTapSet, 48000.0);
    return 1.0 / network.flatMidbandGain();
}

// Plan S4-S6 calibration: small-signal gain of the whole device into its rated 600 ohm load = the
// first build's make-up gain, split as the S3 x2 step-up times the amplifier. The line-level
// source makes it the same for every generator resistance.
AmpConfig makeAmpConfig(const PullteqConfig &config) noexcept {
    return AmpConfig{.smallSignalGain = flatMakeupGain(config) / amp_values::interstageStepUp,
                     .fullScaleVolts = config.fullScaleVolts};
}

// Non-finite input becomes silence, so it can never reach the output or later state.
float finiteOrZero(float sample) noexcept { return std::isfinite(sample) ? sample : 0.0f; }

template <std::size_t N>
int nearestPosition(const std::array<double, N> &positionsHz, double hz) noexcept {
    std::size_t nearest = 0;
    for (std::size_t i = 1; i < N; ++i)
        if (std::abs(positionsHz[i] - hz) < std::abs(positionsHz[nearest] - hz))
            nearest = i;
    return static_cast<int>(nearest);
}

bool samePositions(const NetworkControls &a, const NetworkControls &b) noexcept {
    return a.lfPosition == b.lfPosition && a.hfBoostPosition == b.hfBoostPosition &&
           a.hfAttenPosition == b.hfAttenPosition;
}

void copyPositions(const NetworkControls &from, NetworkControls &to) noexcept {
    to.lfPosition = from.lfPosition;
    to.hfBoostPosition = from.hfBoostPosition;
    to.hfAttenPosition = from.hfAttenPosition;
}

// Equal-gain smoothstep: weights sum to 1, so the mix never exceeds the louder setting, and the
// ramp starts and ends with zero slope.
double incomingWeight(double t) noexcept { return t * t * (3.0 - 2.0 * t); }

} // namespace

PullteqPa1::PullteqPa1(const PullteqConfig &config) : config_(config) {
    if (!isValidConfig(config))
        throw std::invalid_argument("PullteqPa1: generatorOhms or fullScaleVolts out of range");
    for (std::size_t i = 0; i < parameterCount; ++i)
        targets_[i].store(parameterInfo[i].defaultValue);
}

void PullteqPa1::prepare(double sampleRate, int maxBlockSize, int numChannels) {
    maxBlockSize_ = std::max(maxBlockSize, 0);
    numChannels_ = std::clamp(numChannels, 0, maxChannels);
    sampleRate_ = sampleRate;
    smoothingStep_ = 1.0 - std::exp(-controlInterval / (smoothingSeconds * sampleRate));
    network_.prepare(makeLineLevelSource(config_), config_.hfTapSet, sampleRate);
    fadingNetwork_.prepare(makeLineLevelSource(config_), config_.hfTapSet, sampleRate);
    fadeLength_ = std::max(1, static_cast<int>(std::lround(selectorFadeSeconds * sampleRate)));
    fadeStep_ = 1.0 / fadeLength_;
    const AmpConfig ampConfig = makeAmpConfig(config_);
    for (ChannelChain &chain : chains_)
        chain.amp.prepare(ampConfig, config_.ampVariant, sampleRate);
    reset();
}

// stageResetCount_ counts over the instance's life and is not cleared.
void PullteqPa1::reset() noexcept {
    for (ChannelChain &chain : chains_) {
        chain.network = {};
        chain.fadingNetwork = {};
        chain.amp.reset();
    }
    appliedControls_ = readControls(false);
    network_.setControls(appliedControls_);
    fadingControls_ = appliedControls_;
    fadeIndex_ = fadeLength_;
}

// spec §3: dial positions to circuit values. With the key OUT, every boost and
// attenuate control acts as if it were at zero (spec §3 IN/OUT key, Q2.5a).
NetworkControls PullteqPa1::readControls(bool smooth) noexcept {
    const bool keyIn = targets_[eqIn].load() >= 0.5;
    for (std::size_t dial = 0; dial < dialCount; ++dial) {
        const bool forcedToZero = !keyIn && dialParameters[dial] != hfBandwidth;
        const double target = forcedToZero ? 0.0 : targets_[dialParameters[dial]].load();
        const double distance = target - smoothedDials_[dial];
        const bool settled = !smooth || std::abs(distance) < settledDialDistance;
        smoothedDials_[dial] = settled ? target : smoothedDials_[dial] + smoothingStep_ * distance;
    }

    NetworkControls controls;
    controls.lfBoostOhms = audio_taper::resistanceFractionAtDial(
                               smoothedDials_[lfBoostDial], audio_taper::lfBoostPointerLeadDials) *
                           network_values::lfBoostPotOhms;
    controls.lfAttenOhms = audio_taper::resistanceFractionAtDial(
                               smoothedDials_[lfAttenDial], audio_taper::lfAttenPointerLeadDials) *
                           network_values::lfAttenPotOhms;
    controls.hfBoostFraction = smoothedDials_[hfBoostDial] / dialMaximum;
    controls.bandwidthOhms =
        smoothedDials_[bandwidthDial] / dialMaximum * network_values::bandwidthPotOhms;
    controls.hfAttenFraction = smoothedDials_[hfAttenDial] / dialMaximum;
    controls.lfPosition = nearestPosition(network_values::lfPositionsHz, targets_[lfFreq].load());
    controls.hfBoostPosition =
        nearestPosition(network_values::hfBoostPositionsHz, targets_[hfBoostFreq].load());
    controls.hfAttenPosition =
        nearestPosition(network_values::hfAttenPositionsHz, targets_[hfAttenFreq].load());
    return controls;
}

void PullteqPa1::process(float *const *io, int numChannels, int numSamples) noexcept {
    const analog::realtime::ScopedDenormalFlush denormalGuard;

    if (io == nullptr)
        return;
    const int channels = std::min(numChannels, numChannels_);
    const int samples = std::min(numSamples, maxBlockSize_);
    for (int intervalStart = 0; intervalStart < samples; intervalStart += controlInterval) {
        applyControls(readControls(true));
        const int intervalCount = std::min(controlInterval, samples - intervalStart);
        const int faded =
            isFading() ? processFading(io, channels, intervalStart, intervalCount) : 0;
        const int start = intervalStart + faded;
        const int count = intervalCount - faded;
        if (count == 0)
            continue;
        if (channels == 2 && io[0] != nullptr && io[1] != nullptr) {
            processChannelPair(io[0] + start, io[1] + start, count);
            continue;
        }
        for (int channel = 0; channel < channels; ++channel)
            if (io[channel] != nullptr)
                processChannel(chains_[static_cast<std::size_t>(channel)], io[channel] + start,
                               count);
    }
}

// spec §3 controls. The pots are smoothed in readControls. The stepped selectors (LF, HF boost
// and HF atten frequency) swap capacitors and inductor taps; an instant swap clicks under program
// (A/B, presets, automation), so a selector change is an equal-gain crossfade of fadeLength_
// samples from the outgoing network to the incoming one. Interpolating component values instead
// would sweep the peak through the frequencies in between. The second network runs only during
// the fade. Both start from the current branch states (physical quantities, as the hardware's
// switch keeps them), so the incoming one starts where the instant switch would.
// A selector change that arrives during a fade waits until it ends (no jump, latest value wins).
void PullteqPa1::applyControls(NetworkControls controls) noexcept {
    if (!samePositions(controls, appliedControls_)) {
        if (isFading())
            copyPositions(appliedControls_, controls);
        else
            startSelectorFade();
    }
    if (controls != appliedControls_) {
        network_.setControls(controls);
        appliedControls_ = controls;
    }
    if (!isFading())
        return;
    NetworkControls outgoing = controls;
    copyPositions(fadingControls_, outgoing);
    if (outgoing != fadingControls_) {
        fadingNetwork_.setControls(outgoing);
        fadingControls_ = outgoing;
    }
}

void PullteqPa1::startSelectorFade() noexcept {
    fadingNetwork_ = network_;
    fadingControls_ = appliedControls_;
    for (ChannelChain &chain : chains_)
        chain.fadingNetwork = chain.network;
    fadeIndex_ = 0;
}

int PullteqPa1::processFading(float *const *io, int numChannels, int offset,
                              int numSamples) noexcept {
    const int count = std::min(numSamples, fadeLength_ - fadeIndex_);
    for (int i = offset; i < offset + count; ++i) {
        ++fadeIndex_;
        const double weight = incomingWeight(fadeIndex_ * fadeStep_);
        for (int channel = 0; channel < numChannels; ++channel) {
            if (io[channel] == nullptr)
                continue;
            ChannelChain &chain = chains_[static_cast<std::size_t>(channel)];
            const double input = finiteOrZero(io[channel][i]);
            const double incoming = network_.processSample(chain.network, input);
            const double outgoing = fadingNetwork_.processSample(chain.fadingNetwork, input);
            const double networkVolts = (1.0 - weight) * outgoing + weight * incoming;
            const double outputVolts = std::isfinite(networkVolts)
                                           ? processAfterNetwork(chain, networkVolts)
                                           : networkVolts;
            io[channel][i] = checkedSample(chain, outputVolts);
        }
    }
    return count;
}

// spec §4 S1-S3 network, S3 step-up, S4-S6 amplifier block with the S6 transformer, then the
// output loading (AmpValues.h). LinearGain is the first build: the network and the make-up
// gain only.
void PullteqPa1::processChannel(ChannelChain &chain, float *samples, int numSamples) noexcept {
    for (int i = 0; i < numSamples; ++i) {
        const double input = finiteOrZero(samples[i]);
        const double networkVolts = network_.processSample(chain.network, input);
        const double outputVolts =
            std::isfinite(networkVolts) ? processAfterNetwork(chain, networkVolts) : networkVolts;
        samples[i] = checkedSample(chain, outputVolts);
    }
}

// Same stages and arithmetic per channel as processChannel (bit-identical output); the two
// channels' solves run side by side because they do not depend on each other.
void PullteqPa1::processChannelPair(float *left, float *right, int numSamples) noexcept {
    ChannelChain &leftChain = chains_[0];
    ChannelChain &rightChain = chains_[1];
    const double loadGain =
        config_.ampVariant == AmpVariant::StaticLoop ? amp_values::outputLoadGain : 1.0;
    const TubeFeedbackAmp::PairConstants ampConstants =
        TubeFeedbackAmp::pairConstants(leftChain.amp, rightChain.amp);
    for (int i = 0; i < numSamples; ++i) {
        const double leftInput = finiteOrZero(left[i]);
        const double rightInput = finiteOrZero(right[i]);
        double leftNetwork = 0.0;
        double rightNetwork = 0.0;
        network_.processSamplePair(leftChain.network, rightChain.network, leftInput, rightInput,
                                   leftNetwork, rightNetwork);
        double leftOutput = leftNetwork;
        double rightOutput = rightNetwork;
        if (std::isfinite(leftNetwork) && std::isfinite(rightNetwork)) {
            TubeFeedbackAmp::processSamplePair(ampConstants, leftChain.amp, rightChain.amp,
                                               amp_values::interstageStepUp * leftNetwork,
                                               amp_values::interstageStepUp * rightNetwork,
                                               leftOutput, rightOutput);
            leftOutput *= loadGain;
            rightOutput *= loadGain;
        } else {
            if (std::isfinite(leftNetwork))
                leftOutput = processAfterNetwork(leftChain, leftNetwork);
            if (std::isfinite(rightNetwork))
                rightOutput = processAfterNetwork(rightChain, rightNetwork);
        }
        left[i] = checkedSample(leftChain, leftOutput);
        right[i] = checkedSample(rightChain, rightOutput);
    }
}

double PullteqPa1::processAfterNetwork(ChannelChain &chain, double networkVolts) noexcept {
    const double ampVolts = chain.amp.processSample(amp_values::interstageStepUp * networkVolts);
    return config_.ampVariant == AmpVariant::StaticLoop ? amp_values::outputLoadGain * ampVolts
                                                        : ampVolts;
}

// A non-finite result clears the channel's network state and becomes silence.
float PullteqPa1::checkedSample(ChannelChain &chain, double outputVolts) noexcept {
    if (std::isfinite(outputVolts))
        return static_cast<float>(outputVolts);
    chain.network = {};
    chain.fadingNetwork = {};
    ++stageResetCount_;
    return 0.0f;
}

bool PullteqPa1::setParameter(std::string_view id, double value) noexcept {
    for (std::size_t i = 0; i < parameterCount; ++i) {
        if (parameterInfo[i].id != id)
            continue;
        if (!std::isfinite(value))
            return false;
        targets_[i].store(std::clamp(value, parameterInfo[i].minimum, parameterInfo[i].maximum));
        return true;
    }
    return false;
}

int PullteqPa1::getLatencySamples() const noexcept { return 0; }

// Measured ring-down of the network: 124 ms at the most extreme settings (dsp-tester). The
// S6 low corner adds an exponential decay with time constant 1 / (2 pi lowCornerHz); the tail
// covers 120 dB of it.
int PullteqPa1::getTailSamples() const noexcept {
    constexpr double decayTimeConstants = 13.9;
    const double transformerTailSeconds =
        config_.ampVariant == AmpVariant::StaticLoop
            ? decayTimeConstants / (2.0 * std::numbers::pi * amp_values::outputLowCornerHz)
            : 0.0;
    return static_cast<int>(
        std::ceil(std::max(networkTailSeconds, transformerTailSeconds) * sampleRate_));
}

// spec §4 S6: the transformer's magnetizing high-pass is the slowest mode (tau = 66 ms). Its
// small-signal recursion is q[n] (1 + g) = q[n-1] (1 - g) + g (x[n] + x[n-1]) with
// g = tan(pi fc / fs) (TubeFeedbackAmp), so a state difference shrinks by
// p = (1 - g) / (1 + g) per sample; the core's own term only raises the shunt slope and decays
// faster. The S1-S3 network's modes are covered by its measured ring-down.
int PullteqPa1::getSettleSamples() const noexcept {
    const double networkSamples = std::ceil(networkTailSeconds * sampleRate_);
    double transformerSamples = 0.0;
    if (config_.ampVariant == AmpVariant::StaticLoop) {
        const double g = std::tan(std::numbers::pi * amp_values::outputLowCornerHz / sampleRate_);
        const double nepersPerSample = std::log((1.0 + g) / (1.0 - g));
        transformerSamples = std::ceil(settleDecayNepers / nepersPerSample);
    }
    return static_cast<int>(std::max(networkSamples, transformerSamples));
}

std::uint64_t PullteqPa1::getStageResetCount() const noexcept {
    std::uint64_t count = stageResetCount_;
    for (const ChannelChain &chain : chains_)
        count += chain.amp.getStageResetCount();
    return count;
}

} // namespace analog::pullteq_pa1
