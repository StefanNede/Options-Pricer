#pragma once
#include <cmath>

namespace math {
    // returns value of standard normal cdf at x 
    inline double norm_cdf(double x) {
        return 0.5 * std::erfc(-x / std::sqrt(2));
    }
}