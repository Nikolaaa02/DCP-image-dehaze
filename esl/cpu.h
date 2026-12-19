#ifndef CPU_H
#define CPU_H

#include "datatypes.h"

#include <systemc>
#include <tlm>
#include <tlm_utils/simple_initiator_socket.h>
#include <cstdint>
#include <string>
#include <opencv2/core.hpp>

class CPU : public sc_core::sc_module{

public:

	tlm_utils::simple_initiator_socket<CPU> socket;

	SC_HAS_PROCESS(CPU);

	CPU(sc_core::sc_module_name name, const std::string& input, const std::string& output, std::uint64_t ddr_size_bytes);

private:

	std::string input_path;
	std::string output_path;
	std::uint64_t ddr_size;
	cv::Mat input_image;
	cv::Vec3d airlight;
	dcp::pixel_t airlight_b;
	dcp::pixel_t airlight_g;
	dcp::pixel_t airlight_r;
	dcp::omega_t omega;
	std::uint32_t radius;
	int guided_radius;
	double guided_eps;
	double t0;
	std::uint64_t input_ddr_address;
	std::uint64_t output_ddr_address;

	void run();

	bool load_input_image();
	bool calculate_dark_channel_and_airlight();
	bool write_input_image_to_ddr();

	bool transport(tlm::tlm_command command, std::uint64_t address, unsigned char* data, unsigned int lenght);
	bool ddr_read(std::uint64_t address, unsigned char* data, unsigned int length);
	bool ddr_write(std::uint64_t address, const unsigned char* data, unsigned int length);

	bool write_register32(std::uint64_t address, std::uint32_t value);
	bool write_register64(std::uint64_t address, std::uint64_t value);
	bool read_register32(std::uint64_t address, std::uint32_t& value);

	bool execute_transmission_accelerator();

	bool postprocess_and_save();
};

#endif
