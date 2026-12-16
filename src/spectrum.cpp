#include "vibroscope/spectrum.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <numbers>
#include <utility>

namespace vibroscope {
namespace {

using std::numbers::pi;

// Below this a phase is only rounding noise.
constexpr double kSilence = 1e-10;

}  // namespace

void fft(std::vector<std::complex<double>>& values) {
    const std::size_t size = values.size();
    assert(is_power_of_two(size));

    // Bit-reversal order lets the butterflies run in place, without recursive copies.
    for (std::size_t i = 1, j = 0; i < size; ++i) {
        std::size_t bit = size >> 1;
        for (; (j & bit) != 0; bit >>= 1) {
            j ^= bit;
        }
        j ^= bit;
        if (i < j) {
            std::swap(values[i], values[j]);
        }
    }

    for (std::size_t length = 2; length <= size; length <<= 1) {
        const double step = -2.0 * pi / static_cast<double>(length);
        for (std::size_t k = 0; k < length / 2; ++k) {
            const auto twiddle = std::polar(1.0, step * static_cast<double>(k));
            for (std::size_t start = 0; start < size; start += length) {
                const auto even = values[start + k];
                const auto odd = twiddle * values[start + k + length / 2];
                values[start + k] = even + odd;
                values[start + k + length / 2] = even - odd;
            }
        }
    }
}

void inverse_fft(std::vector<std::complex<double>>& values) {
    for (auto& value : values) {
        value = std::conj(value);
    }
    fft(values);
    for (auto& value : values) {
        value = std::conj(value) / static_cast<double>(values.size());
    }
}

Spectrum fourier_series(std::span<const double> signal) {
    assert(signal.size() >= 2 && signal.size() % 2 == 0);
    const std::size_t n = signal.size() / 2;
    Spectrum result{std::vector<double>(n + 1), std::vector<double>(n + 1)};
    for (std::size_t k = 0; k <= n; ++k) {
        double a = 0.0;
        double b = 0.0;
        for (std::size_t i = 0; i < signal.size(); ++i) {
            const double angle = pi * static_cast<double>(i * k) / static_cast<double>(n);
            a += signal[i] * std::cos(angle);
            b += signal[i] * std::sin(angle);
        }
        // The constant and the Nyquist harmonic have no mirrored half.
        const double scale = (k == 0 || k == n ? 0.5 : 1.0) / static_cast<double>(n);
        result.amplitude[k] = std::hypot(a, b) * scale;
        result.phase[k] = result.amplitude[k] > kSilence ? std::atan2(b, a) : 0.0;
    }
    return result;
}

Spectrum fft_spectrum(std::span<const double> signal) {
    std::vector<std::complex<double>> values(signal.begin(), signal.end());
    fft(values);
    const std::size_t n = signal.size() / 2;
    Spectrum result{std::vector<double>(n + 1), std::vector<double>(n + 1)};
    for (std::size_t k = 0; k <= n; ++k) {
        const double scale = (k == 0 || k == n ? 0.5 : 1.0) / static_cast<double>(n);
        result.amplitude[k] = std::abs(values[k]) * scale;
        // The transform uses exp(-i*k*t), so its argument is the negated series phase.
        result.phase[k] = result.amplitude[k] > kSilence ? -std::arg(values[k]) : 0.0;
    }
    return result;
}

std::vector<double> restore_signal(const Spectrum& spectrum) {
    assert(spectrum.amplitude.size() >= 2);
    const std::size_t n = spectrum.amplitude.size() - 1;
    std::vector<double> signal(2 * n);
    for (std::size_t i = 0; i < signal.size(); ++i) {
        const double t = pi * static_cast<double>(i) / static_cast<double>(n);
        for (std::size_t k = 0; k <= n; ++k) {
            signal[i] +=
                spectrum.amplitude[k] * std::cos(static_cast<double>(k) * t - spectrum.phase[k]);
        }
    }
    return signal;
}

}  // namespace vibroscope
