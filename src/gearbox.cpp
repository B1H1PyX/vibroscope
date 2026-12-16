#include "vibroscope/gearbox.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vibroscope {
namespace {

constexpr double kShaft = 25.0;          // Hz, 1500 rpm
constexpr double kMesh = kShaft * 20.0;  // a gear with 20 teeth
constexpr double kCasing = 1800.0;       // resonance that every hit on the bad tooth excites
constexpr double kRinging = 250.0;       // 1/s, how fast that ringing fades

}  // namespace

double Gearbox::noise() {
    // xorshift32: the same sequence on every platform, unlike std:: distributions.
    random_ ^= random_ << 13;
    random_ ^= random_ >> 17;
    random_ ^= random_ << 5;
    return static_cast<double>(random_) / 2147483648.0 - 1.0;
}

void Gearbox::generate(std::span<float> samples, double wear) {
    wear = std::clamp(wear, 0.0, 1.0);
    for (float& sample : samples) {
        const double t = static_cast<double>(position_++) / kSampleRate;
        const double turn = 2.0 * std::numbers::pi * kShaft * t;
        const double mesh = 2.0 * std::numbers::pi * kMesh * t;
        const double since_hit = t - std::floor(t * kShaft) / kShaft;
        double value = 0.20 * std::sin(turn) + 0.05 * std::sin(2.0 * turn);
        // A worn gear meshes unevenly: once per turn the mesh tone gets louder.
        value += 0.10 * (1.0 + wear * std::cos(turn)) * std::sin(mesh);
        value += (0.02 + 0.05 * wear) * std::sin(2.0 * mesh);
        value += 0.35 * wear * std::exp(-kRinging * since_hit) *
                 std::sin(2.0 * std::numbers::pi * kCasing * since_hit);
        value += 0.03 * noise();
        sample = static_cast<float>(value);
    }
}

}  // namespace vibroscope
