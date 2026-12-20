#include "browser/tools/model/model.h"
#include "formats/archive_index/archive_index.h"
#include "staple/strings/strings.h"
#include "staple/math/math.h"

int32_t browser::browser::assets_find_entry ( const wchar_t* path ) {

	return formats::find_entry ( assets_archive, path );

}

void browser::browser::assets_capture_entry ( const wchar_t* path, const wchar_t* entry ) {

	staple::copy_text ( path, assets_path.text, 256 );
	assets_path.length = staple::text_length ( assets_path.text );
	assets_open ( path );
	assets_select ( assets_find_entry ( entry ) );

}

void browser::browser::assets_capture_skin ( const wchar_t* name ) {

	for ( int32_t i = 0; i < assets_skins.count ( ); i++ ) {

		if ( staple::contains_folded ( assets_archive.entries [ static_cast < size_t > ( assets_skins [ static_cast < size_t > ( i ) ] ) ].path.get ( ), name ) ) {

			assets_pick_skin ( i );

			return;

		}

	}

}

void browser::browser::assets_frame_model ( ) {

	if ( !assets_is_map || !assets_map_focused ) {

		stage::frame_model ( assets_model, assets_view_aspect, assets_camera );

		if ( assets_is_map )
			assets_camera.pitch = 0.75f;

		assets_framed_camera = assets_camera;

		return;

	}

	formats::model_mesh area;

	for ( int32_t i = 0; i < 3; i++ ) {

		area.low [ i ] = assets_map_focus [ i ];
		area.high [ i ] = assets_map_focus [ i + 3 ];

	}

	stage::frame_model ( area, assets_view_aspect, assets_camera );
	assets_camera.pitch = 0.75f;
	assets_framed_camera = assets_camera;

}

bool browser::browser::assets_read_material ( const wchar_t* material, model_texture& out ) {

	return stage::read_material ( *this, material, out );

}

bool browser::browser::assets_read_map ( const wchar_t* texture, model_map& out ) {

	out = model_map ( );

	if ( !texture || !*texture )
		return false;

	if ( staple::ends_with_folded ( texture, L".vtf" ) )
		return assets_read_vtf_map ( texture, out );

	formats::vtex_layout layout;
	staple::text problem;
	staple::list < uint8_t > bytes;

	if ( !assets_read_any ( staple::writer ( ).add ( texture ).add ( staple::ends_with_folded ( texture, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) || !formats::read_vtex_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) )
		return false;

	int32_t mip = 0;
	int32_t cap = assets_is_map ? assets_map_texture_limit : assets_model_texture_limit;

	while ( mip + 1 < layout.info.mips && ( formats::vtex_level_width ( layout, mip ) > cap || formats::vtex_level_height ( layout, mip ) > cap ) )
		mip++;

	int32_t format = layout.info.format;
	int32_t gpu_format = format == formats::vtex_dxt1 ? 1 : ( format == formats::vtex_dxt5 ? 3 : ( format == formats::vtex_ati1n ? 4 : ( format == formats::vtex_ati2n ? 5 : ( format == formats::vtex_bc6h ? 6 : ( format == formats::vtex_bc7 ? 7 : ( format == formats::vtex_rgba8888 ? 8 : ( format == formats::vtex_bgra8888 ? 9 : 0 ) ) ) ) ) ) );

	out.width = formats::vtex_level_width ( layout, mip );
	out.height = formats::vtex_level_height ( layout, mip );

	if ( gpu_format && layout.faces == 1 && layout.depth == 1 && !layout.ycocg && formats::vtex_mip_bytes_at ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, mip, out.pixels, problem ) ) {

		out.format = gpu_format;
		out.hemi = layout.hemi_normal;

		return true;

	}

	formats::texture_image image;

	if ( !formats::decode_vtex_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, mip, 0, image, problem ) )
		return false;

	formats::texture_display ( image, formats::channel_red | formats::channel_green | formats::channel_blue | formats::channel_alpha, 0.0f, out.pixels );
	out.width = image.width;
	out.height = image.height;
	out.format = 9;

	return true;

}

bool browser::browser::assets_read_vtf_map ( const wchar_t* texture, model_map& out ) {

	staple::list < uint8_t > bytes;
	formats::vtf_layout layout;

	if ( !assets_read_any ( texture, bytes ) || !formats::read_vtf_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) )
		return false;

	int32_t mip = 0;
	int32_t cap = assets_is_map ? assets_map_texture_limit : assets_model_texture_limit;

	while ( mip + 1 < layout.mips && formats::vtf_level_width ( layout, mip ) > cap )
		mip++;

	int32_t width = formats::vtf_level_width ( layout, mip );
	int32_t height = formats::vtf_level_height ( layout, mip );
	int32_t gpu_format = layout.format == formats::vtf_dxt1 || layout.format == formats::vtf_dxt1_onebitalpha ? 1 : ( layout.format == formats::vtf_dxt5 ? 3 : 0 );
	const uint8_t* surface = nullptr;
	uint64_t length = 0;

	out.width = width;
	out.height = height;

	if ( gpu_format && !( width & 3 ) && !( height & 3 ) && formats::vtf_surface_bytes ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, mip, 0, surface, length ) ) {

		out.pixels.resize_raw ( static_cast < size_t > ( length ) );

		for ( uint64_t i = 0; i < length; i++ )
			out.pixels [ static_cast < size_t > ( i ) ] = surface [ i ];

		out.format = gpu_format;

		return true;

	}

	formats::texture_image image;
	staple::text problem;

	if ( !formats::decode_vtf_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, mip, 0, image, problem ) )
		return false;

	formats::texture_display ( image, formats::channel_red | formats::channel_green | formats::channel_blue | formats::channel_alpha, 0.0f, out.pixels );
	out.width = image.width;
	out.height = image.height;
	out.format = 9;

	return true;

}

int32_t browser::browser::assets_material_slot ( const wchar_t* material ) {

	for ( int32_t i = 0; i < assets_model_textures.count ( ); i++ ) {

		if ( !staple::compare_folded ( assets_model_textures [ static_cast < size_t > ( i ) ].material.get ( ), material ) )
			return i;

	}

	if ( assets_model_textures.count ( ) >= assets_model_slot_limit )
		return -1;

	model_texture& made = assets_model_textures.emplace ( );

	assets_read_material ( material, made );
	assets_textures_revision++;

	return assets_model_textures.count ( ) - 1;

}

const wchar_t* browser::browser::assets_part_material ( const formats::model_part& part ) const {

	const wchar_t* material = part.material.get ( );

	if ( assets_material_group <= 0 || assets_material_group >= assets_model.material_groups.count ( ) || assets_model.material_groups.empty ( ) )
		return material;

	const formats::material_group& base_group = assets_model.material_groups [ 0 ];
	const formats::material_group& chosen = assets_model.material_groups [ static_cast < size_t > ( assets_material_group ) ];

	for ( int32_t k = 0; k < base_group.materials.count ( ) && k < chosen.materials.count ( ); k++ ) {

		if ( !staple::compare_folded ( base_group.materials [ static_cast < size_t > ( k ) ].get ( ), material ) )
			return chosen.materials [ static_cast < size_t > ( k ) ].get ( );

	}

	return material;

}

void browser::browser::assets_parse_body_groups ( ) {

	assets_body_names.clear ( );
	assets_group_body.clear ( );
	assets_group_choice.clear ( );

	for ( const staple::text& group : assets_model.mesh_groups ) {

		const wchar_t* name = group.get ( );
		int32_t at = staple::find_folded ( name, L"_@" );
		int32_t choice_at = staple::find_folded ( name, L"#&" );
		staple::writer body;
		int32_t body_index = -1;

		for ( int32_t i = 0; name [ i ] && ( at < 0 || i < at ); i++ )
			body.add ( name [ i ] );

		for ( int32_t i = 0; i < assets_body_names.count ( ); i++ ) {

			if ( at >= 0 && staple::same_text ( assets_body_names [ static_cast < size_t > ( i ) ].get ( ), body.text ( ) ) )
				body_index = i;

		}

		if ( body_index < 0 ) {

			assets_body_names.push ( staple::text ( at >= 0 ? body.text ( ) : name ) );
			body_index = assets_body_names.count ( ) - 1;

		}

		assets_group_body.push ( at >= 0 ? body_index : -1 - body_index );
		assets_group_choice.push ( staple::text ( choice_at >= 0 ? name + choice_at + 2 : name ) );

	}

}

void browser::browser::assets_build_overlay ( staple::list < float >& lines ) {

	lines.clear ( );

	if ( !assets_show_bones )
		return;

	optics::color tint = ink ( tone::ACCENT );
	bool posed = assets_pose_world.count ( ) == assets_model.bones.count ( ) * 16;

	for ( int32_t b = 0; b < assets_model.bones.count ( ); b++ ) {

		const formats::model_bone& bone = assets_model.bones [ static_cast < size_t > ( b ) ];

		if ( bone.parent < 0 || bone.parent >= assets_model.bones.count ( ) )
			continue;

		const float* from = posed ? assets_pose_world.data ( ) + static_cast < size_t > ( bone.parent ) * 16 : assets_model.bones [ static_cast < size_t > ( bone.parent ) ].world;
		const float* to = posed ? assets_pose_world.data ( ) + static_cast < size_t > ( b ) * 16 : bone.world;
		const float* points [ 2 ] = { from + 12, to + 12 };

		for ( const float* point : points ) {

			lines.push ( point [ 0 ] );
			lines.push ( point [ 1 ] );
			lines.push ( point [ 2 ] );
			lines.push ( tint.r );
			lines.push ( tint.g );
			lines.push ( tint.b );
			lines.push ( 0.0f );
			lines.push ( 0.0f );

		}

	}

}

void browser::browser::assets_model_parts ( staple::list < int32_t >& triples ) {

	triples.clear ( );

	uint32_t lod_bit = 1u << staple::clamp ( assets_model_lod, 0, 31 );
	bool painted = ( assets_skin >= 0 || assets_stickers_used ( ) ) && !assets_skin_pixels.empty ( ) && !assets_paint_folder.empty ( );

	for ( const formats::model_part& part : assets_model.parts ) {

		if ( !( part.lod_mask & lod_bit ) || !( part.group_mask & assets_model_groups ) || !part.index_count )
			continue;

		const wchar_t* material = assets_part_material ( part );
		int32_t slot = painted && staple::contains_folded ( material, assets_paint_folder.get ( ) ) ? assets_paint_slot : assets_material_slot ( material );

		if ( assets_is_map && slot >= 0 && slot < assets_model_textures.count ( ) && ( assets_model_textures [ static_cast < size_t > ( slot ) ].flags & link::scene_flag_additive ) )
			continue;

		triples.push ( static_cast < int32_t > ( part.first_index ) );
		triples.push ( static_cast < int32_t > ( part.index_count ) );
		triples.push ( slot );

	}

}

bool browser::browser::assets_load_texture ( const wchar_t* material ) {

	model_texture loaded;
	bool ok = assets_read_material ( material, loaded );

	assets_skin_pixels = staple::move ( loaded.pixels );
	assets_skin_info = formats::vtex_info ( );
	assets_skin_info.width = loaded.width;
	assets_skin_info.height = loaded.height;
	assets_skin_info.format = loaded.format;
	assets_skin_revision++;

	return ok && !assets_skin_pixels.empty ( );

}

void browser::browser::assets_pick_skin ( int32_t skin ) {

	assets_skin = skin >= 0 && skin < assets_skins.count ( ) ? skin : -1;

	if ( assets_skin < 0 ) {

		assets_skin_pixels.clear ( );
		assets_skin_revision++;
		assets_apply_stickers ( );

		return;

	}

	if ( !assets_weapon_folder.empty ( ) )
		assets_paint_folder = assets_weapon_folder;

	const formats::asset_entry& entry = assets_archive.entries [ static_cast < size_t > ( assets_skins [ static_cast < size_t > ( assets_skin ) ] ) ];
	const wchar_t* leaf = entry.path.get ( );
	staple::writer stem;

	for ( const wchar_t* at = leaf; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
		stem.add ( *at );

	int32_t kit = assets_catalog.ready ? formats::catalog_kit ( assets_catalog, stem.text ( ) ) : -1;

	assets_finish_low = kit >= 0 ? assets_catalog.kits [ static_cast < size_t > ( kit ) ].wear_min : 0.0f;
	assets_finish_high = kit >= 0 ? assets_catalog.kits [ static_cast < size_t > ( kit ) ].wear_max : 1.0f;
	assets_finish_wear = staple::clamp ( assets_finish_wear, assets_finish_low, assets_finish_high );

	if ( formats::entry_missing ( assets_archive, entry ) )
		assets_note.set ( L"This skin's files are in a VPK part that is not downloaded." );
	else if ( !assets_compose_skin ( entry.path.get ( ) ) && !assets_load_texture ( entry.path.get ( ) ) )
		assets_note.set ( L"This skin's pattern texture is in a VPK part that is not downloaded." );

	assets_finish_dirty = false;
	assets_finish_clock = clock;
	assets_apply_stickers ( );

}

void browser::browser::assets_step_animation ( ) {

	double now = clock;
	double elapsed = assets_anim_clock > 0.0 ? now - assets_anim_clock : 0.0;

	assets_anim_clock = now;

	if ( assets_hold_active ) {

		assets_hold_step ( elapsed );

		return;

	}

	if ( assets_anim < 0 || assets_anim >= assets_anims.clips.count ( ) || !assets_model.skinned ) {

		if ( assets_anim_frame != -1 ) {

			assets_anim_frame = -1;
			assets_pose_world.clear ( );
			assets_model_uploaded = -1;
			assets_overlay_revision++;
			assets_charm_tracked = false;

			return;

		}

		if ( assets_charm_vertex_start < 0 || assets_charm_shape.empty ( ) || assets_is_map )
			return;

		if ( assets_skinned_packed.count ( ) != assets_model.vertices.count ( ) * 8 || assets_charm_packed_revision != assets_model_revision ) {

			assets_skinned_packed.resize ( static_cast < size_t > ( assets_model.vertices.count ( ) ) * 8 );

			for ( int32_t v = 0; v < assets_model.vertices.count ( ); v++ ) {

				const formats::model_vertex& vertex = assets_model.vertices [ static_cast < size_t > ( v ) ];
				float* out = assets_skinned_packed.data ( ) + static_cast < size_t > ( v ) * 8;

				for ( int32_t k = 0; k < 3; k++ ) {

					out [ k ] = vertex.position [ k ];
					out [ 3 + k ] = vertex.normal [ k ];

				}

				out [ 6 ] = vertex.uv [ 0 ];
				out [ 7 ] = vertex.uv [ 1 ];

			}

			assets_charm_packed_revision = assets_model_revision;

		}

		bool turned = assets_camera.yaw != assets_charm_yaw_seen;

		if ( !turned && !assets_charm_moving )
			return;

		assets_charm_yaw_seen = assets_camera.yaw;
		assets_charm_swing ( assets_skinned_packed, elapsed );
		gpu->scene_update_vertices ( assets_skinned_packed.data ( ), assets_model.vertices.count ( ) );
		redraw ( 2 );

		return;

	}

	const formats::anim_clip& clip = assets_anims.clips [ static_cast < size_t > ( assets_anim ) ];

	if ( assets_anim_playing ) {

		assets_anim_time += elapsed * static_cast < double > ( assets_anim_speed );
		redraw ( 2 );

	}

	double position = assets_anim_time * static_cast < double > ( clip.fps );
	double whole = static_cast < double > ( static_cast < int64_t > ( position >= 0.0 ? position : position - 1.0 ) );
	int32_t frame = static_cast < int32_t > ( whole );
	float amount = static_cast < float > ( position - whole );
	bool swinging = assets_charm_vertex_start >= 0 && !assets_charm_shape.empty ( );

	frame = clip.frames > 0 ? ( ( frame % clip.frames ) + clip.frames ) % clip.frames : 0;

	int32_t next = clip.frames > 0 ? ( frame + 1 ) % clip.frames : 0;
	bool moved = frame != assets_anim_frame || amount != assets_anim_amount;

	if ( !moved && !( swinging && assets_charm_moving ) )
		return;

	if ( moved ) {

		staple::list < formats::bone_pose > from;
		staple::list < formats::bone_pose > to;
		staple::list < formats::bone_pose > pose;

		formats::sample_clip ( assets_anims, clip, frame, assets_model, from );

		if ( amount > 0.0f && next != frame ) {

			formats::sample_clip ( assets_anims, clip, next, assets_model, to );
			formats::blend_poses ( from, to, amount, pose );

		} else
			pose = staple::move ( from );

		formats::pose_matrices ( assets_model, pose, assets_pose_world );
		formats::skin_vertices ( assets_model, assets_pose_world, assets_skinned_packed );
		assets_anim_amount = amount;

	}

	if ( swinging ) {

		assets_charm_swing ( assets_skinned_packed, elapsed );

		if ( assets_charm_moving )
			redraw ( 2 );

	}

	gpu->scene_update_vertices ( assets_skinned_packed.data ( ), assets_model.vertices.count ( ) );
	assets_anim_frame = frame;

	if ( assets_show_bones )
		assets_overlay_revision++;

}

void browser::browser::assets_load_catalog ( ) {

	if ( assets_catalog_tried )
		return;

	assets_catalog_tried = true;

	int32_t items = assets_find_entry ( L"scripts/items/items_game.txt" );
	int32_t english = assets_find_entry ( L"resource/csgo_english.txt" );
	staple::list < uint8_t > items_bytes;
	staple::list < uint8_t > english_bytes;

	if ( items < 0 || !formats::extract_asset ( assets_archive, items, items_bytes ) )
		return;

	if ( english >= 0 )
		formats::extract_asset ( assets_archive, english, english_bytes );

	formats::load_catalog ( items_bytes.data ( ), static_cast < uint64_t > ( items_bytes.count ( ) ), english_bytes.data ( ), static_cast < uint64_t > ( english_bytes.count ( ) ), assets_catalog );

}

void browser::browser::assets_collect_skins ( int32_t index ) {

	assets_load_catalog ( );

	if ( !assets_catalog.ready )
		return;

	const wchar_t* weapon = formats::catalog_weapon_for_model ( assets_catalog, assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ) );
	staple::list < int32_t > kits;

	if ( !weapon )
		return;

	formats::catalog_kits_for_weapon ( assets_catalog, weapon, kits );

	staple::list < int32_t > composites;

	for ( int32_t i = 0; i < assets_archive.entries.count ( ); i++ )
		if ( staple::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( i ) ].path.get ( ), L".vcompmat_c" ) )
			composites.push ( i );

	for ( int32_t pass = 7; pass >= 0; pass-- ) {

		for ( int32_t kit : kits ) {

			const formats::paint_kit& item = assets_catalog.kits [ static_cast < size_t > ( kit ) ];

			if ( formats::rarity_rank ( item.rarity.get ( ) ) != pass )
				continue;

			int32_t entry = assets_find_entry ( staple::writer ( ).add ( L"materials/models/weapons/customization/paints/vmats/" ).add ( item.name.get ( ) ).add ( L".vmat_c" ).text ( ) );
			staple::writer leaf;

			leaf.add ( L"/" ).add ( item.name.get ( ) ).add ( L".vcompmat_c" );

			for ( int32_t k = 0; entry < 0 && k < composites.count ( ); k++ )
				if ( staple::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( composites [ static_cast < size_t > ( k ) ] ) ].path.get ( ), leaf.text ( ) ) )
					entry = composites [ static_cast < size_t > ( k ) ];

			if ( entry < 0 )
				continue;

			assets_skins.push ( entry );
			assets_skin_names.push ( item.display );
			assets_skin_rarity.push ( item.rarity );

		}

	}

}

void browser::browser::assets_load_model ( int32_t index ) {

	const wchar_t* opened = assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( );

	assets_model_twin.set ( L"" );
	assets_model_stand_in = staple::find_folded ( opened, L"characters/models/" ) == 0 && assets_bytes.count ( ) < assets_stand_in_size;

	if ( assets_model_stand_in ) {

		staple::writer real_path;

		real_path.add ( L"agents/models/" ).add ( opened + 18 );

		int32_t twin = assets_find_entry ( real_path.text ( ) );
		staple::list < uint8_t > real;

		if ( twin >= 0 && formats::extract_asset ( assets_archive, twin, real ) ) {

			assets_bytes = staple::move ( real );
			assets_model_twin.set ( assets_archive.entries [ static_cast < size_t > ( twin ) ].path.get ( ) );

		}

	}

	assets_model.keep_uv_sets = true;
	assets_charm_part_start = -1;
	assets_charm_index_start = -1;
	assets_charm_vertex_start = -1;
	assets_charm_custom = false;
	assets_charm_placing = false;
	assets_charm_shape.clear ( );
	assets_hold_bone = -1;
	assets_hold_part_start = -1;
	assets_hold_index_start = -1;
	assets_hold_vertex_start = -1;
	assets_hold_frame = -1;
	assets_has_model = formats::load_vmdl ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_model, assets_problem );
	assets_model_revision++;
	assets_skins.clear ( );
	assets_skin_names.clear ( );
	assets_skin_rarity.clear ( );
	assets_skin = -1;
	assets_model_textures.clear ( );
	assets_textures_revision++;
	assets_model_lod = 0;
	assets_model_groups = assets_model.default_groups;
	assets_material_group = 0;
	assets_paint_folder.set ( L"" );
	assets_overlay_revision++;
	assets_parse_body_groups ( );
	assets_anims = formats::anim_set ( );
	assets_anim = -1;
	assets_anim_time = 0.0;
	assets_anim_frame = -1;
	assets_pose_world.clear ( );

	if ( !assets_has_model )
		return;

	formats::load_animations ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_model, assets_anims );

	assets_vertices = assets_model.vertices.count ( );
	assets_faces = assets_model.indices.count ( ) / 3;
	assets_frame_model ( );
	assets_frame_pending = true;

	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( );
	int32_t start = staple::find_folded ( path, L"weapons/models/" );
	staple::writer suffix;

	if ( start >= 0 ) {

		staple::writer folder;

		folder.add ( L"weapons/models/" );
		suffix.add ( L"_" );

		for ( const wchar_t* at = path + start + 15; *at && *at != L'/'; at++ ) {

			suffix.add ( *at );
			folder.add ( *at );

		}

		folder.add ( L"/" );
		assets_paint_folder.set ( folder.text ( ) );
		suffix.add ( L".vmat_c" );
		assets_collect_skins ( index );

		bool fallback = assets_skins.empty ( );

		for ( int32_t i = 0; fallback && i < assets_archive.entries.count ( ) && assets_skins.count ( ) < assets_skin_limit; i++ ) {

			const wchar_t* candidate = assets_archive.entries [ static_cast < size_t > ( i ) ].path.get ( );

			if ( !staple::contains_folded ( candidate, L"customization/paints/vmats/" ) || !staple::ends_with_folded ( candidate, suffix.text ( ) ) )
				continue;

			staple::writer label;
			const wchar_t* leaf = candidate;

			for ( const wchar_t* at = candidate; *at; at++ )
				leaf = *at == L'/' ? at + 1 : leaf;

			for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
				label.add ( *at );

			assets_skins.push ( i );
			assets_skin_names.push ( staple::text ( label.text ( ) ) );
			assets_skin_rarity.push ( staple::text ( L"" ) );

		}

	}

	assets_weapon_folder = assets_paint_folder;
	stage::read_markup ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_sticker_slots, assets_charm_anchors, assets_markup_problem );
	assets_sticker_choice.fill ( static_cast < size_t > ( assets_sticker_slots.count ( ) ), -1 );
	assets_sticker_wear.fill ( static_cast < size_t > ( assets_sticker_slots.count ( ) ), 0.0f );
	assets_sticker_slot = 0;
	assets_pick_skin ( -1 );

	if ( assets_charm_choice >= 0 )
		assets_attach_charm ( );

	if ( assets_hold_active && assets_hold_ready ( ) )
		assets_hold_set_weapon ( assets_hold_weapon );
	else
		assets_hold_active = false;

}