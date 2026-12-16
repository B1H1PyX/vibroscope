#include "vibroscope/spectrum.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

namespace vibroscope {
namespace {

using std::numbers::pi;

std::vector<double> mixture(std::size_t size) {
    std::vector<double> signal(size);
    for (std::size_t i = 0; i < size; ++i) {
        const double t = 2.0 * pi * static_cast<double>(i) / static_cast<double>(size);
        signal[i] = 0.5 + std::sin(3.0 * t) + 0.25 * std::cos(7.0 * t + 1.0) +
                    (i % 2 == 0 ? 0.125 : -0.125);
    }
    return signal;
}

TEST(Spectrum, FindsAmplitudesAndPhases) {
    const auto spectrum = fft_spectrum(mixture(64));
    EXPECT_NEAR(spectrum.amplitude[0], 0.5, 1e-12);
    EXPECT_NEAR(spectrum.amplitude[3], 1.0, 1e-12);
    EXPECT_NEAR(spectrum.phase[3], pi / 2, 1e-12);
    EXPECT_NEAR(spectrum.amplitude[7], 0.25, 1e-12);
    EXPECT_NEAR(spectrum.phase[7], -1.0, 1e-12);
    EXPECT_NEAR(spectrum.amplitude[32], 0.125, 1e-12);
    EXPECT_NEAR(spectrum.amplitude[5], 0.0, 1e-12);
}

TEST(Spectrum, SeriesAndFftAgreeInAmplitudeAndPhase) {
    const auto signal = mixture(128);
    const auto series = fourier_series(signal);
    const auto fast = fft_spectrum(signal);
    ASSERT_EQ(series.amplitude.size(), fast.amplitude.size());
    for (std::size_t k = 0; k < series.amplitude.size(); ++k) {
        EXPECT_NEAR(series.amplitude[k], fast.amplitude[k], 1e-10) << k;
        EXPECT_NEAR(std::cos(series.phase[k]), std::cos(fast.phase[k]), 1e-9) << k;
        EXPECT_NEAR(std::sin(series.phase[k]), std::sin(fast.phase[k]), 1e-9) << k;
    }
}

TEST(Spectrum, RestoresTheSignal) {
    const auto signal = mixture(64);
    const auto restored = restore_signal(fft_spectrum(signal));
    for (std::size_t i = 0; i < signal.size(); ++i) {
        EXPECT_NEAR(restored[i], signal[i], 1e-10) << i;
    }
}

TEST(Fft, InverseReturnsTheInput) {
    for (const std::size_t size : {1U, 2U, 16U, 1024U}) {
        std::vector<std::complex<double>> values(size);
        for (std::size_t i = 0; i < size; ++i) {
            values[i] = {std::sin(static_cast<double>(i)), std::cos(static_cast<double>(3 * i))};
        }
        auto copy = values;
        fft(copy);
        inverse_fft(copy);
        for (std::size_t i = 0; i < size; ++i) {
            EXPECT_LT(std::abs(copy[i] - values[i]), 1e-12);
        }
    }
}

}  // namespace
}  // namespace vibroscope
