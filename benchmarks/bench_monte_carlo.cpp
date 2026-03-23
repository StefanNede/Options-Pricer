#include <benchmark/benchmark.h>
#include "models/MonteCarlo.hpp"

// --- European Option Benchmark ---
static void BM_MonteCarloEuropeanScalar(benchmark::State& state) {
    double S = 100.0;
    double K = 100.0;
    double T = 1.0;
    double r = 0.05;
    double v = 0.20;
    bool is_call = true;
    
    std::size_t num_paths = state.range(0); // extract number of paths parameter passed into function

    for (auto _ : state) { // run it as many times as it can for ~0.5s
        double price = models::monte_carlo_european_scalar(S, K, T, r, v, num_paths, is_call);
        benchmark::DoNotOptimize(price); // so compiler doesn't optimise price away as is unused (this is better than marking it volatile)
    }
}

static void BM_MonteCarloEuropeanSimd(benchmark::State& state) {
    double S = 100.0;
    double K = 100.0;
    double T = 1.0;
    double r = 0.05;
    double v = 0.20;
    bool is_call = true;
    
    std::size_t num_paths = state.range(0); // extract number of paths parameter passed into function

    for (auto _ : state) { // run it as many times as it can for ~0.5s
        double price = models::monte_carlo_european_simd(S, K, T, r, v, num_paths, is_call);
        benchmark::DoNotOptimize(price); 
    }
}

// Benchmark the European pricer with 100k, 1 million, and 100 million paths
BENCHMARK(BM_MonteCarloEuropeanScalar)->Arg(100000)->Arg(1000000)->Arg(100000000)->Unit(benchmark::kMillisecond);
BENCHMARK(BM_MonteCarloEuropeanSimd)->Arg(100000)->Arg(1000000)->Arg(100000000)->Unit(benchmark::kMillisecond);


// --- Asian Option Benchmark ---
static void BM_MonteCarloAsianScalar(benchmark::State& state) {
    double S = 100.0;
    double K = 100.0;
    double T = 1.0;
    double r = 0.05;
    double v = 0.20;
    bool is_call = true;
    std::size_t num_steps = 251; // 251 trading days per year
    
    std::size_t num_paths = state.range(0);

    for (auto _ : state) {
        double price = models::monte_carlo_asian_scalar(S, K, T, r, v, num_paths, num_steps, is_call);
        benchmark::DoNotOptimize(price); 
    }
}

static void BM_MonteCarloAsianSimd(benchmark::State& state) {
    double S = 100.0;
    double K = 100.0;
    double T = 1.0;
    double r = 0.05;
    double v = 0.20;
    bool is_call = true;
    std::size_t num_steps = 251; // 251 trading days per year
    
    std::size_t num_paths = state.range(0);

    for (auto _ : state) {
        double price = models::monte_carlo_asian_simd(S, K, T, r, v, num_paths, num_steps, is_call);
        benchmark::DoNotOptimize(price); 
    }
}

// we lowered the path counts here
// 100,000 paths * 252 steps = 25,200,000 random numbers generated
BENCHMARK(BM_MonteCarloAsianScalar)->Arg(10000)->Arg(100000)->Arg(1000000)->Unit(benchmark::kMillisecond);
BENCHMARK(BM_MonteCarloAsianSimd)->Arg(10000)->Arg(100000)->Arg(1000000)->Unit(benchmark::kMillisecond);


// Generates the main() function for the benchmark executable
BENCHMARK_MAIN();