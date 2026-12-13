#include "datatypes.h"
#include "transmission_ops.h"

#include <iostream>
#include <vector>

using namespace dcp;

// --------------------------------------------------
// Helper function for checking test results
// --------------------------------------------------

bool check_result(
    const char* test_name,
    std::int64_t actual,
    std::int64_t expected
)
{
    std::cout << test_name << ": ";

    if (actual == expected) {
        std::cout << "PASSED"
                  << " (result = " << actual << ")"
                  << std::endl;
        return true;
    }

    std::cout << "FAILED"
              << " (expected = " << expected
              << ", actual = " << actual << ")"
              << std::endl;

    return false;
}

// --------------------------------------------------
// Main testbench
// --------------------------------------------------

int sc_main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;

    std::cout << "\n";
    std::cout << "========================================\n";
    std::cout << " DCP Transmission Operations Testbench\n";
    std::cout << "========================================\n\n";

    int passed_tests = 0;
    int total_tests = 0;

    // ==================================================
    // TEST 1: calculate_pixel_min()
    // ==================================================

    std::cout << "[TEST 1] calculate_pixel_min()\n";

    RGBPixel pixel{100, 50, 25};

    const pixel_t airlight_b = 200;
    const pixel_t airlight_g = 100;
    const pixel_t airlight_r = 50;

    const dark_min_t pixel_min =
        calculate_pixel_min(
            pixel,
            airlight_b,
            airlight_g,
            airlight_r
        );

    ++total_tests;

    if (check_result(
            "Normalized pixel minimum",
            pixel_min,
            128
        ))
    {
        ++passed_tests;
    }

    std::cout << std::endl;

    // ==================================================
    // TEST 2: calculate_pixel_min() with zero airlight
    // ==================================================

    std::cout << "[TEST 2] calculate_pixel_min() - zero airlight\n";

    RGBPixel pixel_zero_test{100, 50, 25};

    const dark_min_t pixel_min_zero =
        calculate_pixel_min(
            pixel_zero_test,
            0,
            0,
            0
        );

    ++total_tests;

    if (check_result(
            "Zero airlight handling",
            pixel_min_zero,
            4095
        ))
    {
        ++passed_tests;
    }

    std::cout << std::endl;

    // ==================================================
    // TEST 3: calculate_local_min()
    // ==================================================

    std::cout << "[TEST 3] calculate_local_min()\n";

    const std::vector<dark_min_t> window_data = {
        128, 100, 80,
         90,  70, 60
    };

    const dark_min_t local_min =
        calculate_local_min(
            window_data.data(),
            3,  // image width
            2,  // number of rows
            1,  // minimum column
            2   // maximum column
        );

    ++total_tests;

    if (check_result(
            "Local window minimum",
            local_min,
            60
        ))
    {
        ++passed_tests;
    }

    std::cout << std::endl;

    // ==================================================
    // TEST 4: calculate_transmission()
    // ==================================================

    std::cout << "[TEST 4] calculate_transmission()\n";

    const dark_min_t transmission_input = 128;
    const omega_t omega = 243;

    const transmission_t transmission =
        calculate_transmission(
            transmission_input,
            omega
        );

    ++total_tests;

    if (check_result(
            "Transmission calculation",
            transmission,
            134
        ))
    {
        ++passed_tests;
    }

    std::cout << std::endl;

    // ==================================================
    // TEST 5: calculate_transmission() saturation
    // ==================================================

    std::cout << "[TEST 5] calculate_transmission() - saturation\n";

    const dark_min_t maximum_dark_min = 4095;
    const omega_t maximum_omega = 511;

    const transmission_t saturated_transmission =
        calculate_transmission(
            maximum_dark_min,
            maximum_omega
        );

    ++total_tests;

    if (check_result(
            "Negative transmission saturation",
            saturated_transmission,
            -1024
        ))
    {
        ++passed_tests;
    }

    std::cout << std::endl;

    // ==================================================
    // TEST SUMMARY
    // ==================================================

    std::cout << "========================================\n";
    std::cout << " Testbench summary\n";
    std::cout << "========================================\n";

    std::cout << "Passed tests: " << passed_tests
              << " / " << total_tests << std::endl;

    if (passed_tests == total_tests) {
        std::cout << "\nALL TESTS PASSED!\n";
    }
    else {
        std::cout << "\nSOME TESTS FAILED!\n";
    }

    std::cout << "========================================\n";

    return (passed_tests == total_tests) ? 0 : 1;
}
