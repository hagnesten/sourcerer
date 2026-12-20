#include "browser/common/stage/stage.h"
#include "staple/math/math.h"
#include "staple/strings/strings.h"
#include "staple/writer/writer.h"
#include "staple/utility/utility.h"
#include "staple/clock/clock.h"

int32_t stage::particle_stage::texture ( const wchar_t* name, formats::texture_sheet& sheet, bool alpha_from_rgb ) {

	sheet = formats::texture_sheet ( );

	if ( !name || !*name )
		return -1;

	staple::writer key;

	key.add ( name ).add ( alpha_from_rgb ? L"|rgb-alpha" : L"" );

	for ( int32_t i = 0; i < textures.count ( ); i++ ) {

		if ( !staple::compare_folded ( textures [ static_cast < size_t > ( i ) ].get ( ), key.text ( ) ) ) {

			sheet = sheets [ static_cast < size_t > ( i ) ];

			return maps [ static_cast < size_t > ( i ) ].pixels.empty ( ) ? -1 : i;

		}

	}

	if ( textures.count ( ) >= particle_puff_slot )
		return -1;

	textures.push ( staple::text ( key.text ( ) ) );
	maps.emplace ( );
	sheets.emplace ( );

	int32_t slot = textures.count ( ) - 1;
	staple::list < uint8_t > bytes;
	formats::vtex_layout layout;

	if ( source && source->read_bytes ( staple::writer ( ).add ( name ).add ( staple::ends_with_folded ( name, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) && formats::read_vtex_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) )
		formats::read_vtex_sheet ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, sheets [ static_cast < size_t > ( slot ) ] );

	if ( source )
		source->read_map ( name, maps [ static_cast < size_t > ( slot ) ] );

	model_map& map = maps [ static_cast < size_t > ( slot ) ];

	if ( alpha_from_rgb && map.format != 9 && !bytes.empty ( ) ) {

		formats::texture_image image;
		staple::text problem;
		int32_t mip = 0;

		while ( mip + 1 < layout.info.mips && formats::vtex_level_width ( layout, mip ) > particle_decode_limit )
			mip++;

		if ( formats::decode_vtex_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, mip, 0, image, problem ) ) {

			formats::texture_display ( image, formats::channel_red | formats::channel_green | formats::channel_blue | formats::channel_alpha, 0.0f, map.pixels );
			map.width = image.width;
			map.height = image.height;
			map.format = 9;

		}

	}

	if ( alpha_from_rgb && map.format == 9 )
		for ( int32_t at = 0; at + 3 < map.pixels.count ( ); at += 4 ) {

			uint8_t* pixel = &map.pixels [ static_cast < size_t > ( at ) ];
			int32_t bright = staple::max ( staple::max ( pixel [ 0 ], pixel [ 1 ] ), pixel [ 2 ] );

			pixel [ 3 ] = static_cast < uint8_t > ( bright * pixel [ 3 ] / 255 );

		}

	sheet = sheets [ static_cast < size_t > ( slot ) ];
	revision++;

	return maps [ static_cast < size_t > ( slot ) ].pixels.empty ( ) ? -1 : slot;

}

void stage::frame_particles ( const float* bounds, optics::orbit_camera& camera ) {

	const float fallback [ 6 ] = { -64.0f, -64.0f, -64.0f, 64.0f, 64.0f, 64.0f };
	float reach = 0.0f;

	for ( int32_t i = 0; i < 3; i++ )
		bounds = bounds [ i + 3 ] <= bounds [ i ] ? fallback : bounds;

	for ( int32_t i = 0; i < 3; i++ )
		reach = staple::max ( reach, bounds [ i + 3 ] - bounds [ i ] );

	camera = optics::orbit_camera ( );
	camera.center [ 0 ] = ( bounds [ 0 ] + bounds [ 3 ] ) * 0.5f;
	camera.center [ 1 ] = ( bounds [ 2 ] + bounds [ 5 ] ) * 0.5f;
	camera.center [ 2 ] = -( bounds [ 1 ] + bounds [ 4 ] ) * 0.5f;
	camera.distance = staple::clamp ( reach * 1.6f, 40.0f, 6000.0f );
	camera.pitch = 0.25f;

}

int32_t stage::particle_stage::model ( const wchar_t* path ) {

	if ( !path || !*path )
		return -1;

	for ( int32_t i = 0; i < model_names.count ( ); i++ )
		if ( !staple::compare_folded ( model_names [ static_cast < size_t > ( i ) ].get ( ), path ) )
			return models [ static_cast < size_t > ( i ) ].vertices.empty ( ) ? -1 : i;

	if ( model_names.count ( ) >= particle_model_limit )
		return -1;

	model_names.push ( staple::text ( path ) );
	models.emplace ( );
	model_maps.emplace ( );

	int32_t index = model_names.count ( ) - 1;
	formats::model_mesh& mesh = models [ static_cast < size_t > ( index ) ];
	staple::list < uint8_t > bytes;
	staple::text problem;

	if ( source && source->read_bytes ( staple::writer ( ).add ( path ).add ( staple::ends_with_folded ( path, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) && !formats::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem ) )
		mesh = formats::model_mesh ( );

	for ( const formats::model_part& part : mesh.parts ) {

		staple::list < uint8_t > material;
		staple::text color;

		if ( part.material.empty ( ) || !source || !source->read_bytes ( staple::writer ( ).add ( part.material.get ( ) ).add ( staple::ends_with_folded ( part.material.get ( ), L"_c" ) ? L"" : L"_c" ).text ( ), material ) )
			continue;

		if ( formats::material_texture ( material.data ( ), static_cast < uint64_t > ( material.count ( ) ), color ) )
			source->read_map ( color.get ( ), model_maps [ static_cast < size_t > ( index ) ] );

		break;

	}

	model_revision++;

	return mesh.vertices.empty ( ) ? -1 : index;

}

bool stage::particle_stage::model_ready ( const wchar_t* path ) const {

	for ( int32_t i = 0; path && i < model_names.count ( ); i++ )
		if ( !staple::compare_folded ( model_names [ static_cast < size_t > ( i ) ].get ( ), path ) )
			return !models [ static_cast < size_t > ( i ) ].vertices.empty ( );

	return false;

}

int32_t stage::particle_stage::model_mesh ( const formats::particle_scene& scene, staple::list < float >& packed, staple::list < uint32_t >& indices, staple::list < int32_t >& parts ) const {

	int32_t vertex_total = 0;
	int32_t stand_found = -1;

	for ( int32_t i = 0; !stand_in.empty ( ) && i < model_names.count ( ) && stand_found < 0; i++ )
		stand_found = !staple::compare_folded ( model_names [ static_cast < size_t > ( i ) ].get ( ), stand_in.get ( ) ) && !models [ static_cast < size_t > ( i ) ].vertices.empty ( ) ? i : -1;

	if ( stand_found >= 0 && stand_in_control >= 0 && stand_in_control < formats::particle_control_limit ) {

		const formats::model_mesh& mesh = models [ static_cast < size_t > ( stand_found ) ];
		const float* at = scene.control [ stand_in_control ];
		int32_t first = indices.count ( );

		for ( const formats::model_vertex& vertex : mesh.vertices ) {

			packed.push ( at [ 0 ] + vertex.position [ 0 ] );
			packed.push ( at [ 2 ] + vertex.position [ 1 ] );
			packed.push ( -at [ 1 ] + vertex.position [ 2 ] );
			packed.push ( vertex.normal [ 0 ] );
			packed.push ( vertex.normal [ 1 ] );
			packed.push ( vertex.normal [ 2 ] );
			packed.push ( vertex.uv [ 0 ] );
			packed.push ( vertex.uv [ 1 ] );

		}

		for ( const formats::model_part& part : mesh.parts ) {

			if ( !( part.lod_mask & 1u ) || !( part.group_mask & mesh.default_groups ) )
				continue;

			for ( uint32_t k = 0; k < part.index_count && part.first_index + k < static_cast < uint32_t > ( mesh.indices.count ( ) ); k++ )
				indices.push ( mesh.indices [ static_cast < size_t > ( part.first_index + k ) ] );

		}

		vertex_total += mesh.vertices.count ( );

		if ( indices.count ( ) > first ) {

			parts.push ( first );
			parts.push ( indices.count ( ) - first );
			parts.push ( stand_found );

		}

	}

	for ( const formats::particle_instance& instance : scene.instances ) {

		if ( instance.entry < 0 || instance.entry >= scene.entries.count ( ) )
			continue;

		const formats::particle_entry& entry = scene.entries [ static_cast < size_t > ( instance.entry ) ];

		if ( entry.hidden )
			continue;

		for ( const formats::particle_renderer& renderer : entry.system.renderers ) {

			int32_t found = -1;

			if ( renderer.off )
				continue;

			for ( int32_t i = 0; renderer.draw == formats::particle_draw::MODELS && i < model_names.count ( ) && found < 0; i++ )
				found = !staple::compare_folded ( model_names [ static_cast < size_t > ( i ) ].get ( ), renderer.model.get ( ) ) && !models [ static_cast < size_t > ( i ) ].vertices.empty ( ) ? i : -1;

			if ( found < 0 )
				continue;

			const formats::model_mesh& mesh = models [ static_cast < size_t > ( found ) ];

			for ( const formats::particle& item : instance.particles ) {

				if ( vertex_total + mesh.vertices.count ( ) > particle_model_vertex_limit )
					break;

				float scale = renderer.ignore_radius ? 1.0f : item.radius;
				float degrees [ 3 ] = { item.pitch / formats::particle_degrees, item.yaw / formats::particle_degrees, item.roll / formats::particle_degrees };
				float m [ 9 ] = { };
				uint32_t base_vertex = static_cast < uint32_t > ( vertex_total );

				formats::particle_angle_matrix ( degrees, m );

				for ( const formats::model_vertex& vertex : mesh.vertices ) {

					float local [ 3 ] = { vertex.position [ 0 ] * scale, -vertex.position [ 2 ] * scale, vertex.position [ 1 ] * scale };
					float turned [ 3 ] = { vertex.normal [ 0 ], -vertex.normal [ 2 ], vertex.normal [ 1 ] };
					float world [ 3 ] = { };
					float normal [ 3 ] = { };

					for ( int32_t r = 0; r < 3; r++ ) {

						world [ r ] = item.position [ r ] + m [ r * 3 ] * local [ 0 ] + m [ r * 3 + 1 ] * local [ 1 ] + m [ r * 3 + 2 ] * local [ 2 ];
						normal [ r ] = m [ r * 3 ] * turned [ 0 ] + m [ r * 3 + 1 ] * turned [ 1 ] + m [ r * 3 + 2 ] * turned [ 2 ];

					}

					packed.push ( world [ 0 ] );
					packed.push ( world [ 2 ] );
					packed.push ( -world [ 1 ] );
					packed.push ( normal [ 0 ] );
					packed.push ( normal [ 2 ] );
					packed.push ( -normal [ 1 ] );
					packed.push ( vertex.uv [ 0 ] );
					packed.push ( vertex.uv [ 1 ] );

				}

				vertex_total += mesh.vertices.count ( );

				int32_t first = indices.count ( );
				uint64_t groups = mesh.default_groups;

				if ( renderer.submodel_field >= 0 && mesh.mesh_groups.count ( ) > 1 ) {

					float value [ 3 ] = { };

					if ( formats::particle_field_read ( item, renderer.submodel_field, value ) > 0 )
						groups = 1ull << ( static_cast < uint32_t > ( staple::max ( value [ 0 ], 0.0f ) ) % static_cast < uint32_t > ( staple::min ( mesh.mesh_groups.count ( ), 64 ) ) );

				}

				for ( const formats::model_part& part : mesh.parts ) {

					if ( !( part.lod_mask & 1u ) || !( part.group_mask & groups ) )
						continue;

					for ( uint32_t k = 0; k < part.index_count && part.first_index + k < static_cast < uint32_t > ( mesh.indices.count ( ) ); k++ )
						indices.push ( mesh.indices [ static_cast < size_t > ( part.first_index + k ) ] + base_vertex );

				}

				if ( indices.count ( ) > first ) {

					parts.push ( first );
					parts.push ( indices.count ( ) - first );
					parts.push ( found );

				}

			}

		}

	}

	return vertex_total;

}

void stage::particle_stage::forget ( ) {

	textures.clear ( );
	maps.clear ( );
	sheets.clear ( );
	model_names.clear ( );
	models.clear ( );
	model_maps.clear ( );
	model_revision++;
	revision++;

}

void stage::particle_stage::restart ( formats::particle_scene& scene, particle_player& player ) {

	formats::reset_particle_scene ( scene );
	player.clock = 0.0;
	player.carry = 0.0f;

}

void stage::particle_stage::step ( formats::particle_scene& scene, particle_player& player ) {

	double now = kit ? kit->clock : 0.0;
	double elapsed = player.clock > 0.0 ? staple::min ( now - player.clock, 0.25 ) : 0.0;

	player.clock = now;

	if ( !player.playing )
		return;

	player.carry += static_cast < float > ( elapsed ) * player.speed;

	int32_t steps = 0;
	double started = staple::seconds ( );

	while ( player.carry >= formats::particle_step && steps < 30 ) {

		formats::step_particle_scene ( scene, formats::particle_step );
		player.carry -= formats::particle_step;
		steps++;

	}

	if ( steps > 0 ) {

		step_seconds = ( staple::seconds ( ) - started ) / static_cast < double > ( steps );
		steps_taken += steps;

	}

	if ( player.loop && formats::live_particles ( scene ) == 0 && scene.time > 0.5f ) {

		bool waiting = false;

		for ( const formats::particle_instance& instance : scene.instances )
			waiting = waiting || !instance.started || scene.time < instance.delay;

		if ( !waiting )
			restart ( scene, player );

	}

}

void stage::particle_stage::slots ( formats::particle_scene& scene ) {

	for ( formats::particle_entry& entry : scene.entries ) {

		if ( entry.slots.count ( ) == entry.system.renderers.count ( ) )
			continue;

		entry.sheets.resize ( static_cast < size_t > ( entry.system.renderers.count ( ) ) );
		entry.slots.resize ( static_cast < size_t > ( entry.system.renderers.count ( ) ) );

		for ( int32_t r = 0; r < entry.system.renderers.count ( ); r++ ) {

			formats::particle_renderer& renderer = entry.system.renderers [ static_cast < size_t > ( r ) ];
			if ( renderer.draw == formats::particle_draw::MODELS )
				model ( renderer.model.get ( ) );

			int32_t slot = texture ( renderer.texture.get ( ), entry.sheets [ static_cast < size_t > ( r ) ], renderer.alpha_from_rgb );

			if ( slot < 0 ) {

				slot = particle_puff_slot;
				renderer.overbright = staple::min ( renderer.overbright, particle_puff_brightness );

			}

			entry.slots [ static_cast < size_t > ( r ) ] = slot;

		}

	}

}

void stage::particle_stage::render ( formats::particle_scene& scene, particle_player& player, const optics::orbit_camera& camera, const scene_frame& frame, optics::color background ) {

	if ( !kit || !kit->gpu )
		return;

	link::host* gpu = kit->gpu;

	if ( gpu->scene_claim ( this ) ) {

		uploaded = -1;
		model_uploaded = -1;

	}

	if ( model_uploaded != model_revision ) {

		for ( int32_t slot = 0; slot < link::scene_material_slots; slot++ ) {

			const model_map* map = slot < model_maps.count ( ) ? &model_maps [ static_cast < size_t > ( slot ) ] : nullptr;

			if ( map && !map->pixels.empty ( ) )
				gpu->scene_texture ( slot * link::scene_map_count, map->pixels.data ( ), map->width, map->height, map->format );
			else
				gpu->scene_texture ( slot * link::scene_map_count, nullptr, 0, 0, 0 );

			for ( int32_t m = 1; m < link::scene_map_count; m++ )
				gpu->scene_texture ( slot * link::scene_map_count + m, nullptr, 0, 0, 0 );

			gpu->scene_material_flags ( slot, 0 );

		}

		model_uploaded = model_revision;

	}

	upload_textures ( );

	staple::list < float > vertices;
	staple::list < int32_t > batches;

	build_quads ( scene, player, camera, vertices, batches );

	staple::list < float > mesh_vertices;
	staple::list < uint32_t > mesh_indices;
	staple::list < int32_t > mesh_parts;
	int32_t mesh_count = model_mesh ( scene, mesh_vertices, mesh_indices, mesh_parts );

	if ( mesh_count > 0 && !mesh_indices.empty ( ) && gpu->scene_mesh ( mesh_vertices.data ( ), mesh_count, mesh_indices.data ( ), mesh_indices.count ( ) ) ) {

		gpu->scene_parts ( mesh_parts.data ( ), mesh_parts.count ( ) / 3 );
		gpu->scene_show_mesh ( true );

	} else
		gpu->scene_show_mesh ( false );
	gpu->scene_lines ( overlay.data ( ), overlay.count ( ) / stage::overlay_floats );
	gpu->particle_upload ( vertices.data ( ), vertices.count ( ) / formats::particle_vertex_floats, batches.data ( ), batches.count ( ) / formats::particle_batch_ints );
	gpu->scene_render ( frame.matrix, frame.light, frame.eye, frame.width, frame.height, background );
	kit->redraw ( 2 );

}

void stage::particle_stage::upload_textures ( ) {

	if ( !kit || !kit->gpu || uploaded == revision )
		return;

	link::host* gpu = kit->gpu;

	for ( int32_t slot = 0; slot < particle_puff_slot; slot++ ) {

		const model_map* map = slot < maps.count ( ) ? &maps [ static_cast < size_t > ( slot ) ] : nullptr;

		if ( map && !map->pixels.empty ( ) )
			gpu->particle_texture ( slot, map->pixels.data ( ), map->width, map->height, map->format );
		else
			gpu->particle_texture ( slot, nullptr, 0, 0, 0 );

	}

	staple::list < uint8_t > puff;

	formats::particle_puff_texture ( particle_puff_size, puff );
	gpu->particle_texture ( particle_puff_slot, puff.data ( ), particle_puff_size, particle_puff_size, 9 );
	uploaded = revision;

}

void stage::particle_stage::build_quads ( formats::particle_scene& scene, particle_player& player, const optics::orbit_camera& camera, staple::list < float >& vertices, staple::list < int32_t >& batches ) {

	step ( scene, player );

	float direction [ 3 ] = { };

	optics::orbit_direction ( camera, direction );

	float forward [ 3 ] = { -direction [ 0 ], -direction [ 1 ], -direction [ 2 ] };
	float right [ 3 ] = { -math::cos ( camera.yaw ), 0.0f, math::sin ( camera.yaw ) };
	float up [ 3 ] = { right [ 1 ] * forward [ 2 ] - right [ 2 ] * forward [ 1 ], right [ 2 ] * forward [ 0 ] - right [ 0 ] * forward [ 2 ], right [ 0 ] * forward [ 1 ] - right [ 1 ] * forward [ 0 ] };

	if ( up [ 1 ] < 0.0f )
		for ( int32_t i = 0; i < 3; i++ )
			up [ i ] = -up [ i ];

	formats::particle_quads ( scene, right, up, forward, vertices, batches );

	float fade = ghost_fade;

	for ( staple::list < formats::particle_instance >& ghost : ghosts ) {

		staple::list < float > ghost_vertices;
		staple::list < int32_t > ghost_batches;
		int32_t offset = vertices.count ( ) / formats::particle_vertex_floats;

		scene.instances.swap ( ghost );
		formats::particle_quads ( scene, right, up, forward, ghost_vertices, ghost_batches );
		scene.instances.swap ( ghost );

		for ( int32_t i = 8; i < ghost_vertices.count ( ); i += formats::particle_vertex_floats )
			ghost_vertices [ static_cast < size_t > ( i ) ] *= fade;

		for ( float value : ghost_vertices )
			vertices.push ( value );

		for ( int32_t i = 0; i < ghost_batches.count ( ); i++ )
			batches.push ( ghost_batches [ static_cast < size_t > ( i ) ] + ( i % formats::particle_batch_ints == 0 ? offset : 0 ) );

		fade *= 0.6f;

	}

	quads = vertices.count ( ) / formats::particle_vertex_floats / 6;

}