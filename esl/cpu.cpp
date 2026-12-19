#include "cpu.h"
#include "hazeremoval.h"
#include "interconnect.h"

#include <opencv2/imgcodecs.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

using namespace sc_core;
using namespace tlm;
using namespace std;

CPU::CPU(sc_core::sc_module_name name, const std::string& input, const std::string& output, std::uint64_t ddr_size_bytes)
	: sc_core::sc_module(name), socket("socket"), input_path(input), output_path(output), ddr_size(ddr_size_bytes),
	  airlight(0.0, 0.0, 0.0), airlight_b(0), airlight_g(0), airlight_r(0), omega(243), radius(7), guided_radius(60),
	  guided_eps(0.001), t0(0.1), input_ddr_address(0), output_ddr_address(0){

	SC_THREAD(run);
}

bool CPU::transport(tlm::tlm_command command, std::uint64_t address, unsigned char* data, unsigned int length){
	if(data == nullptr ||length == 0)
		return false;

	tlm_generic_payload trans;
	sc_time delay = sc_core::SC_ZERO_TIME;

	trans.set_command(command);
	trans.set_address(address);
	trans.set_data_ptr(data);
	trans.set_data_length(length);
	trans.set_streaming_width(length);
	trans.set_byte_enable_ptr(nullptr);
	trans.set_byte_enable_length(0);
	trans.set_dmi_allowed(false);
	trans.set_response_status(TLM_INCOMPLETE_RESPONSE);

	socket->b_transport(trans, delay);

	wait(delay);

	return trans.is_response_ok();
}


bool CPU::ddr_read(std::uint64_t address, unsigned char* data, unsigned int length){
	return transport(TLM_READ_COMMAND, address, data, length);
}

bool CPU::ddr_write(std::uint64_t address, const unsigned char* data, unsigned int length){
	return transport(TLM_WRITE_COMMAND, address, const_cast<unsigned char*>(data), length);
}

bool CPU::write_register32(std::uint64_t address, std::uint32_t value){
	return transport(TLM_WRITE_COMMAND, address, reinterpret_cast<unsigned char*>(&value), sizeof(value));
}

bool CPU::write_register64(std::uint64_t address, std::uint64_t value){
	return transport(TLM_WRITE_COMMAND, address, reinterpret_cast<unsigned char*>(&value), sizeof(value));
}

bool CPU::read_register32(std::uint64_t address, std::uint32_t& value){
	return transport(TLM_READ_COMMAND, address, reinterpret_cast<unsigned char*>(&value), sizeof(value));
}

bool CPU::load_input_image(){
	input_image = cv::imread(input_path, cv::IMREAD_COLOR);

	if(input_image.empty()){
		cerr << "CPU: Cannot load input image: "
		     << input_path << endl;

		return false;
	}

	if(input_image.type() != CV_8UC3){
		cerr << "CPU: Input image must be CV_8UC3"
		     << endl;

		return false;
	}

	if(!input_image.isContinuous()){
		input_image = input_image.clone();
	}

	cout << "CPU: Input image loaded."
	     << endl;

	cout << "CPU: Width = " << input_image.cols
	     << ", Height = " << input_image.rows
	     << endl;

	return true;
}

bool CPU::calculate_dark_channel_and_airlight(){
	const int rows = input_image.rows;
	const int cols = input_image.cols;
	const int channels = input_image.channels();

	if(input_image.total() < 1000){
		cerr << "CPU: Current get_air_light() implementation "
		     << "requires at least 1000 pixels."
		     << endl;

		return false;
	}

	vector<Pixel> dark_channel_pixels;

	get_dark_channel(&input_image, dark_channel_pixels, rows, cols, channels, static_cast<int>(radius));

	if(dark_channel_pixels.empty()){
		cerr << "CPU: Dark Channel calculation failed."
		     << endl;

		return false;
	}

	cv::Vec3d estimated_airlight(0.0,0.0,0.0);

	get_air_light(&input_image, dark_channel_pixels, &estimated_airlight, rows, cols, channels);

	auto quantize_airlight = [](double value) -> dcp::pixel_t{
		const long rounded = std::llround(value);
		const long saturated = std::clamp(rounded, 0L, 255L);

		return static_cast<dcp::pixel_t>(saturated);
	};

	airlight_b = quantize_airlight(estimated_airlight[0]);
	airlight_g = quantize_airlight(estimated_airlight[1]);
	airlight_r = quantize_airlight(estimated_airlight[2]);

	airlight = cv::Vec3d(static_cast<double>(airlight_b), static_cast<double>(airlight_g), static_cast<double>(airlight_r));

	cout << "CPU: Dark Channel calculated."
	     << endl;

	cout << "CPU: Atmospheric Light (B, G, R) ="
	     << static_cast<int>(airlight_b) << ", "
	     << static_cast<int>(airlight_g) << ", "
	     << static_cast<int>(airlight_r)
	     << endl;

	return true;
}

bool CPU::write_input_image_to_ddr(){
	const std::uint64_t pixel_count = input_image.total();
	const std::uint64_t input_size = pixel_count * sizeof(dcp::RGBPixel);
	const std::uint64_t output_size = pixel_count * sizeof(dcp::transmission_t);

	if(input_size > std::numeric_limits<unsigned int>::max() || output_size > std::numeric_limits<unsigned int>::max()){
		cerr << "CPU: Image is too large for the current DMA model."
		     << endl;

		return false;
	}

	input_ddr_address = 0;
	output_ddr_address = (input_size + 7ULL) & ~std::uint64_t{7};

	if(input_size > ddr_size){
		cerr << "CPU: Input image exceeds DDR capacity"
		     << endl;

		return false;
	}

	if(output_ddr_address > ddr_size || output_size > ddr_size - output_ddr_address){
		cerr << "CPU: Not enough DDR memory for transmission map."
		     << endl;

		return false;
	}

	const bool success = ddr_write(input_ddr_address, input_image.data, static_cast<unsigned int>(input_size));

	if(!success){
		cerr << "CPU: Failed to write input image to DDR."
		     << endl;

		return false;
	}

	cout << "CPU: Input image written to DDR."
	     << endl;

	cout << "CPU: Input address = "
	     << input_ddr_address
	     << ", Output address = "
	     << output_ddr_address
	     << endl;

	return true;
}

bool CPU::execute_transmission_accelerator(){
	const std::uint64_t pixel_count = input_image.total();
	const std::uint64_t input_size = pixel_count * sizeof(dcp::RGBPixel);
	const std::uint64_t output_size = pixel_count * sizeof(dcp::transmission_t);

	//Configure DMA addresses and transfer sizes
	if(!write_register64(ADDR_DMA_SRC_ADDR, input_ddr_address))
		return false;

	if(!write_register64(ADDR_DMA_SRC_SIZE, input_size))
		return false;

	if(!write_register64(ADDR_DMA_DST_ADDR, output_ddr_address))
		return false;

	if(!write_register64(ADDR_DMA_DST_SIZE, output_size))
		return false;

	//Configure Transmission Accelerator
        if(!write_register32(ADDR_WIDTH, input_image.cols))
                return false;

        if(!write_register32(ADDR_HEIGHT, input_image.rows))
                return false;

        if(!write_register32(ADDR_AIRLIGHT_B, airlight_b))
                return false;

        if(!write_register32(ADDR_AIRLIGHT_G, airlight_g))
                return false;

        if(!write_register32(ADDR_AIRLIGHT_R, airlight_r))
                return false;

	if(!write_register32(ADDR_OMEGA, omega))
		return false;

	if(!write_register32(ADDR_RADIUS, radius))
		return false;

	//Start D2H first
	cout << "CPU: Starting D2H DMA..."
	     << endl;

	if(!write_register32(ADDR_DMA_START, 0x02))
		return false;

	//Start Transmission Accelerator
	cout << "CPU: Starting Transmission Accelerator..."
	     << endl;

	if(!write_register32(ADDR_CTRL, 0x01))
		return false;

	//Start H2D
	cout << "CPU: Starting H2D DMA..."
	     << endl;

	if(!write_register32(ADDR_DMA_START, 0x01))
		return false;

	//Poll accelerator and DMA status registers
	bool accelerator_done = false;
	bool h2d_done = false;
	bool d2h_done = false;

	while(!accelerator_done || !h2d_done || !d2h_done){
		std::uint32_t accelerator_status = 0;
		std::uint32_t dma_status = 0;

		if(!read_register32(ADDR_STATUS, accelerator_status))
			return false;

		if(!read_register32(ADDR_DMA_STATUS, dma_status))
			return false;

		if(dma_status & 0x04){
			cerr << "CPU: H2D DMA error."
			     << endl;

			return false;
		}

		if(dma_status & 0x08){
			cerr << "CPU: D2H DMA error."
			     << endl;

			return false;
		}

		accelerator_done = (accelerator_status & 0x02) != 0;

		h2d_done = (dma_status & 0x01) != 0;
		d2h_done = (dma_status & 0x02) != 0;

		if(!accelerator_done || !h2d_done || !d2h_done){
			wait(sc_time(100, SC_NS));
		}
	}

	cout << "CPU: DMA and Transmission Accelerator finished."
	     << endl;

	return true;
}

bool CPU::postprocess_and_save(){
	const int rows = input_image.rows;
	const int cols = input_image.cols;

	const std::uint64_t pixel_count = input_image.total();
	const std::uint64_t output_size = pixel_count * sizeof(dcp::transmission_t);

	vector<dcp::transmission_t> raw_transmission(static_cast<std::size_t>(pixel_count));

	if(!ddr_read(output_ddr_address, reinterpret_cast<unsigned char*>(raw_transmission.data()), static_cast<unsigned int>(output_size))){
		cerr << "CPU: Failed to read transmission map from DDR."
		     << endl;

		return false;
	}

	cv::Mat transmission_map(rows, cols, CV_64FC1);

	for(int y = 0; y < rows; y++){
		double* row_ptr = transmission_map.ptr<double>(y);

		for(int x = 0; x < cols; x++){
			const std::size_t index = static_cast<std::size_t> (y) * cols + x;

			row_ptr[x] = static_cast<double>(raw_transmission[index]) / 256.0;
		}
	}

	cv::Mat guided_transmission;

	guided_filter(&input_image, &transmission_map, &guided_transmission, guided_radius, guided_eps);

	cv::Mat recovered(rows, cols, CV_64FC3);

	recover(&input_image, &guided_transmission, &recovered, &airlight, rows, cols, input_image.channels(), t0);

	cv::Mat output_image(rows, cols, CV_8UC3);

	assign_data(output_image.data, &recovered, rows, cols, input_image.channels());

	if(!cv::imwrite(output_path, output_image)){
		cerr << "CPU: Failed to save output image:"
		     << output_path << endl;

		return false;
	}

	cout << "CPU: Output image saved to "
	     << output_path << endl;

	return true;
}

void CPU::run(){
	cout << "\n========================================="
	     << endl;

        cout << "DCP CPU started"
             << endl;

        cout << "=========================================\n"
             << endl;

	if(!load_input_image()){
		SC_REPORT_FATAL("CPU", "Input image loading failed");
		return;
	}

	if(!calculate_dark_channel_and_airlight()){
		SC_REPORT_FATAL("CPU", "Dark Channel / Airlight failed");
		return;
	}

	if(!write_input_image_to_ddr()){
		SC_REPORT_FATAL("CPU", "DDR input transfer failed");
		return;
	}

	if(!execute_transmission_accelerator()){
		SC_REPORT_FATAL("CPU", "Hardware transmission processing failed");
		return;
	}

	if(!postprocess_and_save()){
		SC_REPORT_FATAL("CPU", "Output postprocessing failed");
		return;
	}

	cout << "\nCPU: DCP processing completed @ "
	     << sc_time_stamp()
	     << endl;

	sc_stop();
}
