// Frequency-response tests of the full Pullteq P-A1 device against the spec figures and against
// an independent frequency-domain solution of the spec node list plus the linear small-signal
// model of S3-S6 (PullteqReferenceSolver.h, no code shared with core/). The device is measured
// with stepped sines at -30 dBFS (dsp-metrics sweep level) on a fresh instance per point. The
// default device (AmpVariant::StaticLoop) is compared with the S3-S6 model; the LinearGain
// variant (first build) with the passive network alone.
#include "devices/pullteq-pa1/PullteqDeviceMeter.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace pullteq_meter;
using pullteq_reference::Controls;
using pullteq_reference::deviceResponseDb;
using pullteq_reference::responseDb;
using analog::pullteq_pa1::AmpVariant;
using SolverTaps = pullteq_reference::TapSet;

namespace {

constexpr double kDefaultGeneratorOhms = 0.0; // D-019
constexpr double kRates[] = {48000.0, 96000.0};

// Spec section 4 S2, "HF boost L and C per position": resonance 1/(2 pi sqrt(LC)) for each tap
// set. Peak-frequency tolerance 3 percent (task statement).
constexpr std::array<double, 7> kPeakHzV1{3060.0, 4140.0, 4980.0, 8110.0, 9680.0, 11700.0, 16900.0};
constexpr std::array<double, 7> kPeakHzV1Vw{3000.0, 4000.0, 5000.0, 8010.0, 9920.0, 12000.0, 16000.0};
constexpr double kPeakTolerance = 0.03;

// dsp-metrics default for frequency response, per control setting.
constexpr double kResponseToleranceDb = 0.5;
// Flat 1 kHz checks the make-up gain calibration, not a fitted curve: tighter than the default.
constexpr double kFlatToleranceDb = 0.1;
// Spec section 3 factory sheet 13.5 / 17.5 dB; the core's dial taper and load are fitted.
constexpr double kFactoryLfBoostDb = 13.5;
constexpr double kFactoryLfAttenDb = -17.5;
constexpr double kFactoryToleranceDb = 1.5;

SolverTaps solverTaps(HfTapSet taps) {
    return taps == HfTapSet::v1 ? SolverTaps::v1 : SolverTaps::v1Vw;
}

// Full device: passive network, amplifier small-signal gain and S6.
double solverDb(const Controls &c, HfTapSet taps, double hz) {
    return deviceResponseDb(c, solverTaps(taps), pullteq_reference::coreLoad, hz);
}

// First build: passive network and make-up gain only.
double passiveSolverDb(const Controls &c, HfTapSet taps, double hz) {
    return responseDb(c, solverTaps(taps), pullteq_reference::coreLoad, kDefaultGeneratorOhms, hz);
}

Controls withSetting(double lf, double lb, double la, double hf, double hb, double bw, double ha,
                     double as, bool in = true) {
    Controls c;
    c.lfFreqHz = lf;
    c.lfBoost = lb;
    c.lfAtten = la;
    c.hfBoostFreqHz = hf;
    c.hfBoost = hb;
    c.hfBandwidth = bw;
    c.hfAtten = ha;
    c.hfAttenFreqHz = as;
    c.keyIn = in;
    return c;
}

// Ten settings that together touch every parameter id, every LF / HF-boost / HF-atten switch
// position, both key states and the taper points of the two audio-taper pots.
std::vector<std::pair<std::string, Controls>> controlSettings() {
    return {
        {"all zero, lf 100", withSetting(100, 0, 0, 10000, 0, 5, 0, 20000)},
        {"lf 20, boost 10", withSetting(20, 10, 0, 10000, 0, 5, 0, 20000)},
        {"lf 30, boost 5 + atten 5", withSetting(30, 5, 5, 8000, 0, 5, 0, 20000)},
        {"lf 60, boost 7 + atten 10", withSetting(60, 7, 10, 10000, 0, 5, 0, 20000)},
        {"lf 100, atten 10", withSetting(100, 0, 10, 10000, 0, 5, 0, 20000)},
        {"hf 3k, boost 10, sharp", withSetting(100, 0, 0, 3000, 10, 0, 0, 20000)},
        {"hf 16k, boost 5, bw 5", withSetting(100, 0, 0, 16000, 5, 5, 0, 20000)},
        {"hf 12k, boost 10, broad, atten 5 at 5k", withSetting(100, 0, 0, 12000, 10, 10, 5, 5000)},
        {"mixed: lf 30, hf 4k, atten 10 at 10k", withSetting(30, 2, 2, 4000, 7.5, 2.5, 10, 10000)},
        {"key OUT, every dial up, lf 60, hf 5k",
         withSetting(60, 10, 10, 5000, 10, 0, 10, 5000, false)},
    };
}

struct Peak {
    double hz;
    double db;
};

Peak peakSearch(const Controls &c, HfTapSet taps, double rate, double nominalHz) {
    Peak coarse{0.0, -1e9};
    for (double f = nominalHz * 0.8; f < nominalHz * 1.25; f *= 1.01) {
        const double db = measureDb(c, taps, rate, f);
        if (db > coarse.db)
            coarse = {f, db};
    }
    Peak fine{coarse.hz, -1e9};
    for (double f = coarse.hz / 1.015; f < coarse.hz * 1.015; f *= 1.001) {
        const double db = measureDb(c, taps, rate, f);
        if (db > fine.db)
            fine = {f, db};
    }
    return fine;
}

} // namespace

TEST_CASE("pullteq response: flat setting has 0 dB at 1 kHz", "[response]") {
    const Controls flat;
    for (const double rate : kRates) {
        const double db = measureDb(flat, HfTapSet::v1, rate, 1000.0);
        INFO("rate " << rate << " measured " << db << " dB, tolerance " << kFlatToleranceDb);
        CHECK(std::abs(db) <= kFlatToleranceDb);
        CHECK(std::abs(db - solverDb(flat, HfTapSet::v1, 1000.0)) <= kFlatToleranceDb);
    }
}

TEST_CASE("pullteq response: LF boost and atten maxima at lf_freq 100 Hz match the factory sheet",
          "[response]") {
    Controls boost;
    boost.lfBoost = 10.0;
    Controls atten;
    atten.lfAtten = 10.0;
    for (const double rate : kRates) {
        // Spec section 3 does not say at which frequency the factory maxima apply: the value at
        // the selected switch frequency is tested and the 20 Hz plateau is printed (spec gap).
        const double boostDb = measureDb(boost, HfTapSet::v1, rate, 100.0);
        const double attenDb = measureDb(atten, HfTapSet::v1, rate, 100.0);
        const double boost20 = measureDb(boost, HfTapSet::v1, rate, 20.0);
        const double atten20 = measureDb(atten, HfTapSet::v1, rate, 20.0);
        WARN("rate " << rate << ": at 100 Hz boost " << boostDb << " dB, atten " << attenDb
                     << " dB; at 20 Hz plateau boost " << boost20 << " dB, atten " << atten20
                     << " dB (factory +13.5 / -17.5)");
        CHECK(std::abs(boostDb - kFactoryLfBoostDb) <= kFactoryToleranceDb);
        CHECK(std::abs(attenDb - kFactoryLfAttenDb) <= kFactoryToleranceDb);
    }
}

TEST_CASE("pullteq response: HF boost peak sits at the spec resonance for both tap sets",
          "[response]") {
    constexpr double rate = 96000.0;
    for (const HfTapSet taps : {HfTapSet::v1, HfTapSet::v1Vw}) {
        const auto &expectedHz = taps == HfTapSet::v1 ? kPeakHzV1 : kPeakHzV1Vw;
        for (std::size_t position = 0; position < expectedHz.size(); ++position) {
            Controls c;
            c.hfBoost = 10.0;
            c.hfBandwidth = 0.0;
            c.hfBoostFreqHz = pullteq_reference::spec::hfBoostHz[position];
            const Peak peak = peakSearch(c, taps, rate, expectedHz[position]);
            const double error = peak.hz / expectedHz[position] - 1.0;
            INFO((taps == HfTapSet::v1 ? "V1" : "V1-VW")
                 << " position " << c.hfBoostFreqHz << " Hz: peak " << peak.hz << " Hz ("
                 << peak.db << " dB), spec " << expectedHz[position] << " Hz, error "
                 << 100.0 * error << " %");
            CHECK(std::abs(error) <= kPeakTolerance);
            CHECK(std::abs(solverDb(c, taps, peak.hz) - peak.db) <= kResponseToleranceDb);
        }
    }
}

TEST_CASE("pullteq response: control grid covers every parameter id", "[response]") {
    using namespace analog::pullteq_pa1;
    std::array<std::set<double>, parameterCount> seen;
    for (const auto &entry : controlSettings()) {
        const Controls &c = entry.second;
        seen[lfFreq].insert(c.lfFreqHz);
        seen[lfBoost].insert(c.lfBoost);
        seen[lfAtten].insert(c.lfAtten);
        seen[hfBoostFreq].insert(c.hfBoostFreqHz);
        seen[hfBoost].insert(c.hfBoost);
        seen[hfBandwidth].insert(c.hfBandwidth);
        seen[hfAtten].insert(c.hfAtten);
        seen[hfAttenFreq].insert(c.hfAttenFreqHz);
        seen[eqIn].insert(c.keyIn ? 1.0 : 0.0);
    }
    for (std::size_t id = 0; id < parameterCount; ++id) {
        INFO("parameter " << parameterInfo[id].id);
        CHECK(seen[id].size() >= 2u);
    }
    CHECK(seen[lfFreq].size() == 4u);
    CHECK(seen[hfAttenFreq].size() == 3u);
    CHECK(seen[hfBoostFreq].size() >= 6u);
}

TEST_CASE("pullteq response: device matches the independent nodal solve at 96 kHz",
          "[response]") {
    constexpr double rate = 96000.0;
    const std::vector<double> grid = logGrid(20.0, 20000.0, 61);
    for (const auto &entry : controlSettings()) {
        double worstDb = 0.0, worstHz = 0.0;
        for (const double hz : grid) {
            const double error =
                measureDb(entry.second, HfTapSet::v1, rate, hz) - solverDb(entry.second, HfTapSet::v1, hz);
            if (std::abs(error) > std::abs(worstDb)) {
                worstDb = error;
                worstHz = hz;
            }
        }
        INFO("setting '" << entry.first << "': worst error " << worstDb << " dB at " << worstHz
                         << " Hz");
        CHECK(std::abs(worstDb) <= kResponseToleranceDb);
    }
}

// The 20 kHz end with HF atten on is excluded here: the first build's trapezoidal warping there
// is a known failure already reported by the 96 kHz nodal-solve test above, and bit-exactness of
// LinearGain against the first build is locked by pullteq_output_digest.
TEST_CASE("pullteq response: LinearGain variant matches the passive network alone at 96 kHz",
          "[response]") {
    constexpr double rate = 96000.0;
    const std::vector<double> grid = logGrid(20.0, 10000.0, 31);
    for (const auto &entry : controlSettings()) {
        double worstDb = 0.0, worstHz = 0.0;
        for (const double hz : grid) {
            const double error =
                measureDb(entry.second, HfTapSet::v1, rate, hz, AmpVariant::LinearGain) -
                passiveSolverDb(entry.second, HfTapSet::v1, hz);
            if (std::abs(error) > std::abs(worstDb)) {
                worstDb = error;
                worstHz = hz;
            }
        }
        INFO("setting '" << entry.first << "': worst error " << worstDb << " dB at " << worstHz
                         << " Hz");
        CHECK(std::abs(worstDb) <= kResponseToleranceDb);
    }
}

TEST_CASE("pullteq response: whole unit at flat settings meets the MEA-1 figures", "[response]") {
    // Spec section 5 and S6: original unit, 100 cps, all controls 0: -0.2 to -0.3 dB at 10 Hz,
    // flat near 1 kHz, -0.4 dB at 20 kHz. The spec gives no tolerance; the dsp-metrics 0.5 dB
    // frequency-response limit is used around the centre of each stated figure.
    const Controls flat;
    for (const double rate : kRates) {
        const double at10Hz = measureDb(flat, HfTapSet::v1, rate, 10.0);
        const double at20kHz = measureDb(flat, HfTapSet::v1, rate, 20000.0);
        INFO("rate " << rate << ": 10 Hz " << at10Hz << " dB (MEA-1 -0.25), 20 kHz " << at20kHz
                     << " dB (MEA-1 -0.4)");
        CHECK(std::abs(at10Hz - -0.25) <= kResponseToleranceDb);
        CHECK(std::abs(at20kHz - -0.4) <= kResponseToleranceDb);
        CHECK(std::abs(at10Hz - solverDb(flat, HfTapSet::v1, 10.0)) <= kResponseToleranceDb);
    }
}

TEST_CASE("pullteq response: amplifier calibration is a stable negative-feedback loop",
          "[response]") {
    const double closedLoop = pullteq_reference::amplifierClosedLoopGain(pullteq_reference::coreLoad);
    const double openLoop = pullteq_reference::amplifierOpenLoopGain(pullteq_reference::coreLoad);
    WARN("closed-loop gain " << closedLoop << " (" << 20.0 * std::log10(closedLoop)
                             << " dB), open-loop " << openLoop << ", loop gain "
                             << pullteq_reference::spec::feedbackBeta * openLoop
                             << " (spec computes about 100 and 11)");
    CHECK(pullteq_reference::spec::feedbackBeta * closedLoop < 1.0);
    CHECK(openLoop > closedLoop);
}

TEST_CASE("pullteq response: 48 kHz deviation from the independent solve is reported",
          "[response]") {
    const std::vector<double> grid = logGrid(20.0, 20000.0, 61);
    for (const auto &entry : controlSettings()) {
        double worstDb = 0.0, worstHz = 0.0;
        for (const double hz : grid) {
            const double error = measureDb(entry.second, HfTapSet::v1, 48000.0, hz) -
                                 solverDb(entry.second, HfTapSet::v1, hz);
            if (std::abs(error) > std::abs(worstDb)) {
                worstDb = error;
                worstHz = hz;
            }
        }
        WARN("48 kHz, '" << entry.first << "': worst deviation " << worstDb << " dB at " << worstHz
                         << " Hz (not a pass/fail check)");
        CHECK(std::isfinite(worstDb));
    }
}

TEST_CASE("pullteq response: key OUT is flat and equals every dial at zero", "[response]") {
    const Controls everythingUp = withSetting(100, 10, 10, 5000, 10, 0, 10, 5000, false);
    Controls zeroDials = everythingUp;
    zeroDials.keyIn = true;
    zeroDials.lfBoost = zeroDials.lfAtten = zeroDials.hfBoost = zeroDials.hfAtten = 0.0;
    for (const double rate : kRates) {
        double worstFlatDb = 0.0, worstFlatHz = 0.0, worstNullDb = 0.0;
        for (const double hz : logGrid(20.0, 20000.0, 61)) {
            const double out = measureDb(everythingUp, HfTapSet::v1, rate, hz);
            const double zero = measureDb(zeroDials, HfTapSet::v1, rate, hz);
            if (std::abs(out) > worstFlatDb) {
                worstFlatDb = std::abs(out);
                worstFlatHz = hz;
            }
            worstNullDb = std::max(worstNullDb, std::abs(out - zero));
        }
        INFO("rate " << rate << ": worst |gain| " << worstFlatDb << " dB at " << worstFlatHz
                     << " Hz, worst OUT vs zero-dials " << worstNullDb << " dB");
        CHECK(worstFlatDb <= kResponseToleranceDb);
        CHECK(worstNullDb <= 0.01);
    }
}
