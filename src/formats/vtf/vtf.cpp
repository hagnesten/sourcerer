#include "formats/vtf/vtf.h"
#include "formats/model/model.h"
#include "formats/bcn/bcn.h"
#include "staple/math/math.h"
#include "staple/writer/writer.h"

const wchar_t* formats::vtf_format_name ( int32_t format ) {

	const wchar_t* names [ vtf_format_count ] = { L"RGBA8888", L"ABGR8888", L"RGB888", L"BGR888", L"RGB565", L"I8", L"IA88", L"P8", L"A8", L"RGB888 bluescreen", L"BGR888 bluescreen", L"ARGB8888", L"BGRA8888", L"DXT1", L"DXT3", L"DXT5", L"BGRX8888", L"BGR565", L"BGRX5551", L"BGRA4444", L"DXT1 one-bit alpha", L"BGRA5551", L"UV88", L"UVWQ8888", L"RGBA16161616F", L"RGBA16161616", L"UVLX8888" };

	return format >= 0 && format < vtf_format_count ? names [ format ] : L"none";

}

bool formats::vtf_block_format ( int32_t format ) {

	return format == vtf_dxt1 || format == vtf_dxt1_onebitalpha || format == vtf_dxt3 || format == vtf_dxt5;

}

int32_t formats::vtf_pixel_bytes ( int32_t format ) {

	switch ( format ) {

	case vtf_rgba8888:
	case vtf_abgr8888:
	case vtf_argb8888:
	case vtf_bgra8888:
	case vtf_bgrx8888:
	case vtf_uvwq8888:
	case vtf_uvlx8888:
		return 4;

	case vtf_rgb888:
	case vtf_bgr888:
	case vtf_rgb888_bluescreen:
	case vtf_bgr888_bluescreen:
		return 3;

	case vtf_rgb565:
	case vtf_ia88:
	case vtf_bgr565:
	case vtf_bgrx5551:
	case vtf_bgra4444:
	case vtf_bgra5551:
	case vtf_uv88:
		return 2;

	case vtf_i8:
	case vtf_p8:
	case vtf_a8:
		return 1;

	case vtf_rgba16161616f:
	case vtf_rgba16161616:
		return 8;

	default:
		break;

	}

	return 0;

}

uint64_t formats::vtf_level_bytes ( int32_t format, int32_t width, int32_t height ) {

	if ( width <= 0 || height <= 0 )
		return 0;

	if ( vtf_block_format ( format ) ) {

		uint64_t blocks = static_cast < uint64_t > ( ( width + 3 ) / 4 ) * static_cast < uint64_t > ( ( height + 3 ) / 4 );

		return blocks * ( format == vtf_dxt1 || format == vtf_dxt1_onebitalpha ? 8 : 16 );

	}

	return static_cast < uint64_t > ( width ) * static_cast < uint64_t > ( height ) * static_cast < uint64_t > ( vtf_pixel_bytes ( format ) );

}

int32_t formats::vtf_level_width ( const vtf_layout& layout, int32_t mip ) {

	int32_t value = layout.width >> ( mip < 0 ? 0 : ( mip > 30 ? 30 : mip ) );

	return value > 0 ? value : 1;

}

int32_t formats::vtf_level_height ( const vtf_layout& layout, int32_t mip ) {

	int32_t value = layout.height >> ( mip < 0 ? 0 : ( mip > 30 ? 30 : mip ) );

	return value > 0 ? value : 1;

}

int32_t formats::vtf_level_depth ( const vtf_layout& layout, int32_t mip ) {

	int32_t value = layout.depth >> ( mip < 0 ? 0 : ( mip > 30 ? 30 : mip ) );

	return value > 0 ? value : 1;

}

int32_t formats::vtf_surface_count ( const vtf_layout& layout, int32_t mip ) {

	return layout.frames * layout.faces * vtf_level_depth ( layout, mip );

}

uint64_t formats::vtf_mip_total ( const vtf_layout& layout, int32_t mip ) {

	return vtf_level_bytes ( layout.format, vtf_level_width ( layout, mip ), vtf_level_height ( layout, mip ) ) * static_cast < uint64_t > ( vtf_surface_count ( layout, mip ) );

}

uint64_t formats::vtf_data_total ( const vtf_layout& layout ) {

	uint64_t total = 0;

	for ( int32_t mip = 0; mip < layout.mips; mip++ )
		total += vtf_mip_total ( layout, mip );

	return total;

}

bool formats::read_vtf_layout ( const uint8_t* data, uint64_t size, vtf_layout& out ) {

	out = vtf_layout ( );

	if ( !data || size < 64 || read_u32 ( data ) != vtf_signature )
		return false;

	out.major = static_cast < int32_t > ( read_u32 ( data + 4 ) );
	out.minor = static_cast < int32_t > ( read_u32 ( data + 8 ) );

	uint32_t header_size = read_u32 ( data + 12 );

	if ( out.major != 7 || out.minor < 0 || out.minor > 5 || header_size > size )
		return false;

	out.width = static_cast < int32_t > ( read_u16 ( data + 16 ) );
	out.height = static_cast < int32_t > ( read_u16 ( data + 18 ) );
	out.flags = read_u32 ( data + 20 );
	out.frames = static_cast < int32_t > ( read_u16 ( data + 24 ) );
	out.first_frame = static_cast < int32_t > ( read_u16 ( data + 26 ) );

	for ( int32_t k = 0; k < 3; k++ )
		out.reflectivity [ k ] = math::bits_float ( read_u32 ( data + 32 + k * 4 ) );

	out.bump_scale = math::bits_float ( read_u32 ( data + 48 ) );
	out.format = static_cast < int32_t > ( read_u32 ( data + 52 ) );
	out.mips = data [ 56 ];
	out.low_format = static_cast < int32_t > ( read_u32 ( data + 57 ) );
	out.low_width = data [ 61 ];
	out.low_height = data [ 62 ];
	out.depth = out.minor >= 2 && size >= 65 ? static_cast < int32_t > ( read_u16 ( data + 63 ) ) : 1;
	out.frames = out.frames > 0 ? out.frames : 1;
	out.depth = out.depth > 0 ? out.depth : 1;
	out.mips = out.mips > 0 ? out.mips : 1;

	if ( out.width <= 0 || out.height <= 0 || out.width > vtf_size_limit || out.height > vtf_size_limit || out.format < 0 || out.format >= vtf_format_count || out.mips > 16 )
		return false;

	uint64_t low_bytes = out.low_format >= 0 && out.low_format < vtf_format_count ? vtf_level_bytes ( out.low_format, out.low_width, out.low_height ) : 0;

	out.data_at = header_size + low_bytes;

	if ( out.minor >= 3 && size >= 80 ) {

		uint32_t resources = read_u32 ( data + 68 );
		bool found = false;

		for ( uint32_t r = 0; r < resources && r < 32 && 80 + static_cast < uint64_t > ( r + 1 ) * 8 <= size; r++ ) {

			const uint8_t* entry = data + 80 + r * 8;
			uint32_t tag = static_cast < uint32_t > ( entry [ 0 ] ) | ( static_cast < uint32_t > ( entry [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( entry [ 2 ] ) << 16 );

			if ( tag == vtf_resource_high ) {

				out.data_at = read_u32 ( entry + 4 );
				found = true;

			}

		}

		if ( !found && resources )
			return false;

	}

	out.data_end = size;

	if ( out.flags & vtf_flag_envmap ) {

		out.faces = out.minor < 5 && out.first_frame != 0xFFFF ? 7 : 6;

		uint64_t needed = out.data_at + vtf_data_total ( out );

		if ( needed > size ) {

			out.faces = out.faces == 7 ? 6 : 7;

			if ( out.data_at + vtf_data_total ( out ) > size )
				out.faces = 6;

		}

	}

	uint64_t total = vtf_data_total ( out );

	while ( out.mips > 1 && out.data_at + total > size ) {

		out.mips--;
		total = vtf_data_total ( out );

	}

	return out.data_at <= size;

}

bool formats::vtf_surface_bytes ( const uint8_t* data, uint64_t size, const vtf_layout& layout, int32_t mip, int32_t surface, const uint8_t*& out, uint64_t& length ) {

	out = nullptr;
	length = 0;

	if ( mip < 0 || mip >= layout.mips || surface < 0 || surface >= vtf_surface_count ( layout, mip ) )
		return false;

	uint64_t at = layout.data_at;

	for ( int32_t m = layout.mips - 1; m > mip; m-- )
		at += vtf_mip_total ( layout, m );

	length = vtf_level_bytes ( layout.format, vtf_level_width ( layout, mip ), vtf_level_height ( layout, mip ) );
	at += length * static_cast < uint64_t > ( surface );

	if ( !length || at + length > size )
		return false;

	out = data + at;

	return true;

}

void formats::decode_bc2_alpha ( const uint8_t* block, uint8_t* rgba ) {

	for ( int32_t i = 0; i < 16; i++ ) {

		uint32_t nibble = ( block [ i / 2 ] >> ( ( i & 1 ) * 4 ) ) & 15;

		rgba [ i * 4 + 3 ] = static_cast < uint8_t > ( nibble * 17 );

	}

}

void formats::vtf_unpack_pixel ( int32_t format, const uint8_t* s, uint8_t* rgba ) {

	uint32_t word = static_cast < uint32_t > ( s [ 0 ] ) | ( vtf_pixel_bytes ( format ) > 1 ? static_cast < uint32_t > ( s [ 1 ] ) << 8 : 0 );

	rgba [ 0 ] = 0;
	rgba [ 1 ] = 0;
	rgba [ 2 ] = 0;
	rgba [ 3 ] = 255;

	switch ( format ) {

	case vtf_rgba8888:
	case vtf_uvwq8888:
	case vtf_uvlx8888:
		rgba [ 0 ] = s [ 0 ];
		rgba [ 1 ] = s [ 1 ];
		rgba [ 2 ] = s [ 2 ];
		rgba [ 3 ] = s [ 3 ];
		break;

	case vtf_abgr8888:
		rgba [ 3 ] = s [ 0 ];
		rgba [ 2 ] = s [ 1 ];
		rgba [ 1 ] = s [ 2 ];
		rgba [ 0 ] = s [ 3 ];
		break;

	case vtf_argb8888:
		rgba [ 3 ] = s [ 0 ];
		rgba [ 0 ] = s [ 1 ];
		rgba [ 1 ] = s [ 2 ];
		rgba [ 2 ] = s [ 3 ];
		break;

	case vtf_bgra8888:
		rgba [ 2 ] = s [ 0 ];
		rgba [ 1 ] = s [ 1 ];
		rgba [ 0 ] = s [ 2 ];
		rgba [ 3 ] = s [ 3 ];
		break;

	case vtf_bgrx8888:
		rgba [ 2 ] = s [ 0 ];
		rgba [ 1 ] = s [ 1 ];
		rgba [ 0 ] = s [ 2 ];
		break;

	case vtf_rgb888:
	case vtf_rgb888_bluescreen:
		rgba [ 0 ] = s [ 0 ];
		rgba [ 1 ] = s [ 1 ];
		rgba [ 2 ] = s [ 2 ];
		rgba [ 3 ] = format == vtf_rgb888_bluescreen && s [ 0 ] == 0 && s [ 1 ] == 0 && s [ 2 ] == 255 ? 0 : 255;
		break;

	case vtf_bgr888:
	case vtf_bgr888_bluescreen:
		rgba [ 2 ] = s [ 0 ];
		rgba [ 1 ] = s [ 1 ];
		rgba [ 0 ] = s [ 2 ];
		rgba [ 3 ] = format == vtf_bgr888_bluescreen && s [ 0 ] == 255 && s [ 1 ] == 0 && s [ 2 ] == 0 ? 0 : 255;
		break;

	case vtf_rgb565:
		rgba [ 0 ] = static_cast < uint8_t > ( ( word & 31 ) * 255 / 31 );
		rgba [ 1 ] = static_cast < uint8_t > ( ( ( word >> 5 ) & 63 ) * 255 / 63 );
		rgba [ 2 ] = static_cast < uint8_t > ( ( ( word >> 11 ) & 31 ) * 255 / 31 );
		break;

	case vtf_bgr565:
		rgba [ 2 ] = static_cast < uint8_t > ( ( word & 31 ) * 255 / 31 );
		rgba [ 1 ] = static_cast < uint8_t > ( ( ( word >> 5 ) & 63 ) * 255 / 63 );
		rgba [ 0 ] = static_cast < uint8_t > ( ( ( word >> 11 ) & 31 ) * 255 / 31 );
		break;

	case vtf_bgrx5551:
	case vtf_bgra5551:
		rgba [ 2 ] = static_cast < uint8_t > ( ( word & 31 ) * 255 / 31 );
		rgba [ 1 ] = static_cast < uint8_t > ( ( ( word >> 5 ) & 31 ) * 255 / 31 );
		rgba [ 0 ] = static_cast < uint8_t > ( ( ( word >> 10 ) & 31 ) * 255 / 31 );
		rgba [ 3 ] = format == vtf_bgra5551 && !( word & 0x8000 ) ? 0 : 255;
		break;

	case vtf_bgra4444:
		rgba [ 2 ] = static_cast < uint8_t > ( ( word & 15 ) * 17 );
		rgba [ 1 ] = static_cast < uint8_t > ( ( ( word >> 4 ) & 15 ) * 17 );
		rgba [ 0 ] = static_cast < uint8_t > ( ( ( word >> 8 ) & 15 ) * 17 );
		rgba [ 3 ] = static_cast < uint8_t > ( ( ( word >> 12 ) & 15 ) * 17 );
		break;

	case vtf_i8:
	case vtf_p8:
		rgba [ 0 ] = s [ 0 ];
		rgba [ 1 ] = s [ 0 ];
		rgba [ 2 ] = s [ 0 ];
		break;

	case vtf_ia88:
		rgba [ 0 ] = s [ 0 ];
		rgba [ 1 ] = s [ 0 ];
		rgba [ 2 ] = s [ 0 ];
		rgba [ 3 ] = s [ 1 ];
		break;

	case vtf_a8:
		rgba [ 3 ] = s [ 0 ];
		break;

	case vtf_uv88:
		rgba [ 0 ] = s [ 0 ];
		rgba [ 1 ] = s [ 1 ];
		break;

	case vtf_rgba16161616:
		rgba [ 0 ] = s [ 1 ];
		rgba [ 1 ] = s [ 3 ];
		rgba [ 2 ] = s [ 5 ];
		rgba [ 3 ] = s [ 7 ];
		break;

	default:
		break;

	}

}

bool formats::decode_vtf_surface ( int32_t format, const uint8_t* data, uint64_t size, int32_t width, int32_t height, texture_image& out, staple::text& problem ) {

	out = texture_image ( );

	uint64_t needed = vtf_level_bytes ( format, width, height );

	if ( !needed || needed > size || !data ) {

		problem.set ( staple::writer ( ).add ( L"VTF format " ).add ( vtf_format_name ( format ) ).add ( L" is not supported or the data is short." ).text ( ) );

		return false;

	}

	out.width = width;
	out.height = height;

	size_t pixels = static_cast < size_t > ( width ) * static_cast < size_t > ( height );

	if ( format == vtf_rgba16161616f ) {

		out.hdr = true;
		out.rgbaf.resize_raw ( pixels * 4 );

		for ( size_t i = 0; i < pixels * 4; i++ )
			out.rgbaf [ i ] = half_bits_to_float ( read_u16 ( data + i * 2 ) );

		return true;

	}

	out.rgba.resize_raw ( pixels * 4 );

	if ( vtf_block_format ( format ) ) {

		int32_t blocks_x = ( width + 3 ) / 4;
		int32_t blocks_y = ( height + 3 ) / 4;
		int32_t block_bytes = format == vtf_dxt1 || format == vtf_dxt1_onebitalpha ? 8 : 16;

		for ( int32_t by = 0; by < blocks_y; by++ ) {

			for ( int32_t bx = 0; bx < blocks_x; bx++ ) {

				const uint8_t* block = data + ( static_cast < size_t > ( by ) * blocks_x + bx ) * block_bytes;
				uint8_t rgba [ 64 ];

				if ( format == vtf_dxt1 || format == vtf_dxt1_onebitalpha )
					decode_bc1_block ( block, rgba, true );
				else {

					decode_bc1_block ( block + 8, rgba, false );

					if ( format == vtf_dxt3 )
						decode_bc2_alpha ( block, rgba );
					else
						decode_bc3_alpha ( block, rgba, 3 );

				}

				for ( int32_t y = 0; y < 4; y++ ) {

					for ( int32_t x = 0; x < 4; x++ ) {

						int32_t px = bx * 4 + x;
						int32_t py = by * 4 + y;

						if ( px >= width || py >= height )
							continue;

						size_t at = ( static_cast < size_t > ( py ) * width + px ) * 4;

						for ( int32_t k = 0; k < 4; k++ )
							out.rgba [ at + k ] = rgba [ ( y * 4 + x ) * 4 + k ];

					}

				}

			}

		}

		return true;

	}

	int32_t stride = vtf_pixel_bytes ( format );

	for ( size_t i = 0; i < pixels; i++ )
		vtf_unpack_pixel ( format, data + i * stride, out.rgba.data ( ) + i * 4 );

	return true;

}

bool formats::decode_vtf_image ( const uint8_t* data, uint64_t size, const vtf_layout& layout, int32_t mip, int32_t surface, texture_image& out, staple::text& problem ) {

	const uint8_t* bytes = nullptr;
	uint64_t length = 0;

	if ( !vtf_surface_bytes ( data, size, layout, mip, surface, bytes, length ) ) {

		out = texture_image ( );
		problem.set ( L"The VTF image data is shorter than its header says." );

		return false;

	}

	return decode_vtf_surface ( layout.format, bytes, length, vtf_level_width ( layout, mip ), vtf_level_height ( layout, mip ), out, problem );

}