#ifndef DIAGNOSTICS_H
#define DIAGNOSTICS_H

#include <vector>
#include <complex>
#include <string>

#define M_PI 3.14159265358979323846
#define N 128

// Structure for storing the parameters of a dynamic system
struct SystemParameters {
    double m;      // weight (kg)
    double c;      // damping coefficient (N·s/m)
    double k_stiffness;  // stiffness (N/m)
    double T;      // time constant (s)
    double dzeta;  // attenuation coefficient
    double k;      // gain factor
    double omega0; // natural frequency (rad/s)
};

// Structure for storing analysis results
struct AnalysisResults {
    std::vector<double> signal;           // Input signal\n
    std::vector<double> time;             // Time samples
    std::vector<double> amplitude_classic; // Amplitude spectrum (classical method)
    std::vector<double> phase_classic;     // Phase spectrum (classical method)
    std::vector<double> amplitude_fft;     // Amplitude spectrum (FFT)
    std::vector<double> phase_fft;         // Phase spectrum (FFT)
    std::vector<double> frequencies;       // Frequencies
    std::vector<double> restored_signal;   // Reconstructed signal
    double U_classic = 0.0;                      // Integral estimate (classical)
    double nju_classic = 0.0;                    // Entropy ratio (classical)
    double U_fft = 0.0;                          // Integral estimate (FFT)
    double nju_fft = 0.0;                        // Entropy ratio (FFT)
    double lambda = 0.0;                         // Threshold
};

// Main functions (classical Fourier method)
void fur(double x[], double A[], double fi[], int n);
void obrfur(double x[], double A[], double fi[], int n);
void inform(double An[], int n, double lambda_n, double* u, double* ny);

// FFT of a function
void fft(std::vector<std::complex<double>>& x);
void ifft(std::vector<std::complex<double>>& x);
void compute_fft_spectrum(const std::vector<double>& signal,
    std::vector<double>& amplitude,
    std::vector<double>& phase);

// Additional features
SystemParameters calculate_system_parameters(double m, double c, double k_stiffness);
void generate_signal(const SystemParameters& params,
    std::vector<double>& signal,
    std::vector<double>& time,
    int num_points);
double calculate_error(const std::vector<double>& original,
    const std::vector<double>& restored);

// Save function
void save_signal_to_file(const std::string& filename,
    const std::vector<double>& time,
    const std::vector<double>& signal);
void save_spectrum_to_file(const std::string& filename,
    const std::vector<double>& frequencies,
    const std::vector<double>& amplitude,
    const std::vector<double>& phase);
void save_comparison_to_file(const std::string& filename,
    const AnalysisResults& results);
void save_full_report(const std::string& filename,
    const SystemParameters& params,
    const AnalysisResults& results);

// Functions for generating graphs (Python matplotlib)
void generate_plots(const AnalysisResults& results,
    const SystemParameters& params,
    const std::string& output_dir);

#endif // DIAGNOSTICS_H
