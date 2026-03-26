#include "diagnostics.h"
#include <iostream>
#include <cmath>
#include <vector>
#include <iomanip>
#include <cassert>
#include <algorithm>

// Console colors
#define GREEN "\033[32m"
#define RED "\033[31m"
#define YELLOW "\033[33m"
#define RESET "\033[0m"

bool test_passed = true;

void print_test_header(const std::string& test_name) {
    std::cout << "\n" << YELLOW << "========================================" << RESET << "\n";
    std::cout << YELLOW << "TEST: " << test_name << RESET << "\n";
    std::cout << YELLOW << "========================================" << RESET << "\n";
}

void print_result(bool passed, const std::string& message) {
    if (passed) {
        std::cout << GREEN << "✓ PASSED: " << RESET << message << "\n";
    }
    else {
        std::cout << RED << "✗ FAILED: " << RESET << message << "\n";
        test_passed = false;
    }
}

// ============================================================================
// TEST 1: Verification of system parameter calculations
// ============================================================================
void test_system_parameters() {
    print_test_header("Calculation of system parameters");

    double m = 1.0;      // 1 kg
    double c = 0.2;      // 0.2 N·s/m
    double k = 10.0;     // 10 N/m

    SystemParameters params = calculate_system_parameters(m, c, k);

    // Expected values
    double expected_omega0 = sqrt(k / m);  // √10 ≈ 3.162
    double expected_dzeta = c / (2.0 * sqrt(k * m));  // 0.2/(2√10) ≈ 0.0316
    double expected_T = m / c;  // 1/0.2 = 5

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "Input data:\n";
    std::cout << "  m = " << m << " kg\n";
    std::cout << "  c = " << c << " N·s/m\n";
    std::cout << "  k = " << k << " N/m\n\n";

    std::cout << "Calculated values:\n";
    std::cout << "  ω₀ = " << params.omega0 << " (expected " << expected_omega0 << ")\n";
    std::cout << "  ζ = " << params.dzeta << " (expected " << expected_dzeta << ")\n";
    std::cout << "  T = " << params.T << " (expected " << expected_T << ")\n\n";

    double eps = 1e-6;
    bool omega_ok = std::abs(params.omega0 - expected_omega0) < eps;
    bool dzeta_ok = std::abs(params.dzeta - expected_dzeta) < eps;
    bool T_ok = std::abs(params.T - expected_T) < eps;
    bool dzeta_range = params.dzeta < 1.0;

    print_result(omega_ok, "Natural frequency calculated correctly");
    print_result(dzeta_ok, "Damping coefficient calculated correctly");
    print_result(T_ok, "Time constant calculated correctly");
    print_result(dzeta_range, "Damping coefficient < 1 (oscillatory mode)");
}

// ============================================================================
// TEST 2: Checking signal generation
// ============================================================================
void test_signal_generation() {
    print_test_header("Signal generation");

    SystemParameters params;
    params.m = 1.0;
    params.c = 0.2;
    params.k_stiffness = 10.0;
    params.omega0 = 3.162;
    params.dzeta = 0.0316;
    params.T = 5.0;
    params.k = 5.0;

    std::vector<double> signal, time;
    int num_points = 256;

    generate_signal(params, signal, time, num_points);

    bool size_ok = (signal.size() == num_points) && (time.size() == num_points);
    print_result(size_ok, "Signal size matches the specified size");

    // Check that the signal is decaying (compare RMS values)
    bool decaying = true;
    double rms_first_half = 0, rms_second_half = 0;

    for (int i = 0; i < num_points / 2; i++) {
        rms_first_half += signal[i] * signal[i];
    }
    rms_first_half = sqrt(rms_first_half / (num_points / 2));

    for (int i = num_points / 2; i < num_points; i++) {
        rms_second_half += signal[i] * signal[i];
    }
    rms_second_half = sqrt(rms_second_half / (num_points / 2));

    // RMS value in the second half should be smaller
    // or at least not larger (for very small damping)
    decaying = rms_second_half <= rms_first_half * 1.1;  // 10% tolerance

    print_result(decaying, "Signal has decaying characteristic");

    std::cout << "RMS first half: " << std::fixed << std::setprecision(6)
        << rms_first_half << "\n";
    std::cout << "RMS second half: " << rms_second_half << "\n";

    // Check that time samples increase monotonically
    bool time_monotonic = true;
    for (int i = 1; i < num_points; i++) {
        if (time[i] <= time[i - 1]) {
            time_monotonic = false;
            break;
        }
    }
    print_result(time_monotonic, "Time samples increase monotonically");

    std::cout << "Signal range: [" << *std::min_element(signal.begin(), signal.end())
        << ", " << *std::max_element(signal.begin(), signal.end()) << "]\n";
}

// ============================================================================
// TEST 3: Comparison of the classical Fourier transform and the FFT
// ============================================================================
void test_fourier_comparison() {
    print_test_header("Comparison of classical Fourier transform and FFT");

    // Generate a simple test signal (sine wave)
    int n = 128;
    std::vector<double> signal(2 * n);
    double freq = 5.0;  // 5 Hz
    double dt = 0.01;

    for (int i = 0; i < 2 * n; i++) {
        signal[i] = sin(2 * M_PI * freq * i * dt);
    }

    // Classical method
    std::vector<double> amp_classic(n + 1), phase_classic(n + 1);
    fur(signal.data(), amp_classic.data(), phase_classic.data(), n);

    // FFT
    std::vector<double> amp_fft, phase_fft;
    compute_fft_spectrum(signal, amp_fft, phase_fft);

    // Compare amplitudes
    double max_diff = 0;
    size_t min_size = std::min(amp_classic.size(), amp_fft.size());

    for (int i = 0; i < min_size; i++) {
        double diff = std::abs(amp_classic[i] - amp_fft[i]);
        if (diff > max_diff) max_diff = diff;
    }

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "Maximum amplitude difference: " << max_diff << "\n";

    bool similar = max_diff < 0.1;  // Allowable error 10%
    print_result(similar, "Amplitude spectra are similar (difference < 0.1)");

    // Find the peak
    int peak_classic = std::max_element(amp_classic.begin(), amp_classic.end()) - amp_classic.begin();
    int peak_fft = std::max_element(amp_fft.begin(), amp_fft.end()) - amp_fft.begin();

    std::cout << "Peak index (classical): " << peak_classic << "\n";
    std::cout << "Peak index (FFT): " << peak_fft << "\n";

    bool peak_match = std::abs(peak_classic - peak_fft) <= 2;
    print_result(peak_match, "Spectrum peaks are approximately at the same location");
}

// ============================================================================
// TEST 4: Signal recovery check
// ============================================================================
void test_signal_restoration() {
    print_test_header("Signal restoration");

    // Generate test signal
    int n = 64;
    std::vector<double> original(2 * n);

    for (int i = 0; i < 2 * n; i++) {
        original[i] = sin(2 * M_PI * i / n) + 0.5 * sin(4 * M_PI * i / n);
    }

    // Fourier series expansion
    std::vector<double> amplitude(n + 1), phase(n + 1);
    fur(original.data(), amplitude.data(), phase.data(), n);

    // Restoration
    std::vector<double> restored(2 * n);
    obrfur(restored.data(), amplitude.data(), phase.data(), n);

    // Calculate error
    double error = calculate_error(original, restored);

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Restoration error: " << error << "%\n";

    bool low_error = error < 5.0;  // Error less than 5%
    print_result(low_error, "Restoration error is acceptable (< 5%)");

    // Check several points
    std::cout << "\nComparison of several points:\n";
    for (int i = 0; i < 5; i++) {
        int idx = i * 2 * n / 5;
        std::cout << "  Point " << idx << ": original = " << original[idx]
            << ", restored = " << restored[idx] << "\n";
    }
}

// ============================================================================
// TEST 5: Verification of the calculation of integral characteristics
// ============================================================================
void test_integral_characteristics() {
    print_test_header("Integral characteristics");

    // Create a test spectrum
    int n = 50;
    std::vector<double> amplitude(n + 1);

    // Fill the spectrum (decaying)
    for (int i = 0; i <= n; i++) {
        amplitude[i] = 1.0 / (1.0 + i);
    }

    double lambda = 0.01;
    double U, nju;

    inform(amplitude.data(), n, lambda, &U, &nju);

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "Threshold λ = " << lambda << "\n";
    std::cout << "U = " << U << " bits\n";
    std::cout << "ν = " << nju << "\n";

    bool U_positive = U > 0;
    bool nju_positive = nju > 0;
    bool nju_reasonable = nju < 100;  // Reasonable value

    print_result(U_positive, "Integral estimate U > 0");
    print_result(nju_positive, "Entropy ratio ν > 0");
    print_result(nju_reasonable, "Value of ν is within reasonable limits");
}

// ============================================================================
// TEST 6: FFT test with different sizes
// ============================================================================
void test_fft_various_sizes() {
    print_test_header("FFT with different sizes");

    std::vector<int> sizes = { 16, 32, 64, 128, 256 };

    for (int size : sizes) {
        std::vector<std::complex<double>> x(size);

        // Fill with sine wave
        for (int i = 0; i < size; i++) {
            x[i] = std::complex<double>(sin(2 * M_PI * i / size), 0);
        }

        // Copy for verification
        auto original = x;

        // Forward and inverse FFT
        fft(x);
        ifft(x);

        // Check restoration
        double max_error = 0;
        for (int i = 0; i < size; i++) {
            double error = std::abs(x[i] - original[i]);
            if (error > max_error) max_error = error;
        }

        std::cout << "Size " << size << ": max error = "
            << std::scientific << max_error << std::fixed << "\n";

        bool ok = max_error < 1e-10;
        print_result(ok, "FFT(" + std::to_string(size) + ") works correctly");
    }
}

// ============================================================================
// TEST 7: Comprehensive test of the entire system
// ============================================================================
void test_full_system() {
    print_test_header("Comprehensive system test");

    // System specifications
    double m = 2.0;
    double c = 0.5;
    double k = 20.0;

    SystemParameters params = calculate_system_parameters(m, c, k);

    // Signal generation (using 2*N points)
    std::vector<double> signal, time;
    int num_points = 2 * N;  // 256 points for N=128
    generate_signal(params, signal, time, num_points);

    // Classical analysis
    std::vector<double> amp_classic(N + 1), phase_classic(N + 1);
    fur(signal.data(), amp_classic.data(), phase_classic.data(), N);

    double U_classic, nju_classic;
    inform(amp_classic.data(), N, 0.01, &U_classic, &nju_classic);

    // FFT analysis
    std::vector<double> amp_fft, phase_fft;
    compute_fft_spectrum(signal, amp_fft, phase_fft);

    double U_fft, nju_fft;
    inform(amp_fft.data(), amp_fft.size() - 1, 0.01, &U_fft, &nju_fft);

    // Restoration
    std::vector<double> restored(num_points);
    obrfur(restored.data(), amp_classic.data(), phase_classic.data(), N);

    double error = calculate_error(signal, restored);

    std::cout << "\nResults:\n";
    std::cout << "  ζ = " << params.dzeta << "\n";
    std::cout << "  U (classical) = " << U_classic << "\n";
    std::cout << "  U (FFT) = " << U_fft << "\n";
    std::cout << "  Restoration error = " << error << "%\n";

    bool all_ok = (params.dzeta < 1.0) && (U_classic > 0) &&
        (U_fft > 0) && (error < 5.0);  // Reduced threshold to 5%

    print_result(all_ok, "The entire system works correctly");
}

// ============================================================================
// MAIN FUNCTION
// ============================================================================
int main() {
    std::cout << "\n";
    std::cout << "╔════════════════════════════════════════╗\n";
    std::cout << "║   COMPREHENSIVE PROGRAM TESTING       ║\n";
    std::cout << "╚════════════════════════════════════════╝\n";

    test_passed = true;

    test_system_parameters();
    test_signal_generation();
    test_fourier_comparison();
    test_signal_restoration();
    test_integral_characteristics();
    test_fft_various_sizes();
    test_full_system();

    std::cout << "\n";
    std::cout << "========================================\n";
    if (test_passed) {
        std::cout << GREEN << "   ALL TESTS PASSED SUCCESSFULLY!" << RESET << "\n";
    }
    else {
        std::cout << RED << "   SOME TESTS FAILED!" << RESET << "\n";
    }
    std::cout << "========================================\n\n";

    return test_passed ? 0 : 1;
}