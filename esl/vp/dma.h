#ifndef DMA_H
#define DMA_H

#include "datatypes.h"
#include <systemc>
#include <cstdint>
#include <tlm>
#include <tlm_utils/simple_target_socket.h>
#include <tlm_utils/simple_initiator_socket.h>

class DMA : public sc_core::sc_module{

	public:
		DMA(sc_core::sc_module_name name);

		tlm_utils::simple_target_socket<DMA> cfg_socket;
		tlm_utils::simple_initiator_socket<DMA> ddr_socket;

		sc_core::sc_fifo_out<dcp::RGBPixel> stream_to_ip;
		sc_core::sc_fifo_in<dcp::transmission_t> stream_from_ip;

		SC_HAS_PROCESS(DMA);

	private:

		std::uint64_t reg_src_addr;
		std::uint64_t reg_src_size;
		std::uint64_t reg_dst_addr;
		std::uint64_t reg_dst_size;

		bool h2d_busy;
		bool d2h_busy;
		bool h2d_done;
		bool d2h_done;
		bool h2d_error;
		bool d2h_error;

		sc_core::sc_event start_h2d_event;
		sc_core::sc_event start_d2h_event;

		void cfg_b_transport(tlm::tlm_generic_payload& trans,sc_core::sc_time& delay);

		void thread_h2d();
		void thread_d2h();

		bool ddr_read(std::uint64_t address, unsigned char* data, unsigned int length);
		bool ddr_write(std::uint64_t address, const unsigned char* data, unsigned int length);

};



#endif
