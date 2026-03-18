#include <gtest/gtest.h>
#include "models/BlackScholes.hpp"

// Test Fixture for standard inputs
class BlackScholesTest : public ::testing::Test {
protected:
    double S = 100.0;
    double K = 100.0;
    double T = 1.0;
    double r = 0.05;
    double v = 0.20;
    
    // We allow a tiny margin of error (1e-4) for floating point math
    double tolerance = 0.0001; 
};

// Test the Call Option Price
TEST_F(BlackScholesTest, EuropeanCallPriceIsCorrect) {
    double expected_call = 10.4506;
    double actual_call = models::black_scholes_call(S, K, T, r, v);
    
    EXPECT_NEAR(actual_call, expected_call, tolerance);
}

// Test the Put Option Price
TEST_F(BlackScholesTest, EuropeanPutPriceIsCorrect) {
    double expected_put = 5.5735;
    double actual_put = models::black_scholes_put(S, K, T, r, v);
    
    EXPECT_NEAR(actual_put, expected_put, tolerance);
}

// Test Put-Call Parity (A fundamental financial law: C - P = S - K*e^(-rT))
TEST_F(BlackScholesTest, PutCallParityHolds) {
    double C = models::black_scholes_call(S, K, T, r, v);
    double P = models::black_scholes_put(S, K, T, r, v);
    
    double lhs = C - P;
    double rhs = S - K * std::exp(-r * T);
    
    EXPECT_NEAR(lhs, rhs, tolerance);
}