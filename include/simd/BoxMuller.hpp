#pragma once
#include <xsimd/xsimd.hpp>
#include "simd/Xoshiro256.hpp"
#include <cmath>
#include <iostream>

namespace simd {

    // struct to store results of vectorised Box-Muller each pair in a vector returning 2 
    // normal independent random variables 
    struct NormalBatches {
        xsimd::batch<double> z0;
        xsimd::batch<double> z1;
    };

    // putting this in a class in case want to switch to a different normal to gaussian transform and want to template method used in main financial code
    class BoxMuller {
    private:
        Xoshiro256PlusPlus& rng;

        const xsimd::batch<double> TWO_PI = xsimd::batch<double>(2 * M_PI);

    public:
        BoxMuller(Xoshiro256PlusPlus& rng_engine) : rng { rng_engine } {}

        inline NormalBatches next() {
            // we use 2 uniform batches so that we can then vectorise this asw - o/w would have to extract values from the batch to use Box-Muller
            auto uniform_random_batch_1 { simd::to_double(rng.next()) };
            auto uniform_random_batch_2 { simd::to_double(rng.next()) };

            // flip range from [0,1) to (0,1] so that log has no issues with being undefined for any point (log(0) = NaN)
            uniform_random_batch_1 = xsimd::batch<double>(1.0) - uniform_random_batch_1;

            // unfortunately ARM NEON bug with xsimd::log where it returns 0.0 so we have to extract values and log them
            constexpr std::size_t SIMD_WIDTH = xsimd::batch<double>::size; // number of doubles stored per vector register
            alignas(xsimd::default_arch::alignment()) double u1_arr[SIMD_WIDTH]; // align corresponding to size of vector register (architecture dependent)
            uniform_random_batch_1.store_aligned(u1_arr);
            
            for (std::size_t i{}; i < SIMD_WIDTH; ++i) {
                u1_arr[i] = std::log(u1_arr[i]);
            }
            
            // load the results back into the SIMD register
            auto log_uniform_random_batch_1 = xsimd::batch<double>::load_aligned(u1_arr);

            // let r := sqrt(-2ln(U_1))
            auto r { xsimd::sqrt(xsimd::batch<double>(-2.0) * log_uniform_random_batch_1) };

            // let theta := 2pi * U_2
            auto theta = TWO_PI * uniform_random_batch_2;

            NormalBatches result;
            result.z0 = r * xsimd::cos(theta); // r*cos(theta)
            result.z1 = r * xsimd::sin(theta); // r*sin(theta)

            return result;
        }
    };
}