#include <iostream>
#include <xsimd/xsimd.hpp>
#include "models/BlackScholes.hpp"
#include "models/BinomialTree.hpp"
#include "models/MonteCarlo.hpp"
#include "simd/Xoshiro256.hpp"
#include "simd/BoxMuller.hpp"

// testing what architecture the code is running on and therefore what SIMD registers are used
void test_xsimd() {
    std::cout << "--- System Check ---" << std::endl;
    
    // Check the hardware register size for double-precision floats
    constexpr std::size_t simd_size = xsimd::batch<double>::size;
    
    std::cout << "Hardware Architecture: ";
    if (simd_size == 2) {
        std::cout << "ARM NEON (Apple Silicon detected)\n";
    } else if (simd_size == 4) {
        std::cout << "AVX2 (Intel/AMD detected)\n";
    } else if (simd_size == 8) {
        std::cout << "AVX-512 (Intel/AMD detected)\n";
    } else {
        std::cout << "Unknown/Scalar\n";
    }
    
    std::cout << "Paths processed per CPU cycle: " << simd_size << std::endl;
}

void test_xoshiro_rng() {
    constexpr uint64_t seed {42};
    constexpr std::size_t SIMD_WIDTH = xsimd::batch<double>::size;
    simd::Xoshiro256PlusPlus rng(seed);

    for (int i{}; i<5; ++i) {
        auto random_batch = simd::to_double(rng.next());

        // Extract the batch from the CPU register back into standard RAM to inspect it
        alignas(xsimd::default_arch::alignment()) double extracted[SIMD_WIDTH];
        random_batch.store_aligned(extracted);
        
        std::cout << "random double precision number 1: " << extracted[0] << "\nrandom double precision number 2: " << extracted[1] << std::endl;
    }
}

void test_box_muller() {
    constexpr uint64_t seed {42};
    constexpr std::size_t SIMD_WIDTH = xsimd::batch<double>::size;
    simd::Xoshiro256PlusPlus rng(seed);
    simd::BoxMuller norm_dist(rng);

    for (int i{}; i<5; ++i) {
        auto normals = norm_dist.next();

        // Extract the batch from the CPU register back into standard RAM to inspect it
        alignas(xsimd::default_arch::alignment()) double extracted_0[SIMD_WIDTH];
        alignas(xsimd::default_arch::alignment()) double extracted_1[SIMD_WIDTH];
        normals.z0.store_aligned(extracted_0);
        normals.z1.store_aligned(extracted_1);
        
        std::cout << "normal randoms: \n" 
                  << extracted_0[0] << "\n" << extracted_0[1] << "\n" 
                  << extracted_1[0] << "\n" << extracted_1[1] << std::endl;
    }
}

int main() {
    std::cout << "Hello World" << std::endl;
    // test_xsimd();
    // test_xoshiro_rng();
    // test_box_muller();

    // Standard Test Case Parameters
    double S { 100.0 }; // Spot Price
    double K { 100.0 }; // Strike Price
    double T { 1.0 };   // Time to Maturity (Years)
    double r { 0.05 };  // Risk-Free Interest Rate (5%)
    double v { 0.20 };  // Volatility (20%)
    std::size_t N { 100 }; // Number of time steps for binomial tree model
    std::size_t num_paths { 250000 }; // Number of paths for Monte Carlo pricing
    std::size_t num_asian_steps { 251 }; // Number of time steps for Monte Carlo Asian option pricing

    // Calculate Prices
    double europe_bs_call_price = models::black_scholes_call(S, K, T, r, v);
    double europe_bs_put_price  = models::black_scholes_put(S, K, T, r, v);
    double american_call_price = models::binomial_tree(S, K, T, r, v, N, models::OptionStyle::AMERICAN, true);
    double american_put_price  = models::binomial_tree(S, K, T, r, v, N, models::OptionStyle::AMERICAN, false);
    double asian_call_price = models::monte_carlo_asian_scalar(S, K, T, r, v, num_paths, num_asian_steps, true);
    double asian_put_price  = models::monte_carlo_asian_scalar(S, K, T, r, v, num_paths, num_asian_steps, false);

    // simd results
    double european_simd_mc_call_price = models::monte_carlo_european_simd(S, K, T, r, v, num_paths, true);
    double european_simd_mc_put_price = models::monte_carlo_european_simd(S, K, T, r, v, num_paths, false);
    double asian_simd_call_price = models::monte_carlo_asian_simd(S, K, T, r, v, num_paths, num_asian_steps, true);
    double asian_simd_put_price  = models::monte_carlo_asian_simd(S, K, T, r, v, num_paths, num_asian_steps, false);

    // Print Results
    std::cout << "Inputs: S=" << S << ", K=" << K << ", T=" << T 
              << ", r=" << r << ", v=" << v << ", N=" << N 
              << ", num_monte_carlo_paths=" << num_paths
              << ", num_steps_per_path=" << num_asian_steps << std::endl;
    std::cout << "European Call Price: $" << europe_bs_call_price << std::endl;
    std::cout << "European Put Price:  $" << europe_bs_put_price << std::endl;
    std::cout << "American Call Price: $" << american_call_price << std::endl;
    std::cout << "American Put Price:  $" << american_put_price << std::endl;
    std::cout << "Asian Call Price: $" << asian_call_price << std::endl;
    std::cout << "Asian Put Price:  $" << asian_put_price << std::endl;
    std::cout << "European Call Price:  $" << european_simd_mc_call_price << std::endl;
    std::cout << "European Put Price:  $" << european_simd_mc_put_price << std::endl;
    std::cout << "Asian SIMD Call Price: $" << asian_simd_call_price << std::endl;
    std::cout << "Asian SIMD Put Price:  $" << asian_simd_put_price << std::endl;

    return 0;
}