#pragma once

#include "components/math/DoublePair.h"
#include "components/math/SquareMatrix.h"
#include "components/network/SeriesRlcBranch.h"
#include "components/transformer/TransformerSourceBranch.h"
#include "devices/pullteq-pa1/PullteqConfig.h"

#include <array>
#include <cstddef>

namespace analog::pullteq_pa1 {

// Control values in circuit units, key IN. Positions index the tables in NetworkValues.h.
struct NetworkControls {
    double hfBoostFraction = 0.0; // 0 = wiper at N_M, 1 = wiper at N_IN
    double hfAttenFraction = 0.0; // 0 = wiper at N_X, 1 = wiper at N_M
    double bandwidthOhms = 0.0;
    double lfAttenOhms = 0.0;
    double lfBoostOhms = 0.0;
    int lfPosition = 3;
    int hfBoostPosition = 4;
    int hfAttenPosition = 2;

    bool operator==(const NetworkControls &) const = default;
};

inline constexpr std::size_t networkBranchCount = 5;
using NetworkState = std::array<analog::network::SeriesRlcState, networkBranchCount>;

// Spec §4 S1+S2+S3 as one linear network: nodal analysis with trapezoidal companion
// models. setControls() rebuilds and inverts the 6x6 matrix; processSample() is one
// matrix-vector product. Neither allocates.
class PassiveNetwork {
  public:
    void prepare(const analog::transformer::TheveninSource &source, HfTapSet tapSet,
                 double sampleRate) noexcept;
    void setControls(const NetworkControls &controls) noexcept;

    // Returns the N_OUT voltage for one sample of generator EMF.
    [[nodiscard]] double processSample(NetworkState &state, double generatorVolts) const noexcept;
    // processSample for two channels at once; each result is bit-identical to processSample.
    void processSamplePair(NetworkState &left, NetworkState &right, double leftVolts,
                           double rightVolts, double &leftOut, double &rightOut) const noexcept;

    // N_OUT volts per generator volt in mid-band with every control at 0 (resistors only).
    [[nodiscard]] double flatMidbandGain() const noexcept;

    // Resistance the source sees at N_IN in mid-band with every control at 0.
    [[nodiscard]] static double flatInputOhms() noexcept;

  private:
    static constexpr std::size_t nodeCount = 6;

    double emfGain_ = 1.0;
    double sourceOhms_ = 1.0;
    double sampleRate_ = 48000.0;
    HfTapSet tapSet_ = HfTapSet::v1;
    std::array<analog::network::SeriesRlcCompanion, networkBranchCount> companions_{};
    analog::math::SquareMatrix<nodeCount> inverse_{};
};

} // namespace analog::pullteq_pa1
