# Changelog

## [2.0.0] - 2026-12-16

### Added

- Live monitoring: healthy baseline, distance from it and a verdict that ignores single knocks.
- Web page in Ukrainian and English, with the C++ engine compiled to WebAssembly.
- Signal sources: gearbox simulator, microphone, phone motion sensor, USB sensor, audio recording.
- Firmware for an MPU-6050 accelerometer.
- Command line tool that reads a file or a pipe.
- CI on Linux, macOS and Windows, and publishing to GitHub Pages.

### Fixed

- The oscillator follows the equation of motion. The thesis version used `T = m/c` and left the damping
  ratio out of the exponent, so stiffness hardly changed the signal. A test now checks the equation.
- Phases of the FFT and of the Fourier series have the same sign, and the Nyquist harmonic the same scale.
- U is labelled in nats: the formula uses the natural logarithm.
- The program builds outside Windows.

## [1.0.0] - 2026-03-26

- Console program of the bachelor's thesis.
