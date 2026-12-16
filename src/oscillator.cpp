#include "vibroscope/oscillator.hpp"

#include <cmath>

namespace vibroscope {

std::optional<Oscillator> Oscillator::from_mechanics(double mass_kg, double damper,
                                                     double stiffness) {
    if (!(mass_kg > 0.0 && damper > 0.0 && stiffness > 0.0)) {
        return std::nullopt;
    }
    const double damping = damper / (2.0 * std::sqrt(stiffness * mass_kg));
    if (!(damping < 1.0)) {
        return std::nullopt;
    }
    const double frequency = std::sqrt(stiffness / mass_kg);
    return Oscillator{frequency, damping, 1.0 / frequency, 1.0 / stiffness};
}

std::vector<double> Oscillator::impulse_response(std::size_t count, double step) const {
    const double root = std::sqrt(1.0 - damping * damping);
    std::vector<double> signal(count);
    for (std::size_t i = 0; i < count; ++i) {
        const double t = static_cast<double>(i) * step / time_constant;
        signal[i] = gain / (root * time_constant) * std::exp(-damping * t) * std::sin(root * t);
    }
    return signal;
}

}  // namespace vibroscope
