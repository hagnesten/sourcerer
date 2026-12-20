#include "browser/tools/source_map/source_map.h"
#include "browser/tools/map/map.h"
#include "formats/bsp/bsp.h"
#include "formats/map_scene/map_scene.h"
#include "formats/mdl/mdl.h"
#include "formats/vtf/vtf.h"
#include "formats/vmt/vmt.h"
#include "formats/archive_index/archive_index.h"
#include "machine/clock/clock.h"
#include "staple/sort/sort.h"
#include "staple/strings/strings.h"
#include "staple/math/math.h"

const wchar_t* const browser::source_sky_sides [ source_sky_faces ] = { L"ft", L"bk", L"lf", L"rt" };

void browser::source_place_vertex ( const formats::model_vertex& from, const float* matrix, formats::model_vertex& out ) {

	float normal [ 3 ] = { };

	out = formats::model_vertex ( );
	stage::transform_point ( matrix, from.position, out.position );

	for ( int32_t i = 0; i < 3; i++ )
		normal [ i ] = from.normal [ 0 ] * matrix [ i ] + from.normal [ 1 ] * matrix [ 4 + i ] + from.normal [ 2 ] * matrix [ 8 + i ];

	float length = math::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );

	for ( int32_t i = 0; i < 3; i++ )
		out.normal [ i ] = normal [ i ] / ( length > 0.0f ? length : 1.0f );

	out.uv [ 0 ] = from.uv [ 0 ];
	out.uv [ 1 ] = from.uv [ 1 ];
	out.weights [ 0 ] = 1.0f;

}

int32_t browser::source_root ( staple::list < int32_t >& parent, int32_t at ) {

	while ( parent [ static_cast < size_t > ( at ) ] != at ) {

		parent [ static_cast < size_t > ( at ) ] = parent [ static_cast < size_t > ( parent [ static_cast < size_t > ( at ) ] ) ];
		at = parent [ static_cast < size_t > ( at ) ];

	}

	return at;

}

bool browser::source_inside ( const float* point, const float* low, const float* high ) {

	return point [ 0 ] >= low [ 0 ] && point [ 0 ] <= high [ 0 ] && point [ 1 ] >= low [ 1 ] && point [ 1 ] <= high [ 1 ] && point [ 2 ] >= low [ 2 ] && point [ 2 ] <= high [ 2 ];

}

void browser::source_sky_place ( float* position, const float* origin, float scale ) {

	for ( int32_t i = 0; i < 3; i++ )
		position [ i ] = ( position [ i ] - origin [ i ] ) * scale;

}

bool browser::source_sky_region ( const formats::map_scene& scene, const formats::model_mesh& world, float* origin, float& scale, staple::list < uint8_t >& sky, float* main_low, float* main_high ) {

	const formats::map_entity* camera = nullptr;
	staple::list < float > spawns;

	for ( const formats::map_entity& entity : scene.entities ) {

		const wchar_t* name = formats::map_entity_value ( entity, L"classname" );

		if ( !name )
			continue;

		if ( staple::same_text ( name, L"sky_camera" ) )
			camera = &entity;

		if ( staple::find_folded ( name, L"info_player_" ) == 0 ) {

			float source [ 3 ] = { };

			if ( staple::parse_reals ( formats::map_entity_value ( entity, L"origin" ), source, 3 ) == 3 ) {

				spawns.push ( source [ 0 ] );
				spawns.push ( source [ 2 ] );
				spawns.push ( -source [ 1 ] );

			}

		}

	}

	int32_t count = world.vertices.count ( );

	sky.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t i = 0; i < 3; i++ ) {

		main_low [ i ] = 1e30f;
		main_high [ i ] = -1e30f;

	}

	if ( world.vertices.empty ( ) || count > static_cast < int32_t > ( formats::lookup_entry_mask ) )
		return false;

	staple::list < int32_t > parent;
	staple::list < uint64_t > keys;

	parent.resize ( static_cast < size_t > ( count ) );
	keys.reserve ( static_cast < size_t > ( count ) );

	for ( int32_t v = 0; v < count; v++ ) {

		const float* p = world.vertices [ static_cast < size_t > ( v ) ].position;
		uint64_t hash = 1469598103934665603ull;

		for ( int32_t i = 0; i < 3; i++ ) {

			hash ^= static_cast < uint64_t > ( static_cast < int64_t > ( math::floor ( p [ i ] + 0.5f ) ) );
			hash *= 1099511628211ull;

		}

		parent [ static_cast < size_t > ( v ) ] = v;
		keys.push ( ( hash << formats::lookup_entry_bits ) | static_cast < uint64_t > ( v ) );

	}

	staple::sort ( keys.data ( ), keys.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	for ( int32_t k = 1; k < keys.count ( ); k++ )
		if ( ( keys [ static_cast < size_t > ( k ) ] >> formats::lookup_entry_bits ) == ( keys [ static_cast < size_t > ( k - 1 ) ] >> formats::lookup_entry_bits ) )
			parent [ static_cast < size_t > ( source_root ( parent, static_cast < int32_t > ( keys [ static_cast < size_t > ( k ) ] & formats::lookup_entry_mask ) ) ) ] = source_root ( parent, static_cast < int32_t > ( keys [ static_cast < size_t > ( k - 1 ) ] & formats::lookup_entry_mask ) );

	for ( int32_t i = 0; i + 2 < world.indices.count ( ); i += 3 ) {

		int32_t a = source_root ( parent, static_cast < int32_t > ( world.indices [ static_cast < size_t > ( i ) ] ) );

		for ( int32_t c = 1; c < 3; c++ )
			parent [ static_cast < size_t > ( source_root ( parent, static_cast < int32_t > ( world.indices [ static_cast < size_t > ( i + c ) ] ) ) ) ] = a;

	}

	staple::list < float > bounds;
	staple::list < uint8_t > seen;

	bounds.fill ( static_cast < size_t > ( count ) * 6, 0.0f );
	seen.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t v = 0; v < count; v++ ) {

		int32_t root = source_root ( parent, v );
		float* box = bounds.data ( ) + static_cast < size_t > ( root ) * 6;
		const float* p = world.vertices [ static_cast < size_t > ( v ) ].position;

		for ( int32_t i = 0; i < 3; i++ ) {

			box [ i ] = seen [ static_cast < size_t > ( root ) ] ? staple::min ( box [ i ], p [ i ] ) : p [ i ];
			box [ i + 3 ] = seen [ static_cast < size_t > ( root ) ] ? staple::max ( box [ i + 3 ], p [ i ] ) : p [ i ];

		}

		seen [ static_cast < size_t > ( root ) ] = 1;

	}

	staple::list < uint8_t > playable;

	playable.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t v = 0; v < count; v++ ) {

		if ( !seen [ static_cast < size_t > ( v ) ] || source_root ( parent, v ) != v )
			continue;

		const float* box = bounds.data ( ) + static_cast < size_t > ( v ) * 6;

		for ( int32_t s = 0; s + 2 < spawns.count ( ); s += 3 ) {

			const float* spot = spawns.data ( ) + s;

			if ( spot [ 0 ] >= box [ 0 ] && spot [ 0 ] <= box [ 3 ] && spot [ 2 ] >= box [ 2 ] && spot [ 2 ] <= box [ 5 ] && spot [ 1 ] >= box [ 1 ] - source_sky_below && spot [ 1 ] <= box [ 4 ] + source_sky_above )
				playable [ static_cast < size_t > ( v ) ] = 1;

		}

	}

	for ( int32_t s = 0; s + 2 < spawns.count ( ); s += 3 ) {

		for ( int32_t i = 0; i < 3; i++ ) {

			float pad = i == 1 ? source_frame_rise : source_frame_reach;

			main_low [ i ] = staple::min ( main_low [ i ], spawns [ static_cast < size_t > ( s + i ) ] - pad );
			main_high [ i ] = staple::max ( main_high [ i ], spawns [ static_cast < size_t > ( s + i ) ] + pad );

		}

	}

	if ( !camera )
		return false;

	float source [ 3 ] = { };
	double read = 0.0;
	const wchar_t* scale_text = formats::map_entity_value ( *camera, L"scale" );

	staple::parse_reals ( formats::map_entity_value ( *camera, L"origin" ), source, 3 );
	scale = scale_text && staple::parse_real ( scale_text, read ) && read > 0.0 ? static_cast < float > ( read ) : source_sky_scale;
	origin [ 0 ] = source [ 0 ];
	origin [ 1 ] = source [ 2 ];
	origin [ 2 ] = -source [ 1 ];

	float best = 1e30f;
	int32_t chosen = -1;

	for ( int32_t v = 0; v < count; v++ ) {

		if ( !seen [ static_cast < size_t > ( v ) ] || source_root ( parent, v ) != v || playable [ static_cast < size_t > ( v ) ] )
			continue;

		const float* box = bounds.data ( ) + static_cast < size_t > ( v ) * 6;
		float area = ( box [ 3 ] - box [ 0 ] ) * ( box [ 5 ] - box [ 2 ] );
		bool across = origin [ 0 ] >= box [ 0 ] && origin [ 0 ] <= box [ 3 ] && origin [ 2 ] >= box [ 2 ] && origin [ 2 ] <= box [ 5 ];
		bool level = origin [ 1 ] >= box [ 1 ] - source_sky_below && origin [ 1 ] <= box [ 4 ] + source_sky_above;

		if ( across && level && area > 1.0f && area < best ) {

			best = area;
			chosen = v;

		}

	}

	if ( chosen < 0 )
		return false;

	const float* box = bounds.data ( ) + static_cast < size_t > ( chosen ) * 6;
	float low [ 3 ] = { box [ 0 ] - ( box [ 3 ] - box [ 0 ] ) * 0.05f, box [ 1 ] - 64.0f, box [ 2 ] - ( box [ 5 ] - box [ 2 ] ) * 0.05f };
	float high [ 3 ] = { box [ 3 ] + ( box [ 3 ] - box [ 0 ] ) * 0.05f, staple::max ( box [ 4 ], origin [ 1 ] ) + source_sky_rise, box [ 5 ] + ( box [ 5 ] - box [ 2 ] ) * 0.05f };

	for ( int32_t s = 0; s + 2 < spawns.count ( ); s += 3 )
		if ( source_inside ( spawns.data ( ) + s, low, high ) )
			return false;

	bool any = false;

	for ( int32_t v = 0; v < count; v++ ) {

		int32_t root = source_root ( parent, v );
		const float* piece = bounds.data ( ) + static_cast < size_t > ( root ) * 6;
		bool inside = !playable [ static_cast < size_t > ( root ) ] && piece [ 0 ] >= low [ 0 ] && piece [ 3 ] <= high [ 0 ] && piece [ 1 ] >= low [ 1 ] && piece [ 4 ] <= high [ 1 ] && piece [ 2 ] >= low [ 2 ] && piece [ 5 ] <= high [ 2 ];

		sky [ static_cast < size_t > ( v ) ] = inside ? 1 : 0;
		any = any || inside;

	}

	for ( int32_t i = 0; i < 3; i++ ) {

		origin [ i + 3 ] = low [ i ];
		origin [ i + 6 ] = high [ i ];

	}

	return any;

}

bool browser::browser::assets_studio_mesh ( const wchar_t* path, formats::model_mesh& out ) {

	staple::list < uint8_t > mdl;
	staple::list < uint8_t > vvd;
	staple::list < uint8_t > vtx;
	staple::text vvd_path;
	staple::list < staple::text > vtx_paths;
	formats::studio_info info;
	staple::text problem;

	if ( !assets_read_any ( path, mdl ) )
		return false;

	formats::studio_sibling_paths ( path, vvd_path, vtx_paths );
	assets_read_any ( vvd_path.get ( ), vvd );

	for ( const staple::text& candidate : vtx_paths ) {

		if ( assets_read_any ( candidate.get ( ), vtx ) && !vtx.empty ( ) )
			break;

		vtx.clear ( );

	}

	if ( !formats::load_studio_model ( mdl.data ( ), static_cast < uint64_t > ( mdl.count ( ) ), vvd.data ( ), static_cast < uint64_t > ( vvd.count ( ) ), vtx.data ( ), static_cast < uint64_t > ( vtx.count ( ) ), out, info, problem ) )
		return false;

	assets_resolve_studio ( out, info );

	return true;

}

bool browser::browser::assets_load_bsp_map ( int32_t index ) {

	uint64_t started = machine::counter ( );
	formats::map_scene scene;
	staple::text problem;

	if ( !formats::load_bsp ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), scene, problem ) )
		return false;

	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( );
	const wchar_t* leaf = path;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'/' || *at == L'\\' ? at + 1 : leaf;

	assets_is_map = true;
	assets_open_companion ( );
	assets_map = formats::map_world ( );
	assets_map.name.set ( leaf );
	assets_map.sky.set ( scene.sky.get ( ) );
	assets_map_owner.clear ( );
	assets_map_missing = 0;
	assets_map_loaded = 0;

	formats::model_mesh combined;
	formats::map_object& world = assets_map.objects.emplace ( );

	world.label.set ( L"World" );
	world.kind = formats::map_object_kind::WORLD;

	for ( const formats::map_mesh& mesh : scene.meshes ) {

		if ( mesh.indices.empty ( ) || map_tool_material ( mesh.material.get ( ) ) )
			continue;

		formats::model_part& made = combined.parts.emplace ( );
		uint32_t base = static_cast < uint32_t > ( combined.vertices.count ( ) );

		made.first_index = static_cast < uint32_t > ( combined.indices.count ( ) );
		made.material = mesh.material;

		for ( const formats::map_vertex& vertex : mesh.vertices ) {

			formats::model_vertex& placed = combined.vertices.emplace ( );

			for ( int32_t i = 0; i < 3; i++ ) {

				placed.position [ i ] = vertex.position [ i ];
				placed.normal [ i ] = vertex.normal [ i ];

			}

			placed.uv [ 0 ] = vertex.uv [ 0 ];
			placed.uv [ 1 ] = vertex.uv [ 1 ];
			placed.weights [ 0 ] = 1.0f;

		}

		for ( uint32_t index_value : mesh.indices )
			combined.indices.push ( base + index_value );

		made.index_count = static_cast < uint32_t > ( mesh.indices.count ( ) );
		assets_map_owner.push ( 0 );

	}

	assets_map_loaded = 1;

	float sky_frame [ 9 ] = { };
	float sky_scale = source_sky_scale;
	float main_low [ 3 ] = { };
	float main_high [ 3 ] = { };
	staple::list < uint8_t > sky_vertex;
	bool skyboxed = source_sky_region ( scene, combined, sky_frame, sky_scale, sky_vertex, main_low, main_high );
	const float* sky_origin = sky_frame;
	const float* sky_low = sky_frame + 3;
	const float* sky_high = sky_frame + 6;
	bool framed = main_low [ 0 ] <= main_high [ 0 ];

	for ( int32_t v = 0; v < combined.vertices.count ( ); v++ ) {

		formats::model_vertex& vertex = combined.vertices [ static_cast < size_t > ( v ) ];

		if ( skyboxed && sky_vertex [ static_cast < size_t > ( v ) ] ) {

			source_sky_place ( vertex.position, sky_origin, sky_scale );

			continue;

		}

		for ( int32_t i = 0; i < 3 && !framed; i++ ) {

			main_low [ i ] = v == 0 ? vertex.position [ i ] : staple::min ( main_low [ i ], vertex.position [ i ] );
			main_high [ i ] = v == 0 ? vertex.position [ i ] : staple::max ( main_high [ i ], vertex.position [ i ] );

		}

	}

	staple::list < staple::text > cache_names;
	staple::list < formats::model_mesh > cache;

	for ( int32_t p = 0; p < scene.props.count ( ) && p < source_map_prop_limit; p++ ) {

		const formats::map_prop& prop = scene.props [ static_cast < size_t > ( p ) ];
		int32_t found = -1;

		for ( int32_t k = 0; k < cache_names.count ( ) && found < 0; k++ )
			if ( !staple::compare_folded ( cache_names [ static_cast < size_t > ( k ) ].get ( ), prop.model.get ( ) ) )
				found = k;

		if ( found < 0 ) {

			formats::model_mesh& loaded = cache.emplace ( );

			cache_names.push ( prop.model );
			found = cache.count ( ) - 1;

			if ( !assets_studio_mesh ( prop.model.get ( ), loaded ) ) {

				loaded = formats::model_mesh ( );
				assets_map_missing++;

			}

		}

		const formats::model_mesh& mesh = cache [ static_cast < size_t > ( found ) ];

		if ( mesh.parts.empty ( ) )
			continue;

		formats::map_object& object = assets_map.objects.emplace ( );
		int32_t owner_index = assets_map.objects.count ( ) - 1;

		object.model = prop.model;
		object.label.set ( prop.from_entity ? L"Prop" : L"Static prop" );
		object.kind = formats::map_object_kind::ENTITY;
		assets_map_loaded++;

		staple::list < int32_t > slot;
		float where [ 3 ] = { prop.position [ 0 ], prop.position [ 2 ], -prop.position [ 1 ] };
		bool in_sky = skyboxed && source_inside ( where, sky_low, sky_high );

		slot.fill ( static_cast < size_t > ( mesh.vertices.count ( ) ), -1 );

		for ( const formats::model_part& part : mesh.parts ) {

			if ( !( part.lod_mask & 1u ) || !( part.group_mask & mesh.default_groups ) || !part.index_count )
				continue;

			formats::model_part& made = combined.parts.emplace ( );

			made.first_index = static_cast < uint32_t > ( combined.indices.count ( ) );
			made.material = part.material;

			for ( uint32_t i = part.first_index; i < part.first_index + part.index_count && i < static_cast < uint32_t > ( mesh.indices.count ( ) ); i++ ) {

				uint32_t vertex = mesh.indices [ i ];

				if ( vertex >= static_cast < uint32_t > ( mesh.vertices.count ( ) ) )
					continue;

				int32_t& placed = slot [ vertex ];

				if ( placed < 0 ) {

					placed = combined.vertices.count ( );

					formats::model_vertex& made_vertex = combined.vertices.emplace ( );

					source_place_vertex ( mesh.vertices [ vertex ], prop.matrix, made_vertex );

					if ( in_sky )
						source_sky_place ( made_vertex.position, sky_origin, sky_scale );

				}

				combined.indices.push ( static_cast < uint32_t > ( placed ) );

			}

			made.index_count = static_cast < uint32_t > ( combined.indices.count ( ) ) - made.first_index;
			assets_map_owner.push ( owner_index );

		}

	}

	assets_map_focused = main_low [ 0 ] < main_high [ 0 ];

	for ( int32_t i = 0; i < 3; i++ ) {

		assets_map_focus [ i ] = main_low [ i ];
		assets_map_focus [ i + 3 ] = main_high [ i ];

	}

	assets_map_adopt ( combined );

	assets_map_has_sky = false;

	for ( const wchar_t* side : source_sky_sides ) {

		formats::vmt_material vmt;
		staple::text texture;
		staple::writer material;
		staple::list < uint8_t > bytes;
		formats::vtf_layout layout;
		formats::texture_image image;
		staple::list < uint8_t > bgra;

		material.add ( L"materials/skybox/" ).add ( scene.sky.get ( ) ).add ( side ).add ( L".vmt" );

		if ( scene.sky.empty ( ) || !stage::load_vmt ( *this, material.text ( ), vmt ) || !formats::vmt_texture ( vmt, L"$basetexture", texture ) || !assets_read_any ( texture.get ( ), bytes ) || !formats::read_vtf_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) )
			continue;

		if ( !formats::decode_vtf_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, staple::max ( layout.mips - 1, 0 ), 0, image, problem ) )
			continue;

		formats::texture_display ( image, formats::channel_red | formats::channel_green | formats::channel_blue, 0.0f, bgra );

		double sum [ 3 ] = { };
		double weight = 0.0;

		for ( int32_t i = 0; i + 3 < bgra.count ( ); i += 4 ) {

			sum [ 0 ] += bgra [ static_cast < size_t > ( i + 2 ) ];
			sum [ 1 ] += bgra [ static_cast < size_t > ( i + 1 ) ];
			sum [ 2 ] += bgra [ static_cast < size_t > ( i ) ];
			weight += 255.0;

		}

		if ( weight > 0.0 ) {

			assets_map_sky = optics::color ( static_cast < float > ( sum [ 0 ] / weight ), static_cast < float > ( sum [ 1 ] / weight ), static_cast < float > ( sum [ 2 ] / weight ), 1.0f );
			assets_map_has_sky = true;

			break;

		}

	}

	uint64_t rate = machine::counter_rate ( );

	assets_map_seconds = rate ? static_cast < double > ( machine::counter ( ) - started ) / static_cast < double > ( rate ) : 0.0;

	return true;

}