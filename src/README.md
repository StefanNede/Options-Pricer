# Core Engine Implementation: Memory & Vectorisation

In here I describe the low level implementation details that allowed me to achieve the latency reductions mentioned in [Benchmark Analysis](benchmarks/README.md), specifically SIMD vectorisation and manual RNG.

## Data-Level Parallelism (SIMD)

It is evident that Monte Carlo simulations are highly parallelisable. Instead of taking the usual route of exploiting multiple processes and threads to achieve this parallelisation I decided to exploit the register architecture through SIMD instruction sets. 

To make the code cross-platform I have used the `xsimd` library which compiles to NEON on ARM and AVX2/AVX-512 on x86-64 processors (intel/amd). 

The basic idea for SIMD is that we can pack multiple values in the size of one register and so we can therefore perform multiple operations at the same time by treating the sections of the register as individual values.

## Custom Random Number Generation

In standard C++ development, one would generate a normal random variable by initialising a Mersenne Twister (`std::mt19937`) and passing it through `std::normal_distribution`. 

Whilst this is an improvement over using C `rand()` which uses a linear congruential generator and has low order bit flaws, for SIMD development it becomes a massive bottleneck for 2 critical hardware reasons:

1. **The SIMD Branching Penalty**
    * SIMD architectures operate on the strict principle of *Single Instruction, Multiple Data*. This means every lane in the CPU register (e.g., all 4 lanes in an AVX2 vector for 64-bit values) must execute the exact same instruction at the exact same time. 

    * Standard C++ normal distributions typically rely on algorithms like the Marsaglia Polar method, which uses **Rejection Sampling**. This requires `while` loops and `if` statements (conditional branching). 
        * What happens if Lane 0 accepts its random number, but Lane 1 rejects its number and needs to redraw? 
        * Because SIMD lanes are physically locked together, Lane 0 must sit idle and wait while Lane 1 loops. 

    * This is known as **Branch/Lane Divergence**. It shatters the parallel pipeline, effectively downgrading the expensive SIMD vector code back to slow, sequential scalar speeds.


2. **The Sequential State Bottleneck**
    * Standard generators like `std::mt19937` are inherently sequential. 
        * The Mersenne Twister maintains a massive internal state array (over 2 Kilobytes) that must be updated one step at a time. 
    * Trying to extract parallel random numbers from a single sequential state object forces the CPU to queue up memory access, destroying the massive data throughput required by Monte Carlo simulations.

<br/>

To feed the SIMD registers at maximum hardware speed without stalling the CPU, I implemented a custom 2-stage mathematical pipeline!

### Xoshiro256++ (Uniform RNG)

Xorshift RNGs are a class of PRNGs invented by George Marsaglia and they generate next numbers by repeatedly taking XOR of a number with a bit-shifted version of itself (extremely efficient execution, requiring very littel code and state). They unfortunately don't pass every statistical test w/o further refinement, leading us to xoshiro++

Short for "xor, shift, rotate" with the "++" referring to the "scrambler" added to the output (read more about this class of PRNGs on [wikipedia](https://en.wikipedia.org/wiki/Xorshift)).

I specifically use xoshiro256++ as we want 64-bit random numbers which uses 4 64-bit integers for the state. Additionally I use the SplitMix64 generator to seed the RNG as the paper "Scrambled Linear Pseudorandom Number Generators" (Blackman & Vigna) recommends.

For the vectorisation as we need 4 state variables we use 4 xsimd batches initialised as follows:

```cpp
// (2 on NEON, 4 on AVX2, 8 on AVX-512)
using batch_u = xsimd::batch<uint64_t>;
batch_u s0, s1, s2, s3;
```

<br/>

Only other thing to note is that xoshiro256++ generates 64 bit **integers** but we want floating points in [0,1). The recommended approach in the paper was to just cast to double and scale by 2^-53 (as double has 52 bits of precision). However, Intel AVX2 lacks hardware instruction to perform `batch_cast<double>` and the multiplication to scale to [0,1) is computationally slow (3 to 5 cycles of latency).

Therefore, instead I directly manipulated the bits to fit with the IEEE double precision floating point standard by:
1. Setting 52 MSBs as mantissa
2. Setting exponent to 1023 and sign bit to 0 so value is within [1,2) which maps to setting 12 MSBs to 0x3FF
3. Telling the CPU to treat these raw bits as a double (using `bitwise_case<double>` which exists on all hardware)
4. Subtracting 1.0 to shift the range to [0,1)

<br/>

<p align="center">
    <img src="../images/IEEE.png">
</p>
The IEEE double floating point structure for reference (credit: Wikipedia).


### Box Muller (Gaussian Distribution Transform)

To avoid branching we convert our uniform variables into standard normal variables using pure, continuous mathematics through the Box-Muller Transform equations

> $$
> \begin{aligned}
>     z_0 &= \sqrt{-2 \ln(u_1)} \cos(2\pi u_2) \\
>     z_1 &= \sqrt{-2 \ln(u_1)} \sin(2\pi u_2)
> \end{aligned}
> $$

One can also refer to [literature from NVIDIA](https://developer.nvidia.com/gpugems/gpugems3/part-vi-gpu-computing/chapter-37-efficient-random-number-generation-and-application) for discussion on efficient RNG and note that the fastest method in scalar software is the ziggurat method which uses looping and branching and see that ”for 2% of of generated numbers, a more complicated route using further uniform samples and function calls must be made” implying branch divergence and performance bottlenecks for SIMD code.

## Memory Alignment & Cache Optimisation

In high-performance computing, the CPU's calculation speed is rarely the actual bottleneck; the limiting factor is usually the **von Neumann bottleneck** — the time it takes to fetch data from physical RAM. To achieve sub-millisecond latency, I architected both the SIMD Monte Carlo engine and the deterministic CRR Binomial Tree to optimise for CPU cache locality and physical memory boundaries.

### 1. SIMD Memory Alignment (`alignas` & `load_aligned`)
Modern CPUs fetch memory from RAM in discrete, 64-byte chunks known as **Cache Lines**. If a 32-byte SIMD vector (like an AVX2 register holding 4 doubles) is allocated randomly in memory, it runs the risk of straddling two separate cache lines. When the CPU requests this unaligned vector, the hardware is forced to issue *two* separate RAM fetches, physically slice the cache lines, and stitch the target bytes together. This cache-straddling penalty destroys vectorisation speed.

To bypass this hardware tollbooth, I strictly enforce physical memory boundaries:
* **`alignas`:** 
    * All arrays fed into the SIMD engine are declared using `alignas(xsimd::default_arch::alignment())` (typically 32 bytes for AVX2). 
    * This instructs the C++ compiler to pad the memory allocation so that the starting address of the array is a mathematically perfect multiple of the SIMD register width. 
* **`load_aligned`:** 
    * As I guarantee alignment at compile-time, we can bypass CPU bounds-checking during the simulation loop. 
    * I utilise `xsimd::load_aligned()` to populate the vector registers. At the assembly level, this translates to specialised, high-speed instructions (e.g., `vmovapd` instead of the slower, unaligned `vmovupd`), resulting in a seamless, zero-penalty data pipeline from L1 cache to the ALU.

### 2. Binomial Tree Cache Locality
As mentioned in [Financial Maths Notes](src/models/README.md) I architected the binomial tree to use a 1D array meaning it can stay in L1 cache the whole time and avoid massive cache thrashing penalties which are induced in the classic 2D matrix implementation - refer to my notes there for a description of how I did this. 

## The Transcendental Hardware Fallback
As you can see from the Box-Muller transform formulae above we need to be able to perform SIMD `cos()` and `sin()`, and then for the actual monte carlo simulation we must perform `exp()`. 

The issue is that ARM NEON lacks specific hardware instructions to perform these and so will lead to errors - we therefore need to extract the individual values from the vector registers and perform the built in transcendental functions.

This will of course create a performance bottleneck, but we can save the performance when running on Intel/AMD processors by using **preprocessor directives** to have conditional compilation depending on the architecture the code is running on as follows:

```cpp
#if defined(__aarch64__) || defined(__ARM_NEON)
    // code that extracts values from vecctor registers into C-arrays, performs transcendental functions and loads back in
    // we use alignas and xsimd::batch<T>::load_aligned as mentioned above to save on some performance
#else
    // code that directly performs transcendental functions on vector registers :) -> optimal for minimising latency
#endif
```

## The `-ffast-math` Compiler Trap

Following on from the above discussion of transcendental functions, using the correct compiler flags is also of great importance.

One must note that we don't include the `-ffast-math` compiler flag because it would cause the compiler to replace the transcendental functions with faster, cheaper polynomial approximations BUT these can break down and spit out garbage for extreme numbers (which we can have as we are performing a stochastic process), and correctness of pricing is just as important as speed!

NB. interestingly `-ffast-math` doesn't break code on MAC because clang compiler is much more conservative and doesn’t swap out `std::exp` for dangerous approximation
