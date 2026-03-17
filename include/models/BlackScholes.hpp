#pragma once
#include <cmath>
#include <numbers>
#include "math/Stats.hpp"

namespace models {
    // Calculate the d_plus and d_minus parameters for the Black-Scholes formula
    inline void calculate_dp_dm(double S, double K, double T, double r, double v, double& d_plus, double& d_minus) {
        d_plus = (std::log(S / K) + (r + 0.5 * v * v) * T) / (v * std::sqrt(T));
        d_minus = d_plus - v * std::sqrt(T);
    }

    // European call option
    inline double black_scholes_call(double S, double K, double T, double r, double v) {
        double d_plus, d_minus;
        calculate_dp_dm(S, K, T, r, v, d_plus, d_minus);

        return math::norm_cdf(d_plus) * S - math::norm_cdf(d_minus) * K * std::exp(-r * T);
    }

    // European put option
    inline double black_scholes_put(double S, double K, double T, double r, double v) {
        double d_plus, d_minus;
        calculate_dp_dm(S, K, T, r, v, d_plus, d_minus);

        return math::norm_cdf(-d_minus) * K * std::exp(-r * T) - math::norm_cdf(-d_plus) * S;
    }
}