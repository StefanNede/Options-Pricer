# Hardware Acceleration & Performance Benchmarks

In here I quantify the latency reductions achieved via SIMD vectorisation and prove mathematical convergence against analytical baselines with the help of the Google Benchmark library.

## Testing Methodology & Hardware Specs



## Latency Profiles: Scalar vs. SIMD



## Cross-Architecture Performance: ARM NEON vs Intel AVX2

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
