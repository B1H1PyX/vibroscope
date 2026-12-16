// Amplitude and phase spectrum of a real signal, by the Fourier series and by the FFT.
#pragma once

#include <complex>
#include <cstddef>
#include <span>
#include <vector>

namespace vibroscope {

// Harmonics 0..n of a signal of 2n samples: x(t) = sum A[k] * cos(k*t - phase[k]).
struct Spectrum {
    std::vector<double> amplitude;
    std::vector<double> phase;
};

[[nodiscard]] constexpr bool is_power_of_two(std::size_t value) {
    return value != 0 && (value & (value - 1)) == 0;
}

// In-place transform. The size must be a power of two.
void fft(std::vector<std::complex<double>>& values);
void inverse_fft(std::vector<std::complex<double>>& values);

// Direct O(n^2) sums, the method of the thesis. Any even number of samples.
[[nodiscard]] Spectrum fourier_series(std::span<const double> signal);

// The same spectrum in O(n log n). The number of samples must be a power of two.
[[nodiscard]] Spectrum fft_spectrum(std::span<const double> signal);

// Rebuilds the 2n samples from harmonics 0..n.
[[nodiscard]] std::vector<double> restore_signal(const Spectrum& spectrum);

}  // namespace vibroscope
