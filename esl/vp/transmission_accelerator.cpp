#include "transmission_accelerator.h"
#include "interconnect.h"
#include "transmission_ops.h"

#include <cstring>
#include <iostream>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

TransmissionAccelerator::TransmissionAccelerator(sc_core::sc_module_name name)
	:sc_core::sc_module(name), control_socket("control_socket"), bram_socket("bram_socket"),
	fifo_input("fifo_input"), fifo_output("fifo_output"), airlight_b(0), airlight_g(0), airlight_r(0),
	omega(0), radius(0), busy(false), done(false)
{

	control_socket.register_b_transport(this, &TransmissionAccelerator::control_b_transport);

	SC_THREAD(processing_thread);
}

void TransmissionAccelerator::control_b_transport(tlm::tlm_generic_payload& trans, sc_core::sc_time& delay){

        uint64_t address = trans.get_address();
        tlm::tlm_command command = trans.get_command();
        unsigned char *data_ptr = trans.get_data_ptr();
        unsigned int data_length = trans.get_data_length();

	if(data_ptr == nullptr || data_length != sizeof(std::uint32_t)){
		trans.set_response_status(tlm::TLM_GENERIC_ERROR_RESPONSE);
		return;
	}

	std::uint32_t value = 0;

	if(command == tlm::TLM_WRITE_COMMAND){
		std::memcpy(&value, data_ptr, sizeof(value));

		switch(address){

			case IP_REG_CTRL:

				if((value & 0x01) != 0){
					if(busy){
						trans.set_response_status(tlm::TLM_GENERIC_ERROR_RESPONSE);
						return;
					}
					busy = true;
					done = false;

					start_event.notify(sc_core::SC_ZERO_TIME);
				}

				break;

			case IP_REG_WIDTH:
				image_config.width = value;
				break;

			case IP_REG_HEIGHT:
				image_config.height = value;
				break;

			case IP_REG_AIRLIGHT_B:
				if(value > 255){
					trans.set_response_status(tlm::TLM_GENERIC_ERROR_RESPONSE);
					return;
				}

				airlight_b = static_cast<dcp::pixel_t>(value);
				break;

			case IP_REG_AIRLIGHT_G:
                                if(value > 255){
                                        trans.set_response_status(tlm::TLM_GENERIC_ERROR_RESPONSE);
                                        return;
                                }

                                airlight_g = static_cast<dcp::pixel_t>(value);
                                break;

			case IP_REG_AIRLIGHT_R:
                                if(value > 255){
                                        trans.set_response_status(tlm::TLM_GENERIC_ERROR_RESPONSE);
                                        return;
                                }

                                airlight_r = static_cast<dcp::pixel_t>(value);
                                break;

			case IP_REG_OMEGA:
				omega = static_cast<dcp::omega_t>(value);
				break;

			case IP_REG_RADIUS:
				radius = value;
				break;

			default:
				trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
				return;

		}
	}else if(command == tlm::TLM_READ_COMMAND){

		switch(address){
			case IP_REG_STATUS:
				value = 0;

				if(busy)
					value |= 0x01;

				if(done)
					value |= 0x02;

				std::memcpy(data_ptr, &value, sizeof(value));

				break;

			default:
				trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
				return;
		}

	}else{
		trans.set_response_status(tlm::TLM_COMMAND_ERROR_RESPONSE);
		return;
	}

	delay += sc_core::sc_time(10, sc_core::SC_NS);

	trans.set_response_status(tlm::TLM_OK_RESPONSE);

}

bool TransmissionAccelerator::bram_read(std::uint64_t address, unsigned char* data, unsigned int length){
	if(data == nullptr || length == 0)
		return false;

	tlm::tlm_generic_payload trans;
	sc_core::sc_time delay = sc_core::SC_ZERO_TIME;

	trans.set_command(tlm::TLM_READ_COMMAND);
	trans.set_address(address);
	trans.set_data_ptr(data);
	trans.set_data_length(length);
	trans.set_streaming_width(length);
	trans.set_byte_enable_ptr(nullptr);
	trans.set_dmi_allowed(false);
	trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);

	bram_socket->b_transport(trans, delay);

	wait(delay);

	return trans.is_response_ok();

}

bool TransmissionAccelerator::bram_write(std::uint64_t address, const unsigned char* data, unsigned int length){
	if(data == nullptr || length == 0)
		return false;

        tlm::tlm_generic_payload trans;
        sc_core::sc_time delay = sc_core::SC_ZERO_TIME;

        trans.set_command(tlm::TLM_WRITE_COMMAND);
        trans.set_address(address);
        trans.set_data_ptr(const_cast<unsigned char*>(data));
        trans.set_data_length(length);
        trans.set_streaming_width(length);
        trans.set_byte_enable_ptr(nullptr);
        trans.set_dmi_allowed(false);
        trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);

        bram_socket->b_transport(trans, delay);

        wait(delay);

        return trans.is_response_ok();

}

void TransmissionAccelerator::processing_thread(){
	while(true){
		wait(start_event);

		std::cout << sc_core::sc_time_stamp()
			  << " Tramsmission Accelerator: started"
			  << std::endl;

		process_image();

		busy = false;
		done = true;

		std::cout << sc_core::sc_time_stamp()
			  << " Transmission Accelerator: finished"
			  << std::endl;
	}
}

void TransmissionAccelerator::process_image(){
	const std::uint32_t width = image_config.width;
	const std::uint32_t height = image_config.height;

	const std::uint32_t line_buffer_rows = 2* radius + 1;

	if(width == 0 || height == 0){
		SC_REPORT_FATAL("TransmissionAccelerator", "Invalid image dimension");
		return;
	}

	const std::size_t row_bytes = static_cast<std::size_t>(width) * sizeof(dcp::dark_min_t);

	std::vector<dcp::dark_min_t> input_row(width);

	for(std::uint32_t y = 0; y < height; y++){
		for(std::uint32_t x = 0; x < width; x++){
			dcp::RGBPixel pixel = fifo_input.read();

			input_row[x] = dcp::ops::calculate_pixel_min(pixel, airlight_b, airlight_g, airlight_r);
		}

		const std::uint32_t slot = y % line_buffer_rows;

		const std::uint64_t address = static_cast<std::uint64_t>(slot) * row_bytes;

		if(!bram_write(address, reinterpret_cast<const unsigned char*>(input_row.data()), static_cast<unsigned int>(row_bytes))){
			SC_REPORT_FATAL("TransmissionAccelerator", "BRAM write failed");
			return;
		}

		if(y >= radius){
			process_output_row(y - radius);
		}
	}

	const std::uint32_t first_bottom_row = (height > radius) ? height - radius : 0;

	for(std::uint32_t y = first_bottom_row; y < height; y++){
		process_output_row(y);
	}

}

void TransmissionAccelerator::process_output_row(std::uint32_t output_y){
	const std::uint32_t width = image_config.width;
	const std::uint32_t height = image_config.height;

	const std::uint32_t line_buffer_rows = 2 * radius + 1;

	const std::uint32_t row_min = (output_y > radius) ? output_y - radius : 0;

	const std::uint32_t row_max = std::min(height - 1, output_y + radius);

	const std::uint32_t rows_count = row_max - row_min + 1;

	const std::size_t row_bytes = static_cast<std::size_t>(width) * sizeof(dcp::dark_min_t);

	std::vector<dcp::dark_min_t> window_data(static_cast<std::size_t>(rows_count) * width);

	const std::uint32_t first_slot = row_min % line_buffer_rows;

	const std::uint32_t first_chunk_rows = std::min(rows_count, line_buffer_rows - first_slot);

	const std::size_t first_chunk_bytes = static_cast<std::size_t>(first_chunk_rows) * row_bytes;

	if(!bram_read(static_cast<std::uint64_t>(first_slot) * row_bytes, reinterpret_cast<unsigned char*>(window_data.data()),static_cast<unsigned int>(first_chunk_bytes))){
		SC_REPORT_FATAL("TransmissionAccelerator", "BRAM read failed");
		return;
	}

	const std::uint32_t remaining_rows = rows_count - first_chunk_rows;

	if(remaining_rows > 0){
		const std::size_t second_chunk_bytes = static_cast<std::size_t>(remaining_rows) * row_bytes;

		dcp::dark_min_t* destination = window_data.data() + static_cast<std::size_t>(first_chunk_rows) * width;

		if(!bram_read(0, reinterpret_cast<unsigned char*>(destination), static_cast<unsigned int>(second_chunk_bytes))){
			SC_REPORT_FATAL("TransmissionAccelerator", "BRAM read failed");
			return;
		}
	}

	for(std::uint32_t x = 0; x < width; x++){
		const std::uint32_t col_min = (x > radius) ? x - radius : 0;

		const std::uint32_t col_max = std::min(width - 1, x + radius);

		const dcp::dark_min_t local_min = dcp::ops::calculate_local_min(window_data.data(), width, rows_count, col_min, col_max);

		const dcp::transmission_t transmission = dcp::ops::calculate_transmission(local_min, omega);

		fifo_output.write(transmission);
	}
}
