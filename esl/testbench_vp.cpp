#include "cpu.h"
#include "ddr.h"
#include "bram.h"
#include "dma.h"
#include "interconnect.h"
#include "transmission_accelerator.h"

#include <systemc>
#include <cstdint>
#include <iostream>
#include <string>

int sc_main(int argc, char* argv[])
{
    // --------------------------------------------------------
    // 1. Image paths
    // --------------------------------------------------------

    const std::string input_path =
        (argc > 1) ? argv[1] : "input.png";

    const std::string output_path =
        (argc > 2) ? argv[2] : "output.png";

    // --------------------------------------------------------
    // 2. Memory sizes
    // --------------------------------------------------------

    constexpr std::uint64_t DDR_SIZE_BYTES =
        64ULL * 1024ULL * 1024ULL;

    constexpr std::uint64_t BRAM_SIZE_BYTES =
        1ULL * 1024ULL * 1024ULL;

    // --------------------------------------------------------
    // 3. Instantiate modules
    // --------------------------------------------------------

    DDR ddr("ddr", DDR_SIZE_BYTES);

    BRAM bram("bram", BRAM_SIZE_BYTES);

    DMA dma("dma");

    TransmissionAccelerator accelerator("accelerator");

    Interconnect interconnect("interconnect", DDR_SIZE_BYTES);

    CPU cpu(
        "cpu",
        input_path,
        output_path,
        DDR_SIZE_BYTES
    );

    // --------------------------------------------------------
    // 4. Instantiate FIFO buffers
    // --------------------------------------------------------

    sc_core::sc_fifo<dcp::RGBPixel> input_fifo(
        "input_fifo", 16
    );

    sc_core::sc_fifo<dcp::transmission_t> output_fifo(
        "output_fifo", 16
    );

    // --------------------------------------------------------
    // 5. TLM connections
    // --------------------------------------------------------

    // CPU -> Interconnect
    cpu.socket.bind(interconnect.socket);

    // Interconnect -> DDR
    interconnect.ddr_socket.bind(ddr.socket);

    // Interconnect -> Transmission Accelerator
    interconnect.ip_socket.bind(accelerator.control_socket);

    // Interconnect -> DMA
    interconnect.dma_socket.bind(dma.cfg_socket);

    // DMA -> DDR
    dma.ddr_socket.bind(ddr.socket);

    // Transmission Accelerator -> BRAM
    accelerator.bram_socket.bind(bram.socket);

    // --------------------------------------------------------
    // 6. FIFO connections
    // --------------------------------------------------------

    // H2D: DMA -> Transmission Accelerator
    dma.stream_to_ip(input_fifo);
    accelerator.fifo_input(input_fifo);

    // D2H: Transmission Accelerator -> DMA
    accelerator.fifo_output(output_fifo);
    dma.stream_from_ip(output_fifo);

    // --------------------------------------------------------
    // 7. Start simulation
    // --------------------------------------------------------

    std::cout << "\n========================================\n";
    std::cout << " DCP VIRTUAL PLATFORM TESTBENCH\n";
    std::cout << "========================================\n";

    std::cout << "Input image:  " << input_path << "\n";
    std::cout << "Output image: " << output_path << "\n";

    sc_core::sc_start();

    std::cout << "\n========================================\n";
    std::cout << " Simulation finished.\n";
    std::cout << "========================================\n";

    return 0;
}
