# Options Pricer

## Folder Structure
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

# European Options

## Analytical Black Scholes

### Parameters

* `t` - time in years
* `T` - time of option expiration
* `r` - risk-free interest rate
* `S(t)` - price of asset at time t (spot price)
* `σ` - standard deviation of stock's returns (volatility)
* `K` - strike price of option

As mentioned below T and t are combined into one parameter `τ` representing time until maturity (T-t) $\implies$ we have 5 parameters into our analytical pricing functions

### API

black_scholes_call(spot price, strike price, time until maturity, risk-free interest rate, volatility)

black_scholes_put(spot price, strike price, time until maturity, risk-free interest rate, volatility)

```C
double black_scholes_call(double S, double K, double T, double r, double v);
double black_scholes_put(double S, double K, double T, double r, double v);
```

### Further Notation
* `C(S,t)` - price of European call option
* `P(S,t)` - price of European put option
* `N(x)` - standard normal cumulative distribution function


### Equations

Value of a call option for a non-dividend-paying underlying stock is:    

$$ C(S_t, t) = N(d_+)S_t - N(d_-)Ke^{-r(T-t)} $$

Value of corresponding put option:

$$
\begin{aligned}
P(S_t, t) &= Ke^{-r(T-t)} - S_t + C(S_t,t) \\
          &= N(-d_-)Ke^{-r(T-t)} - N(-d_+)S_t
\end{aligned}
$$

where

$$
\begin{aligned}
d_+ &= \frac{1}{\sigma \sqrt{T - t}} \left[ \ln\left(\frac{S_t}{K}\right) + \left( r + \frac{\sigma^2}{2} \right)(T - t) \right] \\
d_- &= d_+ - \sigma \sqrt{T - t}
\end{aligned}
$$

NB. In the code we use the variable T as T - t which is the time to maturity and normally written as $\tau$
