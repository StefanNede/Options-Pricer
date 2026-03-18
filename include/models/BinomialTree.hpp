#pragma once

namespace models {
    enum class OptionStyle {
        EUROPEAN,
        AMERICAN
    };

    double binomial_tree(double S, double K, double T, double r, double v, int N, OptionStyle style, bool is_call);
}