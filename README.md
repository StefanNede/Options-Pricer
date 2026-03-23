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

Can price using Black-Scholes, CRR Binomial Tree, or GBM Monte Carlo Models. 

## Black-Scholes
Offers close formed quick solution and closed form solutions for the Greeks too (although I do not implement them in this project)

### API

black_scholes_call(spot price, strike price, time until maturity, risk-free interest rate, volatility)

black_scholes_put(spot price, strike price, time until maturity, risk-free interest rate, volatility)

```C
double black_scholes_call(double S, double K, double T, double r, double v);
double black_scholes_put(double S, double K, double T, double r, double v);
```

## CRR Binomial Tree Model

As this uses discrete time steps to price options over time as $N \rightarrow \infty$ the binomial tree price will mathematically converge to the exact Black-Scholes price

### API

binomial_tree(spot price, strike price, time until maturity, risk-free interest rate, volatility, number of steps in tree, American or European option, is it a call option flag)

```C
double binomial_tree(double S, double K, double T, double r, double v, std::size_t N, OptionStyle style, bool is_call)
```
| set style as `models::OptionStyle::EUROPEAN`

## GBM Monte Carlo

Just average up the final stock prices from the random paths at the end, calculate payoff and discount back to today's value using risk-free rate

### API

monte_carlo_european_scalar(spot price, strike price, time until maturity, risk-free interest rate, volatility, number of random paths, is it a call option flag)

```C
double monte_carlo_european_scalar(double S, double K, double T, double r, double v, std::size_t M, bool is_call);
```


# American Options

Price using the CRR binomial tree model

## Results

Merton's Theorem -> American call price = European call price 

| never optimal to exercise an American call early - holding the call means you keep your cash (earning interest) and aren't exposed to all the downward risk of becoming the owner of the stock

<br/>

American put price > European put price

| money has time value and on exercising a put you receive the strike price immediately (minus the put option premium paid)

### API

binomial_tree(spot price, strike price, time until maturity, risk-free interest rate, volatility, number of steps in tree, American or European option, is it a call option flag)

```C
double binomial_tree(double S, double K, double T, double r, double v, std::size_t N, OptionStyle style, bool is_call)
```
| set style as `models::OptionStyle::AMERICAN`

# Asian Options

As these are fully path-dependent we price using GBM Monte Carlo

## Results
As Asian option averages stock price over time -> smooths out highs and lows -> should be cheaper than European counterpart in both calls and puts

NB: no exact mathematical formula exists for Asian options (sum of log-normally distributed variables isn't log-normally distributed so can only check this expected bound)

### API

monte_carlo_asian_scalar(spot price, strike price, time until maturity, risk-free interest rate, volatility, number of random paths, number of steps per path, is it a call option flag)

```C
double monte_carlo_asian_scalar(double S, double K, double T, double r, double v, std::size_t M, std::size_t N, bool is_call);
```
| set `N = 251` if option is over a year as there are 251 trading days in a year

# Black Scholes

## Parameters

* `t` - time in years
* `T` - time of option expiration
* `r` - risk-free interest rate
* `S(t)` - price of asset at time t (spot price)
* `σ` - standard deviation of stock's returns (volatility)
* `K` - strike price of option

As mentioned below T and t are combined into one parameter `τ` representing time until maturity (T-t) $\implies$ we have 5 parameters into our analytical pricing functions


## Further Notation
* `C(S,t)` - price of European call option
* `P(S,t)` - price of European put option
* `N(x)` - standard normal cumulative distribution function


## Equations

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


# CRR Binomial Tree Model

Option Valuation using this method is a 3-step process:
1. Price tree generation
2. Caculation of option value at each final node
3. Sequential calculation of the option value at each preceding node

## Efficient Implementation
I provide an $O(n^2)$ time with $O(n)$ space paired with optimal cache locality implementation.

<br/>

Initial inspection of the data structure and algorithm would take you to either an OOP implementation (very bad for spatial locality) or a 2D array implementation (slightly better and potentially performant given cache structure but not ideal).

The key insight is that we will only ever have to hold at most N+1 values (both in creating the price tree and in the backwards layer-by-layer traversal for option valuation as values of one layer only depend on one other layer). Note that we still need stock prices $S_i$ for American options but we still don't need to hold 2N values as we can just re-calculate this on the fly using the following formula:

$$
S_i = S_0 \times u^{N_u - N_d}
$$

where $N_u$ is the number of up ticks and $N_d$ is the number of down ticks. Therefore we have the above $S_i$ as being the stock price in layer $N_u+N_d$ at level $N_u$ where level 0 is the bottom and $N_u$ the top (see the image below of a binomial tree for clarity).

| further $S_0$ is the spot price

NB: instead of repeatedly calling std::pow on u, you can just multiply by $u^2$ as d = 1/u and to get from $S_i$ to $S_{i+1}$ you need to multiply by u and divide by d. This optimisation decreased latency for a CRR binomial tree with 1000 steps/levels from 7ms to 1ms!

<br/>

Therefore, we can just make use of a single N+1 1D array that can live in L1 cache!

## Theory
### 1. Create the Binomial Price Tree

Produced by working forward from valuation date to expiration.

At each step, option either moves up or down by factor u or d respectively per step of the tree. These factors are calculated using volatility and time step (which we set to time till maturity / number of steps):

$$
\begin{aligned}
u &= e^{\sigma \sqrt{\Delta t}}\\
d &= e^{-\sigma \sqrt{\Delta t}} = \frac{1}{u}
\end{aligned}
$$

<p align="center">
    <img src="./images/CRR.png">
</p>
Credit: Wikipedia

### 2. Find option value at each final node

Call option: $\max(S_n-K, 0)$

Put option: $\max(K-S_n, 0)$

### 3. Find option value at earlier nodes

Work backwards towards first node of tree (valuation date).

Under risk neutrality assumption, today's fair price of a derivative = expected value of its future payoff discounted by the risk free rate:

$$
\text{Binomial Value} = \bigl[p \times \text{Option up} + (1 - p) \times \text{Option down}\bigr] \times \exp(-r \times \Delta t)
$$

where

$$
p = \frac{e^{r\Delta t} - d}{u - d}
$$

Now depending on the style of option we evaluate possibility of exercise at each node:

* European option - cannot exercise early
    * value = binomial value
* American option - can either hold onto option (binomial value) or exercise it right now (exercise value)
    * exercise value = ($S_i - K$ for call) and ($K - S_i$ for put) where $S_i$ is stock price at that specific node in the tree 
    * value = max(binomial value, exercise value)

# GBM Monte Carlo Model

When options become too complex for Black-Scholes (e.g. Asian options or complex barriers), we brute-force the answer by simulating millions of possible paths. I use GBM (geometric brownian motion) to model stock prices as it captures 2 essential empirial realities about financial markets:
1. Strict Positivity (Limited Liability)
2. Proportional Returns

<br/>

## Equations
To run the Monte Carlo simulation we convert the theoretical continuous-time model (SDE describing dynamic of a stock price under GBM) to a discrete-time formula (by applying Ito's lemma). We therefore get:

$$
S_T = S_0 \exp\left(\left(r - \frac{\sigma^2}{2}\right) T + \sigma \sqrt{T}\, Z \right)
$$

where $Z$ is a random draw from a standard normal distribution i.e. $ Z \sim \mathcal{N}(0,1) $

<br/>

Of course the above only works for European options (or any other path-independent derivative) because it only applies a single random shock (Z) to calculate final price in 1 giant leap (ignoring actual path stock took to get there). 

Hence, to prive path-dependent options we simulate every single day of the stock's journey using the iterative version of the equation:

$$
S_{t+\Delta t} = S_t \exp\left(\left(r - \frac{\sigma^2}{2}\right)\Delta t + \sigma \sqrt{\Delta t}\, Z_t \right)
$$

<br/>

Note that you can't price American options practically using this approach because to evaluate early exercise need to look into the future of every single random path simulatneously to see if holding is better than execising (requiring the Longstaff-Schwartz algorithm - polynomial regression across the paths)


On ARM (my mac):

| Paths (N) | SIMD Latency | MC Call Price | BS Exact Price | Absolute Error |
| :-------- | :----------- | :------------ | :------------- | :------------- |
|     10000 |  0.2579 ms  |       10.5638 |        10.4506 | **0.1132** |
|    100000 |  2.4939 ms  |       10.4376 |        10.4506 | **0.0130** |
|   1000000 | 20.1106 ms  |       10.4107 |        10.4506 | **0.0399** |
|  10000000 | 127.6981 ms  |       10.4490 |        10.4506 | **0.0016** |

On Intel:
