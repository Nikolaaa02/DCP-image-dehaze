#include "datatypes.h"
#include "bram.h"
#include "transmission_accelerator.h"
#include "transmission_ops.h"
#include "interconnect.h"

#include <systemc>
#include <tlm>
#include <tlm_utils/simple_initiator_socket.h>

#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>
#include <algorithm>

class AcceleratorTestbench : public sc_core::sc_module
{
public:

    tlm_utils::simple_initiator_socket<AcceleratorTestbench> control_socket;

    sc_core::sc_fifo_out<dcp::RGBPixel> fifo_input;
    sc_core::sc_fifo_in<dcp::transmission_t> fifo_output;

    SC_HAS_PROCESS(AcceleratorTestbench);

    AcceleratorTestbench(sc_core::sc_module_name name)
        : sc_core::sc_module(name),
          control_socket("control_socket"),
          fifo_input("fifo_input"),
          fifo_output("fifo_output")
    {
        SC_THREAD(run_test);
    }

private:

    // -------------------------------------------------
    // Pomocna funkcija za upis kontrolnog registra
    // -------------------------------------------------

    void write_register(std::uint64_t address, std::uint32_t value)
    {
        tlm::tlm_generic_payload trans;
        sc_core::sc_time delay = sc_core::SC_ZERO_TIME;

        trans.set_command(tlm::TLM_WRITE_COMMAND);
        trans.set_address(address);
        trans.set_data_ptr(reinterpret_cast<unsigned char*>(&value));
        trans.set_data_length(sizeof(value));
        trans.set_streaming_width(sizeof(value));
        trans.set_byte_enable_ptr(nullptr);
        trans.set_dmi_allowed(false);
        trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);

        control_socket->b_transport(trans, delay);

        wait(delay);

        if (trans.get_response_status() != tlm::TLM_OK_RESPONSE)
        {
            SC_REPORT_FATAL("AcceleratorTestbench",
                            "Control register write failed");
        }
    }

    // -------------------------------------------------
    // Pomocna funkcija za citanje kontrolnog registra
    // -------------------------------------------------

    std::uint32_t read_register(std::uint64_t address)
    {
        std::uint32_t value = 0;

        tlm::tlm_generic_payload trans;
        sc_core::sc_time delay = sc_core::SC_ZERO_TIME;

        trans.set_command(tlm::TLM_READ_COMMAND);
        trans.set_address(address);
        trans.set_data_ptr(reinterpret_cast<unsigned char*>(&value));
        trans.set_data_length(sizeof(value));
        trans.set_streaming_width(sizeof(value));
        trans.set_byte_enable_ptr(nullptr);
        trans.set_dmi_allowed(false);
        trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);

        control_socket->b_transport(trans, delay);

        wait(delay);

        if (trans.get_response_status() != tlm::TLM_OK_RESPONSE)
        {
            SC_REPORT_FATAL("AcceleratorTestbench",
                            "Control register read failed");
        }

        return value;
    }

    // -------------------------------------------------
    // Glavni test
    // -------------------------------------------------

    void run_test()
    {
        constexpr std::uint32_t width = 3;
        constexpr std::uint32_t height = 3;
        constexpr std::uint32_t radius = 1;

        const dcp::omega_t omega = 243;

        const dcp::pixel_t airlight_b = 100;
        const dcp::pixel_t airlight_g = 100;
        const dcp::pixel_t airlight_r = 100;

        // Ulazna slika 3x3.
        const dcp::pixel_t pixels[height][width] = {
            {100,  80, 60},
            { 40,  20, 10},
            { 50,  70, 90}
        };

        std::cout << std::endl;
        std::cout << "Starting Transmission Accelerator test..."
                  << std::endl;

        // -------------------------------------------------
        // 1. Konfiguracija akceleratora
        // -------------------------------------------------

        write_register(IP_REG_WIDTH, width);
        write_register(IP_REG_HEIGHT, height);

        write_register(IP_REG_AIRLIGHT_B, airlight_b);
        write_register(IP_REG_AIRLIGHT_G, airlight_g);
        write_register(IP_REG_AIRLIGHT_R, airlight_r);

        write_register(IP_REG_OMEGA, omega);
        write_register(IP_REG_RADIUS, radius);

        // -------------------------------------------------
        // 2. Slanje RGB piksela u ulazni FIFO
        // -------------------------------------------------

        for (std::uint32_t y = 0; y < height; ++y)
        {
            for (std::uint32_t x = 0; x < width; ++x)
            {
                const dcp::pixel_t value = pixels[y][x];

                dcp::RGBPixel pixel{
                    value,
                    value,
                    value
                };

                fifo_input.write(pixel);
            }
        }

        // -------------------------------------------------
        // 3. Pokretanje akceleratora
        // -------------------------------------------------

        write_register(IP_REG_CTRL, 1);

        // -------------------------------------------------
        // 4. Racunanje ocekivanih rezultata
        // -------------------------------------------------

        std::vector<dcp::dark_min_t> pixel_minima(width * height);

        for (std::uint32_t y = 0; y < height; ++y)
        {
            for (std::uint32_t x = 0; x < width; ++x)
            {
                const dcp::pixel_t value = pixels[y][x];

                const dcp::RGBPixel pixel{
                    value,
                    value,
                    value
                };

                pixel_minima[y * width + x] =
                    dcp::calculate_pixel_min(
                        pixel,
                        airlight_b,
                        airlight_g,
                        airlight_r
                    );
            }
        }

        std::vector<dcp::transmission_t> expected;

        for (std::uint32_t y = 0; y < height; ++y)
        {
            const std::uint32_t row_min =
                (y > radius) ? y - radius : 0;

            const std::uint32_t row_max =
                std::min(height - 1, y + radius);

            const std::uint32_t rows_count =
                row_max - row_min + 1;

            for (std::uint32_t x = 0; x < width; ++x)
            {
                const std::uint32_t col_min =
                    (x > radius) ? x - radius : 0;

                const std::uint32_t col_max =
                    std::min(width - 1, x + radius);

                const dcp::dark_min_t local_min =
                    dcp::calculate_local_min(
                        pixel_minima.data() + row_min * width,
                        width,
                        rows_count,
                        col_min,
                        col_max
                    );

                expected.push_back(
                    dcp::calculate_transmission(local_min, omega)
                );
            }
        }

        // -------------------------------------------------
        // 5. Prijem rezultata iz izlaznog FIFO-a
        // -------------------------------------------------

        bool results_correct = true;

        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            const dcp::transmission_t result = fifo_output.read();

            std::cout << "Pixel " << i
                      << " | Expected: " << expected[i]
                      << " | Received: " << result
                      << std::endl;

            if (result != expected[i])
            {
                results_correct = false;
            }
        }

        // -------------------------------------------------
        // 6. Provera STATUS registra
        // -------------------------------------------------

        std::uint32_t status = 0;

        for (int i = 0; i < 1000; ++i)
        {
            status = read_register(IP_REG_STATUS);

            // Bit 1 oznacava da je obrada zavrsena.
            if ((status & 0x02) != 0)
            {
                break;
            }

            wait(10, sc_core::SC_NS);
        }

        if ((status & 0x02) == 0)
        {
            SC_REPORT_FATAL("AcceleratorTestbench",
                            "Accelerator did not finish");
        }

        // -------------------------------------------------
        // 7. Konacni rezultat
        // -------------------------------------------------

        if (results_correct)
        {
            std::cout << std::endl;
            std::cout << "[PASS] Transmission Accelerator"
                      << std::endl;
        }
        else
        {
            std::cout << std::endl;
            std::cout << "[FAIL] Transmission Accelerator"
                      << std::endl;
        }

        sc_core::sc_stop();
    }
};

// -------------------------------------------------
// SystemC entry point
// -------------------------------------------------

int sc_main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;

    constexpr std::uint32_t width = 3;
    constexpr std::uint32_t height = 3;
    constexpr std::uint32_t radius = 1;

    constexpr std::uint64_t bram_size =
        (2 * radius + 1) *
        width *
        sizeof(dcp::dark_min_t);

    // BRAM
    BRAM bram("bram", bram_size);

    // Transmission Accelerator
    TransmissionAccelerator accelerator("accelerator");

    // FIFO kanali
    sc_core::sc_fifo<dcp::RGBPixel> input_fifo("input_fifo", 16);

    sc_core::sc_fifo<dcp::transmission_t> output_fifo("output_fifo", 16);

    // Testbench
    AcceleratorTestbench testbench("testbench");

    // Povezivanje akceleratora i BRAM-a
    accelerator.bram_socket.bind(bram.socket);

    // Povezivanje ulaznog i izlaznog FIFO-a
    accelerator.fifo_input(input_fifo);
    accelerator.fifo_output(output_fifo);

    // Povezivanje testbencha i akceleratora
    testbench.control_socket.bind(accelerator.control_socket);

    testbench.fifo_input(input_fifo);
    testbench.fifo_output(output_fifo);

    sc_core::sc_start();

    return 0;
}
