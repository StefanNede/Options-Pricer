#pragma once
#include <xsimd/xsimd.hpp>
#include <array>

// we include all the logic in the header file to avoid function call overheads as we will be generating random numbers regularly and these would add up
namespace simd {
    // vectorised rotate left (as not built in) each int in vector x by k
    inline xsimd::batch<uint64_t> rotl(const xsimd::batch<uint64_t>& x, int k) {
        return (x << k) | (x >> (64 - k));
    }

    // we really want to work with doubles in our Monte Carlo so convert our 64 bit integers to doubles in each batch
    // also we move them to be in [0,1) so represent uniform[0,1] distribution
    inline xsimd::batch<double> to_double(const xsimd::batch<uint64_t>& x) {
        // exploit the structure of a double (sign,exponent,mantissa) for maximum efficiency
        auto mantissa { x >> 12 }; // get 52 most significant bits as mantissa

        // set exponent to 1023 and sign bit to 0 -> now have value in [1,2)
        // this is 0x3FF for most significant 12 bits (sign and exponent)
        auto double_bits { xsimd::batch<uint64_t>(0x3FF0000000000000ULL) | mantissa }; 
        
        // tell the CPU to treat these raw bits as a double
        auto double_batch { xsimd::bitwise_cast<double>(double_bits) };
        
        // subtract 1.0 to shift the range strictly to [0,1)
        return double_batch - 1.0;
    }

    class Xoshiro256PlusPlus {
    private:
        xsimd::batch<uint64_t> s0, s1, s2, s3;
    public:
        Xoshiro256PlusPlus(uint64_t base_seed) {
            // need to initialise state differently for each lane
            constexpr std::size_t batch_size { xsimd::batch<uint64_t>::size }; // size of the vectors (as this varies on different architectures)

            // define arrays we use to store initial states for each batch whilst calculating values
            // we use arrays (as contiguous) and alignas as needs to be aligned correctly so can them move data into the vector register 
            // batches in 1 clock cycle per batch (vector register)
            alignas(xsimd::default_arch::alignment()) std::array<uint64_t, batch_size> init_s0;
            alignas(xsimd::default_arch::alignment()) std::array<uint64_t, batch_size> init_s1;
            alignas(xsimd::default_arch::alignment()) std::array<uint64_t, batch_size> init_s2;
            alignas(xsimd::default_arch::alignment()) std::array<uint64_t, batch_size> init_s3;

            // using SplitMix64 generator as recommended in Xoshiro paper 
            // we maintain state here & use a lambda function to keep everything inside here instead of having to add a separate class
            uint64_t sm_state { base_seed };

            auto splitmix64 = [&sm_state]() -> uint64_t {
                uint64_t result { (sm_state += 0x9E3779B97F4A7C15ULL) }; // added ULL to make sure treated as unsigned 
                result = (result ^ (result >> 30)) * 0xBF58476D1CE4E5B9ULL;
                result = (result ^ (result >> 27)) * 0x94D049BB133111EBULL;
                return result ^ (result >> 31);
            };

            // populate the arrays
            for (std::size_t i{}; i < batch_size; ++i) {
                init_s0[i] = splitmix64();
                init_s1[i] = splitmix64();
                init_s2[i] = splitmix64();
                init_s3[i] = splitmix64();
            }

            // move values into vector registers (batches) using pointers to start of the arrays (.data())
            s0 = xsimd::batch<uint64_t>::load_aligned(init_s0.data());
            s1 = xsimd::batch<uint64_t>::load_aligned(init_s1.data());
            s2 = xsimd::batch<uint64_t>::load_aligned(init_s2.data());
            s3 = xsimd::batch<uint64_t>::load_aligned(init_s3.data());
        }

        // generate next batch of random numbers
        inline xsimd::batch<uint64_t> next() {
            xsimd::batch<uint64_t> result {rotl(s0 + s3, 23) + s0};

            // STATE UPDATE (4 stages)
            // 1 - temporary shift
            const xsimd::batch<uint64_t> temp = s1 << 17;

            // 2 - XOR cascade
            s2 ^= s0;
            s3 ^= s1;
            s1 ^= s2;
            s0 ^= s3;

            // 3 - injection of temporary value
            s2 ^= temp;

            // 4 - final rotation
            s3 = rotl(s3, 45);

            return result;
        }
    };
}
