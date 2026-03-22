#include <gtest/gtest.h>
#include "simd/Xoshiro256.hpp"

constexpr std::size_t SIMD_WIDTH = xsimd::batch<uint64_t>::size;

TEST(SimdRngTest, LanesAreMathematicallyIndependent) {
    simd::Xoshiro256PlusPlus rng(42); 
    
    auto random_batch { rng.next() };
    
    // extract the batch from the CPU register back into standard RAM to inspect it
    alignas(xsimd::default_arch::alignment()) uint64_t extracted[SIMD_WIDTH];
    random_batch.store_aligned(extracted);
    
    // test that lane 0 (extracted[0]) does NOT equal lane 1 (extracted[1])
    EXPECT_NE(extracted[0], extracted[1]);
}

TEST(SimdRngTest, EngineIsStrictlyDeterministic) {
    // two separate RNG engines initialized with the exact same seed
    simd::Xoshiro256PlusPlus rng1(1337);
    simd::Xoshiro256PlusPlus rng2(1337);
    
    // draw 100 batches from both and prove they match bit-for-bit
    for (int i{}; i < 100; ++i) {
        auto batch1 { rng1.next() };
        auto batch2 { rng2.next() };
        
        alignas(xsimd::default_arch::alignment()) uint64_t ext1[SIMD_WIDTH];
        alignas(xsimd::default_arch::alignment()) uint64_t ext2[SIMD_WIDTH];
        
        batch1.store_aligned(ext1);
        batch2.store_aligned(ext2);
        
        for (std::size_t j{}; j < SIMD_WIDTH; ++j) {
            EXPECT_EQ(ext1[j], ext2[j]);
        }
    }
}

// test that the to double function I made using bit hacking of a IEE double precision floating point is in [0,1)
TEST(SimdRngTest, ToDoubleBitHackIsBounded) {
    simd::Xoshiro256PlusPlus rng(999);
    
    const int num_draws { 100000 };
    
    for (int i{}; i < num_draws; ++i) {
        auto raw_bits { rng.next() };
        auto doubles { simd::to_double(raw_bits) };
        
        alignas(xsimd::default_arch::alignment()) double ext[SIMD_WIDTH];
        doubles.store_aligned(ext);
        
        for (std::size_t j{}; j < SIMD_WIDTH; ++j) {
            // boundary check
            EXPECT_GE(ext[j], 0.0);
            EXPECT_LT(ext[j], 1.0);
        }
    }
}

// test that RNG is uniformly distributed
TEST(SimdRngTest, EngineIsUniform) {
    // we use to_double to move it in interval [0,1) where we would expect mean tends to 0.5 if uniformly distributed
    simd::Xoshiro256PlusPlus rng(999);

    const int num_draws { 100000 };
    double running_sum { 0.0 };
    
    for (int i{}; i < num_draws; ++i) {
        auto raw_bits { rng.next() };
        auto doubles { simd::to_double(raw_bits) };
        
        alignas(xsimd::default_arch::alignment()) double ext[SIMD_WIDTH];
        doubles.store_aligned(ext);
        
        for (std::size_t j{}; j < SIMD_WIDTH; ++j) {
            running_sum += ext[j];
        }
    }
    
    double mean { running_sum / (num_draws * SIMD_WIDTH) };
    
    // allow a small standard error tolerance
    EXPECT_NEAR(mean, 0.5, 0.005); 
}