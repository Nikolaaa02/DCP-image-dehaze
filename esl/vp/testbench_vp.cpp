#include "interconnect.h"
#include "ddr.h"
#include "dma.h"
#include "datatypes.h"

#include <systemc>
#include <tlm>
#include <tlm_utils/simple_initiator_socket.h>

#include <cstdint>
#include <cstring>
#include <iostream>

using namespace sc_core;
using namespace tlm;

SC_MODULE(DMATestbench)
{
    tlm_utils::simple_initiator_socket<DMATestbench> cfg_socket;

    sc_fifo_in<dcp::RGBPixel> stream_from_dma;
    sc_fifo_out<dcp::transmission_t> stream_to_dma;

    SC_CTOR(DMATestbench)
        : cfg_socket("cfg_socket"),
          stream_from_dma("stream_from_dma"),
          stream_to_dma("stream_to_dma")
    {
        SC_THREAD(run);
    }

    // --------------------------------------------------------
    // Upis u DMA konfiguracioni registar
    // --------------------------------------------------------

    void write_register(
        std::uint64_t address,
        std::uint64_t value,
        unsigned int length)
    {
        unsigned char data[8] = {};

        std::memcpy(data, &value, length);

        tlm_generic_payload trans;
        sc_time delay = SC_ZERO_TIME;

        trans.set_command(TLM_WRITE_COMMAND);
        trans.set_address(address);
        trans.set_data_ptr(data);
        trans.set_data_length(length);
        trans.set_streaming_width(length);
        trans.set_byte_enable_ptr(nullptr);
        trans.set_byte_enable_length(0);
        trans.set_response_status(TLM_INCOMPLETE_RESPONSE);

        cfg_socket->b_transport(trans, delay);

        wait(delay);

        if (!trans.is_response_ok())
        {
            SC_REPORT_ERROR("DMA_TEST",
                            "DMA register write failed");
        }
    }

    // --------------------------------------------------------
    // Čitanje DMA status registra
    // --------------------------------------------------------

    std::uint32_t read_status()
    {
        std::uint32_t status = 0;

        tlm_generic_payload trans;
        sc_time delay = SC_ZERO_TIME;

        trans.set_command(TLM_READ_COMMAND);
        trans.set_address(DMA_REG_STATUS);
        trans.set_data_ptr(
            reinterpret_cast<unsigned char*>(&status)
        );
        trans.set_data_length(4);
        trans.set_streaming_width(4);
        trans.set_byte_enable_ptr(nullptr);
        trans.set_byte_enable_length(0);
        trans.set_response_status(TLM_INCOMPLETE_RESPONSE);

        cfg_socket->b_transport(trans, delay);

        wait(delay);

        if (!trans.is_response_ok())
        {
            SC_REPORT_ERROR("DMA_TEST",
                            "DMA status read failed");
        }

        return status;
    }

    // --------------------------------------------------------
    // Glavni test
    // --------------------------------------------------------

    void run()
    {
        std::cout << "\n===== DMA TEST STARTED =====\n";

        // Testiraćemo dva RGB piksela.
        constexpr std::uint64_t PIXEL_COUNT = 2;

        constexpr std::uint64_t SRC_ADDR = 0;
        constexpr std::uint64_t DST_ADDR = 64;

        constexpr std::uint64_t SRC_SIZE =
            PIXEL_COUNT * sizeof(dcp::RGBPixel);

        constexpr std::uint64_t DST_SIZE =
            PIXEL_COUNT * sizeof(dcp::transmission_t);

        // ----------------------------------------------------
        // 1. Konfiguracija DMA-a
        // ----------------------------------------------------

        write_register(DMA_REG_SRC_ADDR, SRC_ADDR, 8);
        write_register(DMA_REG_SRC_SIZE, SRC_SIZE, 8);

        write_register(DMA_REG_DST_ADDR, DST_ADDR, 8);
        write_register(DMA_REG_DST_SIZE, DST_SIZE, 8);

        std::cout << "DMA configured.\n";

        // ----------------------------------------------------
        // 2. Priprema D2H podataka
        // ----------------------------------------------------

        const dcp::transmission_t test_values[PIXEL_COUNT] =
        {
            128,
            200
        };

        for (std::uint64_t i = 0; i < PIXEL_COUNT; i++)
        {
            stream_to_dma.write(test_values[i]);
        }

        std::cout << "D2H test data prepared.\n";

        // ----------------------------------------------------
        // 3. Pokretanje oba DMA transfera
        // ----------------------------------------------------

        write_register(DMA_REG_START, 0x03, 4);

        std::cout << "H2D and D2H transfers started.\n";

        // ----------------------------------------------------
        // 4. Provera H2D transfera
        // ----------------------------------------------------

        bool h2d_ok = true;

        for (std::uint64_t i = 0; i < PIXEL_COUNT; i++)
        {
            dcp::RGBPixel pixel = stream_from_dma.read();

            std::cout << "Received pixel " << i << ": "
                      << pixel << "\n";

            if (pixel.b != 0 ||
                pixel.g != 0 ||
                pixel.r != 0)
            {
                h2d_ok = false;
            }
        }

        // ----------------------------------------------------
        // 5. Čekanje završetka oba transfera
        // ----------------------------------------------------

        std::uint32_t status = 0;

        do
        {
            wait(1, SC_NS);
            status = read_status();

        } while ((status & 0x03) != 0x03);

        // ----------------------------------------------------
        // 6. Provera rezultata
        // ----------------------------------------------------

        const bool h2d_done = (status & 0x01) != 0;
        const bool d2h_done = (status & 0x02) != 0;

        const bool h2d_error = (status & 0x04) != 0;
        const bool d2h_error = (status & 0x08) != 0;

        std::cout << "\n===== DMA TEST RESULTS =====\n";

        std::cout << "H2D done: " << h2d_done << "\n";
        std::cout << "D2H done: " << d2h_done << "\n";

        std::cout << "H2D error: " << h2d_error << "\n";
        std::cout << "D2H error: " << d2h_error << "\n";

        std::cout << "H2D pixel check: "
                  << (h2d_ok ? "PASS" : "FAIL") << "\n";

        const bool d2h_ok = d2h_done && !d2h_error;

        std::cout << "D2H transfer check: "
                  << (d2h_ok ? "PASS" : "FAIL") << "\n";

        const bool test_passed =
            h2d_done && d2h_done &&
            !h2d_error && !d2h_error &&
            h2d_ok;

        std::cout << "\nOverall result: "
                  << (test_passed ? "PASS" : "FAIL")
                  << "\n";

        std::cout << "===== DMA TEST FINISHED =====\n";

        sc_stop();
    }
};

// ------------------------------------------------------------
// SystemC top-level
// ------------------------------------------------------------

int sc_main(int argc, char* argv[])
{
    // DDR memorija: 4096 bajtova.
    DDR ddr("ddr", 4096);

    // DMA modul.
    DMA dma("dma");

    // FIFO baferi.
    sc_fifo<dcp::RGBPixel> input_fifo("input_fifo", 4);
    sc_fifo<dcp::transmission_t> output_fifo("output_fifo", 4);

    // Testbench.
    DMATestbench tb("tb");

    // TLM povezivanje DMA-a i DDR-a.
    dma.ddr_socket.bind(ddr.socket);

    // TLM povezivanje testbencha i DMA kontrolnog interfejsa.
    tb.cfg_socket.bind(dma.cfg_socket);

    // H2D: DMA -> testbench.
    dma.stream_to_ip(input_fifo);
    tb.stream_from_dma(input_fifo);

    // D2H: testbench -> DMA.
    tb.stream_to_dma(output_fifo);
    dma.stream_from_ip(output_fifo);

    sc_start();

    return 0;
}
