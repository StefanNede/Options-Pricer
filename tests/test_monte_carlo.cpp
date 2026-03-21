#include <gtest/gtest.h>
#include "models/MonteCarlo.hpp"
#include "models/BlackScholes.hpp"

class MonteCarloTest : public ::testing::Test {
protected:
    double S = 100.0;
    double K = 100.0;
    double T = 1.0;
    double r = 0.05;
    double v = 0.20;
    
    // using 250,000 paths for unit tests
    // high enough for accuracy, but fast enough to not stall testing pipeline
    std::size_t num_paths = 250000; 
    std::size_t num_steps = 251; // 251 trading days in 1 Wall Street year 
    
    // use wider tolerance (5 cents) compared to the Binomial Tree's 1 cent as has inherent variance
    double mc_tolerance = 0.05; 
};

// --- European Convergence Tests ---

TEST_F(MonteCarloTest, EuropeanCallConvergesToBlackScholes) {
    double bs_call = models::black_scholes_call(S, K, T, r, v);
    double mc_call = models::monte_carlo_european_scalar(S, K, T, r, v, num_paths, true);
    
    EXPECT_NEAR(mc_call, bs_call, mc_tolerance);
}

TEST_F(MonteCarloTest, EuropeanPutConvergesToBlackScholes) {
    double bs_put = models::black_scholes_put(S, K, T, r, v);
    double mc_put = models::monte_carlo_european_scalar(S, K, T, r, v, num_paths, false);
    
    EXPECT_NEAR(mc_put, bs_put, mc_tolerance);
}

// --- Asian Options Bounds Testing ---
// as Asian option averages stock price over time -> smooths out highs and lows -> should be cheaper than European counterpart
// NB: no exact mathematical formula exists for Asian options (sum of log-normally distributed variables isn't log-normally distributed so can only check expected bounds

TEST_F(MonteCarloTest, AsianCallIsCheaperThanEuropeanCall) {
    double eur_call = models::monte_carlo_european_scalar(S, K, T, r, v, num_paths, true);
    double asn_call = models::monte_carlo_asian_scalar(S, K, T, r, v, num_paths, num_steps, true);
    
    EXPECT_LT(asn_call, eur_call);
}

TEST_F(MonteCarloTest, AsianPutIsCheaperThanEuropeanPut) {
    double eur_put = models::monte_carlo_european_scalar(S, K, T, r, v, num_paths, false);
    double asn_put = models::monte_carlo_asian_scalar(S, K, T, r, v, num_paths, num_steps, false);
    
    EXPECT_LT(asn_put, eur_put);
}