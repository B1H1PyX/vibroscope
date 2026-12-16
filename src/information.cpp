#include "vibroscope/information.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <vector>

namespace vibroscope {
namespace {

constexpr double kNoiseFactor = 3.0;
// A muted microphone sends zeros or rounding errors.
constexpr double kSilence = 1e-9;
// Resampled and compressed audio has an empty top of the spectrum, 90 dB or more below the peak.
// Those harmonics are not noise and would pull the threshold down to nothing.
constexpr double kEmptyBand = 3e-5;

}  // namespace

Information information(std::span<const double> amplitude, double threshold) {
    assert(amplitude.size() >= 2 && threshold > 0.0);
    const std::size_t n = amplitude.size() - 1;
    Information result;
    for (std::size_t k = 1; k < n; ++k) {
        if (amplitude[k] > threshold) {
            const double level = std::log(amplitude[k] / threshold);
            result.u += level / (static_cast<double>(k) + 0.5);
            result.entropy += level;
        }
    }
    // Trapezoid rule: the two end harmonics count by half.
    if (amplitude[0] > threshold && amplitude[n] > threshold) {
        const double ends =
            (std::log(amplitude[0] / threshold) + std::log(amplitude[n] / threshold)) / 2.0;
        result.u += ends;
        result.entropy += ends;
    }
    result.ratio = result.u > 0.0 ? result.entropy / result.u : 0.0;
    return result;
}

double noise_threshold(std::span<const double> amplitude) {
    assert(!amplitude.empty());
    const double peak = std::ranges::max(amplitude);
    if (peak < kSilence) {
        return 0.0;
    }
    std::vector<double> levels;
    std::ranges::copy_if(amplitude, std::back_inserter(levels),
                         [&](double value) { return value > peak * kEmptyBand; });
    const auto middle = levels.begin() + static_cast<std::ptrdiff_t>(levels.size() / 2);
    std::nth_element(levels.begin(), middle, levels.end());
    return *middle * kNoiseFactor;
}

}  // namespace vibroscope
