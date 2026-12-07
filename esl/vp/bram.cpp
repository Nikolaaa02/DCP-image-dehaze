#include "bram.h"
#include <cstring>


BRAM::BRAM(sc_core::sc_module_name name, uint64_t size_bytes)
        : sc_core::sc_module(name), socket("socket"), memory(size_bytes, 0){
        socket.register_b_transport(this, &BRAM::b_transport);
}

void BRAM::b_transport(tlm::tlm_generic_payload& trans, sc_core::sc_time& delay){

        uint64_t address = trans.get_address();
        tlm::tlm_command command = trans.get_command();
        unsigned char *data_ptr = trans.get_data_ptr();
        unsigned int data_length = trans.get_data_length();


        if(data_ptr == nullptr || data_length == 0){
                trans.set_response_status(tlm::TLM_GENERIC_ERROR_RESPONSE);
                return;
        }

        uint64_t memory_size = static_cast<uint64_t>(memory.size());

        if(address > memory_size || static_cast<uint64_t>(data_length) > memory_size - address){
                trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
                return;
        }

        unsigned char* memory_ptr = memory.data() + address;

        if(command == tlm::TLM_READ_COMMAND){
                std::memcpy(data_ptr, memory_ptr , data_length);
        }else if(command == tlm::TLM_WRITE_COMMAND){
                std::memcpy(memory_ptr, data_ptr , data_length);
        }else{
                trans.set_response_status(tlm::TLM_COMMAND_ERROR_RESPONSE);
                return;
        }

        delay += sc_core::sc_time(1, sc_core::SC_NS);

       trans.set_response_status(tlm::TLM_OK_RESPONSE);
}
