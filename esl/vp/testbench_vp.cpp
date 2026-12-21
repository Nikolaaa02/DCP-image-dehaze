#include "vp.h"

#include <systemc>
#include <cstdint>
#include <iostream>
#include <string>

int sc_main(int argc, char* argv[])
{
    const std::string input_path =
        (argc > 1) ? argv[1] : "input.png";

    const std::string output_path =
        (argc > 2) ? argv[2] : "output.png";

    constexpr std::uint64_t DDR_SIZE_BYTES =
        64ULL * 1024ULL * 1024ULL;

    constexpr std::uint64_t BRAM_SIZE_BYTES =
        1ULL * 1024ULL * 1024ULL;

    VP vp("vp",
          input_path,
          output_path,
          DDR_SIZE_BYTES,
          BRAM_SIZE_BYTES);

    sc_core::sc_start();

    std::cout << "Simulation finished." << std::endl;

    return 0;
}
