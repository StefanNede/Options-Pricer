#pragma once
#include <xsimd/xsimd.hpp>
#include "simd/Xoshiro256.hpp"
#include <cmath>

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

            // sqrt(-2ln(U_1))
            auto common_multiplier { xsimd::sqrt(xsimd::batch<double>(-2.0) * xsimd::log(uniform_random_batch_1)) };

            NormalBatches result;
            result.z0 = common_multiplier * xsimd::cos(TWO_PI * uniform_random_batch_2);
            result.z1 = common_multiplier * xsimd::sin(TWO_PI * uniform_random_batch_2);

            return result;
        }
    };
}