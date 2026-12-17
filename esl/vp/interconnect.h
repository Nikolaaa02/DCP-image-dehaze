#ifndef INTERCONNECT_H
#define INTERCONNECT_H

#include <cstdint>

constexpr std::uint64_t IP_BASE = 0x40000000ULL;
constexpr std::uint64_t IP_SIZE = 0x100ULL;

constexpr std::uint64_t IP_REG_CTRL = 0x00ULL;
constexpr std::uint64_t IP_REG_STATUS = 0x04ULL;
constexpr std::uint64_t IP_REG_WIDTH = 0x08ULL;
constexpr std::uint64_t IP_REG_HEIGHT = 0x0CULL;
constexpr std::uint64_t IP_REG_AIRLIGHT_B = 0x10ULL;
constexpr std::uint64_t IP_REG_AIRLIGHT_G = 0x14ULL;
constexpr std::uint64_t IP_REG_AIRLIGHT_R = 0x18ULL;
constexpr std::uint64_t IP_REG_OMEGA = 0x1CULL;
constexpr std::uint64_t IP_REG_RADIUS = 0x20ULL;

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

#endif
