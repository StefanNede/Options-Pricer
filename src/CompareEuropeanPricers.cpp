// compare all 3 methods for pricing European
#include "models/MonteCarlo.hpp"
#include "models/BlackScholes.hpp"
#include "models/BinomialTree.hpp"
#include <iostream>
#include <iomanip>
#include <vector>
#include <cmath>
#include <chrono>

struct TimingResult {
    double pricing_result;
    std::chrono::duration<double, std::milli> latency;
};

template <typename F>
TimingResult get_latency(F func) {
    TimingResult latency_result_pair;
    // start stopwatch
    auto start = std::chrono::high_resolution_clock::now();

    // call pricing algorithm
    latency_result_pair.pricing_result = func();

    // stop stopwatch
    auto end = std::chrono::high_resolution_clock::now();
    latency_result_pair.latency = end - start;

    return latency_result_pair;
}

int main() {
    // standard financial test parameters
    double S { 100.0 };  // Spot Price
    double K { 100.0 };  // Strike Price (At-the-money)
    double T { 1.0 };    // 1 Year to Expiry
    double r { 0.05 };   // 5% Risk-free rate
    double v { 0.20 };   // 20% Volatility
    bool is_call { true };

    std::size_t num_steps { 20000 }; // Number of time steps for binomial tree model
    std::size_t num_paths { 1000000 }; // Number of paths for Monte Carlo pricing

    // create lambdas for each function call so we can then pass into template timing function
    auto bs_price_function = [S,K,T,r,v]() -> double { return models::black_scholes_call(S, K, T, r, v); };
    auto simd_mc_price_function = [S,K,T,r,v,num_paths]() -> double { return models::monte_carlo_european_simd(S, K, T, r, v, num_paths, true); };
    auto bt_price_function = [S,K,T,r,v,num_steps]() -> double{ return models::binomial_tree(S, K, T, r, v, num_steps, models::OptionStyle::EUROPEAN, true); };

    TimingResult bs_latency_result = get_latency(bs_price_function);
    TimingResult simd_mc_latency_result = get_latency(simd_mc_price_function);
    TimingResult bt_latency_result = get_latency(bt_price_function);
    
    // output markdown table
    std::cout << "\n### Model Comparison: European Call (S=100, K=100, T=1, r=0.05, v=0.2)\n";
    std::cout << "| Model | Parameter | Price | Latency (ms) | vs. BSM Error |\n";
    std::cout << "| :--- | :--- | :--- | :--- | :--- |\n";


    std::cout << "| Black-Scholes | Analytical | " << bs_latency_result.pricing_result << " | " << bs_latency_result.latency.count() << " | 0.0000 |\n";
    std::cout << "| SIMD Monte Carlo | 1M Paths | " << simd_mc_latency_result.pricing_result << " | " << simd_mc_latency_result.latency.count() << " | " << std::abs(simd_mc_latency_result.pricing_result - bs_latency_result.pricing_result) << " |\n";
    std::cout << "| Binomial Tree | 20000 Steps | " << bt_latency_result.pricing_result << " | " << bt_latency_result.latency.count() << " | " << std::abs(bt_latency_result.pricing_result - bs_latency_result.pricing_result) << " |\n";

    return 0;
}