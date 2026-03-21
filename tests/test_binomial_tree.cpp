#include <gtest/gtest.h>
#include "models/BinomialTree.hpp"
#include "models/BlackScholes.hpp"

class BinomialTreeTest : public ::testing::Test {
protected:
    double S = 100.0;
    double K = 100.0;
    double T = 1.0;
    double r = 0.05;
    double v = 0.20;
    std::size_t N = 1000; // 1,000 steps for high-precision convergence
    
    // Binomial trees converge relatively slowly (O(1/N)), 
    // so we set our tolerance to 1 penny ($0.01)
    double convergence_tolerance = 0.01; 
};

// --- Convergence Tests ---

TEST_F(BinomialTreeTest, EuropeanCallConvergesToBlackScholes) {
    double bs_call = models::black_scholes_call(S, K, T, r, v);
    double tree_call = models::binomial_tree(S, K, T, r, v, N, models::OptionStyle::EUROPEAN, true);
    
    EXPECT_NEAR(tree_call, bs_call, convergence_tolerance);
}

TEST_F(BinomialTreeTest, EuropeanPutConvergesToBlackScholes) {
    double bs_put = models::black_scholes_put(S, K, T, r, v);
    double tree_put = models::binomial_tree(S, K, T, r, v, N, models::OptionStyle::EUROPEAN, false);
    
    EXPECT_NEAR(tree_put, bs_put, convergence_tolerance);
}

// --- American vs. European Logic Tests ---

TEST_F(BinomialTreeTest, AmericanCallEqualsEuropeanCall) {
    // Merton's Theorem: American Call == European Call (No dividends)
    double euro_call = models::binomial_tree(S, K, T, r, v, N, models::OptionStyle::EUROPEAN, true);
    double amer_call = models::binomial_tree(S, K, T, r, v, N, models::OptionStyle::AMERICAN, true);
    
    // These use the exact same tree logic, so they should match down to the micro-decimal
    EXPECT_DOUBLE_EQ(amer_call, euro_call); 
}

TEST_F(BinomialTreeTest, AmericanPutHasEarlyExercisePremium) {
    // Because you can exercise a put early to get your cash and earn interest,
    // American Put > European Put
    double euro_put = models::binomial_tree(S, K, T, r, v, N, models::OptionStyle::EUROPEAN, false);
    double amer_put = models::binomial_tree(S, K, T, r, v, N, models::OptionStyle::AMERICAN, false);
    
    EXPECT_GT(amer_put, euro_put);
}