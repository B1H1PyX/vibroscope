# VibroScope

A C++ diagnostics engine that learns how a healthy machine sounds and reports when that changes. It
runs in the browser through WebAssembly and listens to a microphone, a phone or a USB sensor.

**[Live demo](https://b1h1pyx.github.io/vibroscope/?lang=en)**: press Start, wait 8 seconds, then raise
the gear wear. The interface is in Ukrainian and English.

![VibroScope detecting a worn gear](docs/screenshot.png)

The method comes from my bachelor's thesis at Sumy State University, "Information System for Assessing
the Current State of a Dynamic Object". The original console program is in the first commits of this
repository.

## How it works

```mermaid
flowchart LR
  A[Simulator, microphone, phone, USB sensor, recording] --> B[Hann window and FFT]
  B --> C[Average spectrum]
  C --> D[U and nu]
  D --> E{Within the healthy range?}
  E -- yes --> F[No change]
  E -- no, 3 readings in a row --> G[State changed]
```

1. The signal is split into overlapping frames, and their spectra are averaged into one reading.
2. Every harmonic louder than the noise threshold λ contributes `ln(A/λ)`. The ε-entropy **H** sums them
   equally. The integral estimate **U** gives harmonic `k` the weight `1/(k + 0.5)`. The ratio
   **ν = H/U** grows when energy moves to high frequencies, which is what wear usually does.
3. The first readings set λ, the next ones describe the healthy state. A reading more than 4 standard
   deviations away is suspicious, and three in a row change the verdict.

On the built-in gearbox simulator (20 random seeds):

| Gear wear | Runs where it was detected | Change of U | Change of ν |
|---|---|---|---|
| 10% | 1 of 20 | +1% | +7% |
| 15% | 20 of 20 | +2% | +17% |
| 30% | 20 of 20 | +3% | +52% |

There were no false alarms in 143,980 healthy readings, about 20 hours of signal. This is a synthetic
machine. The method has not been validated on real equipment with known faults.

## Sensors

| Source | Where it works | Notes |
|---|---|---|
| Simulator | Everywhere | A gearbox with adjustable wear |
| Microphone | Any modern browser | Echo cancellation, noise suppression and auto gain are requested off |
| Phone motion sensor | Phones | About 60 samples a second, so vibrations up to 30 Hz |
| USB sensor | Desktop Chrome and Edge | Arduino or ESP32 with an MPU-6050, see [the firmware](firmware/vibration_sensor/vibration_sensor.ino) |
| Audio recording | Any modern browser | The beginning is taken as the healthy state |

Any other board works too if it prints one number per line at 115200 baud, with a `# rate 500` line for
the sampling rate. Samples are processed on the device and are not sent anywhere.

## Run it

The engine and the command line tool need CMake 3.20 and a C++20 compiler.

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

```bash
./build/vibroscope oscillator 2 0.5 20   # mass, damper, stiffness: the experiment of the thesis
./build/vibroscope monitor samples.txt   # one number per line, or pipe a sensor into stdin
```

`monitor` exits with code 3 when the signal ended in a changed state, so a script can react to it.

The site needs Node 24 and Python, which brings the Zig compiler for WebAssembly:

```bash
pip install ziglang
./scripts/build-wasm.sh
npm --prefix web ci
npm --prefix web run dev
```

## Code map

- [spectrum.cpp](src/spectrum.cpp): Fourier series and an in-place FFT that must agree in amplitude and phase.
- [information.cpp](src/information.cpp): U, H, ν and the noise threshold.
- [monitor.cpp](src/monitor.cpp): averaging, baseline and verdict.
- [api.cpp](wasm/api.cpp) and [engine.ts](web/src/engine.ts): the bridge to the browser, a 50 KB module.
- [sources.ts](web/src/sources.ts): the five signal sources behind one interface.

CI builds and tests the engine on Linux, macOS and Windows, with address and undefined behaviour
sanitizers on the first two. It also compiles the firmware for Arduino Uno.

## Limits

- The method reports a change, not the faulty part.
- Speed, load, distance to the microphone and other noise change the signal as well.
- The firmware compiles but has not been tried on a physical board yet.

## License

[MIT](LICENSE)
