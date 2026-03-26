#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <windows.h>
#include "diagnostics.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <cmath>
#include <string>
#include <sys/stat.h>
#include <direct.h>
#include <cerrno>
// Function to create directory
bool create_directory(const std::string& path) {
#ifdef _WIN32
    return _mkdir(path.c_str()) == 0 || errno == EEXIST;
#else
    return mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
#endif
}

void print_header() {
    std::cout << "========================================\n";
    std::cout << "   DIAGNOSTICS OF DYNAMIC OBJECT\n";
    std::cout << "========================================\n\n";
}

void print_system_parameters(const SystemParameters& params) {
    std::cout << std::fixed << std::setprecision(6);
    std::cout << "SYSTEM PARAMETERS:\n";
    std::cout << "  Mass (m): " << params.m << " kg\n";
    std::cout << "  Damping coefficient (c): " << params.c << " N·s/m\n";
    std::cout << "  Stiffness (k): " << params.k_stiffness << " N/m\n";
    std::cout << "  Natural frequency (ω₀): " << params.omega0 << " rad/s\n";
    std::cout << "  Damping ratio (ζ): " << params.dzeta << "\n";
    std::cout << "  Time constant (T): " << params.T << " s\n";
    std::cout << "  Gain coefficient (k): " << params.k << "\n\n";

    if (params.dzeta >= 1.0) {
        std::cout << "⚠ WARNING: Damping ratio ζ >= 1!\n";
        std::cout << "  The system does not have an oscillatory mode.\n";
        std::cout << "  It is recommended to increase mass or decrease damping coefficient.\n\n";
    }
}

void print_analysis_results(const AnalysisResults& results) {
    std::cout << std::fixed << std::setprecision(6);
    std::cout << "ANALYSIS RESULTS:\n";
    std::cout << "  Threshold λ: " << results.lambda << "\n\n";

    std::cout << "  CLASSICAL FOURIER METHOD:\n";
    std::cout << "    U (integral estimate): " << results.U_classic << " bits\n";
    std::cout << "    ν (entropy ratio): " << results.nju_classic << "\n\n";

    std::cout << "  FAST FOURIER TRANSFORM (FFT):\n";
    std::cout << "    U (integral estimate): " << results.U_fft << " bits\n";
    std::cout << "    ν (entropy ratio): " << results.nju_fft << "\n\n";

    double error = calculate_error(results.signal, results.restored_signal);
    std::cout << "  RESTORATION ERROR: " << error << "%\n\n";

    // Comparison of methods
    double diff_U = std::abs(results.U_classic - results.U_fft);
    double diff_nju = std::abs(results.nju_classic - results.nju_fft);

    std::cout << "  DIFFERENCE BETWEEN METHODS:\n";
    std::cout << "    ΔU: " << diff_U << " bits ("
        << (results.U_classic > 0 ? diff_U / results.U_classic * 100 : 0) << "%)\n";
    std::cout << "    Δν: " << diff_nju << " ("
        << (results.nju_classic > 0 ? diff_nju / results.nju_classic * 100 : 0) << "%)\n\n";
}

int main() {
    print_header();

    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    // Input system parameters
    double m, c, k_stiffness;

    std::cout << "ENTER DYNAMIC SYSTEM PARAMETERS:\n";
    std::cout << "Enter mass (m) [kg]: ";
    std::cin >> m;

    std::cout << "Enter damping coefficient (c) [N·s/m]: ";
    std::cin >> c;

    std::cout << "Enter stiffness (k) [N/m]: ";
    std::cin >> k_stiffness;

    std::cout << "\n";

    // Validate input data
    if (m <= 0 || c <= 0 || k_stiffness <= 0) {
        std::cerr << "ERROR: All parameters must be positive!\n";
        return 1;
    }

    // Calculate system parameters
    SystemParameters params = calculate_system_parameters(m, c, k_stiffness);
    print_system_parameters(params);

    // Check oscillatory mode condition
    if (params.dzeta >= 1.0) {
        char choice;
        std::cout << "Continue execution? (y/n): ";
        std::cin >> choice;
        if (choice != 'y' && choice != 'Y') {
            return 0;
        }
        std::cout << "\n";
    }

    // Signal generation
    int num_points = 2 * N;  // N is defined in the header file
    AnalysisResults results;

    std::cout << "Generating signal (" << num_points << " points)...\n";
    generate_signal(params, results.signal, results.time, num_points);
    std::cout << "✓ Signal generated\n\n";

    // Parameters for spectral analysis
    double lambda = 0.0062;  // Threshold
    results.lambda = lambda;

    // ========================================================================
    // CLASSICAL FOURIER METHOD
    // ========================================================================
    std::cout << "Performing classical Fourier transform...\n";

    std::vector<double> amplitude_classic(N + 1);
    std::vector<double> phase_classic(N + 1);

    fur(results.signal.data(), amplitude_classic.data(), phase_classic.data(), N);

    results.amplitude_classic = amplitude_classic;
    results.phase_classic = phase_classic;

    // Signal restoration
    results.restored_signal.resize(num_points);
    obrfur(results.restored_signal.data(), amplitude_classic.data(),
        phase_classic.data(), N);

    // Calculate integral characteristics
    inform(amplitude_classic.data(), N, lambda, &results.U_classic, &results.nju_classic);

    std::cout << "✓ Classical method completed\n\n";

    // ========================================================================
    // FAST FOURIER TRANSFORM (FFT)
    // ========================================================================
    std::cout << "Performing Fast Fourier Transform (FFT)...\n";

    compute_fft_spectrum(results.signal, results.amplitude_fft, results.phase_fft);

    // Calculate integral characteristics for FFT
    inform(results.amplitude_fft.data(), results.amplitude_fft.size() - 1,
        lambda, &results.U_fft, &results.nju_fft);

    std::cout << "✓ FFT completed\n\n";

    // ========================================================================
    // FREQUENCY ARRAY GENERATION
    // ========================================================================
    double dt = results.time[1] - results.time[0];
    double fs = 1.0 / dt;  // Sampling frequency

    results.frequencies.resize(results.amplitude_fft.size());
    for (size_t i = 0; i < results.frequencies.size(); i++) {
        results.frequencies[i] = i * fs / num_points;
    }

    // ========================================================================
    // DISPLAY RESULTS
    // ========================================================================
    print_analysis_results(results);

    // ========================================================================
    // SAVE RESULTS TO FILES
    // ========================================================================
    std::string output_dir = "results";
    std::cout << "Saving results to directory '" << output_dir << "'...\n";

    if (!create_directory(output_dir)) {
        std::cerr << "⚠ Failed to create directory. Files will be saved in the current directory.\n";
        output_dir = ".";
    }

    // Save signal
    save_signal_to_file(output_dir + "/signal.csv", results.time, results.signal);

    // Save spectra
    save_spectrum_to_file(output_dir + "/spectrum_classic.csv",
        results.frequencies,
        results.amplitude_classic,
        results.phase_classic);

    save_spectrum_to_file(output_dir + "/spectrum_fft.csv",
        results.frequencies,
        results.amplitude_fft,
        results.phase_fft);

    // Save comparison
    save_comparison_to_file(output_dir + "/comparison.csv", results);

    // Save full report
    save_full_report(output_dir + "/report.txt", params, results);

    // Generate Python script for visualization
    generate_plots(results, params, output_dir);

    std::cout << "\n";
    std::cout << "========================================\n";
    std::cout << "   PROGRAM FINISHED\n";
    std::cout << "========================================\n";
    std::cout << "\nResults saved in directory: " << output_dir << "/\n";
    std::cout << "For visualization run:\n";
    std::cout << "  python3 " << output_dir << "/plot_results.py\n\n";

    return 0;
}