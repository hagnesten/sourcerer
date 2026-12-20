#pragma once

#include "staple/list/list.h"

namespace optics {

	void encode_png ( const uint8_t* bgra, int32_t width, int32_t height, staple::list < uint8_t >& out );

	bool write_png ( const wchar_t* path, const uint8_t* bgra, int32_t width, int32_t height );

	uint32_t png_crc ( const uint8_t* data, size_t size, uint32_t crc );

	void png_filtered_rows ( const uint8_t* bgra, int32_t width, int32_t height, staple::list < uint8_t >& raw );

	void encode_apng ( const staple::list < staple::list < uint8_t > >& frames, int32_t width, int32_t height, int32_t delay_ms, staple::list < uint8_t >& out );

}