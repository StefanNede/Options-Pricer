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

        // prices of last step and option values
        for (std::size_t i{}; i<N+1; ++i) {
            double price {std::pow(u,i) * std::pow(d, static_cast<double>(N)-i) * S};
            values[i] = is_call ? std::max(price-K, 0.0) : std::max(K-price, 0.0);
        }

        // backward propagation of option values
        for (int level{static_cast<int>(N)-1}; level>=0; --level) {
            // go over each option value at level (there is 1 less than for the in front of it)
            // let N_u = i (refer to README for meaning of N_u)
            for (int i{}; i<=level; ++i) {
                double price {std::pow(u,i) * std::pow(d, level-i) * S};
                double option_up {values[i+1]};
                double option_down {values[i]};

                // fair price of derivative at time t_step*level and price possibility i
                double binomial_value {(p*option_up + (1-p)*option_down) * risk_free_rate_discount};

                // check if can exercise option early (American) and take this into account for option value
                if (style == OptionStyle::AMERICAN) {
                    double exercise_value {is_call ? std::max(price-K, 0.0) : std::max(K-price, 0.0)};
                    values[i] = std::max(binomial_value, exercise_value);
                } else if (style == OptionStyle::EUROPEAN) {
                    values[i] = binomial_value;
                } else {
                    std::cout << "Non-valid option style provided for CRR Binomial Tree pricing model";
                    throw 505;
                }
            }
        }

        return values[0];
    }
}