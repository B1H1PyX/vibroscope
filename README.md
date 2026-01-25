# Exam Project

This repository contains a C++ project named *Exam*. It is designed as a sample application with several test files and core source code. The project uses CMake for build configuration.

## Repository Structure

- `CMakeLists.txt` – CMake build configuration.
- `main.cpp` – Main application source file.
- `diagnostics.cpp` / `diagnostics.h` – Diagnostic related implementation and declarations.
- `test_fur.cpp`, `test_inform.cpp`, `test_obrfur.cpp` – Example test files for various internal tests.
- `packages.config` – Configuration for external packages (if any).
- Other files relevant to building and testing.

## Requirements

- C++ compiler with C++17 support or later.
- CMake 3.15+ (or compatible version).
- Build tools for your platform (e.g., make, Ninja, Visual Studio Build Tools).

## Build Instructions

```bash
# Clone the repository
git clone https://github.com/B1H1PyX/exam.git
cd exam
```

# Create build directory
mkdir build
cd build

# Generate build files with CMake
cmake ..

# Build the project
cmake --build .
Run Tests
After building the project, execute the generated test binaries to verify functionality:

./test_fur
./test_inform
./test_obrfur
Adjust commands depending on your OS and build configuration.

# Contributing
Contributions are welcome. To contribute:

Fork this repository.

Create a new branch for your feature/fix.

Submit a pull request with a clear description of changes.

# License

This project is distributed under the MIT License. See the [LICENSE](LICENSE)
 file for details.
