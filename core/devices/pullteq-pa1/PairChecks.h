#pragma once

#include "components/math/DoublePair.h"

#include <limits>

namespace analog::pullteq_pa1 {

// Both lanes are +0 or -0.
inline bool isZero(analog::math::DoublePair a) noexcept {
    return analog::math::leftOf(a) == 0.0 && analog::math::rightOf(a) == 0.0;
}

// Neither lane is infinite or NaN.
inline bool isFinite(analog::math::DoublePair a) noexcept {
    const auto largest = analog::math::splat(std::numeric_limits<double>::max());
    return analog::math::bitsOf(analog::math::abs(a) <= largest) == 3;
}

} // namespace analog::pullteq_pa1
