#pragma once

#include "formats/texture/texture.h"

namespace formats {

	constexpr int32_t vtf_none = -1;

	constexpr int32_t vtf_rgba8888 = 0;

	constexpr int32_t vtf_abgr8888 = 1;

	constexpr int32_t vtf_rgb888 = 2;

	constexpr int32_t vtf_bgr888 = 3;

	constexpr int32_t vtf_rgb565 = 4;

	constexpr int32_t vtf_i8 = 5;

	constexpr int32_t vtf_ia88 = 6;

	constexpr int32_t vtf_p8 = 7;

	constexpr int32_t vtf_a8 = 8;

	constexpr int32_t vtf_rgb888_bluescreen = 9;

	constexpr int32_t vtf_bgr888_bluescreen = 10;

	constexpr int32_t vtf_argb8888 = 11;

	constexpr int32_t vtf_bgra8888 = 12;

	constexpr int32_t vtf_dxt1 = 13;

	constexpr int32_t vtf_dxt3 = 14;

	constexpr int32_t vtf_dxt5 = 15;

	constexpr int32_t vtf_bgrx8888 = 16;

	constexpr int32_t vtf_bgr565 = 17;

	constexpr int32_t vtf_bgrx5551 = 18;

	constexpr int32_t vtf_bgra4444 = 19;

	constexpr int32_t vtf_dxt1_onebitalpha = 20;

	constexpr int32_t vtf_bgra5551 = 21;

	constexpr int32_t vtf_uv88 = 22;

	constexpr int32_t vtf_uvwq8888 = 23;

	constexpr int32_t vtf_rgba16161616f = 24;

	constexpr int32_t vtf_rgba16161616 = 25;

	constexpr int32_t vtf_uvlx8888 = 26;

	constexpr int32_t vtf_format_count = 27;

	constexpr uint32_t vtf_signature = 0x00465456;

	constexpr uint32_t vtf_flag_envmap = 0x4000;

	constexpr uint32_t vtf_resource_low = 0x01;

	constexpr uint32_t vtf_resource_high = 0x30;

	constexpr int32_t vtf_size_limit = 16384;

	struct vtf_layout {

		int32_t major = 0;
		int32_t minor = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t depth = 1;
		int32_t frames = 1;
		int32_t first_frame = 0;
		int32_t faces = 1;
		int32_t mips = 1;
		int32_t format = vtf_none;
		int32_t low_format = vtf_none;
		int32_t low_width = 0;
		int32_t low_height = 0;
		uint32_t flags = 0;
		float reflectivity [ 3 ] = { };
		float bump_scale = 1.0f;
		uint64_t data_at = 0;
		uint64_t data_end = 0;

	};

	const wchar_t* vtf_format_name ( int32_t format );

	bool vtf_block_format ( int32_t format );

	int32_t vtf_pixel_bytes ( int32_t format );

	uint64_t vtf_level_bytes ( int32_t format, int32_t width, int32_t height );

	int32_t vtf_level_width ( const vtf_layout& layout, int32_t mip );

	int32_t vtf_level_height ( const vtf_layout& layout, int32_t mip );

	int32_t vtf_level_depth ( const vtf_layout& layout, int32_t mip );

	int32_t vtf_surface_count ( const vtf_layout& layout, int32_t mip );

	uint64_t vtf_mip_total ( const vtf_layout& layout, int32_t mip );

	uint64_t vtf_data_total ( const vtf_layout& layout );

	bool read_vtf_layout ( const uint8_t* data, uint64_t size, vtf_layout& out );

	bool vtf_surface_bytes ( const uint8_t* data, uint64_t size, const vtf_layout& layout, int32_t mip, int32_t surface, const uint8_t*& out, uint64_t& length );

	bool decode_vtf_surface ( int32_t format, const uint8_t* data, uint64_t size, int32_t width, int32_t height, texture_image& out, staple::text& problem );

	bool decode_vtf_image ( const uint8_t* data, uint64_t size, const vtf_layout& layout, int32_t mip, int32_t surface, texture_image& out, staple::text& problem );

	void vtf_unpack_pixel ( int32_t format, const uint8_t* source, uint8_t* rgba );

	void decode_bc2_alpha ( const uint8_t* block, uint8_t* rgba );

}