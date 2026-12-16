#include "vibroscope/information.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace vibroscope {
namespace {

TEST(Information, MatchesTheFormula) {
    const double e = std::exp(1.0);
    // Harmonics 1 and 2 are e and e^2 times the threshold, the rest are below it.
    const std::vector<double> amplitude{0.0, e, e * e, 0.5, 0.0};
    const auto result = information(amplitude, 1.0);
    EXPECT_NEAR(result.u, 1.0 / 1.5 + 2.0 / 2.5, 1e-12);
    EXPECT_NEAR(result.entropy, 3.0, 1e-12);
    EXPECT_NEAR(result.ratio, 3.0 / (1.0 / 1.5 + 2.0 / 2.5), 1e-12);
}

TEST(Information, RepeatsTheReferenceValueOfTheThesis) {
    std::vector<double> amplitude(51);
    for (std::size_t k = 0; k < amplitude.size(); ++k) {
        amplitude[k] = 1.0 / (1.0 + static_cast<double>(k));
    }
    const auto result = information(amplitude, 0.01);
    EXPECT_NEAR(result.u, 12.388372, 1e-6);
    EXPECT_NEAR(result.ratio, 6.442721, 1e-6);
}

TEST(Information, HighFrequenciesRaiseTheRatio) {
    std::vector<double> low(65, 0.0);
    std::vector<double> high(65, 0.0);
    low[2] = high[50] = 1.0;
    EXPECT_GT(information(high, 0.01).ratio, information(low, 0.01).ratio);
}

TEST(Information, SilenceIsZero) {
    const std::vector<double> silence(17, 0.0);
    EXPECT_EQ(noise_threshold(silence), 0.0);
    const auto result = information(silence, 1.0);
    EXPECT_EQ(result.u, 0.0);
    EXPECT_EQ(result.ratio, 0.0);
}

TEST(NoiseThreshold, IgnoresTheEmptyBandOfResampledAudio) {
    std::vector<double> amplitude(101, 1e-9);
    std::fill_n(amplitude.begin(), 30, 0.01);
    amplitude[10] = 1.0;
    EXPECT_NEAR(noise_threshold(amplitude), 0.03, 1e-12);
}

TEST(NoiseThreshold, IgnoresLoudTones) {
    std::vector<double> amplitude(101, 0.01);
    amplitude[10] = 5.0;
    EXPECT_NEAR(noise_threshold(amplitude), 0.03, 1e-12);
}

}  // namespace
}  // namespace vibroscope
