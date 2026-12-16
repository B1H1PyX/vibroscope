// Watches a live signal: learns what the healthy machine sounds like, then reports a change.
#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

#include "vibroscope/information.hpp"

namespace vibroscope {

struct MonitorConfig {
    std::size_t frame = 4096;     // samples per spectrum, a power of two
    std::size_t averages = 8;     // spectra averaged into one reading
    std::size_t settle = 2;       // first readings, used only to measure the noise
    std::size_t baseline = 20;    // readings that describe the healthy state
    double tolerance = 4.0;       // standard deviations that still count as normal
    std::size_t persistence = 3;  // readings in a row needed to change the verdict
};

enum class Status { learning = 0, normal = 1, changed = 2 };

struct Reading {
    Information info;
    double threshold = 0.0;
    double deviation = 0.0;  // distance from the baseline in standard deviations
    double progress = 0.0;   // share of the baseline collected so far
    Status status = Status::learning;
};

class Monitor {
public:
    // Empty when the configuration makes no sense.
    [[nodiscard]] static std::optional<Monitor> create(const MonitorConfig& config);

    // Adds samples and returns the readings they completed.
    std::vector<Reading> push(std::span<const float> samples);

    // Forgets the healthy state and learns it again from the next samples.
    void relearn();

    // Average spectrum of the last reading, harmonics 0..frame/2.
    [[nodiscard]] const std::vector<double>& spectrum() const { return spectrum_; }

private:
    // Mean and variance without storing the history (Welford).
    class Statistics {
    public:
        void add(double value);
        [[nodiscard]] double mean() const { return mean_; }
        [[nodiscard]] double deviation() const;
        [[nodiscard]] double distance(double value) const;

    private:
        std::size_t count_ = 0;
        double mean_ = 0.0;
        double squares_ = 0.0;
    };

    explicit Monitor(const MonitorConfig& config);
    void add_frame();
    Reading finish_reading();
    void judge(Reading& reading);

    MonitorConfig config_;
    std::vector<double> window_;
    std::vector<double> buffer_;
    std::vector<double> power_;
    std::vector<double> spectrum_;
    std::size_t frames_ = 0;
    std::size_t settled_ = 0;
    std::size_t learned_ = 0;
    std::size_t against_ = 0;
    double threshold_ = 0.0;
    Status status_ = Status::learning;
    Statistics u_;
    Statistics ratio_;
};

}  // namespace vibroscope
