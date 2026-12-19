#include "interconnect.h"

#include <iostream>
#include <iomanip>

Interconnect::Interconnect(sc_core::sc_module_name name, std::uint64_t ddr_size_bytes)
	:sc_core::sc_module(name), ip_socket("ip_socket"), dma_socket("dma_socket"),
	ddr_socket("ddr_socket"), ddr_size(ddr_size_bytes){

	socket.register_b_transport(this, &Interconnect::b_transport);
}

void Interconnect::b_transport(int id, tlm::tlm_generic_payload& trans, sc_core::sc_time& delay){
	(void)id;

	const uint64_t global_addr = trans.get_address();

	if(global_addr < ddr_size){
		ddr_socket->b_transport(trans, delay);
		return;
	}

	if(global_addr >= IP_BASE && global_addr < IP_BASE + IP_SIZE){
		trans.set_address(global_addr - IP_BASE);

		ip_socket->b_transport(trans, delay);

		trans.set_address(global_addr);

		return;
	}

	if(global_addr >= DMA_BASE && global_addr < DMA_BASE + DMA_SIZE){
		trans.set_address(global_addr - DMA_BASE);

		dma_socket->b_transport(trans, delay);

		trans.set_address(global_addr);
		return;
	}

	std::cerr << "Interconnect: unmapped address 0x"
	          << std::hex << global_addr << std::dec << std::endl;

	trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
}
