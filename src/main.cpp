#include <iostream>
#include <xsimd/xsimd.hpp>

using namespace std;

// testing what architecture the code is running on and therefore what SIMD registers are used
void test_xsimd() {
    std::cout << "--- System Check ---" << std::endl;
    
    // Check the hardware register size for double-precision floats
    constexpr std::size_t simd_size = xsimd::batch<double>::size;
    
    std::cout << "Hardware Architecture: ";
    if (simd_size == 2) {
        std::cout << "ARM NEON (Apple Silicon detected)\n";
    } else if (simd_size == 4) {
        std::cout << "AVX2 (Intel/AMD detected)\n";
    } else {
        std::cout << "Unknown/Scalar\n";
    }
    
    std::cout << "Paths processed per CPU cycle: " << simd_size << std::endl;
}

int main() {
    cout << "Hello World" << endl;
    test_xsimd();
    return 0;
}