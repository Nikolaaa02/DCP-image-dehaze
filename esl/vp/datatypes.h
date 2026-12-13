#ifndef DATATYPES_H
#define DATATYPES_H

#ifndef SC_INCLUDE_FX
#define SC_INCLUDE_FX
#endif

#include <systemc>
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

using normalized_rgb_t = std::uint16_t;
using omega_t = std::uint16_t;
using dark_min_t = std::uint16_t
using transmission_t = std::int16_t;

constexpr int NORMALIZED_RGB_BITS = 15;
constexpr int NORMALIZED_RGB_FRAC = 8;

using normalized_rgb_fx_t = sc_dt::sc_ufixed<15, 7, sc_dt::SC_RND, sc_dt::SC_SAT>;

using pixel_integer_fx_t = sc_dt::sc_ufixed<8, 8, sc_dt::SC_RND, sc_dt::SC_SAT>;

constexpr int OMEGA_BITS = 9;
constexpr int OMEGA_FRAC = 8;

using omega_fx_t = sc_dt::sc_ufixed<9, 1, sc_dt::SC_RND, sc_dt::SC_SAT>;

constexpr int DARK_MIN_BITS = 12;
constexpr int DARK_MIN_FRAC = 8;

using dark_min_fx_t = sc_dt::sc_ufixed<12, 4, sc_dt::SC_RND, sc_dt::SC_SAT>;

constexpr int PRODUCT_BITS = OMEGA_BITS + DARK_MIN_BITS;
constexpr int PRODUCT_FRAC = OMEGA_FRAC + DARK_MIN_FRAC;
constexpr int PRODUCT_IWL = PRODUCT_BITS - PRODUCT_FRAC;

using product_fx_t = sc_dt::sc_ufixed<PRODUCT_BITS, PRODUCT_IWL, sc_dt::SC_RND, sc_dt::SC_SAT>;

constexpr int PRODUCT_ROUNDED_FRAC = TRANSMISSION_FRAC;

constexpr int PRODUCT_ROUNDED_BITS = PRODUCT_BITS - (PRODUCT_FRAC - PRODUCT_ROUNDED_FRAC);

constexpr int PRODUCT_ROUNDED_IWL = PRODUCT_ROUNDED_BITS - PRODUCT_ROUNDED_FRAC;

using product_rounded_fx_t = sc_dt::sc_ufixed<PRODUCT_ROUNDED_BITS, PRODUCT_ROUNDED_IWL, sc_dt::SC_RND, sc_dt::SC_SAT>;

constexpr int TRANSMISSION_INTERMEDIATE_FRAC = PRODUCT_ROUNDED_FRAC;

constexpr int TRANSMISSION_INTERMEDIATE_IWL = PRODUCT_ROUNDED_IWL + 1;

constexpr int TRANSMISSION_INTERMEDIATE_BITS = TRANSMISSION_INTERMEDIATE_IWL + TRANSMISSION_INTERMEDIATE_FRAC;

using transmission_intermediate__fx_t = sc_dt::sc_fixed<TRANSMISSION_INTERMEDIATE_BITS, TRANSMISSION_INTERMEDIATE_IWL, sc_dt::SC_RND, sc_dt::SC_SAT>;

constexpr int TRANSMISSION_BITS = 11;
constexpr int TRANSMISSION_FRAC = 8;

using transmission_fx_t = <sc_dt::sc_fixed<TRANSMISSION_BITS, TRANSMISSION_BITS - TRANSMISSION_FRAC, sc_dt::SC_RND, sc_dt::SC_SAT>;

} // namespace dcp

#endif
