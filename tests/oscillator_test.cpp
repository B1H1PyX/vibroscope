#include "vibroscope/oscillator.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>

namespace vibroscope {
namespace {

TEST(Oscillator, DerivesItsParameters) {
    const auto object = Oscillator::from_mechanics(1.0, 0.2, 10.0);
    ASSERT_TRUE(object);
    EXPECT_NEAR(object->natural_frequency, std::sqrt(10.0), 1e-12);
    EXPECT_NEAR(object->damping, 0.2 / (2.0 * std::sqrt(10.0)), 1e-12);
}

TEST(Oscillator, RejectsImpossibleSystems) {
    EXPECT_FALSE(Oscillator::from_mechanics(0.0, 1.0, 1.0));
    EXPECT_FALSE(Oscillator::from_mechanics(1.0, -1.0, 1.0));
    EXPECT_FALSE(Oscillator::from_mechanics(1.0, 1.0, NAN));
    EXPECT_FALSE(Oscillator::from_mechanics(1.0, 2.0, 1.0));  // critically damped
}

// The response must satisfy m*x'' + c*x' + k*x = 0 after the hit and start with velocity 1/m.
TEST(Oscillator, ObeysTheEquationOfMotion) {
    constexpr double mass = 2.0;
    constexpr double damper = 0.5;
    constexpr double stiffness = 20.0;
    constexpr double step = 1e-4;
    const auto object = Oscillator::from_mechanics(mass, damper, stiffness);
    ASSERT_TRUE(object);
    const auto x = object->impulse_response(20'000, step);
    EXPECT_NEAR(x[1] / step, 1.0 / mass, 1e-4);
    for (std::size_t i = 1; i + 1 < x.size(); i += 777) {
        const double velocity = (x[i + 1] - x[i - 1]) / (2.0 * step);
        const double acceleration = (x[i + 1] - 2.0 * x[i] + x[i - 1]) / (step * step);
        EXPECT_NEAR(mass * acceleration + damper * velocity + stiffness * x[i], 0.0, 1e-5) << i;
    }
}

}  // namespace
}  // namespace vibroscope
