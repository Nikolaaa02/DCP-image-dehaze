#include "transmission_ops.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace dcp{

	static_assert(NORMALIZED_RGB_FRAC == DARK_MIN_FRAC, "Fractional bits must match.");

namespace{

std::uint64_t max_unsigned_value(int bits){
	return(std::uint64_t{1} << bits) - 1;
}

normalized_rgb_t normalize_channel(pixel_t pixel, pixel_t airlight){
	const std::uint64_t denominator = (airlight == 0) ? 1 : airlight;

	const std::uint64_t numerator = static_cast<std::uint64_t>(pixel) << NORMALIZED_RGB_FRAC;

	const std::uint64_t result = (numerator + denominator / 2) / denominator;

	const std::uint64_t max_value = max_unsigned_value(NORMALIZED_RGB_BITS);

	return static_cast<normalized_rgb_t>(std::min(result, max_value));
}

}

dark_min_t calculate_pixel_min(const RGBPixel& pixel, pixel_t airlight_b, pixel_t airlight_g, pixel_t airlight_r){
	const normalized_rgb_t normalized_b = normalize_channel(pixel.b, airlight_b);

	const normalized_rgb_t normalized_g = normalize_channel(pixel.g, airlight_g);

	const normalized_rgb_t normalized_r = normalize_channel(pixel.r, airlight_r);

	const std::uint64_t min_value = std::min({normalized_b, normalized_g, normalized_r});

	const std::uint64_t max_value = max_unsigned_value(DARK_MIN_BITS);

	return static_cast<dark_min_t>(std::min(min_value, max_value));
}

dark_min_t calculate_local_min(const dark_min_t* window_data, std::uint32_t image_width, std::uint32_t rows_count, std::uint32_t col_min, std::uint32_t col_max){
	dark_min_t min_value = window_data[col_min];

	for(std::uint32_t row = 0; row < rows_count; row++){
		for(std::uint32_t col = col_min; col <= col_max; col++){
			const std::size_t index = static_cast<std::size_t>(row) * image_width + col;

			if(window_data[index] < min_value){
				min_value = window_data[index];
			}
		}

	}
	return min_value;
}

transmission_t calculate_transmission(dark_min_t local_min, omega_t omega){
	const std::uint64_t product = static_cast<std::uint64_t>(omega) * local_min;

	constexpr int PRODUCT_FRAC = OMEGA_FRAC + DARK_MIN_FRAC;
	constexpr int SHIFT = PRODUCT_FRAC - TRANSMISSION_FRAC;

	std::uint64_t product_raw;

	if constexpr(SHIFT > 0){
		product_raw = (product + (std::uint64_t{1} << (SHIFT - 1))) >> SHIFT;
	}else{
		product_raw = product;
	}

	const std::int64_t one = std::int64_t{1} << TRANSMISSION_FRAC;

	const std::int64_t result = one - static_cast<std::int64_t>(product_raw);

	const std::int64_t max_value = (std::int64_t{1} << (TRANSMISSION_BITS - 1)) - 1;

	const std::int64_t min_value = -(std::int64_t{1} << (TRANSMISSION_BITS - 1));

	const std::int64_t saturated = std::max(min_value, std::min(result, max_value));

	return static_cast<transmission_t>(saturated);
}

}
