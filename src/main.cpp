#include <iostream>
#include <xsimd/xsimd.hpp>
#include "models/BlackScholes.hpp"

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
    } else {
        std::cout << "Unknown/Scalar\n";
    }
    
    std::cout << "Paths processed per CPU cycle: " << simd_size << std::endl;
}

int main() {
    std::cout << "Hello World" << std::endl;
    // test_xsimd();

    // Standard Test Case Parameters
    double S = 100.0; // Spot Price
    double K = 100.0; // Strike Price
    double T = 1.0;   // Time to Maturity (Years)
    double r = 0.05;  // Risk-Free Interest Rate (5%)
    double v = 0.20;  // Volatility (20%)

    // Calculate Prices
    double call_price = models::black_scholes_call(S, K, T, r, v);
    double put_price  = models::black_scholes_put(S, K, T, r, v);

    // Print Results
    std::cout << "Inputs: S=" << S << ", K=" << K << ", T=" << T 
              << ", r=" << r << ", v=" << v << std::endl;
    std::cout << "European Call Price: $" << call_price << std::endl;
    std::cout << "European Put Price:  $" << put_price << std::endl;

    return 0;
}