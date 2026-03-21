#pragma once

namespace models {
    enum class OptionStyle {
        EUROPEAN,
        AMERICAN
    };

    double binomial_tree(double S, double K, double T, double r, double v, std::size_t N, OptionStyle style, bool is_call);
}