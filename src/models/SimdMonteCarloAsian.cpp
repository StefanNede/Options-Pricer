#include <cmath>
#include <algorithm>
#include <xsimd/xsimd.hpp>
#include "models/MonteCarlo.hpp"
#include "simd/Xoshiro256.hpp"
#include "simd/BoxMuller.hpp"

#define SEED 67

namespace models {

    double monte_carlo_asian_simd(double S, double K, double T, double r, double v, std::size_t M, std::size_t N, bool is_call) {
        using double_batch = xsimd::batch<double>;
        constexpr std::size_t SIMD_WIDTH = double_batch::size;

        // round paths up to fit into SIMD registers
        std::size_t padded_paths = (M + SIMD_WIDTH*2 -1) & ~(SIMD_WIDTH*2 -1); // using bitwise rounding trick as know SIMD_WIDTH*2 will be a power of 2

        double dt { T / N };

        // constants for daily step 
        double drift { (r - 0.5 * v * v) * dt };
        double vol_path { v * std::sqrt(dt) };

        // convert all scalar variables needed to vectors
        double_batch v_drift { double_batch(drift) };
        double_batch v_vol_path { double_batch(vol_path) };
        double_batch v_S { double_batch(S) };
        double_batch v_K { double_batch(K) };
        double_batch v_N { double_batch(N) };
        double_batch v_zero { double_batch(0.0) };

        double_batch v_sum { double_batch(0.0) }; // hold per-lane sum in here and then perform horizontal reduction at end

        // initialise vectorised RNG and gaussian transform (Box Muller)
        simd::Xoshiro256PlusPlus rng(SEED);
        simd::BoxMuller norm_dist(rng);

        // increment by SIMD_WIDTH*2 as box muller returns 2 batches per call => loop unrolling
        for (std::size_t i{}; i < padded_paths; i += (SIMD_WIDTH * 2)) {
            // 2 of each as box muller returns 2 batches
            double_batch S_t_0 { double_batch(S) };
            double_batch S_t_1 { double_batch(S) };

            double_batch path_sum_0 { double_batch(0.0) };
            double_batch path_sum_1 { double_batch(0.0) };

            // N steps per path
            for (std::size_t j{}; j < N; ++j) {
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
                for (std::size_t k{}; k < SIMD_WIDTH; ++k) {
                    ext_power_0[k] = std::exp(ext_power_0[k]);
                    ext_power_1[k] = std::exp(ext_power_1[k]);
                }

                // load results back into SIMD vector registers
                S_t_0 *= double_batch::load_aligned(ext_power_0);
                S_t_1 *= double_batch::load_aligned(ext_power_1);
#else
                // apply formula -> jump one time step
                S_t_0 *= xsimd::exp(v_drift + v_vol_path * normals.z0);
                S_t_1 *= xsimd::exp(v_drift + v_vol_path * normals.z1);
#endif
                
                // update path sums
                path_sum_0 += S_t_0;
                path_sum_1 += S_t_1;
            }

            // average over steps for each path
            double_batch average_price_0 { path_sum_0 / v_N };
            double_batch average_price_1 { path_sum_1 / v_N };

            // calculate payoffs (depending on option type)
            double_batch payoff_0 { is_call ? xsimd::max(average_price_0 - v_K, v_zero) : xsimd::max(v_K - average_price_0, v_zero) };
            double_batch payoff_1 { is_call ? xsimd::max(average_price_1 - v_K, v_zero) : xsimd::max(v_K - average_price_1, v_zero) };

            v_sum += payoff_0 + payoff_1;
        }

        // horizontal reduction
        double payoff_sum { xsimd::reduce_add(v_sum) };

        // average over all random paths
        double expected_payoff { payoff_sum / padded_paths };
        return expected_payoff * std::exp(-r*T); 
    }

}