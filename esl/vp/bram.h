#ifndef BRAM_H
#define BRAM_H

#include <systemc>
#include <cstdint>
#include <tlm>
#include <tlm_utils/simple_target_socket.h>
#include <vector>

class BRAM : public sc_core::sc_module{
public:

        BRAM(sc_core::sc_module_name name,uint64_t size_bytes);

        tlm_utils::simple_target_socket<BRAM> socket;

private:

        std::vector<unsigned char>  memory;

        void b_transport(tlm::tlm_generic_payload& trans, sc_core::sc_time& delay);
};

#endif
