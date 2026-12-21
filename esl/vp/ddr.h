#ifndef DDR_H
#define DDR_H

#include <systemc>
#include <cstdint>
#include <tlm>
#include <tlm_utils/multi_passthrough_target_socket.h>
#include <vector>

class DDR : public sc_core::sc_module{

public:

	DDR(sc_core::sc_module_name name,uint64_t size_bytes);

	tlm_utils::multi_passthrough_target_socket<DDR> socket;

private:

	std::vector<unsigned char>  memory;

	void b_transport(int id, tlm::tlm_generic_payload& trans, sc_core::sc_time& delay);
};

#endif
