#include "models/MonteCarlo.hpp"
#include "models/BlackScholes.hpp"
#include <iostream>
#include <iomanip>
#include <vector>
#include <cmath>
#include <chrono>

int main() {
    // standard financial test parameters
    double S { 100.0 };  // Spot Price
    double K { 100.0 };  // Strike Price (At-the-money)
    double T { 1.0 };    // 1 Year to Expiry
    double r { 0.05 };   // 5% Risk-free rate
    double v { 0.20 };   // 20% Volatility
    bool is_call { true };

    // use Black-Scholes for absolute truth
    double bs_price { models::black_scholes_call(S, K, T, r, v) };

    // path milestones we test
    std::vector<std::size_t> path_steps = {10000, 100000, 1000000, 10000000};

    // markdown table header (so can include in README)
    std::cout << "| Paths (N) | SIMD Latency | MC Call Price | BS Exact Price | Absolute Error |\n";
    std::cout << "| :-------- | :----------- | :------------ | :------------- | :------------- |\n";

    // format numbers to 4 decimal places for clean output
    std::cout << std::fixed << std::setprecision(4);

    for (std::size_t N : path_steps) {
        // start stopwatch
        auto start = std::chrono::high_resolution_clock::now();
        
        // run SIMD hardware engine
        double mc_price = models::monte_carlo_european_simd(S, K, T, r, v, N, is_call);
        
        // stop stopwatch
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> latency = end - start;

        double absolute_error = std::abs(mc_price - bs_price);

        // print formatted markdown row
        std::cout << "| " << std::setw(9) << N 
                  << " | " << std::setw(7) << latency.count() << " ms "
                  << " | " << std::setw(13) << mc_price 
                  << " | " << std::setw(14) << bs_price 
                  << " | **" << absolute_error << "** |\n";
    }

    return 0;
}