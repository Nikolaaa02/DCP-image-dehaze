#include "dma.h"
#include "interconnect.h"

#include <cstring>
#include <iostream>
#include <limits>
#include <vector>

DMA::DMA(sc_core::sc_module_name name):sc_core::sc_module(name), cfg_socket("cfg_socket"), ddr_socket("ddr_socket"),
				       stream_to_ip("stream_to_ip"), stream_from_ip("stream_from_ip"),
				       reg_src_addr(0), reg_src_size(0), reg_dst_addr(0), reg_dst_size(0),
				       h2d_busy(false),d2h_busy(false),h2d_done(false), d2h_done(false),
				       h2d_error(false), d2h_error(false){

	cfg_socket.register_b_transport(this, &DMA::cfg_b_transport);

	SC_THREAD(thread_h2d);
	SC_THREAD(thread_d2h);
}

void DMA::cfg_b_transport(tlm::tlm_generic_payload& trans,sc_core::sc_time& delay){

	const std::uint64_t address = trans.get_address();
	tlm::tlm_command command = trans.get_command();
	unsigned char *data_ptr = trans.get_data_ptr();
	unsigned int data_length = trans.get_data_length();

	if(data_ptr == nullptr || data_length == 0){
		trans.set_response_status(tlm::TLM_GENERIC_ERROR_RESPONSE);
		return;
	}

	if(command == tlm::TLM_WRITE_COMMAND && data_length == 8){
		if(h2d_busy || d2h_busy){
			trans.set_response_status(tlm::TLM_GENERIC_ERROR_RESPONSE);
			return;
		}
		std::uint64_t value = 0;
		std::memcpy(&value, data_ptr, sizeof(value));

		switch(address){

			case DMA_REG_SRC_ADDR:
				reg_src_addr = value;
				break;

			case DMA_REG_SRC_SIZE:
				reg_src_size = value;
				break;

                        case DMA_REG_DST_ADDR:
                                reg_dst_addr = value;
                                break;

                        case DMA_REG_DST_SIZE:
                                reg_dst_size = value;
                                break;

                        default:
                                trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
				return;
		}

		trans.set_response_status(tlm::TLM_OK_RESPONSE);
		delay += sc_core::sc_time(1, sc_core::SC_NS);
		return;
	}

	if(command == tlm::TLM_WRITE_COMMAND && address == DMA_REG_START && data_length == 4){
		std::uint32_t control = 0;
		std::memcpy(&control, data_ptr, sizeof(control));

		if((control & ~0x03u) != 0 || control == 0){
			trans.set_response_status(tlm::TLM_GENERIC_ERROR_RESPONSE);
			return;
		}

		const bool start_h2d = (control & 0x01u) != 0;
		const bool start_d2h = (control & 0x02u) != 0;

		if(start_h2d && h2d_busy){
			trans.set_response_status(tlm::TLM_GENERIC_ERROR_RESPONSE);
			return;
		}

		if(start_d2h && d2h_busy){
			trans.set_response_status(tlm::TLM_GENERIC_ERROR_RESPONSE);
			return;
		}

		if(start_h2d && (reg_src_size == 0 || reg_src_size % sizeof(dcp::RGBPixel) != 0 || reg_src_size > std::numeric_limits<unsigned int>::max())){
			trans.set_response_status(tlm::TLM_GENERIC_ERROR_RESPONSE);
			return;
		}

                if(start_d2h && (reg_dst_size == 0 || reg_dst_size % sizeof(dcp::transmission_t) != 0 || reg_dst_size > std::numeric_limits<unsigned int>::max())){
                        trans.set_response_status(tlm::TLM_GENERIC_ERROR_RESPONSE);
                        return;
                }

		if(start_h2d && start_d2h){
			const std::uint64_t input_pixels = reg_src_size / sizeof(dcp::RGBPixel);
			const std::uint64_t output_pixels = reg_dst_size / sizeof(dcp::transmission_t);

			if(input_pixels != output_pixels){
				trans.set_response_status(tlm::TLM_GENERIC_ERROR_RESPONSE);
				return;
			}
		}

		if(start_h2d){
			h2d_busy = true;
			h2d_done = false;
			h2d_error = false;

			start_h2d_event.notify(sc_core::SC_ZERO_TIME);
		}

		if(start_d2h){
			d2h_busy = true;
			d2h_done = false;
			d2h_error = false;

			start_d2h_event.notify(sc_core::SC_ZERO_TIME);
		}

		trans.set_response_status(tlm::TLM_OK_RESPONSE);
		delay += sc_core::sc_time(1, sc_core::SC_NS);
		return;
	}

	if(address == DMA_REG_STATUS && command == tlm::TLM_READ_COMMAND && data_length == 4){
		std::uint32_t status = 0;

		if(h2d_done)
			status |= 0x01u;

		if(d2h_done)
			status |= 0x02;

		if(h2d_error)
			status |= 0x04;

		if(d2h_error)
			status |= 0x08;

		std::memcpy(data_ptr, &status, sizeof(status));

		trans.set_response_status(tlm::TLM_OK_RESPONSE);
		delay += sc_core::sc_time(1, sc_core::SC_NS);
		return;
	}

	trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
}

bool DMA::ddr_read(std::uint64_t address, unsigned char* data, unsigned int length){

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

	ddr_socket->b_transport(trans, delay);

	wait(delay);

	return trans.is_response_ok();
}

bool DMA::ddr_write(std::uint64_t address,const unsigned char* data, unsigned int length){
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

	ddr_socket->b_transport(trans, delay);

	wait(delay);

	return trans.is_response_ok();
}

void DMA::thread_h2d(){
	while(true){
		wait(start_h2d_event);

		const std::uint64_t address = reg_src_addr;
		const std::uint64_t size = reg_src_size;

		std::vector<unsigned char> buffer(static_cast<std::size_t>(size));

		const bool success = ddr_read(address, buffer.data(), static_cast<unsigned int>(size));

		if(success){
			const std::uint64_t pixel_count = size/sizeof(dcp::RGBPixel);

			for(std::uint64_t i = 0; i < pixel_count; i++){
				const std::size_t offset = static_cast<std::size_t>(i * sizeof(dcp::RGBPixel));

				dcp::RGBPixel pixel;

				pixel.b = buffer[offset + 0];
				pixel.g = buffer[offset + 1];
				pixel.r = buffer[offset + 2];

				stream_to_ip.write(pixel);
			}
		}else{
			std::cerr << name()
				  << ": H2D DDR read failed!"
				  << std::endl;
		}

		h2d_error = !success;
		h2d_busy = false;
		h2d_done = true;
	}
}

void DMA::thread_d2h(){
	while(true){
		wait(start_d2h_event);

		const std::uint64_t address = reg_dst_addr;
		const std::uint64_t size = reg_dst_size;

		std::vector<unsigned char> buffer(static_cast<std::size_t>(size));

		const std::uint64_t pixel_count = size / sizeof(dcp::transmission_t);

		for(std::uint64_t i = 0; i < pixel_count; i++){
			const dcp::transmission_t value = stream_from_ip.read();

			const std::size_t offset = static_cast<std::size_t>(i * sizeof(dcp::transmission_t));

			std::memcpy(&buffer[offset], &value, sizeof(dcp::transmission_t));
		}

		const bool success = ddr_write(address, buffer.data(), static_cast<unsigned int>(size));

		if(!success){
			std::cerr << name()
				  << ": D2H DDR write failed!"
				  << std::endl;
		}

		d2h_error = !success;
		d2h_busy = false;
		d2h_done = true;
	}
}
