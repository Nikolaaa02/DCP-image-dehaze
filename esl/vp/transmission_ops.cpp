#include "transmission_ops.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace dcp{

	static_assert(NORMALIZED_RGB_FRAC == DARK_MIN_FRAC, "Fractional bits must match.");

	static_assert(PRODUCT_BITS == 21, "Unexpected product width.");

	static_assert(PRODUCT_FRAC == 16, "Unexpected product fractional width");

namespace{

template <typename Fixed, typename Raw> Fixed from_raw(Raw raw){
	Fixed format = 0;

	const int fractional_bits = format.wl() - format.iwl();

	return Fixed(std::ldexp(static_cast<double>(raw), -fractional_bits));
}

template <typename Fixed> std::int64_t to_raw(const Fixed& value){
	const int fractional_bits = value.wl() - value.iwl();

	const double scaled_value = std::ldexp(value.to_double(), fractional_bits);

	return static_cast<std::int64_t>(std::llround(scaled_value));
}

normalized_rgb_fx_t normalize_channel(pixel_t pixel, pixel_t airlight){
	const pixel_t airlight_safe = (airlight == 0) ? 1 : airlight;

	const pixel_integer_fx_t pixel_value = static_cast<unsigned int>(pixel);

	const pixel_integer_fx_t airlight_value = static_cast<unsigned int>(airlight_safe);

	normalized_rgb_fx_t normalized = pixel_value / airlight_value;

	return normalized;
}

}

dark_min_t calculate_pixel_min(const RGBPixel& pixel, pixel_t airlight_b, pixel_t airlight_g, pixel_t airlight_r){
	const normalized_rgb_fx_t normalized_b = normalize_channel(pixel.b, airlight_b);

	const normalized_rgb_fx_t normalized_g = normalize_channel(pixel.g, airlight_g);

	const normalized_rgb_fx_t normalized_r = normalize_channel(pixel.r, airlight_r);

	const normalized_rgb_fx_t normalized_min = std::min({normalized_b, normalized_g, normalized_r});

	const dark_min_fx_t min_value = normalized_min;

	return static_cast<dark_min_t>(to_raw(min_value));
}

dark_min_t calculate_local_min(const dark_min_t* window_data, std::uint32_t image_width, std::uint32_t rows_count, std::uint32_t col_min, std::uint32_t col_max){
	dark_min_fx_t min_value = from_raw<dark_min_fx_t>(window_data[col_min]);

	for(std::uint32_t row = 0; row < rows_count; row++){
		for(std::uint32_t col = col_min; col <= col_max; col++){
			const std::size_t index = static_cast<std::size_t>(row) * image_width + col;

			const dark_min_fx_t current_value = from_raw<dark_min_fx_t>(window_data[index]);

			if(current_value < min_value){
				min_value = current_value;
			}
		}

	}
	return static_cast<dark_min_t>(to_raw(min_value));
}

transmission_t calculate_transmission(dark_min_t local_min, omega_t omega){
	const omega_fx_t omeag_value = from_raw<omega_fx_t>(omega);

	const dark_min_fx_t local_min_value = from_raw<dark_min_fx_t>(local_min);

	const product_fx_t product = omega_value * local_min_value;

	const product_rounded_fx_t product_rounded = product;

	const transmission_intermediate_fx_t one = 1;

	const transmission_intermediate_fx_t product_signed = product_rounded;

	const transmission_intermediate_fx_t result_wide = one - product_signed;

	const transmission_fx_t result = result_wide;

	return static_cast<transmission_t>(to_raw(result));
}

}
