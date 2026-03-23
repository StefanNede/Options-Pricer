# 1. Define Project and C++ Standard
cmake_minimum_required(VERSION 3.14)
project(OptionsPricer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 2. Hardware Architecture & Performance Flags
# don't include -ffast-math because replaces transcendental functions for cheap polynomial approximations which can break
if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
    # Apple Silicon (M1/M2/M3/M4) - Native NEON
    message(STATUS "Detected Apple Silicon. Configuring for ARM NEON.")
    add_compile_options(-O3 -march=native)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "amd64|x86_64")
    # Intel / AMD Fallback
    message(STATUS "Detected x86_64. Configuring for SIMD (i.e.AVX2).") 
    add_compile_options(-O3 -march=native) # don't include -mavx2 as -march=native selects best one anyway (doing -mavx2 when AVX512 is available would limit potential)
endif()

# 3. Tell CMake where to find your custom headers
include_directories(include)

# 4. Download Dependencies via FetchContent
include(FetchContent)

# Fetch xsimd (Zero-Overhead SIMD Library)
FetchContent_Declare(
  xsimd
  GIT_REPOSITORY https://github.com/xtensor-stack/xsimd.git
  GIT_TAG        13.0.0
)
FetchContent_MakeAvailable(xsimd)

# Fetch Google Test 
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        release-1.12.1
)
FetchContent_MakeAvailable(googletest)

# Fetch Google Benchmark
FetchContent_Declare(
  googlebenchmark
  GIT_REPOSITORY https://github.com/google/benchmark.git
  GIT_TAG        v1.8.3
)
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "Disable benchmark tests" FORCE)
FetchContent_MakeAvailable(googlebenchmark)

# 5. Create the Main Executable
add_executable(
  OptionsPricer 
  src/main.cpp 
  src/models/BinomialTree.cpp 
  src/models/MonteCarlo.cpp
  src/models/SimdMonteCarloEuropean.cpp
  src/models/SimdMonteCarloAsian.cpp
)

# 6. Link Libraries to Executable
# This tells the compiler to attach xsimd to your main program
target_link_libraries(OptionsPricer PRIVATE xsimd)

# 7. Unit Testing using Google Test
enable_testing()
add_executable(
  RunTests 
  tests/test_black_scholes.cpp 
  tests/test_binomial_tree.cpp 
  tests/test_monte_carlo.cpp
  tests/test_simd_monte_carlo.cpp
  tests/test_simd_rng.cpp
  tests/test_simd_box_muller.cpp
  src/models/BinomialTree.cpp
  src/models/MonteCarlo.cpp
  src/models/SimdMonteCarloEuropean.cpp
  src/models/SimdMonteCarloAsian.cpp
)

# Link GTest, SIMD library, and thread support
target_link_libraries(RunTests PRIVATE gtest_main gtest xsimd pthread)

# Tell CMake to include your headers for the test file too
target_include_directories(RunTests PRIVATE include)

# Register the test executable with CTest
include(GoogleTest)
gtest_discover_tests(RunTests)

# 8. Benchmarks (Google Benchmark) 
add_executable(
  RunBenchmarks 
  benchmarks/main.cpp
  benchmarks/bench_monte_carlo.cpp 
  benchmarks/bench_binomial_tree.cpp 
  src/models/BinomialTree.cpp
  src/models/MonteCarlo.cpp
  src/models/SimdMonteCarloEuropean.cpp
  src/models/SimdMonteCarloAsian.cpp
)

# Link the benchmark library, thread support, and xsimd
target_link_libraries(RunBenchmarks PRIVATE benchmark::benchmark pthread xsimd)

# 9. European Monte Carlo Convergence + Latency Table Generation
add_executable(
  ValidateMonteCarlo
  src/ValidateMonteCarlo.cpp 
  src/models/SimdMonteCarloEuropean.cpp
)

target_link_libraries(ValidateMonteCarlo PRIVATE xsimd)

# 10. Comparing all methods for European options pricing
add_executable(
  CompareEuropeanPricers
  src/CompareEuropeanPricers.cpp 
  src/models/SimdMonteCarloEuropean.cpp
  src/models/BinomialTree.cpp
)

target_link_libraries(CompareEuropeanPricers PRIVATE xsimd)