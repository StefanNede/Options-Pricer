# 1. Define Project and C++ Standard
cmake_minimum_required(VERSION 3.14)
project(OptionsPricer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 2. Hardware Architecture & Performance Flags
if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
    # Apple Silicon (M1/M2/M3/M4) - Native NEON
    message(STATUS "Detected Apple Silicon. Configuring for ARM NEON & Fast-Math.")
    add_compile_options(-O3 -march=native -ffast-math)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "amd64|x86_64")
    # Intel / AMD Fallback
    message(STATUS "Detected x86_64. Configuring for AVX2 & Fast-Math.")
    add_compile_options(-O3 -march=native -mavx2 -ffast-math)
endif()

# 3. Tell CMake where to find your custom headers
include_directories(include)

# 4. Download Dependencies via FetchContent
include(FetchContent)

# Fetch xsimd (The Zero-Overhead SIMD Library)
FetchContent_Declare(
  xsimd
  GIT_REPOSITORY https://github.com/xtensor-stack/xsimd.git
  GIT_TAG        13.0.0
)
FetchContent_MakeAvailable(xsimd)

# Fetch Google Test (For Math Verification)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        release-1.12.1
)
FetchContent_MakeAvailable(googletest)

# Fetch Google Benchmark (For Latency Testing)
FetchContent_Declare(
  googlebenchmark
  GIT_REPOSITORY https://github.com/google/benchmark.git
  GIT_TAG        v1.8.3
)
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "Disable benchmark tests" FORCE)
FetchContent_MakeAvailable(googlebenchmark)

# 5. Create the Main Executable
add_executable(OptionsPricer src/main.cpp)

# 6. Link Libraries to Executable
# This tells the compiler to attach xsimd to your main program
target_link_libraries(OptionsPricer PRIVATE xsimd)