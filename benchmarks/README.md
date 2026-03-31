# Hardware Acceleration & Performance Benchmarks

In here I quantify the latency reductions achieved via SIMD vectorisation and prove mathematical convergence against analytical baselines with the help of the Google Benchmark library.

## Testing Methodology & Hardware Specs

TO COMPLETE

---

## Latency Profiles: Scalar vs. SIMD

See `bench_monte_carlo.cpp` for code.

### Results (AVX512)

| Benchmark                                      | Time    | CPU     | Iterations |
|-----------------------------------------------|---------|---------|------------|
| BM_MonteCarloEuropeanScalar/100000            | 2.90 ms | 2.90 ms | 246        |
| BM_MonteCarloEuropeanScalar/1000000           | 28.2 ms | 28.2 ms | 25         |
| BM_MonteCarloEuropeanScalar/100000000         | 2799 ms | 2799 ms | 1          |
| BM_MonteCarloEuropeanSimd/100000              | 0.471 ms| 0.471 ms| 1502       |
| BM_MonteCarloEuropeanSimd/1000000             | 4.64 ms | 4.64 ms | 151        |
| BM_MonteCarloEuropeanSimd/100000000           | 464 ms  | 464 ms  | 2          |
| BM_MonteCarloAsianScalar/10000                | 68.1 ms | 68.1 ms | 10         |
| BM_MonteCarloAsianScalar/100000               | 671 ms  | 671 ms  | 1          |
| BM_MonteCarloAsianScalar/1000000              | 6715 ms | 6715 ms | 1          |
| BM_MonteCarloAsianSimd/10000                  | 13.7 ms | 13.6 ms | 49         |
| BM_MonteCarloAsianSimd/100000                 | 137 ms  | 137 ms  | 5          |
| BM_MonteCarloAsianSimd/1000000                | 1342 ms | 1342 ms | 1          |
| BM_BinomialTree_American/500                  | 0.165 ms| 0.165 ms| 4058       |
| BM_BinomialTree_American/1000                 | 0.628 ms| 0.628 ms| 1115       |
| BM_BinomialTree_American/10000                | 61.0 ms | 61.0 ms | 11         |

<br/>

### Interpretation

The above results show a x6 speed up for European options, and a x5 for Asian options of the SIMD engine over the standard C++ loop.

The Asian engine is particularly impressive as it processed 252 million continuous exponent calculations and running averages in just over a second (1.342 seconds).

### Latency Results

**European SIMD Engine**
* ~215M paths/sec
* ~4-5ns per path

**Asian SIMD Engine**
* ~0.73M paths/sec
* ~1.37µs per path

Note that these results are acheived on an underpowered Intel cloud machine as well so on high performant hardware we would be even closer to the x8 maximum possible improvement with AVX512.

---

## Cross-Architecture Performance: ARM NEON vs Intel AVX2

The testing code is exactly the same as for the previous section so I will just include the ARM NEON results below from my MAC.

### ARM Results

| Benchmark                                      | Time    | CPU     | Iterations |
|-----------------------------------------------|---------|---------|------------|
| BM_MonteCarloEuropeanScalar/100000            | 2.19 ms | 2.18 ms | 325        |
| BM_MonteCarloEuropeanScalar/1000000           | 25.5 ms | 25.0 ms | 28         |
| BM_MonteCarloEuropeanScalar/100000000         | 2386 ms | 2385 ms | 1          |
| BM_MonteCarloEuropeanSimd/100000              | 1.13 ms | 1.13 ms | 613        |
| BM_MonteCarloEuropeanSimd/1000000             | 12.4 ms | 12.4 ms | 58         |
| BM_MonteCarloEuropeanSimd/100000000           | 1261 ms | 1259 ms | 1          |
| BM_MonteCarloAsianScalar/10000                | 58.8 ms | 58.8 ms | 12         |
| BM_MonteCarloAsianScalar/100000               | 585 ms  | 585 ms  | 2          |
| BM_MonteCarloAsianScalar/1000000              | 5965 ms | 5964 ms | 1          |
| BM_MonteCarloAsianSimd/10000                  | 31.0 ms | 31.0 ms | 22         |
| BM_MonteCarloAsianSimd/100000                 | 311 ms  | 311 ms  | 2          |
| BM_MonteCarloAsianSimd/1000000                | 3125 ms | 3125 ms | 1          |
| BM_BinomialTree_American/500                  | 0.106 ms| 0.106 ms| 6760       |
| BM_BinomialTree_American/1000                 | 0.412 ms| 0.412 ms| 1675       |
| BM_BinomialTree_American/10000                | 40.9 ms | 40.9 ms | 17         |

<br/>

### Interpretation

We can see that the improvement is only x2 for European and x1.5 for Asian. 

This is because for ARM NEON the vector registers are only 128-bit wide so we can have at most 2 doubles per lane capping our speed improvement by x2. For AVX2, they are 256-bit wide and AVX512, 512-bit wide giving 4 and 8 doubles per lane respectively.

ARM also lacks a native hardware `exp()` instruction for vectors requiring us to make a linear pass over each element and apply it. We make use of `alignas()` memory extraction to bride the gap through the CPU cache. 

---

## Algorithmic Comparison: SIMD Monte Carlo vs CRR Binomial Tree

### European Call (S=100, K=100, T=1, r=0.05, v=0.2)

| Model | Parameter | Price | Latency (ms) | vs. BSM Error |
| :--- | :--- | :--- | :--- | :--- |
| Black-Scholes | Analytical | 10.4506 | 0.00075 | **0.0000** |
| SIMD Monte Carlo | 1M Paths | 10.4107 | 28.7214 | **0.0399278** |
| Binomial Tree | 20000 Steps | 10.4505 | 36.2372 | **9.99853e-05** |

### Interpretation
The above was ran on MAC hence the high SIMD latency but even so we can see that hardware-accelerated SIMD engine computes a 1 million path stochastic simulation **faster** than the CPU can traverse a high-resolution deterministic lattice. 

This exhibits the fact that Monte Carlo scales linearly ($O(N)$), whilst the Binomial Tree scales quadratically ($O(N^2)$).

---

## Mathematical Validation & Convergence

### European Call (S=100, K=100, T=1, r=0.05, v=0.2)
| Paths (N) | SIMD Latency | MC Call Price | BS Exact Price | Absolute Error |
| :-------- | :----------- | :------------ | :------------- | :------------- |
|     10000 |  0.1372 ms  |       10.3233 |        10.4506 | **0.1273** |
|    100000 |  0.5205 ms  |       10.4601 |        10.4506 | **0.0096** |
|   1000000 |  4.7207 ms  |       10.4791 |        10.4506 | **0.0285** |
|  10000000 | 46.5037 ms  |       10.4546 |        10.4506 | **0.0041** |


### Interpretation
Note that the **absolute error** shrinks proportionally to $1/\sqrt{N}$, which is what we expected as a result of the Law of Large Numbers (the 100,000 paths result being an anomaly).

This proves that the bitwise rounding, vector registers, and memory alignments did not corrupt the financial mathematics.

---

## Conclusion

TO COMPLETE