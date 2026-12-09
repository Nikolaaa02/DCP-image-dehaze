#ifndef DATATYPES_H
#define DATATYPES_H

#include <cstdint>
#include <ostream>

namespace dcp{

constexpr std::uint32_t RGB_CHANNELS = 3;

using pixel_t = std::uint8_t;

struct RGBPixel{
	pixel_t b;
	pixel_t g;
	pixel_t r;
};

inline std::ostream& operator<<(std::ostream& os, const RGBPixel& pixel)
{
    os << "RGBPixel(B=" << static_cast<int>(pixel.b)
       << ", G=" << static_cast<int>(pixel.g)
       << ", R=" << static_cast<int>(pixel.r) << ")";

    return os;
}

struct ImageConfig{
	std::uint32_t width = 0;
	std::uint32_t height = 0;
};

constexpr int NORMALIZED_RGB_BITS = 15;
constexpr int NORMALIZED_RGB_FRAC = 8;
using normalized_rgb_t = std::uint16_t;

constexpr int OMEGA_BITS = 9;
constexpr int OMEGA_FRAC = 8;
using omega_t = std::uint16_t;

constexpr int DARK_MIN_BITS = 12;
constexpr int DARK_MIN_FRAC = 8;
using dark_min_t = std::uint16_t;

constexpr int TRANSMISSION_BITS = 11;
constexpr int TRANSMISSION_FRAC = 8;
using transmission_t = std::int16_t;

} // namespace dcp

#endif
