#include "browser/tools/charms/charms.h"
#include "formats/vmdl/vmdl.h"
#include "staple/strings/strings.h"
#include "staple/math/math.h"
#include "optics/camera/camera.h"

void browser::charm_attachment_matrix ( const formats::model_attachment& attachment, const float* bone_world, float* out ) {

	float position [ 3 ] = { attachment.offset [ 0 ], attachment.offset [ 2 ], -attachment.offset [ 1 ] };
	float rotation [ 4 ] = { attachment.rotation [ 0 ], attachment.rotation [ 2 ], -attachment.rotation [ 1 ], attachment.rotation [ 3 ] };
	float local [ 16 ];

	formats::quaternion_matrix ( rotation, position, local );

	for ( int32_t row = 0; row < 4; row++ ) {

		for ( int32_t column = 0; column < 4; column++ ) {

			float sum = 0.0f;

			for ( int32_t k = 0; k < 4; k++ )
				sum += local [ row * 4 + k ] * bone_world [ k * 4 + column ];

			out [ row * 4 + column ] = sum;

		}

	}

}

void browser::browser::assets_charm_swing ( staple::list < float >& packed, double elapsed ) {

	int32_t count = assets_charm_shape.count ( ) / 6;

	if ( assets_charm_vertex_start < 0 || count <= 0 || packed.count ( ) < ( assets_charm_vertex_start + count ) * 8 )
		return;

	float identity [ 16 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
	const float* world = identity;
	float placed [ 16 ];

	if ( assets_charm_bone >= 0 && assets_pose_world.count ( ) >= ( assets_charm_bone + 1 ) * 16 )
		world = assets_pose_world.data ( ) + static_cast < size_t > ( assets_charm_bone ) * 16;
	else if ( assets_charm_bone >= 0 && assets_charm_bone < assets_model.bones.count ( ) )
		world = assets_model.bones [ static_cast < size_t > ( assets_charm_bone ) ].world;

	charm_attachment_matrix ( assets_charm_used, world, placed );

	float point [ 3 ] = { placed [ 12 ], placed [ 13 ], placed [ 14 ] };
	float seconds = staple::clamp ( static_cast < float > ( elapsed ), 0.0f, 0.1f );
	float push [ 3 ] = { };
	float yaw_sine = 0.0f;
	float yaw_cosine = 1.0f;

	math::sin_cos ( assets_camera.yaw, yaw_sine, yaw_cosine );

	float offset [ 3 ] = { point [ 0 ] - assets_camera.center [ 0 ], point [ 1 ] - assets_camera.center [ 1 ], point [ 2 ] - assets_camera.center [ 2 ] };
	float held [ 3 ] = { offset [ 0 ] * yaw_cosine - offset [ 2 ] * yaw_sine, offset [ 1 ], offset [ 0 ] * yaw_sine + offset [ 2 ] * yaw_cosine };

	if ( assets_charm_tracked && seconds > 0.0f ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			float velocity = ( held [ k ] - assets_charm_last [ k ] ) / seconds;

			push [ k ] = staple::clamp ( ( velocity - assets_charm_velocity [ k ] ) / seconds, -charm_push_limit, charm_push_limit );
			assets_charm_velocity [ k ] = velocity;

		}

	} else
		for ( int32_t k = 0; k < 3; k++ )
			assets_charm_velocity [ k ] = 0.0f;

	assets_charm_tracked = true;

	for ( int32_t k = 0; k < 3; k++ )
		assets_charm_last [ k ] = held [ k ];

	int32_t steps = static_cast < int32_t > ( seconds / charm_step ) + 1;
	float dt = seconds / static_cast < float > ( steps );

	for ( int32_t step = 0; seconds > 0.0f && step < steps; step++ ) {

		float sine_x = 0.0f;
		float cosine_x = 1.0f;
		float sine_z = 0.0f;
		float cosine_z = 1.0f;

		math::sin_cos ( assets_charm_angle [ 0 ], sine_x, cosine_x );
		math::sin_cos ( assets_charm_angle [ 1 ], sine_z, cosine_z );

		float turn_x = -( charm_gravity / charm_length ) * sine_x + push [ 2 ] / charm_length * cosine_x - charm_damping * assets_charm_spin [ 0 ];
		float turn_z = -( charm_gravity / charm_length ) * sine_z - push [ 0 ] / charm_length * cosine_z - charm_damping * assets_charm_spin [ 1 ];

		assets_charm_spin [ 0 ] += turn_x * dt;
		assets_charm_spin [ 1 ] += turn_z * dt;
		assets_charm_angle [ 0 ] += assets_charm_spin [ 0 ] * dt;
		assets_charm_angle [ 1 ] += assets_charm_spin [ 1 ] * dt;

	}

	assets_charm_moving = math::abs ( assets_charm_angle [ 0 ] ) + math::abs ( assets_charm_angle [ 1 ] ) + math::abs ( assets_charm_spin [ 0 ] ) + math::abs ( assets_charm_spin [ 1 ] ) > charm_rest;

	float sine_x = 0.0f;
	float cosine_x = 1.0f;
	float sine_z = 0.0f;
	float cosine_z = 1.0f;

	math::sin_cos ( assets_charm_angle [ 0 ], sine_x, cosine_x );
	math::sin_cos ( assets_charm_angle [ 1 ], sine_z, cosine_z );

	for ( int32_t v = 0; v < count; v++ ) {

		float* out = packed.data ( ) + static_cast < size_t > ( assets_charm_vertex_start + v ) * 8;
		const float* shape = assets_charm_shape.data ( ) + static_cast < size_t > ( v ) * 6;

		for ( int32_t part = 0; part < 2; part++ ) {

			const float* source = shape + part * 3;
			float from [ 3 ] = { source [ 0 ] * yaw_cosine - source [ 2 ] * yaw_sine, source [ 1 ], source [ 0 ] * yaw_sine + source [ 2 ] * yaw_cosine };
			float y = from [ 1 ] * cosine_x - from [ 2 ] * sine_x;
			float z = from [ 1 ] * sine_x + from [ 2 ] * cosine_x;
			float x = from [ 0 ] * cosine_z - y * sine_z;

			y = from [ 0 ] * sine_z + y * cosine_z;

			float back [ 3 ] = { x * yaw_cosine + z * yaw_sine, y, -x * yaw_sine + z * yaw_cosine };

			for ( int32_t k = 0; k < 3; k++ )
				out [ part * 3 + k ] = back [ k ] + ( part == 0 ? point [ k ] : 0.0f );

		}

	}

}

bool browser::browser::assets_charm_place ( math::rect view, math::vec2 at ) {

	if ( view.w < 2.0f || view.h < 2.0f || assets_charm_anchors.empty ( ) )
		return false;

	float origin [ 3 ];
	float direction [ 3 ];
	float across = ( at.x - view.x ) / view.w * 2.0f - 1.0f;
	float up = 1.0f - ( at.y - view.y ) / view.h * 2.0f;

	optics::orbit_ray ( assets_camera, view.w / view.h, across, up, origin, direction );

	float best = 1e30f;
	float best_reach = 1e30f;
	float best_point [ 3 ] = { };
	const stage::charm_anchor* best_anchor = nullptr;

	for ( const stage::charm_anchor& anchor : assets_charm_anchors ) {

		formats::model_attachment probe;
		const float* world = nullptr;

		for ( const formats::model_bone& bone : assets_model.bones )
			if ( !world && staple::same_text ( bone.name.get ( ), anchor.bone.get ( ) ) )
				world = bone.world;

		if ( !world )
			continue;

		for ( int32_t s = 0; s <= charm_strip_samples; s++ ) {

			float t = static_cast < float > ( s ) / static_cast < float > ( charm_strip_samples );
			float placed [ 16 ];

			for ( int32_t k = 0; k < 3; k++ )
				probe.offset [ k ] = ( ( anchor.corners [ k ] + anchor.corners [ 3 + k ] ) * ( 1.0f - t ) + ( anchor.corners [ 6 + k ] + anchor.corners [ 9 + k ] ) * t ) * 0.5f;

			charm_attachment_matrix ( probe, world, placed );

			float to [ 3 ] = { placed [ 12 ] - origin [ 0 ], placed [ 13 ] - origin [ 1 ], placed [ 14 ] - origin [ 2 ] };
			float along = to [ 0 ] * direction [ 0 ] + to [ 1 ] * direction [ 1 ] + to [ 2 ] * direction [ 2 ];
			float side [ 3 ] = { to [ 0 ] - direction [ 0 ] * along, to [ 1 ] - direction [ 1 ] * along, to [ 2 ] - direction [ 2 ] * along };
			float miss = math::sqrt ( side [ 0 ] * side [ 0 ] + side [ 1 ] * side [ 1 ] + side [ 2 ] * side [ 2 ] );

			float score = miss + along * charm_near_bias;

			if ( along <= 0.0f || miss / along > charm_pick_reach || score >= best )
				continue;

			best = score;
			best_reach = along;
			best_anchor = &anchor;

			for ( int32_t k = 0; k < 3; k++ )
				best_point [ k ] = probe.offset [ k ];

		}

	}

	if ( !best_anchor || best_reach >= 1e29f )
		return false;

	assets_charm_spot = formats::model_attachment ( );
	assets_charm_spot.name.set ( L"keychain" );
	assets_charm_spot.bone = best_anchor->bone;

	for ( int32_t k = 0; k < 3; k++ )
		assets_charm_spot.offset [ k ] = best_point [ k ];

	assets_charm_custom = true;
	assets_attach_charm ( );

	return true;

}

bool browser::browser::assets_charm_point ( float* point, int32_t& bone ) {

	bool legacy = false;

	for ( int32_t g = 0; g < assets_model.mesh_groups.count ( ) && g < 64; g++ )
		if ( ( assets_model_groups >> g ) & 1ull )
			legacy = legacy || staple::contains_folded ( assets_model.mesh_groups [ static_cast < size_t > ( g ) ].get ( ), L"legacy" );

	const formats::model_attachment* found = assets_charm_custom ? &assets_charm_spot : nullptr;

	for ( const formats::model_attachment& item : assets_model.attachments ) {

		if ( assets_charm_custom )
			break;

		if ( staple::same_text ( item.name.get ( ), legacy ? L"keychain_legacy" : L"keychain" ) )
			found = &item;
		else if ( !found && staple::same_text ( item.name.get ( ), L"keychain" ) )
			found = &item;

	}

	if ( !found )
		return false;

	assets_charm_used = *found;

	float identity [ 16 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
	const float* world = identity;
	float placed [ 16 ];

	bone = -1;

	for ( int32_t b = 0; b < assets_model.bones.count ( ); b++ ) {

		if ( !staple::same_text ( assets_model.bones [ static_cast < size_t > ( b ) ].name.get ( ), found->bone.get ( ) ) )
			continue;

		bone = b;
		world = assets_model.bones [ static_cast < size_t > ( b ) ].world;

		break;

	}

	charm_attachment_matrix ( *found, world, placed );

	for ( int32_t k = 0; k < 3; k++ )
		point [ k ] = placed [ 12 + k ];

	assets_charm_bone = bone;

	return true;

}

void browser::browser::assets_attach_charm ( ) {

	if ( assets_charm_part_start >= 0 ) {

		assets_model.parts.resize ( static_cast < size_t > ( assets_charm_part_start ) );
		assets_model.indices.resize ( static_cast < size_t > ( assets_charm_index_start ) );
		assets_model.vertices.resize ( static_cast < size_t > ( assets_charm_vertex_start ) );

		for ( staple::list < float >& values : assets_model.uv_sets )
			if ( values.count ( ) > assets_charm_vertex_start * 2 )
				values.resize ( static_cast < size_t > ( assets_charm_vertex_start ) * 2 );

		assets_charm_part_start = -1;
		assets_charm_index_start = -1;
		assets_charm_vertex_start = -1;

	}

	assets_charm_shape.clear ( );
	assets_model_revision++;
	assets_vertices = assets_model.vertices.count ( );
	assets_faces = assets_model.indices.count ( ) / 3;

	if ( assets_charm_choice < 0 || assets_charm_choice >= assets_catalog.charms.count ( ) )
		return;

	float point [ 3 ] = { };
	int32_t bone = -1;
	staple::list < uint8_t > bytes;
	formats::model_mesh charm;
	staple::text problem;
	const wchar_t* model = assets_catalog.charms [ static_cast < size_t > ( assets_charm_choice ) ].model.get ( );

	if ( !assets_charm_point ( point, bone ) || !assets_read_any ( staple::writer ( ).add ( model ).add ( staple::ends_with_folded ( model, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) )
		return;

	if ( !formats::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), charm, problem ) )
		return;

	int32_t vertex_start = assets_model.vertices.count ( );

	assets_charm_vertex_start = vertex_start;
	assets_charm_index_start = assets_model.indices.count ( );
	assets_charm_part_start = assets_model.parts.count ( );

	assets_charm_shape.clear ( );
	assets_charm_tracked = false;

	for ( int32_t a = 0; a < 2; a++ ) {

		assets_charm_angle [ a ] = 0.0f;
		assets_charm_spin [ a ] = 0.0f;

	}

	for ( const formats::model_vertex& source : charm.vertices ) {

		formats::model_vertex& made = assets_model.vertices.emplace ( );

		made = source;

		for ( int32_t k = 0; k < 3; k++ )
			assets_charm_shape.push ( source.position [ k ] );

		for ( int32_t k = 0; k < 3; k++ )
			assets_charm_shape.push ( source.normal [ k ] );

		for ( int32_t k = 0; k < 3; k++ )
			made.position [ k ] += point [ k ];

		for ( int32_t k = 0; k < 4; k++ ) {

			made.bones [ k ] = static_cast < uint16_t > ( bone >= 0 ? bone : 0 );
			made.weights [ k ] = k == 0 ? 1.0f : 0.0f;

		}

	}

	for ( staple::list < float >& values : assets_model.uv_sets )
		if ( !values.empty ( ) )
			values.resize ( static_cast < size_t > ( assets_model.vertices.count ( ) ) * 2 );

	for ( const formats::model_part& source : charm.parts ) {

		if ( !( source.lod_mask & 1u ) || !( source.group_mask & charm.default_groups ) )
			continue;

		formats::model_part& made = assets_model.parts.emplace ( );

		made.material = source.material;
		made.mesh = source.mesh;
		made.lod_mask = ~0u;
		made.group_mask = ~0ull;
		made.first_index = static_cast < uint32_t > ( assets_model.indices.count ( ) );

		for ( uint32_t i = source.first_index; i < source.first_index + source.index_count && i < static_cast < uint32_t > ( charm.indices.count ( ) ); i++ )
			assets_model.indices.push ( charm.indices [ i ] + static_cast < uint32_t > ( vertex_start ) );

		made.index_count = static_cast < uint32_t > ( assets_model.indices.count ( ) ) - made.first_index;

	}

	assets_vertices = assets_model.vertices.count ( );
	assets_faces = assets_model.indices.count ( ) / 3;

}