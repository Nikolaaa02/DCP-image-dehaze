#ifndef TRANSMISSION_OPS_H
#define TRANSMISSION_OPS_H

#include "datatypes.h"
#include <cstdint>

namespace dcp{

	dark_min_t calculate_pixel_min(const RGBPixel& pixel, pixel_t airlight_b, pixel_t airlight_g, pixel_t airlight_r);

	dark_min_t calculate_local_min(const dark_min_t* window_data, std::uint32_t image_width, std::uint32_t rows_count, std::uint32_t col_min, std::uint32_t col_max);

	transmission_t calculate_transmission(dark_min_t local_min, omega_t omega);
}

#endif
