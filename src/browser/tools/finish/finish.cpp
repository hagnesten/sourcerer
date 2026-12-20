#include "browser/tools/finish/finish.h"
#include "formats/vmat/vmat.h"
#include "staple/strings/strings.h"
#include "staple/math/math.h"

const wchar_t* const browser::finish_wear_names [ finish_wear_count ] = { L"Factory New", L"Minimal Wear", L"Field-Tested", L"Well-Worn", L"Battle-Scarred" };

const wchar_t* browser::finish_wear_name ( float wear ) {

	for ( int32_t i = 0; i < finish_wear_count; i++ )
		if ( wear < finish_wear_edges [ i ] || i == finish_wear_count - 1 )
			return finish_wear_names [ i ];

	return finish_wear_names [ 0 ];

}

bool browser::finish_seeded_style ( int32_t style ) {

	return style == 2 || style == 3 || style == 5 || style == 6 || style == 8;

}

void browser::finish_seed_place ( int32_t seed, float& offset_x, float& offset_y, float& turn ) {

	uint32_t state = static_cast < uint32_t > ( seed ) * 2654435761u + 0x9E3779B9u;
	float values [ 3 ] = { };

	for ( float& value : values ) {

		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		value = static_cast < float > ( state & 0xFFFFFF ) / 16777216.0f;

	}

	offset_x = values [ 0 ];
	offset_y = values [ 1 ];
	turn = values [ 2 ] * 360.0f;

}

void browser::finish_sample ( const finish_map& map, float u, float v, float* out ) {

	if ( map.width <= 0 || map.height <= 0 || map.bgra.empty ( ) ) {

		out [ 0 ] = out [ 1 ] = out [ 2 ] = out [ 3 ] = 1.0f;

		return;

	}

	u -= math::floor ( u );
	v -= math::floor ( v );

	int32_t x = staple::clamp ( static_cast < int32_t > ( u * static_cast < float > ( map.width ) ), 0, map.width - 1 );
	int32_t y = staple::clamp ( static_cast < int32_t > ( v * static_cast < float > ( map.height ) ), 0, map.height - 1 );
	const uint8_t* texel = map.bgra.data ( ) + ( static_cast < size_t > ( y ) * static_cast < size_t > ( map.width ) + static_cast < size_t > ( x ) ) * 4;

	out [ 0 ] = texel [ 2 ] / 255.0f;
	out [ 1 ] = texel [ 1 ] / 255.0f;
	out [ 2 ] = texel [ 0 ] / 255.0f;
	out [ 3 ] = texel [ 3 ] / 255.0f;

}

void browser::finish_numbers ( const wchar_t* text, float* out, int32_t count ) {

	int32_t read = 0;

	for ( const wchar_t* at = text ? text : L""; *at && read < count; ) {

		wchar_t piece [ 48 ] = { };
		int32_t n = 0;
		double value = 0.0;

		while ( *at && !( ( *at >= L'0' && *at <= L'9' ) || *at == L'-' || *at == L'.' ) )
			at++;

		while ( *at && ( ( *at >= L'0' && *at <= L'9' ) || *at == L'-' || *at == L'.' || *at == L'e' || *at == L'E' ) && n < 47 )
			piece [ n++ ] = *at++;

		if ( n && staple::parse_real ( piece, value ) )
			out [ read++ ] = static_cast < float > ( value );

	}

}

bool browser::browser::assets_texture_bgra ( const wchar_t* texture, int32_t cap, staple::list < uint8_t >& bgra, int32_t& width, int32_t& height ) {

	bgra.clear ( );
	width = 0;
	height = 0;

	if ( !texture || !*texture )
		return false;

	staple::list < uint8_t > bytes;
	formats::vtex_layout layout;
	formats::texture_image image;
	staple::text problem;

	if ( !assets_read_any ( staple::writer ( ).add ( texture ).add ( staple::ends_with_folded ( texture, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) || !formats::read_vtex_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) )
		return false;

	int32_t mip = 0;

	while ( mip + 1 < layout.info.mips && ( formats::vtex_level_width ( layout, mip ) > cap || formats::vtex_level_height ( layout, mip ) > cap ) )
		mip++;

	if ( !formats::decode_vtex_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, mip, 0, image, problem ) )
		return false;

	formats::texture_display ( image, formats::channel_red | formats::channel_green | formats::channel_blue | formats::channel_alpha, 0.0f, bgra );
	width = image.width;
	height = image.height;

	return bgra.count ( ) >= static_cast < int32_t > ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 4 );

}

bool browser::browser::assets_compose_skin ( const wchar_t* paint ) {

	staple::list < uint8_t > bytes;
	formats::material_info info;

	if ( !assets_read_any ( staple::writer ( ).add ( paint ).add ( staple::ends_with_folded ( paint, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) || !formats::read_material ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), info ) )
		return false;

	const wchar_t* pattern_path = nullptr;
	const wchar_t* wear_path = nullptr;
	const wchar_t* grunge_path = nullptr;
	float scale = 1.0f;
	float turn = 0.0f;
	float offset [ 4 ] = { };
	float colors [ 4 ] [ 4 ] = { { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f, 1.0f } };
	bool colored [ 4 ] = { };

	assets_finish_style = 0;

	for ( const formats::material_param& param : info.params ) {

		const wchar_t* name = param.name.get ( );
		const wchar_t* value = param.value.get ( );
		float number = 0.0f;

		finish_numbers ( value, &number, 1 );

		if ( staple::same_text ( name, L"g_tPattern" ) )
			pattern_path = value;
		else if ( staple::same_text ( name, L"g_tWear" ) )
			wear_path = value;
		else if ( staple::same_text ( name, L"g_tGrunge" ) )
			grunge_path = value;
		else if ( staple::same_text ( name, L"g_flPatternTexCoordScale" ) )
			scale = number > 0.001f ? number : 1.0f;
		else if ( staple::same_text ( name, L"g_flPatternTexCoordRotation" ) )
			turn = number;
		else if ( staple::same_text ( name, L"g_vPatternTexCoordOffset" ) )
			finish_numbers ( value, offset, 4 );
		else if ( staple::same_text ( name, L"F_PAINT_STYLE" ) )
			assets_finish_style = static_cast < int32_t > ( number ) + 1;
		else {

			for ( int32_t k = 0; k < 4; k++ ) {

				wchar_t key [ 16 ] = { L'g', L'_', L'v', L'C', L'o', L'l', L'o', L'r', static_cast < wchar_t > ( L'0' + k ), 0 };

				if ( staple::same_text ( name, key ) ) {

					finish_numbers ( value, colors [ k ], 4 );
					colored [ k ] = true;

				}

			}

		}

	}

	for ( int32_t k = 0; k < 4; k++ )
		if ( colored [ k ] && ( colors [ k ] [ 0 ] > 1.5f || colors [ k ] [ 1 ] > 1.5f || colors [ k ] [ 2 ] > 1.5f ) )
			for ( int32_t c = 0; c < 3; c++ )
				colors [ k ] [ c ] /= 255.0f;

	finish_map pattern;
	finish_map wear;
	finish_map grunge;

	assets_texture_bgra ( pattern_path, finish_pattern_limit, pattern.bgra, pattern.width, pattern.height );
	assets_texture_bgra ( wear_path, finish_mask_limit, wear.bgra, wear.width, wear.height );
	assets_texture_bgra ( grunge_path, finish_mask_limit, grunge.bgra, grunge.width, grunge.height );

	int32_t style = assets_finish_style;
	int32_t width = pattern.width > 0 ? pattern.width : finish_mask_limit;
	int32_t height = pattern.height > 0 ? pattern.height : finish_mask_limit;
	float seed_x = 0.0f;
	float seed_y = 0.0f;
	float seed_turn = 0.0f;

	if ( finish_seeded_style ( style ) )
		finish_seed_place ( assets_finish_seed, seed_x, seed_y, seed_turn );

	float angle = ( turn + seed_turn ) * 3.14159265f / 180.0f;
	float sine = 0.0f;
	float cosine = 1.0f;
	bool masked = style == 1 || ( colored [ 0 ] && style != 7 && style != 9 );
	float amount = staple::clamp ( assets_finish_wear, 0.0f, 1.0f );

	math::sin_cos ( angle, sine, cosine );
	assets_skin_pixels.resize_raw ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 4 );

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < width; x++ ) {

			float u = ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( width );
			float v = ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( height );
			float du = u - 0.5f;
			float dv = v - 0.5f;
			float pu = ( du * cosine - dv * sine ) / scale + 0.5f + offset [ 0 ] + seed_x;
			float pv = ( du * sine + dv * cosine ) / scale + 0.5f + offset [ 1 ] + seed_y;
			float paint [ 4 ] = { };
			float scratch [ 4 ] = { };
			float grime [ 4 ] = { };
			float color [ 3 ] = { };

			finish_sample ( pattern, pu, pv, paint );
			finish_sample ( wear, u, v, scratch );
			finish_sample ( grunge, u, v, grime );

			if ( masked ) {

				for ( int32_t c = 0; c < 3; c++ ) {

					float mixed = colors [ 0 ] [ c ];

					if ( style != 1 ) {

						mixed += ( colors [ 1 ] [ c ] - mixed ) * paint [ 0 ];
						mixed += ( colors [ 2 ] [ c ] - mixed ) * paint [ 1 ];
						mixed += ( colors [ 3 ] [ c ] - mixed ) * paint [ 2 ];

					}

					color [ c ] = mixed;

				}

			} else
				for ( int32_t c = 0; c < 3; c++ )
					color [ c ] = paint [ c ];

			bool bare = scratch [ 0 ] < amount * finish_scratch_reach;
			float dirt = 1.0f - amount * finish_grime_weight * ( 1.0f - grime [ 1 ] );

			for ( int32_t c = 0; c < 3; c++ ) {

				float base = bare ? finish_metal [ c ] * ( 0.7f + 0.3f * grime [ c ] ) : color [ c ] * dirt;

				color [ c ] = staple::clamp ( base, 0.0f, 1.0f );

			}

			uint8_t* out = assets_skin_pixels.data ( ) + ( static_cast < size_t > ( y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x ) ) * 4;

			out [ 0 ] = static_cast < uint8_t > ( color [ 2 ] * 255.0f + 0.5f );
			out [ 1 ] = static_cast < uint8_t > ( color [ 1 ] * 255.0f + 0.5f );
			out [ 2 ] = static_cast < uint8_t > ( color [ 0 ] * 255.0f + 0.5f );
			out [ 3 ] = 255;

		}

	}

	assets_skin_info = formats::vtex_info ( );
	assets_skin_info.width = width;
	assets_skin_info.height = height;
	assets_skin_info.format = 9;
	assets_skin_revision++;

	return pattern.width > 0 || masked;

}