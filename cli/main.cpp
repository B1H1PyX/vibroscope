// Command line front end.
//
//   vibroscope oscillator <mass> <damper> <stiffness>   the experiment of the thesis
//   vibroscope monitor [file] [--frame N]                one sample per line, "-" or no file =
//   stdin
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <numbers>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "vibroscope/information.hpp"
#include "vibroscope/monitor.hpp"
#include "vibroscope/oscillator.hpp"
#include "vibroscope/spectrum.hpp"

namespace {

constexpr std::size_t kSamples = 256;
constexpr double kDuration = 4.0 * std::numbers::pi;  // s
constexpr double kThreshold = 0.0062;

int usage() {
    std::cerr << "Usage:\n"
                 "  vibroscope oscillator <mass kg> <damper N*s/m> <stiffness N/m>\n"
                 "  vibroscope monitor [file|-] [--frame N]\n";
    return 2;
}

std::optional<double> to_number(const std::string& text) {
    char* end = nullptr;
    const double value = std::strtod(text.c_str(), &end);
    return end != text.c_str() && *end == '\0' && std::isfinite(value) ? std::optional(value)
                                                                       : std::nullopt;
}

int run_oscillator(std::span<const std::string> arguments) {
    if (arguments.size() != 3) {
        return usage();
    }
    std::vector<double> values;
    for (const auto& argument : arguments) {
        const auto value = to_number(argument);
        if (!value) {
            return usage();
        }
        values.push_back(*value);
    }
    const auto object = vibroscope::Oscillator::from_mechanics(values[0], values[1], values[2]);
    if (!object) {
        std::cerr << "All values must be positive and the damping ratio below 1.\n";
        return 1;
    }
    const auto signal = object->impulse_response(kSamples, kDuration / kSamples);
    const auto series = vibroscope::fourier_series(signal);
    const auto fast = vibroscope::fft_spectrum(signal);
    const auto info = vibroscope::information(series.amplitude, kThreshold);
    const auto fast_info = vibroscope::information(fast.amplitude, kThreshold);
    std::cout << "natural frequency  " << object->natural_frequency << " rad/s\n"
              << "damping ratio      " << object->damping << "\n"
              << "Fourier series     U = " << info.u << " nats, nu = " << info.ratio << "\n"
              << "FFT                U = " << fast_info.u << " nats, nu = " << fast_info.ratio
              << "\n";
    return 0;
}

std::string_view name(vibroscope::Status status) {
    switch (status) {
        case vibroscope::Status::learning:
            return "learning";
        case vibroscope::Status::normal:
            return "normal";
        case vibroscope::Status::changed:
            return "CHANGED";
    }
    return "";
}

int run_monitor(std::span<const std::string> arguments) {
    vibroscope::MonitorConfig config;
    config.frame = 1024;
    std::string path = "-";
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        if (arguments[i] != "--frame") {
            path = arguments[i];
            continue;
        }
        if (++i == arguments.size()) {
            return usage();
        }
        const auto& text = arguments[i];
        const auto parsed = std::from_chars(text.data(), text.data() + text.size(), config.frame);
        if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size()) {
            return usage();
        }
    }
    auto monitor = vibroscope::Monitor::create(config);
    if (!monitor) {
        std::cerr << "--frame must be a power of two, 16 or more.\n";
        return 1;
    }
    std::ifstream file;
    if (path != "-") {
        file.open(path);
        if (!file) {
            std::cerr << "Cannot open " << path << "\n";
            return 1;
        }
    }
    std::istream& input = path == "-" ? std::cin : file;
    std::cout << "reading,u,nu,deviation,status\n";
    std::size_t number = 0;
    auto last = vibroscope::Status::learning;
    for (std::string line; std::getline(input, line);) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        const auto value = to_number(line);
        if (!value) {
            continue;  // headers and half-sent serial lines
        }
        const auto sample = static_cast<float>(*value);
        for (const auto& reading : monitor->push(std::span(&sample, 1))) {
            last = reading.status;
            std::cout << ++number << ',' << reading.info.u << ',' << reading.info.ratio << ','
                      << reading.deviation << ',' << name(reading.status) << std::endl;
        }
    }
    // A distinct exit code lets a script react to a detected change.
    return last == vibroscope::Status::changed ? 3 : 0;
}

}  // namespace

int main(int argc, char** argv) {
    const std::vector<std::string> arguments(argv + 1, argv + argc);
    if (arguments.empty()) {
        return usage();
    }
    const auto rest = std::span(arguments).subspan(1);
    if (arguments[0] == "oscillator") {
        return run_oscillator(rest);
    }
    return arguments[0] == "monitor" ? run_monitor(rest) : usage();
}
