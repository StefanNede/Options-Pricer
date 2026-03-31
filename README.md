# High-Performance SIMD Options Pricing Engine

Here we include folder structure, executables, and takeaways + future work

## Project Overview

## Key Features

## Repository Structure

## Prerequisites & Dependencies

## Build & Installation Instructions

## Quick Start / Usage

## Key Engineering Takeaways

## Future Work

## (OLD) Folder Structure
```
options-pricer/
├── CMakeLists.txt          # The master build file 
├── include/                # (.h / .hpp files) Your interfaces and templates
│   ├── models/             # Headers for Black-Scholes, Binomial Tree, Monte Carlo
│   ├── math/               # Headers for statistical functions (e.g., Normal CDF)
│   └── simd/               # Headers for vectorized RNG
├── src/                    # (.cpp files) Your actual compiled logic
│   ├── models/             # Implementation of the pricing engines
│   ├── math/               # Implementation of the math functions
│   └── main.cpp            # The entry point / command-line interface
├── tests/                  # Unit tests (GTest) to prove your math is correct
└── benchmarks/             # Google Benchmark files to prove your SIMD is fast
```