#include <cmath>
#include <algorithm>
#include <xsimd/xsimd.hpp>
#include "models/MonteCarlo.hpp"
#include "simd/Xoshiro256.hpp"
#include "simd/BoxMuller.hpp"

#define SEED 67

namespace models {
    double monte_carlo_european_simd(double S, double K, double T, double r, double v, std::size_t M, bool is_call) {
        using double_batch = xsimd::batch<double>;
        constexpr std::size_t SIMD_WIDTH = double_batch::size;

        // round paths up to fit into SIMD registers
        std::size_t padded_paths = (M + SIMD_WIDTH*2 -1) & ~(SIMD_WIDTH*2 -1); // using bitwise rounding trick as know SIMD_WIDTH*2 will be a power of 2

        double drift { (r - 0.5 * v * v) * T };
        double vol_path { v * std::sqrt(T) };

        // convert all scalar variables needed to vectors
        double_batch v_drift { double_batch(drift) };
        double_batch v_vol_path { double_batch(vol_path) };
        double_batch v_S { double_batch(S) };
        double_batch v_K { double_batch(K) };
        double_batch v_zero { double_batch(0.0) };

        double_batch v_sum { double_batch(0.0) }; // hold per-lane sum in here and then perform horizontal reduction at end

        // initialise vectorised RNG and gaussian transform (Box Muller)
        simd::Xoshiro256PlusPlus rng(SEED);
        simd::BoxMuller norm_dist(rng);

        // increment by SIMD_WIDTH*2 as box muller returns 2 batches per call => loop unrolling
        for (std::size_t i{}; i < padded_paths; i += (SIMD_WIDTH * 2)) {
            auto normals = norm_dist.next(); // 2 batches - z0 + z1

            // ARM NEON doesn't have transcendental function hardware support so need to load into cache, use CPU, then load back into vector registers
            // this bottlenecks performance gains on ARM computers :(
#if defined(__aarch64__) || defined(__ARM_NEON)
            // calculate the internal math in pure SIMD hardware
            double_batch power_0 { v_drift + v_vol_path * normals.z0 };
            double_batch power_1 { v_drift + v_vol_path * normals.z1 };

            // extract to aligned RAM to bypass the ARM NEON missing exp() instruction
            alignas(xsimd::default_arch::alignment()) double ext_power_0[SIMD_WIDTH];
            alignas(xsimd::default_arch::alignment()) double ext_power_1[SIMD_WIDTH];
            
            power_0.store_aligned(ext_power_0);
            power_1.store_aligned(ext_power_1);

            // use standard C++ exp() 
            for (std::size_t j{}; j < SIMD_WIDTH; ++j) {
                ext_power_0[j] = std::exp(ext_power_0[j]);
                ext_power_1[j] = std::exp(ext_power_1[j]);
            }

            // load results back into SIMD vector registers
            double_batch S_T_0 { v_S * double_batch::load_aligned(ext_power_0) };
            double_batch S_T_1 { v_S * double_batch::load_aligned(ext_power_1) };
#else
            // apply formula -> jump to termination price
            double_batch S_T_0 { v_S * xsimd::exp(v_drift + v_vol_path * normals.z0) };
            double_batch S_T_1 { v_S * xsimd::exp(v_drift + v_vol_path * normals.z0) };
#endif
            
            // calculate payoffs (depending on option type)
            double_batch payoff_0 { is_call ? xsimd::max(S_T_0 - v_K, v_zero) : xsimd::max(v_K - S_T_0, v_zero) };
            double_batch payoff_1 { is_call ? xsimd::max(S_T_1 - v_K, v_zero) : xsimd::max(v_K - S_T_1, v_zero) };

            v_sum += payoff_0 + payoff_1;
        }

        // horizontal reduction
        double payoff_sum { xsimd::reduce_add(v_sum) };

        // calculate option value
        double expected_payoff { payoff_sum / padded_paths };
        return expected_payoff * std::exp(-r*T); 
    }

    double monte_carlo_asian_simd(double S, double K, double T, double r, double v, std::size_t M, std::size_t N, bool is_call) {

    }
}