// Integral information characteristics of a spectrum: the diagnostic features of the thesis.
#pragma once

#include <span>

namespace vibroscope {

struct Information {
    double u = 0.0;        // integral estimate U, in nats
    double entropy = 0.0;  // epsilon-entropy H, in nats
    double ratio = 0.0;    // nu = H / U
};

// Every harmonic above `threshold` adds ln(A/threshold). H counts all harmonics equally, U gives
// harmonic k the weight 1/(k + 0.5), so together they show how much there is and where it sits.
[[nodiscard]] Information information(std::span<const double> amplitude, double threshold);

// A threshold for a sensor with an unknown scale: a few times the typical (noise) harmonic.
// Zero when the signal is digital silence, which says nothing about the noise of the sensor.
[[nodiscard]] double noise_threshold(std::span<const double> amplitude);

}  // namespace vibroscope
