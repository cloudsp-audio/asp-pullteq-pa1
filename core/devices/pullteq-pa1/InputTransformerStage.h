#pragma once

#include "components/transformer/TransformerSourceBranch.h"
#include "devices/pullteq-pa1/PullteqConfig.h"

namespace analog::pullteq_pa1 {

// Spec §4 S1 and node list E1: 620 ohm across the HS-56 secondary (N_IN to GND).
// The S2 network must not stamp E1 again.
inline constexpr double inputTerminationOhms = 620.0;

// Spec §4 S1: HS-56 secondary:primary ratio at the 600 ohm strap. INFERRED [INF] in
// the spec, not a sourced value; replace when a source is found.
inline constexpr double inputTurnsRatio = 1.0;

// Thevenin source at N_IN, referred to the generator EMF.
// Precondition: config.generatorOhms in [0, 100000].
[[nodiscard]] analog::transformer::TheveninSource
makeInputSource(const PullteqConfig &config) noexcept;

// The same source with its EMF scaled so that a sample value is the voltage across the input
// terminals with every control flat, which is how a line level is read. The flat overall gain
// then does not depend on generatorOhms; the source resistance only acts where a control changes
// the network's input impedance (mainly HF BOOST). Equal to makeInputSource for a 0 ohm generator.
[[nodiscard]] analog::transformer::TheveninSource
makeLineLevelSource(const PullteqConfig &config) noexcept;

} // namespace analog::pullteq_pa1
