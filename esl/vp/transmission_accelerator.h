#ifndef TRANSMISSION_ACCELERATOR_H
#define TRANSMISSION_ACCELERATOR_H

#include "datatypes.h"
#include <systemc>
#include <cstdint>
#include <tlm>
#include <tlm_utils/simple_initiator_socket.h>
#include <tlm_utils/simple_target_socket.h>

class TransmissionAccelerator:public sc_core::sc_module{

public:

	tlm_utils::simple_target_socket<TransmissionAccelerator> control_socket;
	tlm_utils::simple_initiator_socket<TransmissionAccelerator> bram_socket;

	sc_core::sc_fifo_in<dcp::RGBPixel> fifo_input;
	sc_core::sc_fifo_out<dcp::transmission_t> fifo_output;

	SC_HAS_PROCESS(TransmissionAccelerator);

	TransmissionAccelerator(sc_core::sc_module_name name);

private:

	dcp::ImageConfig image_config;
	dcp::pixel_t airlight_b;
	dcp::pixel_t airlight_g;
	dcp::pixel_t airlight_r;
	dcp::omega_t omega;
	std::uint32_t radius;

	bool busy;
	bool done;

	sc_core::sc_event start_event;

	void control_b_transport(tlm::tlm_generic_payload& trans, sc_core::sc_time& delay);

	void processing_thread();
	void process_image();
	void process_output_row(std::uint32_t output_y);

	bool bram_read(std::uint64_t address, unsigned char* data, unsigned int length);
	bool bram_write(std::uint64_t address, const unsigned char* data, unsigned int length);

};

#endif
