#include <cmath>
#include <algorithm>
#include <random>
#include "models/MonteCarlo.hpp"

#define SEED 67

namespace models {
    double monte_carlo_european_scalar(double S, double K, double T, double r, double v, std::size_t M, bool is_call) {
        // pre-calculate constants for step to expiration
        double drift { (r - 0.5 * v * v) * T };
        double vol_path { v * std::sqrt(T) };

        // initialise RNG 
        std::mt19937_64 rng(SEED); // normally would use random seed from hardware but using set seed for benchmarking
        std::normal_distribution<double> norm_dist(0.0,1.0); // standard normal

        double payoff_sum { 0.0 };

        // M different simulated paths
        for (std::size_t i{}; i < M; ++i) {
            double Z { norm_dist(rng) };
            double S_T { S * std::exp(drift + vol_path*Z) };

            payoff_sum += is_call ? std::max(S_T - K, 0.0) : std::max(K - S_T, 0.0);
        }

        // average over all random paths 
        double expected_payoff { payoff_sum / M };
        return expected_payoff * std::exp(-r*T); // discount to present vaue using risk-free rate
    }

    double monte_carlo_asian_scalar(double S, double K, double T, double r, double v, std::size_t M, std::size_t N, bool is_call) {
        double dt { T / N };

        // pre-calculate constants for daily step
        double drift { (r - 0.5 * v * v) * dt };
        double vol_path { v * std::sqrt(dt) };

        // initialise RNG 
        std::mt19937_64 rng(SEED);
        std::normal_distribution<double> norm_dist(0.0,1.0); // standard normal

        double payoff_sum { 0.0 };

        // M different simulated paths
        for (std::size_t i{}; i < M; ++i) {
            double S_t { S };
            double path_sum { 0.0 };

            // N steps for a path (as Asian options are path-dependent)
            for (std::size_t j{}; j < N; ++j) {
                double Z { norm_dist(rng) };
                S_t *= std::exp(drift + vol_path*Z);
                path_sum += S_t;
            }

            // average over steps for this 1 path 
            double average_price { path_sum / N };

            payoff_sum += is_call ? std::max(average_price - K, 0.0) : std::max(K - average_price, 0.0);
        }

        // average over all random paths 
        double expected_payoff { payoff_sum / M };
        return expected_payoff * std::exp(-r*T); // discount to present vaue using risk-free rate
    }
}