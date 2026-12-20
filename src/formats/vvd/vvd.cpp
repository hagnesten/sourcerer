#include "formats/vvd/vvd.h"
#include "formats/model/model.h"
#include "staple/math/math.h"

void formats::source_to_view ( const float* source, float* out ) {

	float x = source [ 0 ];
	float y = source [ 1 ];
	float z = source [ 2 ];

	out [ 0 ] = x;
	out [ 1 ] = z;
	out [ 2 ] = -y;

}

void formats::vvd_vertex ( const uint8_t* source, model_vertex& out ) {

	float position [ 3 ];
	float normal [ 3 ];
	int32_t count = source [ 15 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		position [ k ] = math::bits_float ( read_u32 ( source + 16 + k * 4 ) );
		normal [ k ] = math::bits_float ( read_u32 ( source + 28 + k * 4 ) );

	}

	source_to_view ( position, out.position );
	source_to_view ( normal, out.normal );
	out.uv [ 0 ] = math::bits_float ( read_u32 ( source + 40 ) );
	out.uv [ 1 ] = math::bits_float ( read_u32 ( source + 44 ) );

	if ( count < 1 || count > 3 )
		count = 1;

	for ( int32_t k = 0; k < 4; k++ ) {

		out.bones [ k ] = 0;
		out.weights [ k ] = 0.0f;

	}

	for ( int32_t k = 0; k < count; k++ ) {

		out.bones [ k ] = source [ 12 + k ];
		out.weights [ k ] = math::bits_float ( read_u32 ( source + k * 4 ) );

	}

	if ( count == 1 )
		out.weights [ 0 ] = 1.0f;

}

bool formats::read_vvd ( const uint8_t* data, uint64_t size, staple::list < model_vertex >& out, int32_t& lods ) {

	out.clear ( );
	lods = 0;

	if ( !data || size < vvd_header_bytes || read_u32 ( data ) != vvd_signature )
		return false;

	lods = static_cast < int32_t > ( read_u32 ( data + 12 ) );

	uint32_t total = read_u32 ( data + 16 );
	uint32_t fixups = read_u32 ( data + 48 );
	uint64_t fixup_at = read_u32 ( data + 52 );
	uint64_t vertex_at = read_u32 ( data + 56 );

	if ( total > static_cast < uint32_t > ( vvd_vertex_limit ) || vertex_at + static_cast < uint64_t > ( total ) * vvd_vertex_bytes > size )
		return false;

	if ( !fixups ) {

		out.resize ( total );

		for ( uint32_t i = 0; i < total; i++ )
			vvd_vertex ( data + vertex_at + static_cast < uint64_t > ( i ) * vvd_vertex_bytes, out [ i ] );

		return true;

	}

	if ( fixup_at + static_cast < uint64_t > ( fixups ) * vvd_fixup_bytes > size )
		return false;

	for ( uint32_t f = 0; f < fixups; f++ ) {

		const uint8_t* fixup = data + fixup_at + static_cast < uint64_t > ( f ) * vvd_fixup_bytes;
		int32_t lod = static_cast < int32_t > ( read_u32 ( fixup ) );
		uint64_t first = read_u32 ( fixup + 4 );
		uint64_t count = read_u32 ( fixup + 8 );

		if ( lod < 0 )
			continue;

		if ( vertex_at + ( first + count ) * vvd_vertex_bytes > size || out.count ( ) + static_cast < int32_t > ( count ) > vvd_vertex_limit )
			return false;

		for ( uint64_t i = 0; i < count; i++ )
			vvd_vertex ( data + vertex_at + ( first + i ) * vvd_vertex_bytes, out.emplace ( ) );

	}

	return true;

}