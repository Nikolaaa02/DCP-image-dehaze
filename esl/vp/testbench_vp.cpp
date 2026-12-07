#include <systemc>
#include <tlm>
#include <tlm_utils/simple_initiator_socket.h>

#include <iostream>
#include <iomanip>

#include "bram.h"


class BRAMTestbench : public sc_core::sc_module
{
public:

    tlm_utils::simple_initiator_socket<BRAMTestbench> socket;

    SC_CTOR(BRAMTestbench) : socket("socket")
    {
        SC_THREAD(run);
    }

private:

    void run()
    {
        tlm::tlm_generic_payload trans;
        sc_core::sc_time delay = sc_core::SC_ZERO_TIME;

        // ---------------------------------
        // 1. WRITE TEST
        // ---------------------------------

        unsigned char write_data[4] = {0x12, 0x34, 0x56, 0x78};

        trans.set_command(tlm::TLM_WRITE_COMMAND);
        trans.set_address(100);
        trans.set_data_ptr(write_data);
        trans.set_data_length(4);
        trans.set_streaming_width(4);
        trans.set_byte_enable_ptr(nullptr);
        trans.set_dmi_allowed(false);
        trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);

        socket->b_transport(trans, delay);
        wait(delay);

        if (trans.is_response_ok())
        {
            std::cout << "WRITE: SUCCESS" << std::endl;
        }
        else
        {
            std::cout << "WRITE: FAILED" << std::endl;
            sc_core::sc_stop();
            return;
        }


        // ---------------------------------
        // 2. READ TEST
        // ---------------------------------

        unsigned char read_data[4] = {0};

        delay = sc_core::SC_ZERO_TIME;

        trans.set_command(tlm::TLM_READ_COMMAND);
        trans.set_address(100);
        trans.set_data_ptr(read_data);
        trans.set_data_length(4);
        trans.set_streaming_width(4);
        trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);

        socket->b_transport(trans, delay);
        wait(delay);

        if (trans.is_response_ok())
        {
            std::cout << "READ: SUCCESS" << std::endl;
        }
        else
        {
            std::cout << "READ: FAILED" << std::endl;
            sc_core::sc_stop();
            return;
        }


        // ---------------------------------
        // 3. DATA CHECK
        // ---------------------------------

        bool data_match = true;

        for (int i = 0; i < 4; i++)
        {
            if (read_data[i] != write_data[i])
            {
                data_match = false;
            }
        }

        if (data_match)
        {
            std::cout << "DATA CHECK: PASS" << std::endl;
        }
        else
        {
            std::cout << "DATA CHECK: FAIL" << std::endl;
        }

        std::cout << "Read data: ";

        for (int i = 0; i < 4; i++)
        {
            std::cout << std::hex
                      << std::setw(2)
                      << std::setfill('0')
                      << static_cast<unsigned int>(read_data[i])
                      << " ";
        }

        std::cout << std::dec << std::endl;


        // ---------------------------------
        // 4. ADDRESS CHECK
        // ---------------------------------

        unsigned char invalid_data[4] = {0};

        delay = sc_core::SC_ZERO_TIME;

        trans.set_command(tlm::TLM_READ_COMMAND);
        trans.set_address(1022);
        trans.set_data_ptr(invalid_data);
        trans.set_data_length(4);
        trans.set_streaming_width(4);
        trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);

        socket->b_transport(trans, delay);

        if (trans.get_response_status() == tlm::TLM_ADDRESS_ERROR_RESPONSE)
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
    BRAM bram("bram", 1024);

    BRAMTestbench tb("tb");

    tb.socket.bind(bram.socket);

    sc_core::sc_start();

    return 0;
}
