# High-Performance SIMD Options Pricing Engine

## Project Overview
This repository contains a hardware-accelerated, cross-platform C++ derivatives pricing library. It bridges the gap between pure quantitative finance and low-level systems engineering by implementing financial models (Monte Carlo, Binomial Trees, Black-Scholes) directly at the CPU register level. 

By leveraging Single Instruction, Multiple Data (SIMD) architectures, custom random number generation, and strict memory alignment, this engine dynamically scales to fully utilise the vector lanes of modern Apple Silicon (ARM NEON) and Intel/AMD (x86_64 AVX2/AVX-512) processors, achieving massive latency reductions over standard scalar or GPU-based implementations.

## Key Features
* **Hardware-Agnostic Vectorisation:** Dynamically targets ARM NEON or Intel AVX2/AVX-512 instruction sets using the `xsimd` library.
* **Custom Vectorised RNG:** Replaces standard C++ random libraries with a hardware-optimised Xoshiro256++ generator and a bit-hacked Box-Muller transform for parallel normal distribution sampling.
* **Comprehensive Pricing Models:**
  * European & Asian Options (SIMD Monte Carlo)
  * American Options (Cox-Ross-Rubinstein Binomial Tree with $O(N)$ space optimisation)
  * Exact Analytical Baselines (Black-Scholes-Merton)
* **Automated CI/CD Pipeline:** Cross-architecture GitHub Actions workflows that automatically compile, audit silicon, and run Google Benchmarks on diverse cloud hardware.
* **Rigorous Testing:** Full suite of mathematical validation scripts and unit tests to guarantee IEEE-754 compliance and accuracy against analytical baselines.

## Repository Structure

* 📂 **`benchmarks/`** - Performance results and latency profiling. Read the [Benchmark Analysis](benchmarks/README.md).
  * 📜 `bench_binomial_tree.cpp`, `bench_monte_carlo.cpp`, `main.cpp`
* 📂 **`include/`** - C++ Header files.
  * 📂 `math/` - Statistical utilities.
  * 📂 `models/` - Pricing algorithms interfaces.
  * 📂 `simd/` - Custom vector math and RNG headers.
* 📂 **`src/`** - Core C++ implementation. Read the [Hardware Architecture Notes](src/README.md).
  * 📂 **`models/`** - Pricing algorithms. Read the [Financial Maths Notes](src/models/README.md).
  * 📜 `CompareEuropeanPricers.cpp` - Executable for pricing comparison.
  * 📜 `ValidateMonteCarlo.cpp` - Mathematical validation to prove $1/\sqrt{N}$ convergence.
  * 📜 `main.cpp` - Entry point into main program (OptionsPricer executable), which one can use for custom calls to the pricers.
* 📂 **`tests/`** - Unit testing suite.
  * 📜 Tests for individual models, RNG distributions, and vector math.
* 📂 **`.github/workflows/`** - CI/CD pipeline definitions for cross-platform benchmarking.

## Prerequisites & Dependencies
* **Compiler:** C++20 compatible compiler (GCC, Clang, or MSVC).
* **Build System:** CMake (3.14 or higher).
* **Libraries:**
  * [`xsimd`](https://github.com/xtensor-stack/xsimd) (Hardware vectorisation)
  * [`google/benchmark`](https://github.com/google/benchmark) (Latency profiling)
  * *Note: Dependencies are typically fetched automatically via CMake depending on your configuration.*

## Build & Installation Instructions

This project uses standard out-of-source CMake builds. To configure the project for your native hardware architecture (using `-march=native` and `-O3`):

```bash
# Clone the repository
git clone [https://github.com/yourusername/options-pricer.git](https://github.com/yourusername/options-pricer.git)
cd options-pricer

# Configure the build directory for Release mode
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Compile all executables utilising all available cores
cmake --build build --config Release -j
```

## Quick Start / Usage

Once compiled, you can run the various executables directly from the `build` directory.

**1. Run the Performance Benchmarks**
Execute the Google Benchmark suite to view the latency profiles of the SIMD engines vs scalar implementations.
```bash
./build/RunBenchmarks
```

**2. Run the Mathematical Validation**
Verify that the Monte Carlo engine converges properly against the exact Black-Scholes analytical price, outputting a formatted markdown table.
```bash
./build/ValidateMonteCarlo
```

**3. Compare the European Pricers**
Compare the 3 pricing algorithms for European options.
```bash
./build/CompareEuropeanPricers
```

**4. Run the Unit Tests**
Ensure all the internal maths, RNG components, and SIMD registers are functioning correctly.
```bash
./build/RunTests
```

**5. Run the Main cpp file**
Executes `src/main.cpp` which you can customise to price options with custom inputs.
```bash
./build/OptionsPricer
```

## Key Engineering Takeaways

Building this engine highlighted several critical intersections between quantitative models and bare-metal hardware constraints:

1. **The Power of SIMD**: The fact that we can acheive a x5 speed up by exploiting CPU vector register structure is awesome.
2. **The Cost of Branching vs. Maths**: In highly vectorized Monte Carlo simulations, conditional branching (like bounds checking) destroys performance. Vectorising the Box-Muller transform proved that raw math operations executed in parallel are significantly faster than scalar branching logic.
3. **Memory Alignment is Mandatory**: To truly bypass the CPU cache tollbooth, arrays passed into vector registers must fall on strict physical memory boundaries. Utilising `alignas(32)` or `alignas(xsimd::default_arch::alignment())` is non-negotiable for stable AVX/NEON performance.
4. **The `-ffast-math` Trap**: Standard compiler optimization flags like `-ffast-math` on GCC can silently swap precise transcendental functions (`exp()`, `log()`) with cheap polynomial approximations. In quantitative finance, where an extreme random variable will break a cheap polynomial, this leads to catastrophic compounding errors (especially in path-dependent Asian options). Strict IEEE-754 compliance must be explicitly protected.

## Future Work

* To speed this up even more one could add multithreading with OpenMP as at the moment we only utilise one core (**add thread-level parallelism**)
* **Add PyBind11 Python Bindings** so that the engine can be called via a clean Python interface
* **Greeks calculation**
