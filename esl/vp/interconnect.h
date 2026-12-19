#ifndef INTERCONNECT_H
#define INTERCONNECT_H

#include <cstdint>
#include <systemc>
#include <tlm>

#include <tlm_utils/multi_passthrough_target_socket.h>
#include <tlm_utils/simple_initiator_socket.h>

//Accelerator base address
constexpr std::uint64_t IP_BASE = 0x40000000ULL;
constexpr std::uint64_t IP_SIZE = 0x100ULL;

//Accelerator register offset
constexpr std::uint64_t IP_REG_CTRL = 0x00ULL;
constexpr std::uint64_t IP_REG_STATUS = 0x04ULL;
constexpr std::uint64_t IP_REG_WIDTH = 0x08ULL;
constexpr std::uint64_t IP_REG_HEIGHT = 0x0CULL;
constexpr std::uint64_t IP_REG_AIRLIGHT_B = 0x10ULL;
constexpr std::uint64_t IP_REG_AIRLIGHT_G = 0x14ULL;
constexpr std::uint64_t IP_REG_AIRLIGHT_R = 0x18ULL;
constexpr std::uint64_t IP_REG_OMEGA = 0x1CULL;
constexpr std::uint64_t IP_REG_RADIUS = 0x20ULL;

//Absolute Accelerator addresses
constexpr std::uint64_t ADDR_CTRL = IP_BASE + IP_REG_CTRL;
constexpr std::uint64_t ADDR_STATUS = IP_BASE + IP_REG_STATUS;
constexpr std::uint64_t ADDR_WIDTH = IP_BASE + IP_REG_WIDTH;
constexpr std::uint64_t ADDR_HEIGHT = IP_BASE + IP_REG_HEIGHT;
constexpr std::uint64_t ADDR_AIRLIGHT_B = IP_BASE + IP_REG_AIRLIGHT_B;
constexpr std::uint64_t ADDR_AIRLIGHT_G = IP_BASE + IP_REG_AIRLIGHT_G;
constexpr std::uint64_t ADDR_AIRLIGHT_R = IP_BASE + IP_REG_AIRLIGHT_R;
constexpr std::uint64_t ADDR_OMEGA = IP_BASE + IP_REG_OMEGA;
constexpr std::uint64_t ADDR_RADIUS = IP_BASE + IP_REG_RADIUS;

//DMA base address
constexpr std::uint64_t DMA_BASE = 0x40000100ULL;
constexpr std::uint64_t DMA_SIZE = 0x100ULL;

//DMA register offset
constexpr std::uint64_t DMA_REG_SRC_ADDR = 0x00ULL;
constexpr std::uint64_t DMA_REG_SRC_SIZE = 0x08ULL;
constexpr std::uint64_t DMA_REG_DST_ADDR = 0x10ULL;
constexpr std::uint64_t DMA_REG_DST_SIZE = 0x18ULL;
constexpr std::uint64_t DMA_REG_START = 0x20ULL;
constexpr std::uint64_t DMA_REG_STATUS = 0x24ULL;

//Absolute DMA addresses
constexpr std::uint64_t ADDR_DMA_SRC_ADDR = DMA_BASE + DMA_REG_SRC_ADDR;
constexpr std::uint64_t ADDR_DMA_SRC_SIZE = DMA_BASE + DMA_REG_SRC_SIZE;
constexpr std::uint64_t ADDR_DMA_DST_ADDR = DMA_BASE + DMA_REG_DST_ADDR;
constexpr std::uint64_t ADDR_DMA_DST_SIZE = DMA_BASE + DMA_REG_DST_SIZE;
constexpr std::uint64_t ADDR_DMA_START = DMA_BASE + DMA_REG_START;
constexpr std::uint64_t ADDR_DMA_STATUS = DMA_BASE + DMA_REG_STATUS;

//Interconnect
class Interconnect : public sc_core::sc_module{

public:

	tlm_utils::multi_passthrough_target_socket<Interconnect> socket;
	tlm_utils::simple_initiator_socket<Interconnect> ip_socket;
	tlm_utils::simple_initiator_socket<Interconnect> dma_socket;
	tlm_utils::simple_initiator_socket<Interconnect> ddr_socket;

	SC_HAS_PROCESS(Interconnect);

	Interconnect(sc_core::sc_module_name name, std::uint64_t ddr_size_bytes);

private:

	std::uint64_t ddr_size;

	void b_transport(int id, tlm::tlm_generic_payload& trans, sc_core::sc_time& delay);
};

#endif
