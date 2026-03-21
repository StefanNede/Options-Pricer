#include <vector>
#include <cmath>
#include <algorithm>
#include <iostream>
#include "models/BinomialTree.hpp"

namespace models {

    // calculate up and down step factors using volatility and time step
    inline void calculate_u_d(double t_step, double v, double& u, double& d) {
        u = std::exp(v * std::sqrt(t_step));
        d = 1/u;
    }

    // calculate probability of an up move using risk-free rate, up and down factors, and time step
    inline void calculate_p(double t_step, double r, double v, double u, double d, double& p) {
        p = (std::exp(r * t_step) - d)/(u-d);
    }

    // perform CRR binomial tree options pricing w/ support for both American and European options
    double binomial_tree(double S, double K, double T, double r, double v, std::size_t N, OptionStyle style, bool is_call) {
        // initialise variables
        double u,d,p;
        double t_step { T / N };
        double risk_free_rate_discount {std::exp(-r*t_step)}; // define here so not recalculated O(N^2) times
        std::vector<double> values(N+1, 0.0);

        calculate_u_d(t_step, v, u, d);
        calculate_p(t_step, r, v, u, d, p);

        // use these to avoid repeated calls to std::pow in loop
        double final_level_price { S * std::pow(d, static_cast<double>(N))};
        double u_sq = u * u; // ratio between u^i * d^(N-i) and u^(i+1) * d^(N-i-1) is u^2 as d = 1/u => *u/d = *u^2

        // prices of last step and option values
        for (std::size_t i{}; i<N+1; ++i) {
            // double price {std::pow(u,i) * std::pow(d, static_cast<double>(N)-i) * S}; <- replaced this with final_level_price to avoid repeated calls to expensive std::pow 
            values[i] = is_call ? std::max(final_level_price-K, 0.0) : std::max(K-final_level_price, 0.0);
            final_level_price *= u_sq;
        }

        // backward propagation of option values
        for (int level{static_cast<int>(N)-1}; level>=0; --level) {
            // use same trick as for previous loop to avoid repeated calls to std::pow in inner loop
            double level_price { S * std::pow(d, level) }; 

            // go over each option value at level (there is 1 less than for the in front of it)
            // let N_u = i (refer to README for meaning of N_u)
            for (int i{}; i<=level; ++i) {
                // double price {std::pow(u,i) * std::pow(d, level-i) * S}; <- replaced this with level_price
                double option_up {values[i+1]};
                double option_down {values[i]};

                // fair price of derivative at time t_step*level and price possibility i
                double binomial_value {(p*option_up + (1-p)*option_down) * risk_free_rate_discount};

                // check if can exercise option early (American) and take this into account for option value
                if (style == OptionStyle::AMERICAN) {
                    double exercise_value {is_call ? std::max(level_price-K, 0.0) : std::max(K-level_price, 0.0)};
                    values[i] = std::max(binomial_value, exercise_value);
                } else if (style == OptionStyle::EUROPEAN) {
                    values[i] = binomial_value;
                } else {
                    std::cout << "Non-valid option style provided for CRR Binomial Tree pricing model";
                    throw 505;
                }

                level_price *= u_sq; // move level price to next node up (i -> i+1)
            }
        }

        return values[0];
    }
}