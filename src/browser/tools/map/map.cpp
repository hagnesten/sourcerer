#include "browser/tools/map/map.h"
#include "browser/tools/model/model.h"
#include "formats/archive_index/archive_index.h"
#include "machine/clock/clock.h"
#include "machine/files/files.h"
#include "staple/strings/strings.h"
#include "staple/math/math.h"

bool browser::map_tool_material ( const wchar_t* material ) {

	return !material || !*material || staple::contains_folded ( material, L"materials/tools/" ) || staple::contains_folded ( material, L"toolsnodraw" ) || staple::contains_folded ( material, L"toolsclip" ) || staple::contains_folded ( material, L"toolsskybox" ) || staple::contains_folded ( material, L"toolsinvisible" ) || staple::contains_folded ( material, L"toolstrigger" );

}

void browser::map_place_vertex ( const formats::model_vertex& from, const float* transform, formats::model_vertex& out ) {

	float source [ 3 ] = { from.position [ 0 ], -from.position [ 2 ], from.position [ 1 ] };
	float normal [ 3 ] = { from.normal [ 0 ], -from.normal [ 2 ], from.normal [ 1 ] };
	float placed [ 3 ] = { };
	float turned [ 3 ] = { };

	formats::apply_transform ( transform, source, placed );
	formats::rotate_vector ( transform, normal, turned );

	float length = math::sqrt ( turned [ 0 ] * turned [ 0 ] + turned [ 1 ] * turned [ 1 ] + turned [ 2 ] * turned [ 2 ] );

	for ( float& value : turned )
		value /= length > 0.0f ? length : 1.0f;

	out = formats::model_vertex ( );
	out.position [ 0 ] = placed [ 0 ];
	out.position [ 1 ] = placed [ 2 ];
	out.position [ 2 ] = -placed [ 1 ];
	out.normal [ 0 ] = turned [ 0 ];
	out.normal [ 1 ] = turned [ 2 ];
	out.normal [ 2 ] = -turned [ 1 ];
	out.uv [ 0 ] = from.uv [ 0 ];
	out.uv [ 1 ] = from.uv [ 1 ];
	out.weights [ 0 ] = 1.0f;

}

bool browser::map_ray_triangle ( const float* origin, const float* direction, const float* a, const float* b, const float* c, float& distance ) {

	float edge_one [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
	float edge_two [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
	float p [ 3 ] = { direction [ 1 ] * edge_two [ 2 ] - direction [ 2 ] * edge_two [ 1 ], direction [ 2 ] * edge_two [ 0 ] - direction [ 0 ] * edge_two [ 2 ], direction [ 0 ] * edge_two [ 1 ] - direction [ 1 ] * edge_two [ 0 ] };
	float det = edge_one [ 0 ] * p [ 0 ] + edge_one [ 1 ] * p [ 1 ] + edge_one [ 2 ] * p [ 2 ];

	if ( math::abs ( det ) < 1e-8f )
		return false;

	float inverse = 1.0f / det;
	float t [ 3 ] = { origin [ 0 ] - a [ 0 ], origin [ 1 ] - a [ 1 ], origin [ 2 ] - a [ 2 ] };
	float u = ( t [ 0 ] * p [ 0 ] + t [ 1 ] * p [ 1 ] + t [ 2 ] * p [ 2 ] ) * inverse;

	if ( u < 0.0f || u > 1.0f )
		return false;

	float q [ 3 ] = { t [ 1 ] * edge_one [ 2 ] - t [ 2 ] * edge_one [ 1 ], t [ 2 ] * edge_one [ 0 ] - t [ 0 ] * edge_one [ 2 ], t [ 0 ] * edge_one [ 1 ] - t [ 1 ] * edge_one [ 0 ] };
	float v = ( direction [ 0 ] * q [ 0 ] + direction [ 1 ] * q [ 1 ] + direction [ 2 ] * q [ 2 ] ) * inverse;

	if ( v < 0.0f || u + v > 1.0f )
		return false;

	distance = ( edge_two [ 0 ] * q [ 0 ] + edge_two [ 1 ] * q [ 1 ] + edge_two [ 2 ] * q [ 2 ] ) * inverse;

	return distance > 0.0f;

}

bool browser::map_companion_path ( const wchar_t* archive_path, staple::writer& out ) {

	int32_t length = staple::text_length ( archive_path );
	int32_t cut = -1;
	int32_t folder_start = -1;
	int32_t slashes = 0;

	for ( int32_t i = length - 1; i >= 0 && slashes < 3; i-- ) {

		if ( archive_path [ i ] == L'\\' || archive_path [ i ] == L'/' ) {

			slashes++;

			if ( slashes == 2 )
				cut = i;
			else if ( slashes == 3 )
				folder_start = i + 1;

		}

	}

	if ( slashes < 2 || cut < 0 )
		return false;

	staple::writer base;

	for ( int32_t i = 0; i <= cut; i++ )
		base.add ( archive_path [ i ] );

	out.clear ( );
	out.add ( base.text ( ) ).add ( L"pak01_dir.vpk" );

	if ( machine::exists ( out.text ( ) ) || folder_start < 0 )
		return true;

	staple::writer named;

	named.add ( base.text ( ) );

	for ( int32_t i = folder_start; i < cut; i++ )
		named.add ( archive_path [ i ] );

	named.add ( L"_pak_dir.vpk" );

	if ( machine::exists ( named.text ( ) ) ) {

		out.clear ( );
		out.add ( named.text ( ) );

	}

	return true;

}

bool browser::browser::assets_exists_any ( const wchar_t* path ) {

	if ( formats::find_entry ( assets_archive, path ) >= 0 )
		return true;

	if ( !assets_companion.entries.empty ( ) && formats::find_entry ( assets_companion, path ) >= 0 )
		return true;

	for ( archive_tab& tab : assets_tabs )
		if ( !tab.archive.entries.empty ( ) && formats::find_entry ( tab.archive, path ) >= 0 )
			return true;

	return false;

}

bool browser::browser::assets_read_any ( const wchar_t* path, staple::list < uint8_t >& out ) {

	if ( formats::read_entry ( assets_archive, path, out ) )
		return true;

	if ( !assets_companion.entries.empty ( ) && formats::read_entry ( assets_companion, path, out ) )
		return true;

	for ( archive_tab& tab : assets_tabs )
		if ( !tab.archive.entries.empty ( ) && formats::read_entry ( tab.archive, path, out ) )
			return true;

	return false;

}

void browser::browser::assets_open_companion ( ) {

	staple::writer wanted;

	if ( !map_companion_path ( assets_open_path.get ( ), wanted ) || !machine::exists ( wanted.text ( ) ) )
		return;

	if ( !staple::compare_folded ( assets_companion_path.get ( ), wanted.text ( ) ) && !assets_companion.entries.empty ( ) )
		return;

	for ( const archive_tab& tab : assets_tabs )
		if ( !staple::compare_folded ( tab.path.get ( ), wanted.text ( ) ) && !tab.archive.entries.empty ( ) )
			return;

	formats::release_archive ( assets_companion );
	assets_companion = formats::asset_archive ( );

	if ( assets_open_file ( wanted.text ( ), assets_companion ) )
		assets_companion_path.set ( wanted.text ( ) );
	else
		assets_companion_path.set ( L"" );

}

bool browser::browser::assets_load_map ( int32_t index ) {

	uint64_t started = machine::counter ( );
	formats::map_world world;

	if ( !formats::read_map_world ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), world ) )
		return false;

	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( );
	const wchar_t* leaf = path;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	world.name.set ( leaf );
	assets_open_companion ( );

	for ( const staple::text& node : world.nodes ) {

		staple::list < uint8_t > bytes;

		if ( assets_read_any ( node.get ( ), bytes ) )
			formats::read_map_node ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), world );

	}

	staple::list < staple::text > lumps = world.lumps;

	for ( int32_t i = 0; i < lumps.count ( ) && i < map_lump_limit; i++ ) {

		staple::list < uint8_t > bytes;
		staple::list < staple::text > children;

		if ( assets_read_any ( lumps [ static_cast < size_t > ( i ) ].get ( ), bytes ) )
			formats::read_map_entities ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), world, children );

		for ( const staple::text& child : children )
			lumps.push ( child );

	}

	assets_map = staple::move ( world );
	assets_is_map = true;
	assets_map_focused = false;
	assets_map_build ( );
	assets_map_read_sky ( );

	uint64_t rate = machine::counter_rate ( );

	assets_map_seconds = rate ? static_cast < double > ( machine::counter ( ) - started ) / static_cast < double > ( rate ) : 0.0;

	return true;

}

void browser::browser::assets_map_build ( ) {

	formats::model_mesh combined;
	staple::list < staple::text > cache_names;
	staple::list < formats::model_mesh > cache;
	staple::list < int32_t > slot;
	staple::list < uint32_t > touched;

	assets_map_owner.clear ( );
	assets_map_missing = 0;
	assets_map_loaded = 0;

	for ( int32_t o = 0; o < assets_map.objects.count ( ) && o < map_model_limit; o++ ) {

		const formats::map_object& object = assets_map.objects [ static_cast < size_t > ( o ) ];
		int32_t found = -1;

		for ( int32_t k = 0; k < cache_names.count ( ) && found < 0; k++ )
			if ( !staple::compare_folded ( cache_names [ static_cast < size_t > ( k ) ].get ( ), object.model.get ( ) ) )
				found = k;

		if ( found < 0 ) {

			staple::writer path;
			staple::list < uint8_t > bytes;
			staple::text problem;
			formats::model_mesh& loaded = cache.emplace ( );

			formats::resource_path ( object.model.get ( ), path );
			cache_names.push ( object.model );
			found = cache.count ( ) - 1;

			if ( !assets_read_any ( path.text ( ), bytes ) ) {

				assets_map_missing++;
				loaded = formats::model_mesh ( );

			} else if ( !formats::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), loaded, problem ) )
				loaded = formats::model_mesh ( );

		}

		const formats::model_mesh& mesh = cache [ static_cast < size_t > ( found ) ];

		if ( mesh.parts.empty ( ) )
			continue;

		int32_t picks = object.kind == formats::map_object_kind::AGGREGATE ? object.draw_calls.count ( ) : mesh.parts.count ( );
		uint32_t present = 0;

		for ( int32_t k = 0; k < picks; k++ ) {

			int32_t part_index = object.kind == formats::map_object_kind::AGGREGATE ? object.draw_calls [ static_cast < size_t > ( k ) ] : k;

			if ( part_index >= 0 && part_index < mesh.parts.count ( ) )
				present |= mesh.parts [ static_cast < size_t > ( part_index ) ].lod_mask;

		}

		uint32_t lod_bit = present & 1u ? 1u : present & ( ~present + 1u );

		if ( !lod_bit )
			continue;

		assets_map_loaded++;

		for ( int32_t k = 0; k < picks; k++ ) {

			int32_t part_index = object.kind == formats::map_object_kind::AGGREGATE ? object.draw_calls [ static_cast < size_t > ( k ) ] : k;

			if ( part_index < 0 || part_index >= mesh.parts.count ( ) )
				continue;

			const formats::model_part& part = mesh.parts [ static_cast < size_t > ( part_index ) ];

			if ( !( part.lod_mask & lod_bit ) || !( part.group_mask & mesh.default_groups ) || map_tool_material ( part.material.get ( ) ) )
				continue;

			const float* transform = object.transform;
			int32_t fragment = object.kind == formats::map_object_kind::AGGREGATE && k < object.fragments.count ( ) ? object.fragments [ static_cast < size_t > ( k ) ] : -1;

			if ( fragment >= 0 && fragment * 12 + 12 <= object.fragment_transforms.count ( ) )
				transform = object.fragment_transforms.data ( ) + static_cast < size_t > ( fragment ) * 12;

			if ( slot.count ( ) < mesh.vertices.count ( ) )
				slot.fill ( static_cast < size_t > ( mesh.vertices.count ( ) ), -1 );

			formats::model_part& made = combined.parts.emplace ( );

			made.first_index = static_cast < uint32_t > ( combined.indices.count ( ) );
			made.material = part.material;
			made.lod_mask = 1u;
			made.group_mask = ~0ull;

			for ( uint32_t i = part.first_index; i < part.first_index + part.index_count && i < static_cast < uint32_t > ( mesh.indices.count ( ) ); i++ ) {

				uint32_t vertex = mesh.indices [ i ];

				if ( vertex >= static_cast < uint32_t > ( mesh.vertices.count ( ) ) )
					continue;

				int32_t& placed = slot [ vertex ];

				if ( placed < 0 ) {

					placed = combined.vertices.count ( );
					touched.push ( vertex );
					map_place_vertex ( mesh.vertices [ vertex ], transform, combined.vertices.emplace ( ) );

				}

				combined.indices.push ( static_cast < uint32_t > ( placed ) );

			}

			for ( uint32_t vertex : touched )
				slot [ vertex ] = -1;

			touched.clear ( );
			made.index_count = static_cast < uint32_t > ( combined.indices.count ( ) ) - made.first_index;

			if ( !made.index_count ) {

				combined.parts.pop ( );

				continue;

			}

			assets_map_owner.push ( o );

		}

	}

	assets_map_adopt ( combined );

}

void browser::browser::assets_map_adopt ( formats::model_mesh& combined ) {

	combined.name.set ( assets_map.name.get ( ) );
	combined.lod_count = 1;
	combined.skinned = false;
	formats::model_bounds ( combined, 1u, ~0ull );

	assets_model = staple::move ( combined );
	assets_has_model = !assets_model.parts.empty ( );
	assets_model_revision++;
	assets_skins.clear ( );
	assets_skin_names.clear ( );
	assets_skin_rarity.clear ( );
	assets_skin = -1;
	assets_model_textures.clear ( );
	assets_textures_revision++;
	assets_model_lod = 0;
	assets_model_groups = ~0ull;
	assets_material_group = 0;
	assets_paint_folder.set ( L"" );
	assets_overlay_revision++;
	assets_body_names.clear ( );
	assets_group_body.clear ( );
	assets_group_choice.clear ( );
	assets_anims = formats::anim_set ( );
	assets_anim = -1;
	assets_anim_time = 0.0;
	assets_anim_frame = -1;
	assets_pose_world.clear ( );
	assets_vertices = assets_model.vertices.count ( );
	assets_faces = assets_model.indices.count ( ) / 3;
	assets_map_picked = -1;
	assets_frame_model ( );
	assets_camera.pitch = 0.75f;
	assets_frame_pending = true;

}

void browser::browser::assets_map_read_sky ( ) {

	assets_map_has_sky = false;

	staple::writer material_path;
	staple::list < uint8_t > bytes;
	formats::material_info info;

	formats::resource_path ( assets_map.sky.get ( ), material_path );

	if ( assets_map.sky.empty ( ) || !assets_read_any ( material_path.text ( ), bytes ) || !formats::read_material ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), info ) )
		return;

	const wchar_t* texture = nullptr;

	for ( const formats::material_param& param : info.params )
		if ( param.kind == formats::material_param_texture && ( !texture || staple::contains_folded ( param.name.get ( ), L"sky" ) ) )
			texture = param.value.get ( );

	staple::writer texture_path;
	staple::list < uint8_t > pixels;
	formats::vtex_layout layout;

	formats::resource_path ( texture, texture_path );
	bytes.clear ( );

	if ( !texture || !assets_read_any ( texture_path.text ( ), bytes ) || !formats::read_vtex_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) )
		return;

	double sum [ 3 ] = { };
	double weight = 0.0;
	int32_t mip = staple::max ( layout.info.mips - 1, 0 );

	for ( int32_t face = 0; face < layout.faces && face < map_sky_faces; face++ ) {

		formats::texture_image image;
		staple::text problem;

		if ( face == map_sky_top || face == map_sky_bottom || !formats::decode_vtex_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, mip, face, image, problem ) )
			continue;

		pixels.clear ( );
		formats::texture_display ( image, formats::channel_red | formats::channel_green | formats::channel_blue, 0.0f, pixels );

		for ( int32_t i = 0; i + 3 < pixels.count ( ); i += 4 ) {

			sum [ 0 ] += pixels [ static_cast < size_t > ( i + 2 ) ];
			sum [ 1 ] += pixels [ static_cast < size_t > ( i + 1 ) ];
			sum [ 2 ] += pixels [ static_cast < size_t > ( i ) ];
			weight += 255.0;

		}

	}

	if ( weight <= 0.0 )
		return;

	assets_map_sky = optics::color ( static_cast < float > ( sum [ 0 ] / weight ), static_cast < float > ( sum [ 1 ] / weight ), static_cast < float > ( sum [ 2 ] / weight ), 1.0f );
	assets_map_has_sky = true;

}

void browser::browser::assets_map_visible ( formats::model_mesh& out ) {

	out = formats::model_mesh ( );

	const float* m = scene_matrix;
	staple::list < int32_t > slot;

	slot.fill ( static_cast < size_t > ( assets_model.vertices.count ( ) ), -1 );

	for ( const formats::model_part& part : assets_model.parts ) {

		int32_t material = assets_material_slot ( part.material.get ( ) );
		bool seen = false;

		if ( material >= 0 && material < assets_model_textures.count ( ) && ( assets_model_textures [ static_cast < size_t > ( material ) ].flags & link::scene_flag_additive ) )
			continue;

		for ( uint32_t i = part.first_index; i < part.first_index + part.index_count && !seen; i++ ) {

			const float* p = assets_model.vertices [ assets_model.indices [ i ] ].position;
			float x = p [ 0 ] * m [ 0 ] + p [ 1 ] * m [ 4 ] + p [ 2 ] * m [ 8 ] + m [ 12 ];
			float y = p [ 0 ] * m [ 1 ] + p [ 1 ] * m [ 5 ] + p [ 2 ] * m [ 9 ] + m [ 13 ];
			float z = p [ 0 ] * m [ 2 ] + p [ 1 ] * m [ 6 ] + p [ 2 ] * m [ 10 ] + m [ 14 ];
			float w = p [ 0 ] * m [ 3 ] + p [ 1 ] * m [ 7 ] + p [ 2 ] * m [ 11 ] + m [ 15 ];

			seen = w > 0.0f && x >= -w && x <= w && y >= -w && y <= w && z >= 0.0f && z <= w;

		}

		if ( !seen )
			continue;

		formats::model_part& made = out.parts.emplace ( );

		made = part;
		made.first_index = static_cast < uint32_t > ( out.indices.count ( ) );

		for ( uint32_t i = part.first_index; i < part.first_index + part.index_count; i++ ) {

			int32_t& placed = slot [ assets_model.indices [ i ] ];

			if ( placed < 0 ) {

				placed = out.vertices.count ( );
				out.vertices.push ( assets_model.vertices [ assets_model.indices [ i ] ] );

			}

			out.indices.push ( static_cast < uint32_t > ( placed ) );

		}

	}

	out.name = assets_model.name;
	out.lod_count = 1;
	formats::model_bounds ( out, 1u, ~0ull );

}

int32_t browser::browser::assets_map_pick ( math::rect view, math::vec2 at ) {

	if ( !assets_is_map || view.w < 2.0f || view.h < 2.0f )
		return -1;

	float origin [ 3 ] = { };
	float direction [ 3 ] = { };
	float across = ( at.x - view.x ) / view.w * 2.0f - 1.0f;
	float up = 1.0f - ( at.y - view.y ) / view.h * 2.0f;

	optics::orbit_ray ( assets_camera, view.w / view.h, across, up, origin, direction );

	float best = 1e30f;
	int32_t best_part = -1;

	for ( int32_t p = 0; p < assets_model.parts.count ( ); p++ ) {

		const formats::model_part& part = assets_model.parts [ static_cast < size_t > ( p ) ];
		int32_t slot = assets_material_slot ( part.material.get ( ) );

		if ( slot >= 0 && slot < assets_model_textures.count ( ) && ( assets_model_textures [ static_cast < size_t > ( slot ) ].flags & link::scene_flag_additive ) )
			continue;

		for ( uint32_t i = part.first_index; i + 2 < part.first_index + part.index_count; i += 3 ) {

			float distance = 0.0f;

			if ( map_ray_triangle ( origin, direction, assets_model.vertices [ assets_model.indices [ i ] ].position, assets_model.vertices [ assets_model.indices [ i + 1 ] ].position, assets_model.vertices [ assets_model.indices [ i + 2 ] ].position, distance ) && distance < best ) {

				best = distance;
				best_part = p;

			}

		}

	}

	return best_part >= 0 && best_part < assets_map_owner.count ( ) ? assets_map_owner [ static_cast < size_t > ( best_part ) ] : -1;

}

void browser::browser::assets_map_open_picked ( ) {

	if ( assets_map_picked < 0 || assets_map_picked >= assets_map.objects.count ( ) )
		return;

	staple::writer path;

	formats::resource_path ( assets_map.objects [ static_cast < size_t > ( assets_map_picked ) ].model.get ( ), path );

	int32_t entry = assets_find_entry ( path.text ( ) );

	if ( entry >= 0 ) {

		assets_reveal ( entry );
		assets_select ( entry );

		return;

	}

	for ( int32_t t = 0; t < assets_tabs.count ( ); t++ ) {

		if ( t == assets_tab || formats::find_entry ( assets_tabs [ static_cast < size_t > ( t ) ].archive, path.text ( ) ) < 0 )
			continue;

		assets_switch_tab ( t );
		entry = assets_find_entry ( path.text ( ) );
		assets_reveal ( entry );
		assets_select ( entry );

		return;

	}

	if ( !assets_companion_path.empty ( ) ) {

		staple::text companion = assets_companion_path;

		assets_open ( companion.get ( ) );
		entry = assets_find_entry ( path.text ( ) );

		if ( entry >= 0 ) {

			assets_reveal ( entry );
			assets_select ( entry );

			return;

		}

	}

	assets_note.set ( L"That model is not in any open archive." );

}