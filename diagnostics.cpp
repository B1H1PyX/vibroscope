#include "diagnostics.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <algorithm>

// ============================================================================
// CLASSICAL FOURIER METHOD
// ============================================================================

void fur(double x[], double A[], double fi[], int n) {
    std::vector<double> a(n + 1), b(n + 1);

    for (int k = 0; k <= n; k++) {
        double s1 = 0, s2 = 0;

        for (int i = 0; i < 2 * n; i++) {
            s1 += x[i] * cos(M_PI * i * k / n);
            s2 += x[i] * sin(M_PI * i * k / n);
        }

        // For k=0 (DC component) divide by 2*n, for others divide by n
        if (k == 0) {
            a[k] = s1 / (2 * n);
            b[k] = 0;
        }
        else {
            a[k] = s1 / n;
            b[k] = s2 / n;
        }

        A[k] = sqrt(a[k] * a[k] + b[k] * b[k]);

        if (A[k] > 1e-10) {
            fi[k] = atan2(b[k], a[k]);
        }
        else {
            fi[k] = 0;
        }
    }
}

void obrfur(double x[], double A[], double fi[], int n) {
    for (int i = 0; i < 2 * n; i++) {
        double s = 0;
        double t = M_PI * i / n;  // Dimensionless time

        for (int k = 1; k < n; k++) {
            // Standard restoration formula using amplitude and phase:
            // A[k] * cos(k*t - fi[k])
            s += A[k] * cos(k * t - fi[k]);
        }

        // a0 + sum + an*cos(n*π*i)/2
        // A[0] is already a0 (without division by 2)
        x[i] = A[0] + s + A[n] * cos(M_PI * i) / 2;
    }
}

void inform(double An[], int n, double lambda_n, double* u, double* ny) {
    double s_u = 0, s_h = 0;
    int count = 0;

    for (int k = 1; k < n; k++) {
        if (An[k] > lambda_n) {
            s_u += 1.0 / (k + 0.5) * log(An[k] / lambda_n);
            s_h += log(An[k] / lambda_n);
            count++;
        }
    }

    if (An[0] > lambda_n && An[n] > lambda_n) {
        double Un = (log(An[0] / lambda_n) + log(An[n] / lambda_n)) / 2.0 + s_u;
        double Hn = (log(An[0] / lambda_n) + log(An[n] / lambda_n)) / 2.0 + s_h;

        *u = Un;
        *ny = (Un > 1e-10) ? (Hn / Un) : 0;
    }
    else {
        *u = s_u;
        *ny = (s_u > 1e-10) ? (s_h / s_u) : 0;
    }
}

// ============================================================================
// FAST FOURIER TRANSFORM (FFT)
// ============================================================================

void fft(std::vector<std::complex<double>>& x) {
    size_t n_size = x.size();
    if (n_size <= 1) return;

    // Check if n_size is a power of 2
    if ((n_size & (n_size - 1)) != 0) {
        std::cerr << "FFT size must be a power of 2!" << std::endl;
        return;
    }

    // Cooley-Tukey algorithm (recursive implementation)
    std::vector<std::complex<double>> even(n_size / 2), odd(n_size / 2);

    for (int i = 0; i < n_size / 2; i++) {
        even[i] = x[2 * i];
        odd[i] = x[2 * i + 1];
    }

    fft(even);
    fft(odd);

    for (int k = 0; k < n_size / 2; k++) {
        std::complex<double> t = std::polar(1.0, -2 * M_PI * k / n_size) * odd[k];
        x[k] = even[k] + t;
        x[k + n_size / 2] = even[k] - t;
    }
}

void ifft(std::vector<std::complex<double>>& x) {
    size_t n_size = x.size();

    // Conjugation
    for (auto& val : x) {
        val = std::conj(val);
    }

    // Forward FFT
    fft(x);

    // Conjugation and normalization
    for (auto& val : x) {
        val = std::conj(val) / static_cast<double>(n_size);
    }
}

void compute_fft_spectrum(const std::vector<double>& signal,
    std::vector<double>& amplitude,
    std::vector<double>& phase) {
    size_t n_size = signal.size();

    // Convert signal to complex numbers
    std::vector<std::complex<double>> x(n_size);
    for (int i = 0; i < n_size; i++) {
        x[i] = std::complex<double>(signal[i], 0);
    }

    // Apply FFT
    fft(x);

    // Calculate amplitude and phase
    amplitude.resize(n_size / 2 + 1);
    phase.resize(n_size / 2 + 1);

    for (int i = 0; i <= n_size / 2; i++) {
        amplitude[i] = 2.0 * std::abs(x[i]) / n_size;
        phase[i] = std::arg(x[i]);

        // Adjust amplitude for DC and Nyquist components
        if (i == 0 || i == n_size / 2) {
            amplitude[i] /= 2.0;
        }
    }
}

// ============================================================================
// SYSTEM PARAMETER CALCULATION
// ============================================================================

SystemParameters calculate_system_parameters(double m, double c, double k_stiffness) {
    SystemParameters params;

    params.m = m;
    params.c = c;
    params.k_stiffness = k_stiffness;

    // Natural frequency: ω₀ = √(k/m)
    params.omega0 = sqrt(k_stiffness / m);

    // Damping ratio: ζ = c / (2√(km))
    params.dzeta = c / (2.0 * sqrt(k_stiffness * m));

    // Time constant: T = m/c
    params.T = m / c;

    // Gain coefficient: k = 1/c (for this model)
    params.k = 1.0 / c;

    return params;
}

// ============================================================================
// SIGNAL GENERATION
// ============================================================================

void generate_signal(const SystemParameters& params,
    std::vector<double>& signal,
    std::vector<double>& time,
    int num_points) {
    signal.resize(num_points);
    time.resize(num_points);

    double dt = (2 * M_PI) / (num_points / 2);
    double r = sqrt(1 - params.dzeta * params.dzeta);

    for (int i = 0; i < num_points; i++) {
        time[i] = i * dt;

        // Generate decaying sinusoid
        // Correct formula: x(t) = (k/(rT)) * exp(-t/T) * sin(rt/T)
        signal[i] = params.k / (r * params.T) *
            exp(-time[i] / params.T) *
            sin(r * time[i] / params.T);
    }
}

// ============================================================================
// ERROR CALCULATION
// ============================================================================

double calculate_error(const std::vector<double>& original,
    const std::vector<double>& restored) {
    if (original.size() != restored.size()) {
        return -1.0;
    }

    double sum_squared_error = 0;
    double sum_squared_original = 0;

    for (size_t i = 0; i < original.size(); i++) {
        double diff = original[i] - restored[i];
        sum_squared_error += diff * diff;
        sum_squared_original += original[i] * original[i];
    }

    // Relative root mean square error
    if (sum_squared_original > 1e-10) {
        return sqrt(sum_squared_error / sum_squared_original) * 100.0;
    }

    return 0;
}

// ============================================================================
// SAVING RESULTS TO FILES
// ============================================================================

void save_signal_to_file(const std::string& filename,
    const std::vector<double>& time,
    const std::vector<double>& signal) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return;
    }

    file << std::fixed << std::setprecision(6);
    file << "Time(s),Signal\n";

    for (size_t i = 0; i < time.size(); i++) {
        file << time[i] << "," << signal[i] << "\n";
    }

    file.close();
    std::cout << "Signal saved to file: " << filename << std::endl;
}

void save_spectrum_to_file(const std::string& filename,
    const std::vector<double>& frequencies,
    const std::vector<double>& amplitude,
    const std::vector<double>& phase) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return;
    }

    file << std::fixed << std::setprecision(6);
    file << "Frequency(Hz),Amplitude,Phase(rad)\n";

    size_t n = std::min({ frequencies.size(), amplitude.size(), phase.size() });

    for (size_t i = 0; i < n; i++) {
        file << frequencies[i] << "," << amplitude[i] << "," << phase[i] << "\n";
    }

    file.close();
    std::cout << "Spectrum saved to file: " << filename << std::endl;
}

void save_comparison_to_file(const std::string& filename,
    const AnalysisResults& results) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return;
    }

    file << std::fixed << std::setprecision(6);
    file << "Frequency(Hz),Amplitude_Classic,Phase_Classic(rad),Amplitude_FFT,Phase_FFT(rad)\n";

    size_t n = std::min({ results.frequencies.size(),
                         results.amplitude_classic.size(),
                         results.amplitude_fft.size() });

    for (size_t i = 0; i < n; i++) {
        file << results.frequencies[i] << ","
            << results.amplitude_classic[i] << ","
            << results.phase_classic[i] << ","
            << results.amplitude_fft[i] << ","
            << results.phase_fft[i] << "\n";
    }

    file.close();
    std::cout << "Comparison saved to file: " << filename << std::endl;
}

void save_full_report(const std::string& filename,
    const SystemParameters& params,
    const AnalysisResults& results) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return;
    }

    file << std::fixed << std::setprecision(6);

    file << "========================================\n";
    file << "DYNAMIC OBJECT DIAGNOSTICS REPORT\n";
    file << "========================================\n\n";

    file << "SYSTEM PARAMETERS:\n";
    file << "  Mass (m): " << params.m << " kg\n";
    file << "  Damping coefficient (c): " << params.c << " N·s/m\n";
    file << "  Stiffness (k): " << params.k_stiffness << " N/m\n";
    file << "  Natural frequency (ω₀): " << params.omega0 << " rad/s\n";
    file << "  Damping ratio (ζ): " << params.dzeta << "\n";
    file << "  Time constant (T): " << params.T << " s\n";
    file << "  Gain coefficient (k): " << params.k << "\n\n";

    file << "INTEGRAL CHARACTERISTICS:\n";
    file << "  Threshold λ: " << results.lambda << "\n\n";

    file << "  CLASSICAL FOURIER METHOD:\n";
    file << "    U (integral estimate): " << results.U_classic << " bits\n";
    file << "    ν (entropy ratio): " << results.nju_classic << "\n\n";

    file << "  FAST FOURIER TRANSFORM (FFT):\n";
    file << "    U (integral estimate): " << results.U_fft << " bits\n";
    file << "    ν (entropy ratio): " << results.nju_fft << "\n\n";

    double error = calculate_error(results.signal, results.restored_signal);
    file << "SIGNAL RESTORATION ERROR: " << error << "%\n\n";

    file << "========================================\n";

    file.close();
    std::cout << "Full report saved to file: " << filename << std::endl;
}

// ============================================================================
// GRAPH GENERATION (via Python)
// ============================================================================

void generate_plots(const AnalysisResults& /* results */,
    const SystemParameters& /* params */,
    const std::string& output_dir) {
    // Create Python script for visualization
    std::string script_filename = output_dir + "/plot_results.py";
    std::ofstream script(script_filename);

    if (!script.is_open()) {
        std::cerr << "Failed to create Python script" << std::endl;
        return;
    }

    script << "import matplotlib.pyplot as plt\n";
    script << "import numpy as np\n";
    script << "import pandas as pd\n\n";

    script << "# Read data\n";
    script << "signal_data = pd.read_csv('" << output_dir << "/signal.csv')\n";
    script << "spectrum_classic = pd.read_csv('" << output_dir << "/spectrum_classic.csv')\n";
    script << "spectrum_fft = pd.read_csv('" << output_dir << "/spectrum_fft.csv')\n";
    script << "comparison = pd.read_csv('" << output_dir << "/comparison.csv')\n\n";

    script << "# Create figure with 4 subplots\n";
    script << "fig, axes = plt.subplots(2, 2, figsize=(14, 10))\n";
    script << "fig.suptitle('Dynamic Object Analysis', fontsize=16)\n\n";

    script << "# Plot 1: Time domain signal\n";
    script << "axes[0, 0].plot(signal_data['Time(s)'], signal_data['Signal'], 'b-', linewidth=1.5)\n";
    script << "axes[0, 0].set_xlabel('Time (s)')\n";
    script << "axes[0, 0].set_ylabel('Amplitude')\n";
    script << "axes[0, 0].set_title('Time Domain Signal')\n";
    script << "axes[0, 0].grid(True, alpha=0.3)\n\n";

    script << "# Plot 2: Amplitude spectra comparison\n";
    script << "axes[0, 1].plot(comparison['Frequency(Hz)'], comparison['Amplitude_Classic'], 'b-', label='Classical method', linewidth=1.5)\n";
    script << "axes[0, 1].plot(comparison['Frequency(Hz)'], comparison['Amplitude_FFT'], 'r--', label='FFT', linewidth=1.5)\n";
    script << "axes[0, 1].set_xlabel('Frequency (Hz)')\n";
    script << "axes[0, 1].set_ylabel('Amplitude')\n";
    script << "axes[0, 1].set_title('Amplitude Spectra Comparison')\n";
    script << "axes[0, 1].legend()\n";
    script << "axes[0, 1].grid(True, alpha=0.3)\n\n";

    script << "# Plot 3: Phase spectra comparison\n";
    script << "axes[1, 0].plot(comparison['Frequency(Hz)'], comparison['Phase_Classic(rad)'], 'b-', label='Classical method', linewidth=1.5)\n";
    script << "axes[1, 0].plot(comparison['Frequency(Hz)'], comparison['Phase_FFT(rad)'], 'r--', label='FFT', linewidth=1.5)\n";
    script << "axes[1, 0].set_xlabel('Frequency (Hz)')\n";
    script << "axes[1, 0].set_ylabel('Phase (rad)')\n";
    script << "axes[1, 0].set_title('Phase Spectra Comparison')\n";
    script << "axes[1, 0].legend()\n";
    script << "axes[1, 0].grid(True, alpha=0.3)\n\n";

    script << "# Plot 4: Difference between methods\n";
    script << "amp_diff = np.abs(comparison['Amplitude_Classic'] - comparison['Amplitude_FFT'])\n";
    script << "axes[1, 1].plot(comparison['Frequency(Hz)'], amp_diff, 'g-', linewidth=1.5)\n";
    script << "axes[1, 1].set_xlabel('Frequency (Hz)')\n";
    script << "axes[1, 1].set_ylabel('Amplitude Difference')\n";
    script << "axes[1, 1].set_title('Absolute Difference Between Methods')\n";
    script << "axes[1, 1].grid(True, alpha=0.3)\n\n";

    script << "plt.tight_layout()\n";
    script << "plt.savefig('" << output_dir << "/analysis_plots.png', dpi=300, bbox_inches='tight')\n";
    script << "print('Plots saved to file: " << output_dir << "/analysis_plots.png')\n";
    script << "plt.show()\n";

    script.close();

    std::cout << "Python visualization script created: " << script_filename << std::endl;
    std::cout << "To generate plots, run: python3 " << script_filename << std::endl;
}