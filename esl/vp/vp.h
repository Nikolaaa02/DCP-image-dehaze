#ifndef VP_H
#define VP_H

#include "datatypes.h"
#include "cpu.h"
#include "ddr.h"
#include "bram.h"
#include "dma.h"
#include "interconnect.h"
#include "transmission_accelerator.h"

#include <systemc>
#include <string>
#include <cstdint>

class VP : public sc_core::sc_module {

public:

	VP(sc_core::sc_module_name name, const std::string& input_path, const std::string& output_path, std::uint64_t ddr_size_bytes, std::uint64_t bram_size_bytes);

private:

	DDR ddr;
	BRAM bram;
	Interconnect interconnect;
	DMA dma;
	TransmissionAccelerator accelerator;
	CPU cpu;

	sc_core::sc_fifo<dcp::RGBPixel> fifo_to_accelerator;
	sc_core::sc_fifo<dcp::transmission_t> fifo_from_accelerator;
};

#endif
