#include "vibroscope/monitor.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <numeric>

#include "vibroscope/spectrum.hpp"

namespace vibroscope {
namespace {

// A very steady baseline must not turn a tiny drift into an alarm.
constexpr double kMinRelativeDeviation = 0.02;

}  // namespace

void Monitor::Statistics::add(double value) {
    ++count_;
    const double delta = value - mean_;
    mean_ += delta / static_cast<double>(count_);
    squares_ += delta * (value - mean_);
}

double Monitor::Statistics::deviation() const {
    const double sample = count_ > 1 ? std::sqrt(squares_ / static_cast<double>(count_ - 1)) : 0.0;
    return std::max({sample, std::abs(mean_) * kMinRelativeDeviation, 1e-9});
}

double Monitor::Statistics::distance(double value) const {
    return std::abs(value - mean_) / deviation();
}

std::optional<Monitor> Monitor::create(const MonitorConfig& config) {
    const bool valid = is_power_of_two(config.frame) && config.frame >= 16 && config.averages > 0 &&
                       config.settle > 0 && config.baseline > 1 && config.tolerance > 0.0 &&
                       config.persistence > 0;
    return valid ? std::optional<Monitor>(Monitor(config)) : std::nullopt;
}

Monitor::Monitor(const MonitorConfig& config)
    : config_(config),
      window_(config.frame),
      power_(config.frame / 2 + 1),
      spectrum_(config.frame / 2 + 1) {
    // Hann window, scaled so that a pure tone keeps its amplitude.
    for (std::size_t i = 0; i < config.frame; ++i) {
        window_[i] = 1.0 - std::cos(2.0 * std::numbers::pi * static_cast<double>(i) /
                                    static_cast<double>(config.frame));
    }
}

std::vector<Reading> Monitor::push(std::span<const float> samples) {
    std::vector<Reading> readings;
    for (const float sample : samples) {
        buffer_.push_back(std::isfinite(sample) ? static_cast<double>(sample) : 0.0);
        if (buffer_.size() < config_.frame) {
            continue;
        }
        add_frame();
        // Neighbouring frames overlap by half, so the window hides no part of the signal.
        buffer_.erase(buffer_.begin(),
                      buffer_.begin() + static_cast<std::ptrdiff_t>(config_.frame / 2));
        if (frames_ == config_.averages) {
            readings.push_back(finish_reading());
        }
    }
    return readings;
}

void Monitor::add_frame() {
    // Gravity on an accelerometer or the ADC midpoint is not a vibration.
    const double mean =
        std::accumulate(buffer_.begin(), buffer_.end(), 0.0) / static_cast<double>(buffer_.size());
    std::vector<double> frame(config_.frame);
    for (std::size_t i = 0; i < frame.size(); ++i) {
        frame[i] = (buffer_[i] - mean) * window_[i];
    }
    const auto spectrum = fft_spectrum(frame);
    for (std::size_t k = 0; k < power_.size(); ++k) {
        power_[k] += spectrum.amplitude[k] * spectrum.amplitude[k];
    }
    ++frames_;
}

Reading Monitor::finish_reading() {
    for (std::size_t k = 0; k < power_.size(); ++k) {
        spectrum_[k] = std::sqrt(power_[k] / static_cast<double>(frames_));
        power_[k] = 0.0;
    }
    frames_ = 0;
    Reading reading;
    if (settled_ < config_.settle) {
        // A sensor may start with silence or a click, so silent readings do not count.
        const double noise = noise_threshold(spectrum_);
        settled_ += noise > 0.0 ? 1 : 0;
        threshold_ = std::max(threshold_, noise);
        reading.threshold = threshold_;
        return reading;
    }
    reading.info = information(spectrum_, threshold_);
    reading.threshold = threshold_;
    judge(reading);
    return reading;
}

void Monitor::judge(Reading& reading) {
    if (status_ == Status::learning) {
        u_.add(reading.info.u);
        ratio_.add(reading.info.ratio);
        ++learned_;
        reading.progress = static_cast<double>(learned_) / static_cast<double>(config_.baseline);
        if (learned_ == config_.baseline) {
            status_ = Status::normal;
        }
        reading.status = status_;
        return;
    }
    reading.progress = 1.0;
    reading.deviation = std::max(u_.distance(reading.info.u), ratio_.distance(reading.info.ratio));
    // One slammed door is not a fault: the verdict changes only after several readings agree.
    const Status seen = reading.deviation > config_.tolerance ? Status::changed : Status::normal;
    against_ = seen == status_ ? 0 : against_ + 1;
    if (against_ >= config_.persistence) {
        status_ = seen;
        against_ = 0;
    }
    reading.status = status_;
}

void Monitor::relearn() {
    settled_ = 0;
    learned_ = 0;
    against_ = 0;
    threshold_ = 0.0;
    status_ = Status::learning;
    u_ = {};
    ratio_ = {};
}

}  // namespace vibroscope
