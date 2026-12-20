#include "browser/tools/stickers/stickers.h"
#include "browser/tools/finish/finish.h"
#include "formats/vmat/vmat.h"
#include "staple/strings/strings.h"
#include "staple/math/math.h"

void browser::sticker_material_path ( const wchar_t* material, staple::writer& out ) {

	out.clear ( );
	out.add ( L"stickers/" ).add ( material ).add ( L".vmat_c" );

}

bool browser::sticker_texture ( const uint8_t* data, uint64_t size, staple::writer& out ) {

	formats::material_info info;

	out.clear ( );

	if ( !formats::read_material ( data, size, info ) )
		return false;

	for ( const formats::material_param& param : info.params ) {

		if ( param.kind != formats::material_param_texture || !staple::same_text ( param.name.get ( ), L"g_tSticker0" ) || param.value.empty ( ) )
			continue;

		out.add ( param.value.get ( ) );

		if ( !staple::ends_with_folded ( param.value.get ( ), L"_c" ) )
			out.add ( L"_c" );

		return true;

	}

	return false;

}

bool browser::sticker_read_look ( const uint8_t* data, uint64_t size, sticker_look& out ) {

	formats::material_info info;

	out.color.clear ( );
	out.mask.clear ( );
	out.effect = sticker_effect_none;

	if ( !formats::read_material ( data, size, info ) )
		return false;

	bool holo = false;
	bool foil = false;

	for ( const formats::material_param& param : info.params ) {

		const wchar_t* name = param.name.get ( );
		bool on = param.kind == formats::material_param_int && staple::same_text ( param.value.get ( ), L"1" );

		if ( staple::same_text ( name, L"g_bHolographicSticker0" ) )
			holo = on;
		else if ( staple::same_text ( name, L"g_bMetallicSticker0" ) || staple::same_text ( name, L"g_bGlitterSticker0" ) )
			foil = foil || on;
		else if ( param.kind == formats::material_param_texture && !param.value.empty ( ) && ( staple::same_text ( name, L"g_tSticker0" ) || ( ( staple::same_text ( name, L"g_tSfxMaskSticker0" ) || staple::same_text ( name, L"g_tHoloSpectrumSticker0" ) ) && !staple::contains_folded ( param.value.get ( ), L"materials/default/" ) ) ) ) {

			staple::writer& target = staple::same_text ( name, L"g_tSticker0" ) ? out.color : ( staple::same_text ( name, L"g_tSfxMaskSticker0" ) ? out.mask : out.spectrum );

			target.add ( param.value.get ( ) );

			if ( !staple::ends_with_folded ( param.value.get ( ), L"_c" ) )
				target.add ( L"_c" );

		}

	}

	out.effect = holo ? sticker_effect_holo : ( foil ? sticker_effect_foil : sticker_effect_none );

	return out.color.size ( ) > 0;

}

void browser::sticker_sample ( const sticker_image& image, float u, float v, float* out ) {

	float x = u * static_cast < float > ( image.width ) - 0.5f;
	float y = v * static_cast < float > ( image.height ) - 0.5f;
	int32_t x0 = math::floor_int ( x );
	int32_t y0 = math::floor_int ( y );
	float fx = x - static_cast < float > ( x0 );
	float fy = y - static_cast < float > ( y0 );

	for ( int32_t c = 0; c < 4; c++ )
		out [ c ] = 0.0f;

	for ( int32_t k = 0; k < 4; k++ ) {

		int32_t sx = staple::clamp ( x0 + ( k & 1 ), 0, image.width - 1 );
		int32_t sy = staple::clamp ( y0 + ( k >> 1 ), 0, image.height - 1 );
		float weight = ( ( k & 1 ) ? fx : 1.0f - fx ) * ( ( k >> 1 ) ? fy : 1.0f - fy );
		const uint8_t* from = image.pixels.data ( ) + ( static_cast < size_t > ( sy ) * static_cast < size_t > ( image.width ) + static_cast < size_t > ( sx ) ) * 4;

		for ( int32_t c = 0; c < 4; c++ )
			out [ c ] += static_cast < float > ( from [ c ] ) * weight;

	}

}

void browser::sticker_place ( const stage::sticker_slot& slot, const sticker_image& image, sticker_frame& out ) {

	float span = sticker_size_factor / staple::max ( slot.scale, 0.001f );
	float aspect = image.height > 0 ? static_cast < float > ( image.width ) / static_cast < float > ( image.height ) : 1.0f;

	out.center [ 0 ] = slot.offset [ 0 ] + sticker_space_origin;
	out.center [ 1 ] = slot.offset [ 1 ] + sticker_space_origin;
	out.span [ 0 ] = aspect >= 1.0f ? span : span * aspect;
	out.span [ 1 ] = aspect >= 1.0f ? span / aspect : span;
	math::sin_cos ( slot.rotation * math::degrees_to_radians, out.sine, out.cosine );

}

bool browser::sticker_lookup ( const sticker_frame& frame, float u, float v, float* place ) {

	float du = u - frame.center [ 0 ];
	float dv = v - frame.center [ 1 ];

	place [ 0 ] = 0.5f - ( du * frame.cosine + dv * frame.sine ) / frame.span [ 0 ];
	place [ 1 ] = ( dv * frame.cosine - du * frame.sine ) / frame.span [ 1 ] + 0.5f;

	return place [ 0 ] >= 0.0f && place [ 0 ] < 1.0f && place [ 1 ] >= 0.0f && place [ 1 ] < 1.0f;

}

void browser::browser::assets_bake_sticker ( const stage::sticker_slot& slot, const sticker_image& image, float wear, const sticker_image* mask, int32_t effect ) {

	const staple::list < float >& projection = assets_model.uv_sets [ 0 ];
	int32_t width = assets_skin_info.width;
	int32_t height = assets_skin_info.height;

	if ( width <= 0 || height <= 0 || image.width <= 0 || image.height <= 0 || projection.count ( ) < assets_model.vertices.count ( ) * 2 )
		return;

	sticker_frame frame;
	uint64_t wanted = 0;

	sticker_place ( slot, image, frame );

	for ( int32_t g = 0; g < assets_model.mesh_groups.count ( ) && g < 64; g++ )
		if ( staple::contains_folded ( assets_model.mesh_groups [ static_cast < size_t > ( g ) ].get ( ), slot.mesh.get ( ) ) )
			wanted |= 1ull << g;

	for ( const formats::model_part& part : assets_model.parts ) {

		if ( !( part.lod_mask & 1u ) || ( wanted && !( part.group_mask & wanted ) ) || !staple::contains_folded ( assets_part_material ( part ), assets_paint_folder.get ( ) ) )
			continue;

		for ( uint32_t t = part.first_index; t + 2 < part.first_index + part.index_count && t + 2 < static_cast < uint32_t > ( assets_model.indices.count ( ) ); t += 3 ) {

			uint32_t corner [ 3 ] = { assets_model.indices [ t ], assets_model.indices [ t + 1 ], assets_model.indices [ t + 2 ] };
			float texel [ 3 ] [ 2 ];
			float projected [ 3 ] [ 2 ];

			for ( int32_t k = 0; k < 3; k++ ) {

				const formats::model_vertex& vertex = assets_model.vertices [ static_cast < size_t > ( corner [ k ] ) ];

				texel [ k ] [ 0 ] = vertex.uv [ 0 ] * static_cast < float > ( width );
				texel [ k ] [ 1 ] = vertex.uv [ 1 ] * static_cast < float > ( height );
				projected [ k ] [ 0 ] = projection [ static_cast < size_t > ( corner [ k ] ) * 2 ];
				projected [ k ] [ 1 ] = projection [ static_cast < size_t > ( corner [ k ] ) * 2 + 1 ];

			}

			float low_u = staple::min ( projected [ 0 ] [ 0 ], staple::min ( projected [ 1 ] [ 0 ], projected [ 2 ] [ 0 ] ) );
			float high_u = staple::max ( projected [ 0 ] [ 0 ], staple::max ( projected [ 1 ] [ 0 ], projected [ 2 ] [ 0 ] ) );
			float low_v = staple::min ( projected [ 0 ] [ 1 ], staple::min ( projected [ 1 ] [ 1 ], projected [ 2 ] [ 1 ] ) );
			float high_v = staple::max ( projected [ 0 ] [ 1 ], staple::max ( projected [ 1 ] [ 1 ], projected [ 2 ] [ 1 ] ) );
			float reach = frame.span [ 0 ] + frame.span [ 1 ];

			if ( high_u < frame.center [ 0 ] - reach || low_u > frame.center [ 0 ] + reach || high_v < frame.center [ 1 ] - reach || low_v > frame.center [ 1 ] + reach )
				continue;

			float area = ( texel [ 1 ] [ 0 ] - texel [ 0 ] [ 0 ] ) * ( texel [ 2 ] [ 1 ] - texel [ 0 ] [ 1 ] ) - ( texel [ 2 ] [ 0 ] - texel [ 0 ] [ 0 ] ) * ( texel [ 1 ] [ 1 ] - texel [ 0 ] [ 1 ] );

			if ( math::abs ( area ) < 1e-6f )
				continue;

			int32_t x0 = math::floor_int ( staple::min ( texel [ 0 ] [ 0 ], staple::min ( texel [ 1 ] [ 0 ], texel [ 2 ] [ 0 ] ) ) );
			int32_t x1 = math::floor_int ( staple::max ( texel [ 0 ] [ 0 ], staple::max ( texel [ 1 ] [ 0 ], texel [ 2 ] [ 0 ] ) ) ) + 1;
			int32_t y0 = math::floor_int ( staple::min ( texel [ 0 ] [ 1 ], staple::min ( texel [ 1 ] [ 1 ], texel [ 2 ] [ 1 ] ) ) );
			int32_t y1 = math::floor_int ( staple::max ( texel [ 0 ] [ 1 ], staple::max ( texel [ 1 ] [ 1 ], texel [ 2 ] [ 1 ] ) ) ) + 1;

			for ( int32_t y = y0; y <= y1; y++ ) {

				for ( int32_t x = x0; x <= x1; x++ ) {

					float px = static_cast < float > ( x ) + 0.5f;
					float py = static_cast < float > ( y ) + 0.5f;
					float w1 = ( ( px - texel [ 0 ] [ 0 ] ) * ( texel [ 2 ] [ 1 ] - texel [ 0 ] [ 1 ] ) - ( texel [ 2 ] [ 0 ] - texel [ 0 ] [ 0 ] ) * ( py - texel [ 0 ] [ 1 ] ) ) / area;
					float w2 = ( ( texel [ 1 ] [ 0 ] - texel [ 0 ] [ 0 ] ) * ( py - texel [ 0 ] [ 1 ] ) - ( px - texel [ 0 ] [ 0 ] ) * ( texel [ 1 ] [ 1 ] - texel [ 0 ] [ 1 ] ) ) / area;
					float w0 = 1.0f - w1 - w2;

					if ( w0 < -sticker_edge_slack || w1 < -sticker_edge_slack || w2 < -sticker_edge_slack )
						continue;

					float u = projected [ 0 ] [ 0 ] * w0 + projected [ 1 ] [ 0 ] * w1 + projected [ 2 ] [ 0 ] * w2;
					float v = projected [ 0 ] [ 1 ] * w0 + projected [ 1 ] [ 1 ] * w1 + projected [ 2 ] [ 1 ] * w2;
					float place [ 2 ];
					float color [ 4 ];

					if ( !sticker_lookup ( frame, u, v, place ) )
						continue;

					sticker_sample ( image, place [ 0 ], place [ 1 ], color );

					int32_t wx = ( ( x % width ) + width ) % width;
					int32_t wy = ( ( y % height ) + height ) % height;
					uint8_t* to = assets_skin_pixels.data ( ) + ( static_cast < size_t > ( wy ) * static_cast < size_t > ( width ) + static_cast < size_t > ( wx ) ) * 4;
					float alpha = staple::clamp ( ( color [ 3 ] - wear * 255.0f ) / sticker_alpha_reach, 0.0f, 1.0f );

					for ( int32_t c = 0; c < 3; c++ )
						to [ c ] = static_cast < uint8_t > ( color [ c ] * alpha + static_cast < float > ( to [ c ] ) * ( 1.0f - alpha ) + 0.5f );

					if ( effect == sticker_effect_none )
						continue;

					float strength = alpha;

					if ( mask && mask->width > 0 ) {

						float masked [ 4 ];

						sticker_sample ( *mask, place [ 0 ], place [ 1 ], masked );
						strength *= masked [ 0 ] / 255.0f;

					}

					float base = effect == sticker_effect_holo ? 0.0f : sticker_effect_split + 0.05f;
					uint8_t coded = static_cast < uint8_t > ( ( base + sticker_effect_span * ( 1.0f - strength ) ) * 255.0f + 0.5f );

					to [ 3 ] = staple::min ( to [ 3 ], coded );

				}

			}

		}

	}

}

bool browser::browser::assets_sticker_shown ( int32_t slot ) {

	if ( slot < 0 || slot >= assets_sticker_slots.count ( ) )
		return false;

	const wchar_t* mesh = assets_sticker_slots [ static_cast < size_t > ( slot ) ].mesh.get ( );
	bool named = false;

	if ( assets_sticker_slots [ static_cast < size_t > ( slot ) ].special.empty ( ) )
		for ( const stage::sticker_slot& other : assets_sticker_slots )
			if ( !other.special.empty ( ) && staple::same_text ( other.mesh.get ( ), mesh ) )
				return false;

	for ( int32_t g = 0; g < assets_model.mesh_groups.count ( ) && g < 64; g++ ) {

		if ( !staple::contains_folded ( assets_model.mesh_groups [ static_cast < size_t > ( g ) ].get ( ), mesh ) )
			continue;

		named = true;

		if ( assets_model_groups & ( 1ull << g ) )
			return true;

	}

	return !named;

}

bool browser::browser::assets_stickers_used ( ) {

	for ( int32_t s = 0; s < assets_sticker_choice.count ( ); s++ )
		if ( assets_sticker_choice [ static_cast < size_t > ( s ) ] >= 0 && assets_sticker_shown ( s ) )
			return true;

	return false;

}

const wchar_t* browser::browser::assets_sticker_target ( ) {

	int32_t first = -1;

	for ( int32_t s = 0; s < assets_sticker_slots.count ( ) && first < 0; s++ )
		if ( assets_sticker_shown ( s ) )
			first = s;

	if ( first < 0 )
		return nullptr;

	const wchar_t* mesh = assets_sticker_slots [ static_cast < size_t > ( first ) ].mesh.get ( );
	uint64_t wanted = 0;

	for ( int32_t g = 0; g < assets_model.mesh_groups.count ( ) && g < 64; g++ )
		if ( staple::contains_folded ( assets_model.mesh_groups [ static_cast < size_t > ( g ) ].get ( ), mesh ) )
			wanted |= 1ull << g;

	for ( const formats::model_part& part : assets_model.parts )
		if ( ( part.lod_mask & 1u ) && ( !wanted || ( part.group_mask & wanted ) ) && !part.material.empty ( ) )
			return part.material.get ( );

	return nullptr;

}

void browser::browser::assets_apply_stickers ( ) {

	bool any = assets_stickers_used ( );
	bool skinned = assets_skin >= 0 && assets_skin < assets_skins.count ( );

	assets_sticker_fx = false;

	if ( !skinned ) {

		assets_skin_pixels.clear ( );
		assets_paint_folder.set ( any ? L"" : assets_weapon_folder.get ( ) );

	}

	if ( !any ) {

		if ( !skinned )
			assets_skin_revision++;

		return;

	}

	if ( skinned )
		assets_compose_skin ( assets_archive.entries [ static_cast < size_t > ( assets_skins [ static_cast < size_t > ( assets_skin ) ] ) ].path.get ( ) );

	if ( !skinned ) {

		const wchar_t* material = assets_sticker_target ( );
		staple::list < uint8_t > bytes;
		staple::text color;

		if ( !material || !assets_read_any ( staple::writer ( ).add ( material ).add ( staple::ends_with_folded ( material, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) || !formats::material_texture ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), color ) )
			return;

		int32_t width = 0;
		int32_t height = 0;

		if ( !assets_texture_bgra ( color.get ( ), sticker_base_limit, assets_skin_pixels, width, height ) )
			return;

		assets_paint_folder.set ( material );
		assets_skin_info = formats::vtex_info ( );
		assets_skin_info.width = width;
		assets_skin_info.height = height;
		assets_skin_info.format = 9;

	}

	if ( assets_skin_info.format != 9 || assets_skin_pixels.empty ( ) )
		return;

	bool fx = false;
	bool spectral = false;

	for ( int32_t k = 0; k < sticker_holo_steps; k++ ) {

		float hue = static_cast < float > ( k ) / static_cast < float > ( sticker_holo_steps );

		for ( int32_t c = 0; c < 3; c++ ) {

			float shifted = hue + static_cast < float > ( 2 - c ) / 3.0f;

			shifted -= math::floor ( shifted );
			assets_holo_palette [ k * 4 + c ] = staple::clamp ( math::abs ( shifted * 6.0f - 3.0f ) - 1.0f, 0.0f, 1.0f );

		}

		assets_holo_palette [ k * 4 + 3 ] = 1.0f;

	}

	for ( int32_t s = 0; s < assets_sticker_slots.count ( ) && s < assets_sticker_choice.count ( ); s++ ) {

		int32_t choice = assets_sticker_choice [ static_cast < size_t > ( s ) ];

		if ( choice < 0 || choice >= assets_catalog.stickers.count ( ) || !assets_sticker_shown ( s ) )
			continue;

		staple::writer path;
		staple::list < uint8_t > bytes;
		sticker_look look;
		sticker_image image;
		sticker_image mask;

		sticker_material_path ( assets_catalog.stickers [ static_cast < size_t > ( choice ) ].material.get ( ), path );

		if ( !assets_read_any ( path.text ( ), bytes ) || !sticker_read_look ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), look ) || !assets_texture_bgra ( look.color.text ( ), sticker_texture_limit, image.pixels, image.width, image.height ) )
			continue;

		if ( look.effect != sticker_effect_none && !fx ) {

			fx = true;

			for ( int32_t i = 3; i < assets_skin_pixels.count ( ); i += 4 )
				assets_skin_pixels [ static_cast < size_t > ( i ) ] = 255;

		}

		bool masked = look.effect != sticker_effect_none && look.mask.size ( ) && assets_texture_bgra ( look.mask.text ( ), sticker_texture_limit, mask.pixels, mask.width, mask.height );
		sticker_image spectrum;

		if ( look.effect == sticker_effect_holo && !spectral && look.spectrum.size ( ) && assets_texture_bgra ( look.spectrum.text ( ), sticker_texture_limit, spectrum.pixels, spectrum.width, spectrum.height ) && spectrum.width > 0 ) {

			for ( int32_t k = 0; k < sticker_holo_steps; k++ ) {

				float color [ 4 ];

				sticker_sample ( spectrum, ( static_cast < float > ( k ) + 0.5f ) / static_cast < float > ( sticker_holo_steps ), 0.5f, color );
				assets_holo_palette [ k * 4 + 0 ] = color [ 2 ] / 255.0f;
				assets_holo_palette [ k * 4 + 1 ] = color [ 1 ] / 255.0f;
				assets_holo_palette [ k * 4 + 2 ] = color [ 0 ] / 255.0f;
				assets_holo_palette [ k * 4 + 3 ] = 1.0f;

			}

			spectral = true;

		}

		assets_bake_sticker ( assets_sticker_slots [ static_cast < size_t > ( s ) ], image, s < assets_sticker_wear.count ( ) ? assets_sticker_wear [ static_cast < size_t > ( s ) ] : 0.0f, masked ? &mask : nullptr, look.effect );

	}

	assets_sticker_fx = fx;
	assets_skin_revision++;

}