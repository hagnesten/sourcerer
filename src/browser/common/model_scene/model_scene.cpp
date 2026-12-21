#include "browser/common/model_scene/model_scene.h"
#include "formats/vmat/vmat.h"
#include "formats/vfx_eval/vfx_eval.h"
#include "staple/strings/strings.h"
#include "staple/writer/writer.h"
#include "staple/math/math.h"

bool stage::material_switch ( const formats::material_info& info, const wchar_t* name ) {

	for ( const formats::material_param& param : info.params )
		if ( param.kind == formats::material_param_int && staple::same_text ( param.name.get ( ), name ) )
			return !staple::same_text ( param.value.get ( ), L"0" ) && !param.value.empty ( );

	return false;

}

bool stage::material_cutout ( const formats::material_info& info ) {

	const wchar_t* shader = info.shader.get ( );

	return material_switch ( info, L"F_ALPHA_TEST" ) || material_switch ( info, L"F_TRANSLUCENT" ) || material_switch ( info, L"F_OVERLAY" ) || staple::contains_folded ( shader, L"overlay" ) || staple::contains_folded ( shader, L"decal" ) || staple::contains_folded ( shader, L"foliage" );

}

void stage::read_self_illum ( texture_source& source, const formats::material_info& info, model_texture& out ) {

	if ( !material_switch ( info, L"F_SELF_ILLUM" ) )
		return;

	for ( const formats::material_param& param : info.params ) {

		const wchar_t* name = param.name.get ( );
		float numbers [ 4 ] = { };
		int32_t count = param.kind == formats::material_param_texture ? 0 : staple::parse_reals ( param.value.get ( ), numbers, 4 );

		if ( param.kind == formats::material_param_texture && staple::same_text ( name, L"g_tSelfIllumMask" ) ) {

			if ( source.read_map ( param.value.get ( ), out.maps [ model_illum_map ] ) ) {

				out.flags |= link::scene_flag_self_illum;
				read_illum_sample ( source, param.value.get ( ), out );

			}

		} else if ( staple::same_text ( name, L"g_vSelfIllumTint" ) && count >= 3 ) {

			for ( int32_t k = 0; k < 3; k++ )
				out.illum [ k ] = numbers [ k ];

		} else if ( staple::same_text ( name, L"g_flSelfIllumAlbedoFactor" ) && count >= 1 )
			out.illum [ 3 ] = numbers [ 0 ];
		else if ( staple::same_text ( name, L"g_flSelfIllumBrightness" ) && count >= 1 )
			out.illum [ 4 ] = numbers [ 0 ];
		else if ( staple::same_text ( name, L"g_flSelfIllumScale" ) && count >= 1 )
			out.illum [ 5 ] = numbers [ 0 ];
		else if ( staple::same_text ( name, L"g_vSelfIllumScrollSpeed" ) && count >= 2 ) {

			out.illum [ 6 ] = numbers [ 0 ];
			out.illum [ 7 ] = numbers [ 1 ];

		}

	}

	for ( const formats::material_dynamic& dynamic : info.dynamics ) {

		if ( staple::same_text ( dynamic.name.get ( ), L"g_flSelfIllumBrightness" ) )
			out.illum_brightness_code = dynamic.code;
		else if ( staple::same_text ( dynamic.name.get ( ), L"g_flSelfIllumScale" ) )
			out.illum_scale_code = dynamic.code;

	}

}

void stage::read_illum_sample ( texture_source& source, const wchar_t* texture, model_texture& out ) {

	staple::list < uint8_t > bytes;
	formats::vtex_layout layout;
	formats::texture_image image;
	staple::text problem;

	out.illum_sample.clear ( );
	out.illum_sample_width = 0;
	out.illum_sample_height = 0;

	if ( !source.read_bytes ( staple::writer ( ).add ( texture ).add ( staple::ends_with_folded ( texture, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) || !formats::read_vtex_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) )
		return;

	int32_t mip = 0;

	while ( mip + 1 < layout.info.mips && formats::vtex_level_width ( layout, mip ) > illum_sample_edge )
		mip++;

	if ( !formats::decode_vtex_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, mip, 0, image, problem ) || image.hdr || image.rgba.count ( ) < image.width * image.height * 4 )
		return;

	out.illum_sample.resize ( static_cast < size_t > ( image.width ) * static_cast < size_t > ( image.height ) );

	for ( int32_t i = 0; i < image.width * image.height; i++ )
		out.illum_sample [ static_cast < size_t > ( i ) ] = image.rgba [ static_cast < size_t > ( i ) * 4 ];

	out.illum_sample_width = image.width;
	out.illum_sample_height = image.height;

}

float stage::illum_mask_at ( const model_texture& texture, float u, float v ) {

	if ( texture.illum_sample.empty ( ) || texture.illum_sample_width <= 0 || texture.illum_sample_height <= 0 )
		return 0.0f;

	u -= math::floor ( u );
	v -= math::floor ( v );

	int32_t x = staple::min ( static_cast < int32_t > ( u * static_cast < float > ( texture.illum_sample_width ) ), texture.illum_sample_width - 1 );
	int32_t y = staple::min ( static_cast < int32_t > ( v * static_cast < float > ( texture.illum_sample_height ) ), texture.illum_sample_height - 1 );

	return static_cast < float > ( texture.illum_sample [ static_cast < size_t > ( y ) * static_cast < size_t > ( texture.illum_sample_width ) + static_cast < size_t > ( x ) ] ) / 255.0f;

}

bool stage::illum_animated ( const model_texture& texture ) {

	return ( texture.flags & link::scene_flag_self_illum ) && ( !texture.illum_brightness_code.empty ( ) || !texture.illum_scale_code.empty ( ) || texture.illum [ 6 ] != 0.0f || texture.illum [ 7 ] != 0.0f );

}

void stage::illum_values ( const model_texture& texture, float time, float* out ) {

	for ( int32_t k = 0; k < model_illum_values; k++ )
		out [ k ] = texture.illum [ k ];

	float value = 0.0f;

	if ( !texture.illum_brightness_code.empty ( ) && formats::vfx_evaluate ( texture.illum_brightness_code.data ( ), texture.illum_brightness_code.count ( ), time, value ) )
		out [ 4 ] = value;

	if ( !texture.illum_scale_code.empty ( ) && formats::vfx_evaluate ( texture.illum_scale_code.data ( ), texture.illum_scale_code.count ( ), time, value ) )
		out [ 5 ] = value;

	out [ 6 ] *= time;
	out [ 7 ] *= time;

}

bool stage::send_illum ( link::host& gpu, int32_t slot, const model_texture* texture, float time ) {

	float values [ model_illum_values ] = { };

	if ( !texture || !( texture->flags & link::scene_flag_self_illum ) ) {

		gpu.scene_material_illum ( slot, values );

		return false;

	}

	illum_values ( *texture, time, values );
	gpu.scene_material_illum ( slot, values );

	return illum_animated ( *texture );

}

void stage::send_maps ( link::host& gpu, int32_t slot, const model_texture* texture ) {

	int32_t base_slot = slot * link::scene_map_count;

	for ( int32_t m = 0; m < model_map_count; m++ ) {

		const model_map* map = texture ? &texture->maps [ m ] : nullptr;

		if ( map && !map->pixels.empty ( ) )
			gpu.scene_texture ( base_slot + 1 + m, map->pixels.data ( ), map->width, map->height, map->format );
		else
			gpu.scene_texture ( base_slot + 1 + m, nullptr, 0, 0, 0 );

	}

}

bool stage::material_additive ( const formats::material_info& info ) {

	const wchar_t* shader = info.shader.get ( );

	return material_switch ( info, L"F_ADDITIVE_BLEND" ) || staple::contains_folded ( shader, L"spritecard" ) || staple::contains_folded ( shader, L"csgo_effects" ) || staple::contains_folded ( shader, L"light_shaft" ) || staple::contains_folded ( shader, L"lightshaft" );

}

bool stage::read_material ( texture_source& source, const wchar_t* material, model_texture& out ) {

	out = model_texture ( );
	out.material.set ( material ? material : L"" );

	if ( !material || !*material )
		return false;

	if ( staple::ends_with_folded ( material, L".vmt" ) )
		return read_vmt_material ( source, material, out );

	staple::list < uint8_t > bytes;
	staple::text texture;

	if ( !source.read_bytes ( staple::writer ( ).add ( material ).add ( staple::ends_with_folded ( material, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) )
		return false;

	formats::material_info info;

	if ( formats::read_material ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), info ) ) {

		out.flags |= material_cutout ( info ) ? link::scene_flag_alpha_test : 0;
		out.flags |= material_additive ( info ) ? link::scene_flag_additive : 0;

		const wchar_t* names [ 3 ] [ 2 ] = { { L"g_tNormal", L"g_tNormalRoughness" }, { L"g_tMetalness", L"g_tRoughness" }, { L"g_tAmbientOcclusion", L"g_tAmbientOcclusion" } };
		const int32_t bits [ 3 ] = { link::scene_flag_normal, link::scene_flag_material, link::scene_flag_occlusion };

		for ( int32_t m = 0; m < 3; m++ ) {

			for ( const formats::material_param& param : info.params ) {

				bool first = staple::same_text ( param.name.get ( ), names [ m ] [ 0 ] );
				bool second = staple::same_text ( param.name.get ( ), names [ m ] [ 1 ] );

				if ( ( !first && !second ) || !source.read_map ( param.value.get ( ), out.maps [ m ] ) )
					continue;

				out.flags |= bits [ m ];

				if ( m == 0 && out.maps [ m ].hemi )
					out.flags |= link::scene_flag_hemi;

				if ( m == 0 && out.maps [ m ].format == 5 )
					out.flags |= link::scene_flag_two_channel;

				if ( m == 1 && ( second || out.maps [ m ].format == 4 ) )
					out.flags |= link::scene_flag_rough_only;

				break;

			}

		}

		read_self_illum ( source, info, out );

	}

	if ( !formats::material_texture ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), texture ) )
		return false;

	model_map color;

	if ( !source.read_map ( texture.get ( ), color ) )
		return false;

	out.pixels = staple::move ( color.pixels );
	out.width = color.width;
	out.height = color.height;
	out.format = color.format;

	return true;

}

bool stage::load_vmt ( texture_source& source, const wchar_t* path, formats::vmt_material& out ) {

	staple::list < uint8_t > bytes;

	if ( !source.read_bytes ( path, bytes ) || !formats::parse_vmt ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), out ) )
		return false;

	for ( int32_t depth = 0; out.patch && depth < formats::vmt_patch_depth; depth++ ) {

		formats::vmt_material base;
		staple::text include;

		formats::vmt_file_path ( out.include.get ( ), L"materials/", L".vmt", include );
		bytes.clear ( );

		if ( !source.read_bytes ( include.get ( ), bytes ) || !formats::parse_vmt ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), base ) )
			return true;

		formats::vmt_apply_patch ( base, out );
		out = staple::move ( base );

	}

	return true;

}

bool stage::read_vmt_material ( texture_source& source, const wchar_t* material, model_texture& out ) {

	formats::vmt_material vmt;
	staple::text color;
	staple::text normal;

	if ( !load_vmt ( source, material, vmt ) )
		return false;

	if ( formats::vmt_texture ( vmt, L"$bumpmap", normal ) || formats::vmt_texture ( vmt, L"$normalmap", normal ) ) {

		if ( source.read_map ( normal.get ( ), out.maps [ 0 ] ) )
			out.flags |= link::scene_flag_normal;

	}

	if ( formats::vmt_flag ( vmt, L"$alphatest" ) || formats::vmt_flag ( vmt, L"$translucent" ) || staple::contains_folded ( vmt.shader.get ( ), L"decal" ) )
		out.flags |= link::scene_flag_alpha_test;

	if ( formats::vmt_flag ( vmt, L"$additive" ) )
		out.flags |= link::scene_flag_additive;

	model_map base;

	if ( !formats::vmt_texture ( vmt, L"$basetexture", color ) || !source.read_map ( color.get ( ), base ) )
		return false;

	out.pixels = staple::move ( base.pixels );
	out.width = base.width;
	out.height = base.height;
	out.format = base.format;

	return true;

}

void stage::frame_model ( const formats::model_mesh& mesh, float aspect, optics::orbit_camera& camera ) {

	for ( int32_t i = 0; i < 3; i++ )
		camera.center [ i ] = ( mesh.high [ i ] + mesh.low [ i ] ) * 0.5f;

	float sine = 0.0f;
	float cosine = 1.0f;

	math::sin_cos ( camera.field * 0.5f, sine, cosine );

	float vertical = cosine > 0.0f ? sine / cosine : 1.0f;
	float horizontal = vertical * staple::max ( aspect, 0.2f );

	camera.yaw = 0.6f;
	camera.pitch = 0.3f;

	float yaw_sine = 0.0f;
	float yaw_cosine = 1.0f;
	float pitch_sine = 0.0f;
	float pitch_cosine = 1.0f;

	math::sin_cos ( camera.yaw, yaw_sine, yaw_cosine );
	math::sin_cos ( camera.pitch, pitch_sine, pitch_cosine );

	float forward [ 3 ] = { -pitch_cosine * yaw_sine, -pitch_sine, -pitch_cosine * yaw_cosine };
	float right [ 3 ] = { forward [ 2 ], 0.0f, -forward [ 0 ] };
	float right_length = math::sqrt ( right [ 0 ] * right [ 0 ] + right [ 2 ] * right [ 2 ] );

	right [ 0 ] /= right_length > 0.0f ? right_length : 1.0f;
	right [ 2 ] /= right_length > 0.0f ? right_length : 1.0f;

	float up [ 3 ] = { forward [ 1 ] * right [ 2 ] - forward [ 2 ] * right [ 1 ], forward [ 2 ] * right [ 0 ] - forward [ 0 ] * right [ 2 ], forward [ 0 ] * right [ 1 ] - forward [ 1 ] * right [ 0 ] };
	float distance = 1.0f;

	for ( int32_t corner = 0; corner < 8; corner++ ) {

		float offset [ 3 ];

		for ( int32_t i = 0; i < 3; i++ )
			offset [ i ] = ( ( corner >> i ) & 1 ? mesh.high [ i ] : mesh.low [ i ] ) - camera.center [ i ];

		float side = offset [ 0 ] * right [ 0 ] + offset [ 1 ] * right [ 1 ] + offset [ 2 ] * right [ 2 ];
		float rise = offset [ 0 ] * up [ 0 ] + offset [ 1 ] * up [ 1 ] + offset [ 2 ] * up [ 2 ];
		float depth = offset [ 0 ] * forward [ 0 ] + offset [ 1 ] * forward [ 1 ] + offset [ 2 ] * forward [ 2 ];

		distance = staple::max ( distance, staple::max ( math::abs ( side ) / horizontal, math::abs ( rise ) / vertical ) - depth );

	}

	camera.distance = distance * model_frame_margin;

}

void stage::prepare_frame ( const optics::orbit_camera& camera, math::rect view, float dpi, scene_frame& out ) {

	float aspect = view.h > 1.0f ? view.w / view.h : 1.0f;
	float near_plane = staple::max ( camera.distance * 0.01f, 0.05f );
	float far_plane = camera.distance * 20.0f + 100.0f;

	optics::orbit_matrix ( camera, aspect, near_plane, far_plane, out.matrix, out.eye );

	float to_eye [ 3 ] = { out.eye [ 0 ] - camera.center [ 0 ], out.eye [ 1 ] - camera.center [ 1 ], out.eye [ 2 ] - camera.center [ 2 ] };

	out.light [ 0 ] = to_eye [ 0 ] + to_eye [ 2 ] * 0.6f;
	out.light [ 1 ] = camera.distance * 0.9f;
	out.light [ 2 ] = to_eye [ 2 ] - to_eye [ 0 ] * 0.6f;
	out.width = staple::min ( static_cast < int32_t > ( view.w * dpi * 2.0f ), 4096 );
	out.height = staple::min ( static_cast < int32_t > ( view.h * dpi * 2.0f ), 4096 );

}

bool stage::project_point ( const scene_frame& frame, math::rect view, const float* point, math::vec2& out ) {

	const float* m = frame.matrix;
	float x = point [ 0 ] * m [ 0 ] + point [ 1 ] * m [ 4 ] + point [ 2 ] * m [ 8 ] + m [ 12 ];
	float y = point [ 0 ] * m [ 1 ] + point [ 1 ] * m [ 5 ] + point [ 2 ] * m [ 9 ] + m [ 13 ];
	float w = point [ 0 ] * m [ 3 ] + point [ 1 ] * m [ 7 ] + point [ 2 ] * m [ 11 ] + m [ 15 ];

	if ( w <= 1e-4f )
		return false;

	out = math::vec2 ( view.x + ( x / w * 0.5f + 0.5f ) * view.w, view.y + ( 0.5f - y / w * 0.5f ) * view.h );

	return true;

}

void stage::transform_point ( const float* matrix, const float* point, float* out ) {

	for ( int32_t i = 0; i < 3; i++ )
		out [ i ] = point [ 0 ] * matrix [ i ] + point [ 1 ] * matrix [ 4 + i ] + point [ 2 ] * matrix [ 8 + i ] + matrix [ 12 + i ];

}

int32_t stage::model_scene::material_slot ( const wchar_t* material ) {

	for ( int32_t i = 0; i < textures.count ( ); i++ )
		if ( !staple::compare_folded ( textures [ static_cast < size_t > ( i ) ].material.get ( ), material ) )
			return i;

	if ( textures.count ( ) >= model_slot_limit )
		return -1;

	model_texture& made = textures.emplace ( );

	if ( source )
		read_material ( *source, material, made );
	else
		made.material.set ( material ? material : L"" );

	textures_revision++;

	return textures.count ( ) - 1;

}

void stage::model_scene::parts ( const formats::model_mesh& mesh, uint32_t lod_bit, uint64_t groups, staple::list < int32_t >& triples ) {

	triples.clear ( );

	for ( const formats::model_part& part : mesh.parts ) {

		if ( !( part.lod_mask & lod_bit ) || !( part.group_mask & groups ) || !part.index_count )
			continue;

		triples.push ( static_cast < int32_t > ( part.first_index ) );
		triples.push ( static_cast < int32_t > ( part.index_count ) );
		triples.push ( material_slot ( part.material.get ( ) ) );

	}

}

void stage::model_scene::forget ( ) {

	textures.clear ( );
	textures_revision++;
	textures_uploaded = -1;
	mesh_uploaded = -1;
	lines_uploaded = -1;

}

void stage::model_scene::render ( link::host& gpu, const void* owner, const formats::model_mesh& mesh, int32_t mesh_revision, uint32_t lod_bit, uint64_t groups, const scene_frame& frame, optics::color background, const staple::list < float >& lines, int32_t lines_revision, particle_stage* effects, const staple::list < float >* quads, const staple::list < int32_t >* batches ) {

	if ( gpu.scene_claim ( owner ) ) {

		textures_uploaded = -1;
		mesh_uploaded = -1;
		lines_uploaded = -1;

		if ( effects )
			effects->uploaded = -1;

	}

	gpu.scene_show_mesh ( true );

	if ( effects )
		effects->upload_textures ( );

	if ( quads && batches && !quads->empty ( ) )
		gpu.particle_upload ( quads->data ( ), quads->count ( ) / formats::particle_vertex_floats, batches->data ( ), batches->count ( ) / formats::particle_batch_ints );
	else
		gpu.particle_upload ( nullptr, 0, nullptr, 0 );

	if ( mesh_uploaded != mesh_revision ) {

		staple::list < float > packed;

		packed.reserve ( static_cast < size_t > ( mesh.vertices.count ( ) ) * mesh_vertex_floats );

		for ( const formats::model_vertex& vertex : mesh.vertices ) {

			for ( int32_t i = 0; i < 3; i++ )
				packed.push ( vertex.position [ i ] );

			for ( int32_t i = 0; i < 3; i++ )
				packed.push ( vertex.normal [ i ] );

			packed.push ( vertex.uv [ 0 ] );
			packed.push ( vertex.uv [ 1 ] );

		}

		gpu.scene_mesh ( packed.data ( ), mesh.vertices.count ( ), mesh.indices.data ( ), mesh.indices.count ( ) );
		mesh_uploaded = mesh_revision;
		mesh_uploads++;

	}

	staple::list < int32_t > triples;

	parts ( mesh, lod_bit, groups, triples );

	if ( textures_uploaded != textures_revision ) {

		for ( int32_t slot = 0; slot < link::scene_material_slots - 1; slot++ ) {

			int32_t base_slot = slot * link::scene_map_count;
			const model_texture* item = slot < textures.count ( ) ? &textures [ static_cast < size_t > ( slot ) ] : nullptr;

			if ( item && !item->pixels.empty ( ) )
				gpu.scene_texture ( base_slot, item->pixels.data ( ), item->width, item->height, item->format );
			else
				gpu.scene_texture ( base_slot, nullptr, 0, 0, 0 );

			send_maps ( gpu, slot, item );
			gpu.scene_material_flags ( slot, item ? item->flags : 0 );
			send_illum ( gpu, slot, item, 0.0f );

		}

		textures_uploaded = textures_revision;

	}

	if ( lines_uploaded != lines_revision ) {

		gpu.scene_lines ( lines.data ( ), lines.count ( ) / overlay_floats );
		lines_uploaded = lines_revision;

	}

	gpu.scene_parts ( triples.data ( ), triples.count ( ) / 3 );
	gpu.scene_render ( frame.matrix, frame.light, frame.eye, frame.width, frame.height, background );

}