#pragma once

namespace models {
    double monte_carlo_european_scalar(double S, double K, double T, double r, double v, int N, bool is_call);
    double monte_carlo_asian_scalar(double S, double K, double T, double r, double v, int N, int M, bool is_call);
}