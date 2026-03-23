#include <benchmark/benchmark.h>
#include "models/BinomialTree.hpp"

static void BM_BinomialTree_American(benchmark::State& state) {
    for (auto _ : state) {
        double price = models::binomial_tree(100, 100, 1, 0.05, 0.2, state.range(0), models::OptionStyle::AMERICAN, true);
        benchmark::DoNotOptimize(price);
    }
}
BENCHMARK(BM_BinomialTree_American)->Arg(500)->Arg(1000)->Arg(10000)->Unit(benchmark::kMillisecond);