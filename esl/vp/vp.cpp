#include "vp.h"

VP::VP(sc_core::sc_module_name name, const std::string& input_path, const std::string& output_path, std::uint64_t ddr_size_bytes, std::uint64_t bram_size_bytes)
	: sc_core::sc_module(name), ddr("ddr", ddr_size_bytes), bram("bram", bram_size_bytes), interconnect("interconnect", ddr_size_bytes), dma("dma"),
	  accelerator("accelerator"), cpu("cpu", input_path, output_path, ddr_size_bytes), fifo_to_accelerator("fifo_to_accelerator", 16),
	  fifo_from_accelerator("fifo_from_accelerator", 16){

	cpu.socket.bind(interconnect.socket);
	dma.ddr_socket.bind(interconnect.socket);
	interconnect.ddr_socket.bind(ddr.socket);
	interconnect.ip_socket.bind(accelerator.control_socket);
	interconnect.dma_socket.bind(dma.cfg_socket);
	accelerator.bram_socket.bind(bram.socket);
	dma.stream_to_ip(fifo_to_accelerator);
	accelerator.fifo_input(fifo_to_accelerator);
	accelerator.fifo_output(fifo_from_accelerator);
	dma.stream_from_ip(fifo_from_accelerator);

	SC_REPORT_INFO("VP", "Virtual Platform initialized");
}

