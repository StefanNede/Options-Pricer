#pragma once
#include <cstddef>

namespace models {
    // Scalar versions
    double monte_carlo_european_scalar(double S, double K, double T, double r, double v, std::size_t M, bool is_call);
    double monte_carlo_asian_scalar(double S, double K, double T, double r, double v, std::size_t M, std::size_t N, bool is_call);

    // SIMD versions
    double monte_carlo_european_simd(double S, double K, double T, double r, double v, std::size_t M, bool is_call);
    double monte_carlo_asian_simd(double S, double K, double T, double r, double v, std::size_t M, std::size_t N, bool is_call);
}