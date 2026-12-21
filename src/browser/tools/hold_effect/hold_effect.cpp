#include "browser/tools/hold_effect/hold_effect.h"
#include "browser/tools/hold/hold.h"
#include "browser/common/effect_load/effect_load.h"
#include "staple/math/math.h"
#include "staple/strings/strings.h"
#include "staple/writer/writer.h"

bool browser::browser::assets_fx_set ( int32_t entry ) {

	assets_fx_entry = -1;
	assets_fx_scene = formats::particle_scene ( );
	assets_fx_stage.forget ( );
	assets_fx_points.clear ( );
	assets_fx_points_model = -1;
	assets_fx_clock = 0.0;
	assets_fx_carry = 0.0f;
	redraw ( 2 );

	if ( entry < 0 || entry >= assets_archive.entries.count ( ) )
		return false;

	if ( !stage::load_effect_path ( assets_archive.entries [ static_cast < size_t > ( entry ) ].path.get ( ), *this, assets_fx_scene ) || assets_fx_scene.entries.empty ( ) ) {

		assets_fx_scene = formats::particle_scene ( );

		return false;

	}

	assets_fx_stage.kit = this;
	assets_fx_stage.source = this;
	assets_fx_stage.slots ( assets_fx_scene );
	formats::reset_particle_scene ( assets_fx_scene );
	assets_fx_entry = entry;

	return true;

}

int32_t browser::browser::assets_fx_pack_effect ( int32_t weapon ) {

	if ( weapon < 0 || weapon >= assets_archive.entries.count ( ) )
		return -1;

	int32_t part = assets_archive.entries [ static_cast < size_t > ( weapon ) ].part;
	int32_t first = -1;
	int32_t last = -1;

	for ( int32_t m = 0; m + 1 < assets_archive.mount_parts.count ( ); m += 2 )
		if ( part >= assets_archive.mount_parts [ static_cast < size_t > ( m ) ] && part < assets_archive.mount_parts [ static_cast < size_t > ( m + 1 ) ] ) {

			first = assets_archive.mount_parts [ static_cast < size_t > ( m ) ];
			last = assets_archive.mount_parts [ static_cast < size_t > ( m + 1 ) ];

		}

	if ( first < 0 )
		return -1;

	staple::list < int32_t > effects;

	for ( int32_t e = 0; e < assets_archive.entries.count ( ); e++ ) {

		const formats::asset_entry& item = assets_archive.entries [ static_cast < size_t > ( e ) ];

		if ( item.part >= first && item.part < last && staple::ends_with_folded ( item.path.get ( ), L".vpcf_c" ) )
			effects.push ( e );

	}

	staple::list < staple::text > children;

	for ( int32_t other : effects ) {

		staple::list < uint8_t > bytes;
		formats::particle_system system;

		if ( !assets_read_any ( assets_archive.entries [ static_cast < size_t > ( other ) ].path.get ( ), bytes ) || !formats::load_particle_system ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), system ) )
			continue;

		for ( const formats::particle_child& child : system.children )
			children.push ( staple::text ( child.path.get ( ) ) );

	}

	for ( int32_t candidate : effects ) {

		staple::writer stem;
		const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( candidate ) ].path.get ( );
		bool child = false;

		stem.add ( path );

		staple::text plain ( stem.text ( ) );

		if ( stem.size ( ) > 2 ) {

			staple::writer trimmed;

			for ( int32_t i = 0; i < stem.size ( ) - 2; i++ )
				trimmed.add ( stem.text ( ) [ i ] );

			plain.set ( trimmed.text ( ) );

		}

		for ( const staple::text& used : children )
			child = child || !staple::compare_folded ( used.get ( ), plain.get ( ) ) || !staple::compare_folded ( used.get ( ), path );

		if ( !child )
			return candidate;

	}

	return -1;

}

void browser::browser::assets_fx_collect_points ( ) {

	assets_fx_points.clear ( );
	assets_fx_points_model = assets_model_revision;
	assets_fx_points_textures = assets_textures_revision;

	if ( assets_hold_part_start < 0 || assets_hold_vertex_start < 0 )
		return;

	staple::list < uint8_t > taken;
	staple::list < int32_t > all;

	taken.fill ( static_cast < size_t > ( assets_model.vertices.count ( ) ), 0 );

	for ( int32_t p = assets_hold_part_start; p < assets_model.parts.count ( ); p++ ) {

		const formats::model_part& part = assets_model.parts [ static_cast < size_t > ( p ) ];
		int32_t slot = assets_material_slot ( assets_part_material ( part ) );
		const model_texture* texture = slot >= 0 && slot < assets_model_textures.count ( ) ? &assets_model_textures [ static_cast < size_t > ( slot ) ] : nullptr;

		for ( uint32_t i = part.first_index; i < part.first_index + part.index_count && i < static_cast < uint32_t > ( assets_model.indices.count ( ) ); i++ ) {

			int32_t v = static_cast < int32_t > ( assets_model.indices [ i ] );

			if ( v < assets_hold_vertex_start || v >= assets_model.vertices.count ( ) || taken [ static_cast < size_t > ( v ) ] )
				continue;

			taken [ static_cast < size_t > ( v ) ] = 1;
			all.push ( v );

			const formats::model_vertex& vertex = assets_model.vertices [ static_cast < size_t > ( v ) ];

			if ( texture && stage::illum_mask_at ( *texture, vertex.uv [ 0 ], vertex.uv [ 1 ] ) >= hold_fx_glow_least && assets_fx_points.count ( ) < hold_fx_point_limit )
				assets_fx_points.push ( v );

		}

	}

	if ( assets_fx_points.empty ( ) )
		for ( int32_t k = 0; k < all.count ( ) && k < hold_fx_point_limit; k++ )
			assets_fx_points.push ( all [ static_cast < size_t > ( k * staple::max ( all.count ( ) / hold_fx_point_limit, 1 ) ) % static_cast < size_t > ( all.count ( ) ) ] );

}

bool browser::browser::assets_fx_build ( staple::list < float >& vertices, staple::list < int32_t >& batches ) {

	vertices.clear ( );
	batches.clear ( );

	if ( assets_fx_entry < 0 || assets_fx_scene.entries.empty ( ) || !assets_hold_active || assets_hold_weapon < 0 )
		return false;

	if ( assets_fx_points_model != assets_model_revision || assets_fx_points_textures != assets_textures_revision )
		assets_fx_collect_points ( );

	if ( assets_fx_points.empty ( ) )
		return false;

	double elapsed = assets_fx_clock > 0.0 ? staple::min ( clock - assets_fx_clock, hold_fx_elapsed_limit ) : 0.0;
	bool skinned = assets_skinned_packed.count ( ) >= assets_model.vertices.count ( ) * 8;

	assets_fx_clock = clock;
	assets_fx_carry += static_cast < float > ( elapsed );

	for ( int32_t steps = 0; assets_fx_carry >= formats::particle_step && steps < hold_fx_steps_limit; steps++ ) {

		int32_t pick = static_cast < int32_t > ( formats::particle_random ( assets_fx_random ) * static_cast < float > ( assets_fx_points.count ( ) ) );
		int32_t v = assets_fx_points [ static_cast < size_t > ( staple::clamp ( pick, 0, assets_fx_points.count ( ) - 1 ) ) ];
		const float* at = skinned ? assets_skinned_packed.data ( ) + static_cast < size_t > ( v ) * 8 : assets_model.vertices [ static_cast < size_t > ( v ) ].position;

		assets_fx_scene.control_base [ 0 ] [ 0 ] = at [ 0 ];
		assets_fx_scene.control_base [ 0 ] [ 1 ] = -at [ 2 ];
		assets_fx_scene.control_base [ 0 ] [ 2 ] = at [ 1 ];
		formats::step_particle_scene ( assets_fx_scene, formats::particle_step );
		assets_fx_carry -= formats::particle_step;

	}

	assets_fx_carry = staple::min ( assets_fx_carry, formats::particle_step );

	float direction [ 3 ] = { };

	optics::orbit_direction ( assets_camera, direction );

	float forward [ 3 ] = { -direction [ 0 ], -direction [ 1 ], -direction [ 2 ] };
	float right [ 3 ] = { -math::cos ( assets_camera.yaw ), 0.0f, math::sin ( assets_camera.yaw ) };
	float up [ 3 ] = { right [ 1 ] * forward [ 2 ] - right [ 2 ] * forward [ 1 ], right [ 2 ] * forward [ 0 ] - right [ 0 ] * forward [ 2 ], right [ 0 ] * forward [ 1 ] - right [ 1 ] * forward [ 0 ] };

	if ( up [ 1 ] < 0.0f )
		for ( int32_t i = 0; i < 3; i++ )
			up [ i ] = -up [ i ];

	formats::particle_quads ( assets_fx_scene, right, up, forward, vertices, batches );

	return true;

}