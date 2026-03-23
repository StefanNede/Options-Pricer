#include <cmath>
#include <algorithm>
#include <xsimd/xsimd.hpp>
#include "models/MonteCarlo.hpp"
#include "simd/Xoshiro256.hpp"
#include "simd/BoxMuller.hpp"

#define SEED 67

namespace models {

    double monte_carlo_asian_simd(double S, double K, double T, double r, double v, std::size_t M, std::size_t N, bool is_call) {
        return 0.0;
    }

}