#include <systemc>
#include <tlm>
#include <tlm_utils/simple_initiator_socket.h>
#include <iostream>

#include "ddr.h"


SC_MODULE(DDRTestbench)
{
    tlm_utils::simple_initiator_socket<DDRTestbench> socket;

    SC_CTOR(DDRTestbench) : socket("socket")
    {
        SC_THREAD(run);
    }


    void run()
    {
        // Podaci koje zelimo da upisemo u DDR
        unsigned char write_data[4] = {0x12, 0x34, 0x56, 0x78};


        // ------------------------------------------------
        // TEST 1: WRITE
        // ------------------------------------------------

        tlm::tlm_generic_payload write_trans;
        sc_core::sc_time delay = sc_core::SC_ZERO_TIME;

        write_trans.set_command(tlm::TLM_WRITE_COMMAND);
        write_trans.set_address(100);
        write_trans.set_data_ptr(write_data);
        write_trans.set_data_length(4);
        write_trans.set_streaming_width(4);
        write_trans.set_byte_enable_ptr(nullptr);
        write_trans.set_byte_enable_length(0);
        write_trans.set_dmi_allowed(false);
        write_trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);

	 socket->b_transport(write_trans, delay);

        wait(delay);

        delay = sc_core::SC_ZERO_TIME;

        if (write_trans.get_response_status() == tlm::TLM_OK_RESPONSE)
        {
            std::cout << "WRITE: SUCCESS" << std::endl;
        }
        else
        {
            std::cout << "WRITE: FAILED" << std::endl;
        }


        // ------------------------------------------------
        // TEST 2: READ
        // ------------------------------------------------

        unsigned char read_data[4] = {0, 0, 0, 0};

        tlm::tlm_generic_payload read_trans;

        read_trans.set_command(tlm::TLM_READ_COMMAND);
        read_trans.set_address(100);
        read_trans.set_data_ptr(read_data);
        read_trans.set_data_length(4);
        read_trans.set_streaming_width(4);
        read_trans.set_byte_enable_ptr(nullptr);
        read_trans.set_byte_enable_length(0);
        read_trans.set_dmi_allowed(false);
        read_trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);

	socket->b_transport(read_trans, delay);

        wait(delay);

        delay = sc_core::SC_ZERO_TIME;

        if (read_trans.get_response_status() == tlm::TLM_OK_RESPONSE)
        {
            std::cout << "READ: SUCCESS" << std::endl;
        }
        else
        {
            std::cout << "READ: FAILED" << std::endl;
        }


        // Provera da li su procitani podaci identicni upisanim
        bool data_correct = true;

        for (int i = 0; i < 4; i++)
        {
            if (read_data[i] != write_data[i])
            {
                data_correct = false;
            }
        }

        if (data_correct)
        {
            std::cout << "DATA CHECK: PASS" << std::endl;
        }
        else
        {
            std::cout << "DATA CHECK: FAIL" << std::endl;
        }

        // Prikaz procitanih podataka
        std::cout << "Read data: ";

        for (int i = 0; i < 4; i++)
        {
            std::cout << std::hex
                      << static_cast<unsigned int>(read_data[i])
                      << " ";
        }

        std::cout << std::dec << std::endl;


        // ------------------------------------------------
        // TEST 3: Pristup van granica memorije
        // ------------------------------------------------

        unsigned char invalid_data[8] = {0};

        tlm::tlm_generic_payload invalid_trans;

        invalid_trans.set_command(tlm::TLM_READ_COMMAND);
        invalid_trans.set_address(1020);
        invalid_trans.set_data_ptr(invalid_data);
        invalid_trans.set_data_length(8);
        invalid_trans.set_streaming_width(8);
        invalid_trans.set_byte_enable_ptr(nullptr);
        invalid_trans.set_byte_enable_length(0);
        invalid_trans.set_dmi_allowed(false);
        invalid_trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);

        socket->b_transport(invalid_trans, delay);

	if (invalid_trans.get_response_status() == tlm::TLM_ADDRESS_ERROR_RESPONSE)
        {
            std::cout << "ADDRESS CHECK: PASS" << std::endl;
        }
        else
        {
            std::cout << "ADDRESS CHECK: FAIL" << std::endl;
        }


        sc_core::sc_stop();
    }
};


int sc_main(int argc, char* argv[])
{
    // DDR memorija od 1024 bajta
    DDR ddr("ddr", 1024);

    // Testbench koji salje TLM zahteve
    DDRTestbench tb("tb");

    // Povezivanje initiator socket-a sa DDR target socket-om
    tb.socket.bind(ddr.socket);

    sc_core::sc_start();

    return 0;
}
