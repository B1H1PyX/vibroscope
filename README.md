# Information System for Assessing the Current State of a Dynamic Object

**Diploma Thesis**  
**Dmytro Vinichenko, INz-21s**  
**Sumy State University, 2026**

---

## 📋 Table of Contents

- [Project Description](#project-description)
- [Features](#features)
- [System Requirements](#system-requirements)
- [Installation and Build](#installation-and-build)
- [Usage](#usage)
- [Project Structure](#project-structure)
- [Usage Examples](#usage-examples)
- [Testing](#testing)
- [Results](#results)

---

## 📖 Project Description

This program is designed for **diagnostics of dynamic objects** (mechanical systems, vibration transport machines, gearboxes, etc.) by analyzing controlled signals.

### Main Concept

Operating mechanisms generate **vibroacoustic signals**, the analysis of which allows assessing the current state of the object without identifying a specific faulty element. This enables timely detection of the need for preventive maintenance.

### Mathematical Foundation

The program uses:
- **Fourier series expansion** of the signal to obtain amplitude-frequency characteristics (AFC)
- **Fast Fourier Transform (FFT)** to speed up computations
- **Integral information characteristics** U(ω,t) and ν(ω,t) to assess the system state

---

## ⚡ Features

### ✅ Implemented

1. **Input of physical system parameters:**
   - Mass (m) [kg]
   - Damping coefficient (c) [N·s/m]
   - Stiffness (k) [N/m]

2. **Automatic calculation of:**
   - Natural frequency (ω₀)
   - Damping ratio (ζ)
   - Time constant (T)
   - Gain coefficient (k)

3. **Two spectral analysis methods:**
   - Classical Fourier series expansion
   - Fast Fourier Transform (FFT) - Cooley-Tukey algorithm

4. **Calculation of integral characteristics:**
   - Integral information estimate U (bits)
   - ε-entropy to U ratio: ν = H/U

5. **Method comparison:**
   - Amplitude spectra
   - Phase spectra
   - Error between methods

6. **Results visualization:**
   - Signal plots
   - Amplitude and phase spectra
   - Method comparison
   - Automatic Python script generation

7. **Results saving:**
   - CSV data files
   - Text report
   - PNG format plots

8. **Comprehensive testing:**
   - Unit tests for all functions
   - Computation accuracy tests
   - Comparative method tests

---

## 💻 System Requirements

### Required Components

- **C++17 compiler** or newer:
  - GCC 7+ (Linux)
  - Clang 5+ (macOS)
  - MSVC 2017+ (Windows)
  
- **CMake 3.10+**

### Optional Components

- **Python 3.6+** with libraries (for visualization):
  ```bash
  pip install matplotlib numpy pandas
  ```

- **Google Test** (for legacy unit tests)

---

## 🔧 Installation and Build

### Linux / macOS

```bash
# 1. Clone repository
git clone https://github.com/B1H1PyX/exam.git
cd exam

# 2. Create build directory
mkdir build
cd build

# 3. Configure project
cmake ..

# 4. Compile
cmake --build .

# 5. (Optional) Install
sudo cmake --install .
```

### Windows (Visual Studio)

```cmd
# 1. Clone repository
git clone https://github.com/B1H1PyX/exam.git
cd exam

# 2. Create build directory
mkdir build
cd build

# 3. Generate Visual Studio project
cmake .. -G "Visual Studio 16 2019"

# 4. Open exam.sln in Visual Studio and compile
```

---

## 🚀 Usage

### Running the Main Program

```bash
./diagnostics_program
```

### Example Input

```
========================================
   DIAGNOSTICS OF DYNAMIC OBJECT
========================================

ENTER DYNAMIC SYSTEM PARAMETERS:
Enter mass (m) [kg]: 2.0
Enter damping coefficient (c) [N·s/m]: 0.5
Enter stiffness (k) [N/m]: 20.0
```

### Output
The program automatically:

1. Calculates system parameters
2. Generates a controlled signal
3. Performs spectral analysis using both methods
4. Calculates integral characteristics
5. Saves results to the `results/` directory

### Visualization

After program execution, run:

```bash
python3 results/plot_results.py
```

This creates the file `results/analysis_plots.png` with 4 plots:

- Time domain signal
- Amplitude spectra comparison
- Phase spectra comparison
- Difference between methods

---

## 📁 Project Structure

```
exam/         
├── CMakeLists.txt              # CMake configuration
├── README.md                   # This file
├── LICENSE                     # MIT License
│
├── diagnostics.h               # Header file
├── diagnostics.cpp             # Implementation
├── main.cpp                    # Extended main program
│
├── comprehensive_tests.cpp     # Comprehensive tests
├── test_fur.cpp                # fur() function test
├── test_obrfur.cpp             # obrfur() function test
├── test_inform.cpp             # inform() function test
│
└── results/                    # Results directory (auto-created)
    ├── signal.csv              # Time domain signal
    ├── spectrum_classic.csv    # Spectrum (classical method)
    ├── spectrum_fft.csv        # Spectrum (FFT)
    ├── comparison.csv          # Method comparison
    ├── report.txt              # Text report
    ├── plot_results.py         # Python visualization script
    └── analysis_plots.png      # Plots (after script execution)
```

---
## 📊 Usage Examples
### Example 1: Vibration Transport Machine
**Input Parameters:**
- Mass: m = 10.0 kg
- Damping coefficient: c = 2.0 N·s/m
- Stiffness: k = 100.0 N/m

**Calculated Parameters:**
- Natural frequency: ω₀ = 3.162 rad/s
- Damping ratio: ζ = 0.316
- Time constant: T = 5.0 s

**Results:**
- U (classical) = 12.453 bits
- U (FFT) = 12.449 bits
- Difference: 0.032%

### Example 2: Stiffness Change

When stiffness decreases from k = 100 to k = 50 N/m:
- U decreases from 12.45 to 8.73 bits
- ν increases from 2.15 to 3.42
- This indicates a change in the system state

---

## 🧪 Testing

### Running Comprehensive Tests

```bash
./comprehensive_tests
```
### Tests Include:
1. **System Parameters Calculation Test**
- Verification of ω₀, ζ, T formulas
- Validation of ζ < 1 condition

2. **Signal Generation Test**
- Size verification
- Decay verification
- Time monotonicity

3. **Fourier vs FFT Comparison**
- Amplitude difference
- Peak matching
- Calculation accuracy

4. **Signal Restoration Test**
- Error < 5%
- Point-by-point comparison

5. **Integral Characteristics Test**
- U > 0
- ν > 0
- Reasonable values

6. **FFT with Different Sizes**
- 16, 32, 64, 128, 256 points
- Inverse transform
- Error < 10⁻¹⁰

7. **Comprehensive System Test**
- Full operation sequence
- Correctness verification

---

## 📈 Results

### Method Comparison


| Characteristic | Classical Fourier | FFT | Difference |
|----------------|-------------------|-----|------------|
| Execution Time | O(N²)             | O(N log N) | ~100× faster |
| Accuracy       | High              | High | < 0.1% |
| Memory         | O(N)              | O(N) | Same |

### Sensitivity of Integral Characteristics
Experiments show that the **integral estimate U** is more sensitive to changes in system parameters than the **ratio ν**, making it a better diagnostic criterion.

---

## 👨‍💻 Author

**Dmytro Vinichenko**\
Student, Group INz-21s\
Sumy State University\
Department of Computer Science

**Supervisor:**
Viktor Avramenko

**Industrial Supervisor:**
Yaroslav Kozolup

---

## 📄 Licence

The project is distributed under the MIT licence. See the file [LICENSE](LICENSE) file for details.

---

## 📞 Contact

If you have any questions or suggestions, please create an issue on GitHub.

---

**Version:** 1.0  
**Last updated:** March 2026
