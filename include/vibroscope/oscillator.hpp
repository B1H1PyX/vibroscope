// The object of the thesis: a mass on a spring with a damper, hit once.
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

namespace vibroscope {

// T^2 x'' + 2*damping*T x' + x = gain * u(t)
struct Oscillator {
    double natural_frequency;  // rad/s
    double damping;            // ratio, below 1 for an oscillating system
    double time_constant;      // s
    double gain;               // m/N

    // Empty unless every value is positive and the system oscillates.
    [[nodiscard]] static std::optional<Oscillator> from_mechanics(double mass_kg, double damper,
                                                                  double stiffness);

    // Displacement after a unit impulse, `count` samples `step` seconds apart.
    [[nodiscard]] std::vector<double> impulse_response(std::size_t count, double step) const;
};

}  // namespace vibroscope
