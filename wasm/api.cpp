// C interface for the browser. One page watches one signal, so one monitor is enough.
#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

#include "vibroscope/gearbox.hpp"
#include "vibroscope/monitor.hpp"

namespace {

constexpr std::size_t kMaxSamples = 4096;

std::array<float, kMaxSamples> samples;
std::optional<vibroscope::Monitor> monitor;
vibroscope::Gearbox gearbox;
std::vector<float> spectrum;
// u, ratio, threshold, deviation, progress, status
std::array<double, 6> reading;

}  // namespace

#define EXPORT(name) extern "C" __attribute__((export_name(#name), used))

EXPORT(samples) float* api_samples() { return samples.data(); }
EXPORT(capacity) int api_capacity() { return static_cast<int>(kMaxSamples); }
EXPORT(reading) const double* api_reading() { return reading.data(); }
EXPORT(spectrum) const float* api_spectrum() { return spectrum.data(); }

EXPORT(start) int api_start(int frame, int averages, int baseline) {
    if (frame <= 0 || averages <= 0 || baseline <= 0) {
        return 0;
    }
    vibroscope::MonitorConfig config;
    config.frame = static_cast<std::size_t>(frame);
    config.averages = static_cast<std::size_t>(averages);
    config.baseline = static_cast<std::size_t>(baseline);
    monitor = vibroscope::Monitor::create(config);
    gearbox = vibroscope::Gearbox();
    spectrum.assign(config.frame / 2 + 1, 0.0F);
    return monitor.has_value() ? 1 : 0;
}

EXPORT(relearn) void api_relearn() {
    if (monitor) {
        monitor->relearn();
    }
}

// Writes `count` simulated samples into the input buffer.
EXPORT(simulate) void api_simulate(int count, double wear) {
    const auto size = static_cast<std::size_t>(std::clamp(count, 0, static_cast<int>(kMaxSamples)));
    gearbox.generate(std::span(samples).first(size), wear);
}

// Reads `count` samples from the input buffer. Returns 1 when a new reading is ready.
EXPORT(push) int api_push(int count) {
    if (!monitor || count <= 0) {
        return 0;
    }
    const auto size = std::min(static_cast<std::size_t>(count), kMaxSamples);
    const auto readings = monitor->push(std::span<const float>(samples).first(size));
    if (readings.empty()) {
        return 0;
    }
    const auto& last = readings.back();
    reading = {last.info.u,    last.info.ratio, last.threshold,
               last.deviation, last.progress,   static_cast<double>(last.status)};
    std::ranges::transform(monitor->spectrum(), spectrum.begin(),
                           [](double value) { return static_cast<float>(value); });
    return 1;
}
