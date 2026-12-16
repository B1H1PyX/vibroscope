#include "vibroscope/monitor.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

#include "vibroscope/gearbox.hpp"

namespace vibroscope {
namespace {

constexpr MonitorConfig kConfig{.frame = 1024, .averages = 4, .baseline = 10};
constexpr std::size_t kReading = 2048;  // samples per reading at half overlap

std::vector<Reading> run(Monitor& monitor, Gearbox& gearbox, double wear, std::size_t readings) {
    std::vector<float> samples(kReading * readings);
    gearbox.generate(samples, wear);
    return monitor.push(samples);
}

Monitor make() { return *Monitor::create(kConfig); }

TEST(Monitor, RejectsBadConfigurations) {
    EXPECT_FALSE(Monitor::create({.frame = 1000}));
    EXPECT_FALSE(Monitor::create({.averages = 0}));
    EXPECT_FALSE(Monitor::create({.baseline = 1}));
}

TEST(Monitor, HealthyMachineStaysNormal) {
    for (std::uint32_t seed = 1; seed <= 5; ++seed) {
        auto monitor = make();
        Gearbox gearbox(seed);
        for (const auto& reading : run(monitor, gearbox, 0.0, 200)) {
            EXPECT_NE(reading.status, Status::changed) << seed;
        }
    }
}

TEST(Monitor, DetectsWearAndRecovery) {
    auto monitor = make();
    Gearbox gearbox;
    EXPECT_EQ(run(monitor, gearbox, 0.0, 20).back().status, Status::normal);
    EXPECT_EQ(run(monitor, gearbox, 0.3, 8).back().status, Status::changed);
    EXPECT_EQ(run(monitor, gearbox, 0.0, 8).back().status, Status::normal);
}

TEST(Monitor, OneLoudMomentIsNotAFault) {
    auto monitor = make();
    Gearbox gearbox;
    run(monitor, gearbox, 0.0, 20);
    std::vector<float> knock(kReading);
    gearbox.generate(knock, 1.0);
    for (const auto& reading : monitor.push(knock)) {
        EXPECT_EQ(reading.status, Status::normal);
    }
    for (const auto& reading : run(monitor, gearbox, 0.0, 10)) {
        EXPECT_EQ(reading.status, Status::normal);
    }
}

TEST(Monitor, SilenceAtTheStartDoesNotSpoilTheBaseline) {
    auto monitor = make();
    for (const auto& reading : monitor.push(std::vector<float>(kReading * 30, 0.0F))) {
        EXPECT_EQ(reading.progress, 0.0);
    }
    Gearbox gearbox;
    EXPECT_EQ(run(monitor, gearbox, 0.0, 20).back().status, Status::normal);
    EXPECT_EQ(run(monitor, gearbox, 0.3, 8).back().status, Status::changed);
}

TEST(Monitor, RelearnAcceptsTheNewState) {
    auto monitor = make();
    Gearbox gearbox;
    run(monitor, gearbox, 0.0, 12);
    monitor.relearn();
    const auto readings = run(monitor, gearbox, 0.5, 30);
    EXPECT_EQ(readings[3].status, Status::learning);
    EXPECT_EQ(readings.back().status, Status::normal);
}

TEST(Monitor, KeepsToneAmplitudeAndDropsTheOffset) {
    auto monitor = make();
    std::vector<float> samples(kReading * 2);
    for (std::size_t i = 0; i < samples.size(); ++i) {
        const double angle = 2.0 * std::numbers::pi * 64.0 * static_cast<double>(i) / 1024.0;
        samples[i] = static_cast<float>(9.81 + 0.3 * std::sin(angle));
    }
    ASSERT_FALSE(monitor.push(samples).empty());
    EXPECT_NEAR(monitor.spectrum()[64], 0.3, 1e-4);
    EXPECT_NEAR(monitor.spectrum()[0], 0.0, 1e-4);
}

TEST(Monitor, ChunkSizeDoesNotMatter) {
    std::vector<float> samples(kReading * 15);
    Gearbox().generate(samples, 0.1);
    auto whole = make();
    auto pieces = make();
    const auto expected = whole.push(samples);
    std::vector<Reading> actual;
    for (std::size_t i = 0; i < samples.size(); i += 333) {
        const auto part = std::span<const float>(samples).subspan(i);
        const auto readings = pieces.push(part.first(std::min<std::size_t>(333, part.size())));
        actual.insert(actual.end(), readings.begin(), readings.end());
    }
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t i = 0; i < actual.size(); ++i) {
        EXPECT_EQ(actual[i].info.u, expected[i].info.u);
    }
}

TEST(Monitor, SurvivesBrokenSamples) {
    auto monitor = make();
    const std::vector<float> samples(kReading * 2, NAN);
    for (const auto& reading : monitor.push(samples)) {
        EXPECT_TRUE(std::isfinite(reading.info.u));
    }
}

}  // namespace
}  // namespace vibroscope
