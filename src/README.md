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

    * This is known as **Branch Divergence**. It shatters the parallel pipeline, effectively downgrading the expensive SIMD vector code back to slow, sequential scalar speeds.


2. **The Sequential State Bottleneck**
    * Standard generators like `std::mt19937` are inherently sequential. 
        * The Mersenne Twister maintains a massive internal state array (over 2 Kilobytes) that must be updated one step at a time. 
    * Trying to extract parallel random numbers from a single sequential state object forces the CPU to queue up memory access, destroying the massive data throughput required by Monte Carlo simulations.

<br/>

To feed the SIMD registers at maximum hardware speed without stalling the CPU, I implemented a custom 2-stage mathematical pipeline!

### Xoshiro256++ (Uniform RNG)



### Gaussian Distribution Transform


## Memory Alignment & Cache Optimisation

Refer to alginas and load_aligned as well as the optimisations for binomial tree American pricer w/ cache optimisation

## The Transcendental Hardware Fallback

Whatever #if ... sections are etc.

## The `-ffast-math` Compiler Trap

This has already been mentioned in some other README so just copy that 