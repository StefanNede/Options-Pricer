#include <gtest/gtest.h>
#include "simd/Xoshiro256.hpp"
#include "simd/BoxMuller.hpp"
#include <cmath>

// test that the sample mean and standard deviation converge to expected value (Weak Law of Large Numbers)
TEST(SimdBoxMullerTest, DistributionMatchesStandardNormal) {
    simd::Xoshiro256PlusPlus rng(42);
    simd::BoxMuller bm(rng);
    
    constexpr std::size_t SIMD_WIDTH = xsimd::batch<double>::size;
    const int iterations { 100000 };
    const double total_samples { iterations * SIMD_WIDTH * 2 }; // *2 because we get z0 and z1
    
    double sum { 0.0 };
    double sum_sq { 0.0 };
    
    for (int i{}; i < iterations; ++i) {
        auto normals = bm.next();
        
        alignas(xsimd::default_arch::alignment()) double ext_z0[SIMD_WIDTH];
        alignas(xsimd::default_arch::alignment()) double ext_z1[SIMD_WIDTH];
        
        normals.z0.store_aligned(ext_z0);
        normals.z1.store_aligned(ext_z1);
        
        for (std::size_t j{}; j < SIMD_WIDTH; ++j) {
            sum += ext_z0[j];
            sum += ext_z1[j];
            
            sum_sq += (ext_z0[j] * ext_z0[j]);
            sum_sq += (ext_z1[j] * ext_z1[j]);
        }
    }
    
    double mean { sum / total_samples };
    double variance { (sum_sq / total_samples) - (mean * mean) };
    
    // mean should be very close to 0
    EXPECT_NEAR(mean, 0.0, 0.01);
    
    // variance should be very close to 1
    EXPECT_NEAR(variance, 1.0, 0.01);
}