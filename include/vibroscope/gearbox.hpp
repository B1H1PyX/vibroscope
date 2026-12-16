// A synthetic gearbox, for a demo without hardware and for tests with a known fault.
#pragma once

#include <cstdint>
#include <span>

namespace vibroscope {

class Gearbox {
public:
    static constexpr double kSampleRate = 8000.0;

    explicit Gearbox(std::uint32_t seed = 1) : random_(seed == 0 ? 1 : seed) {}

    // Continues the vibration signal. `wear` goes from 0 (healthy) to 1 (a broken tooth).
    void generate(std::span<float> samples, double wear);

private:
    double noise();

    std::uint32_t random_;
    std::uint64_t position_ = 0;
};

}  // namespace vibroscope
