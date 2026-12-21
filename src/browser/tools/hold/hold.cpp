#include "browser/tools/hold/hold.h"
#include "formats/vmdl/vmdl.h"
#include "staple/strings/strings.h"
#include "staple/math/math.h"

const browser::hold_rule& browser::hold_rule_for ( const wchar_t* weapon_path ) {

	int32_t count = static_cast < int32_t > ( sizeof ( hold_rules ) / sizeof ( hold_rules [ 0 ] ) );

	for ( int32_t i = 0; weapon_path && i < count - 1; i++ )
		if ( staple::contains_folded ( weapon_path, hold_rules [ i ].weapon ) )
			return hold_rules [ i ];

	return hold_rules [ count - 1 ];

}

void browser::hold_pose_matrix ( const formats::nm_pose& pose, float* out ) {

	float position [ 3 ] = { pose.position [ 0 ], pose.position [ 2 ], -pose.position [ 1 ] };
	float rotation [ 4 ] = { pose.rotation [ 0 ], pose.rotation [ 2 ], -pose.rotation [ 1 ], pose.rotation [ 3 ] };

	formats::quaternion_matrix ( rotation, position, out );

}

void browser::hold_multiply ( const float* a, const float* b, float* out ) {

	for ( int32_t row = 0; row < 4; row++ ) {

		for ( int32_t column = 0; column < 4; column++ ) {

			float sum = 0.0f;

			for ( int32_t k = 0; k < 4; k++ )
				sum += a [ row * 4 + k ] * b [ k * 4 + column ];

			out [ row * 4 + column ] = sum;

		}

	}

}

void browser::hold_bone_position ( const formats::nm_skeleton& skeleton, const staple::list < formats::nm_pose >& pose, int32_t bone, float* out ) {

	float world [ 16 ];
	int32_t chain [ 64 ];
	int32_t depth = 0;

	for ( int32_t k = 0; k < 16; k++ )
		world [ k ] = k % 5 == 0 ? 1.0f : 0.0f;

	for ( int32_t at = bone; at >= 0 && at < pose.count ( ) && at < skeleton.parents.count ( ) && depth < 64; at = skeleton.parents [ static_cast < size_t > ( at ) ] )
		chain [ depth++ ] = at;

	for ( int32_t i = depth - 1; i >= 0; i-- ) {

		float local [ 16 ];
		float joined [ 16 ];

		formats::quaternion_matrix ( pose [ static_cast < size_t > ( chain [ i ] ) ].rotation, pose [ static_cast < size_t > ( chain [ i ] ) ].position, local );
		hold_multiply ( local, world, joined );

		for ( int32_t k = 0; k < 16; k++ )
			world [ k ] = joined [ k ];

	}

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = world [ 12 + k ];

}

void browser::hold_measure_travel ( const formats::nm_skeleton& skeleton, const formats::nm_part& body, float* velocity ) {

	velocity [ 0 ] = 0.0f;
	velocity [ 1 ] = 0.0f;

	int32_t feet [ 2 ] = { -1, -1 };

	for ( int32_t s = 0; s < skeleton.bones.count ( ); s++ ) {

		if ( staple::same_text ( skeleton.bones [ static_cast < size_t > ( s ) ].get ( ), L"ankle_L" ) )
			feet [ 0 ] = s;
		else if ( staple::same_text ( skeleton.bones [ static_cast < size_t > ( s ) ].get ( ), L"ankle_R" ) )
			feet [ 1 ] = s;

	}

	if ( feet [ 0 ] < 0 || feet [ 1 ] < 0 || body.frames < 3 || body.duration <= 0.0f )
		return;

	float step = body.duration / static_cast < float > ( body.frames - 1 );
	float sum [ 2 ] = { };
	int32_t counted = 0;
	staple::list < formats::nm_pose > before;
	staple::list < formats::nm_pose > after;

	for ( int32_t frame = 0; frame + 1 < body.frames; frame++ ) {

		float a [ 2 ] [ 3 ];
		float b [ 2 ] [ 3 ];

		formats::sample_nm_part ( body, frame, before );
		formats::sample_nm_part ( body, frame + 1, after );

		for ( int32_t f = 0; f < 2; f++ ) {

			hold_bone_position ( skeleton, before, feet [ f ], a [ f ] );
			hold_bone_position ( skeleton, after, feet [ f ], b [ f ] );

		}

		int32_t planted = a [ 0 ] [ 2 ] < a [ 1 ] [ 2 ] ? 0 : 1;

		sum [ 0 ] -= ( b [ planted ] [ 0 ] - a [ planted ] [ 0 ] ) / step;
		sum [ 1 ] -= ( b [ planted ] [ 1 ] - a [ planted ] [ 1 ] ) / step;
		counted++;

	}

	if ( counted ) {

		velocity [ 0 ] = sum [ 0 ] / static_cast < float > ( counted );
		velocity [ 1 ] = sum [ 1 ] / static_cast < float > ( counted );

	}

	if ( velocity [ 0 ] * velocity [ 0 ] + velocity [ 1 ] * velocity [ 1 ] < hold_travel_least * hold_travel_least ) {

		velocity [ 0 ] = 0.0f;
		velocity [ 1 ] = 0.0f;

	}

}

bool browser::browser::assets_hold_ready ( ) {

	if ( assets_is_map || !assets_has_model )
		return false;

	bool pelvis = false;
	bool hand = false;

	for ( const formats::model_bone& bone : assets_model.bones ) {

		pelvis = pelvis || staple::same_text ( bone.name.get ( ), L"pelvis" );
		hand = hand || staple::same_text ( bone.name.get ( ), L"hand_R" );

	}

	return pelvis && hand;

}

void browser::browser::assets_hold_collect ( ) {

	if ( assets_hold_collected )
		return;

	assets_hold_collected = true;
	assets_hold_weapons.clear ( );
	assets_hold_clips.clear ( );

	for ( int32_t i = 0; i < assets_archive.entries.count ( ); i++ ) {

		const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( i ) ].path.get ( );
		const wchar_t* leaf = path;

		for ( const wchar_t* at = path; *at; at++ )
			leaf = *at == L'/' ? at + 1 : leaf;

		if ( staple::find_folded ( path, L"weapons/models/" ) == 0 && staple::ends_with_folded ( path, L".vmdl_c" ) && staple::find_folded ( leaf, L"weapon_" ) == 0 && staple::find_folded ( leaf, L"_mag" ) < 0 && staple::find_folded ( leaf, L"_ag2" ) < 0 )
			assets_hold_weapons.push ( i );
		else if ( staple::ends_with_folded ( path, L".vnmclip_c" ) && staple::find_folded ( path, L"+" ) < 0 && ( staple::find_folded ( path, L"animation/anims/ui_anims/main_menu/" ) == 0 || staple::find_folded ( path, L"animation/anims/world/" ) == 0 ) )
			assets_hold_clips.push ( i );

	}

}

bool browser::browser::assets_hold_load_clip ( int32_t entry ) {

	if ( entry < 0 || entry >= assets_archive.entries.count ( ) )
		return false;

	staple::list < uint8_t > bytes;
	formats::nm_clip clip;
	formats::nm_skeleton skeleton;
	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( entry ) ].path.get ( );
	staple::writer non_additive;

	for ( const wchar_t* at = path; *at; at++ )
		non_additive.add ( *at );

	if ( staple::ends_with_folded ( path, L".vnmclip_c" ) ) {

		non_additive.clear ( );

		for ( int32_t i = 0; i < staple::text_length ( path ) - 2; i++ )
			non_additive.add ( path [ i ] );

		non_additive.add ( L"+non_additive.vnmclip_c" );

		int32_t variant = assets_find_entry ( non_additive.text ( ) );

		if ( variant >= 0 )
			path = assets_archive.entries [ static_cast < size_t > ( variant ) ].path.get ( );

	}

	if ( !assets_read_any ( path, bytes ) || !formats::read_nm_clip ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), clip ) )
		return false;

	staple::writer skeleton_path;

	skeleton_path.add ( clip.parts [ 0 ].skeleton.get ( ) );

	if ( !staple::ends_with_folded ( skeleton_path.text ( ), L"_c" ) )
		skeleton_path.add ( L"_c" );

	bytes.clear ( );

	if ( !assets_read_any ( skeleton_path.text ( ), bytes ) || !formats::read_nm_skeleton ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), skeleton ) )
		return false;

	assets_hold_clip = staple::move ( clip );
	assets_hold_skeleton = staple::move ( skeleton );
	assets_hold_clip_entry = entry;
	assets_hold_map.clear ( );
	assets_hold_hand = -1;
	assets_hold_root = -1;

	for ( int32_t s = 0; s < assets_hold_skeleton.bones.count ( ); s++ ) {

		const wchar_t* name = assets_hold_skeleton.bones [ static_cast < size_t > ( s ) ].get ( );
		int32_t found = -1;

		for ( int32_t b = 0; b < assets_model.bones.count ( ) && found < 0; b++ )
			if ( b != assets_hold_bone && staple::same_text ( assets_model.bones [ static_cast < size_t > ( b ) ].name.get ( ), name ) )
				found = b;

		assets_hold_map.push ( found );

		if ( staple::same_text ( name, L"wpn" ) || ( assets_hold_hand < 0 && staple::same_text ( name, L"attachHand_R" ) ) )
			assets_hold_hand = s;

		if ( staple::same_text ( name, L"root_motion" ) )
			assets_hold_root = s;

	}

	assets_hold_upper_mask.clear ( );

	for ( int32_t s = 0; s < assets_hold_skeleton.bones.count ( ); s++ ) {

		bool upper = staple::find_folded ( assets_hold_skeleton.bones [ static_cast < size_t > ( s ) ].get ( ), L"wpn" ) == 0;

		for ( int32_t at = s; at >= 0 && at < assets_hold_skeleton.bones.count ( ) && !upper; at = assets_hold_skeleton.parents [ static_cast < size_t > ( at ) ] )
			upper = staple::same_text ( assets_hold_skeleton.bones [ static_cast < size_t > ( at ) ].get ( ), hold_upper_from );

		assets_hold_upper_mask.push ( upper );

	}

	hold_measure_travel ( assets_hold_skeleton, assets_hold_clip.parts [ 0 ], assets_hold_velocity );
	assets_hold_active = true;
	assets_hold_playing = true;
	assets_hold_time = 0.0;
	assets_hold_frame = -1;
	assets_hold_amount = -1.0f;
	assets_anim = -1;
	redraw ( 2 );

	return true;

}

void browser::browser::assets_hold_pick_move ( int32_t move ) {

	move = staple::clamp ( move, 0, hold_move_count - 1 );

	int32_t entry = assets_hold_find ( move );

	if ( entry >= 0 && assets_hold_load_clip ( entry ) )
		assets_hold_move = move;

	assets_hold_load_upper ( );

}

void browser::browser::assets_hold_load_upper ( ) {

	staple::list < uint8_t > bytes;
	int32_t entry = assets_hold_relaxed ? assets_hold_find ( 0 ) : -1;

	assets_hold_upper = formats::nm_clip ( );

	if ( entry >= 0 && entry != assets_hold_clip_entry && formats::extract_asset ( assets_archive, entry, bytes ) )
		formats::read_nm_clip ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), assets_hold_upper );

	assets_hold_frame = -1;

}

int32_t browser::browser::assets_hold_find ( int32_t move ) {

	assets_hold_collect ( );

	const wchar_t* weapon_path = assets_hold_weapon >= 0 && assets_hold_weapon < assets_archive.entries.count ( ) ? assets_archive.entries [ static_cast < size_t > ( assets_hold_weapon ) ].path.get ( ) : nullptr;
	const hold_rule& rule = weapon_path ? hold_rule_for ( weapon_path ) : hold_rules [ hold_bare_rule ];
	const wchar_t* opened = assets_pick >= 0 && assets_pick < assets_archive.entries.count ( ) ? assets_archive.entries [ static_cast < size_t > ( assets_pick ) ].path.get ( ) : L"";
	bool counter = staple::contains_folded ( opened, L"/ctm_" );
	int32_t entry = -1;

	move = staple::clamp ( move, 0, hold_move_count - 1 );

	if ( move > 0 && weapon_path ) {

		staple::writer folder;
		staple::writer named;
		int32_t start = staple::find_folded ( weapon_path, L"weapons/models/" );
		const wchar_t* tail = start >= 0 ? weapon_path + start + 15 : weapon_path;
		const wchar_t* last = tail;

		for ( const wchar_t* at = tail; *at; at++ )
			if ( *at == L'/' && at [ 1 ] && staple::find_folded ( at + 1, L"/" ) >= 0 )
				last = at + 1;

		for ( const wchar_t* at = last; *at && *at != L'/'; at++ )
			folder.add ( *at );

		named.add ( L"/" );

		if ( staple::find_folded ( folder.text ( ), rule.family ) != 0 )
			named.add ( rule.family ).add ( L"_" );

		named.add ( folder.text ( ) ).add ( L"/" );

		for ( int32_t k = 0; k < assets_hold_clips.count ( ) && entry < 0; k++ ) {

			const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( assets_hold_clips [ static_cast < size_t > ( k ) ] ) ].path.get ( );
			const wchar_t* leaf = path;

			for ( const wchar_t* at = path; *at; at++ )
				leaf = *at == L'/' ? at + 1 : leaf;

			if ( staple::find_folded ( path, L"animation/anims/world/" ) != 0 || staple::find_folded ( path, named.text ( ) ) < 0 || staple::find_folded ( leaf, hold_move_stems [ move ] ) != 0 || staple::find_folded ( leaf, L"silent" ) >= 0 )
				continue;

			if ( move == 1 && staple::find_folded ( leaf, L"crouch" ) >= 0 )
				continue;

			if ( move == 8 && ( staple::find_folded ( leaf, L"crouch" ) >= 0 || staple::find_folded ( leaf, L"empty" ) >= 0 ) )
				continue;

			if ( move == 7 && staple::find_folded ( leaf, L"crouch" ) >= 0 )
				continue;

			entry = assets_hold_clips [ static_cast < size_t > ( k ) ];

		}

	}

	for ( int32_t attempt = 0; attempt < 2 && entry < 0; attempt++ ) {

		staple::writer path;

		if ( move == 0 ) {

			const wchar_t* side = ( counter ? attempt == 0 : attempt == 1 ) ? L"ct" : L"t";

			path.add ( L"animation/anims/ui_anims/main_menu/" ).add ( side ).add ( L"/" ).add ( side ).add ( L"_main_menu_" ).add ( rule.menu ).add ( L".vnmclip_c" );

		} else {

			const wchar_t* family = attempt == 0 ? rule.family : L"knife";

			if ( staple::same_text ( family, L"c4" ) )
				path.add ( L"animation/anims/world/equipment/c4/" ).add ( hold_move_stems [ move ] ).add ( L"c4.vnmclip_c" );
			else
				path.add ( L"animation/anims/world/" ).add ( family ).add ( L"/_default_" ).add ( family ).add ( L"/" ).add ( hold_move_stems [ move ] ).add ( family ).add ( L".vnmclip_c" );

		}

		entry = assets_find_entry ( path.text ( ) );

	}

	return entry;

}

void browser::browser::assets_hold_attach_weapon ( ) {

	if ( assets_hold_part_start >= 0 ) {

		assets_model.parts.resize ( static_cast < size_t > ( assets_hold_part_start ) );
		assets_model.indices.resize ( static_cast < size_t > ( assets_hold_index_start ) );
		assets_model.vertices.resize ( static_cast < size_t > ( assets_hold_vertex_start ) );

		for ( staple::list < float >& values : assets_model.uv_sets )
			if ( values.count ( ) > assets_hold_vertex_start * 2 )
				values.resize ( static_cast < size_t > ( assets_hold_vertex_start ) * 2 );

		assets_hold_part_start = -1;
		assets_hold_index_start = -1;
		assets_hold_vertex_start = -1;

	}

	if ( assets_hold_bone >= 0 && assets_hold_bone == assets_model.bones.count ( ) - 1 )
		assets_model.bones.resize ( static_cast < size_t > ( assets_hold_bone ) );

	assets_hold_bone = -1;
	assets_model_revision++;
	assets_hold_frame = -1;

	if ( assets_hold_weapon < 0 || assets_hold_weapon >= assets_archive.entries.count ( ) ) {

		assets_vertices = assets_model.vertices.count ( );
		assets_faces = assets_model.indices.count ( ) / 3;

		return;

	}

	staple::list < uint8_t > bytes;
	formats::model_mesh weapon;
	staple::text problem;

	if ( !formats::extract_asset ( assets_archive, assets_hold_weapon, bytes ) || !formats::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), weapon, problem ) )
		return;

	int32_t root = weapon.bones.empty ( ) ? -1 : 0;

	for ( int32_t b = 0; b < weapon.bones.count ( ); b++ )
		if ( staple::same_text ( weapon.bones [ static_cast < size_t > ( b ) ].name.get ( ), L"weapon_offset" ) )
			root = b;

	for ( int32_t k = 0; k < 16; k++ )
		assets_hold_bind [ k ] = root >= 0 ? weapon.bones [ static_cast < size_t > ( root ) ].world [ k ] : ( k % 5 == 0 ? 1.0f : 0.0f );

	formats::model_bone& held = assets_model.bones.emplace ( );

	held.name.set ( L"held_weapon" );
	held.parent = -1;

	for ( int32_t k = 0; k < 16; k++ )
		held.world [ k ] = assets_hold_bind [ k ];

	assets_hold_bone = assets_model.bones.count ( ) - 1;

	int32_t vertex_start = assets_model.vertices.count ( );

	assets_hold_vertex_start = vertex_start;
	assets_hold_index_start = assets_model.indices.count ( );
	assets_hold_part_start = assets_model.parts.count ( );

	for ( const formats::model_vertex& source : weapon.vertices ) {

		formats::model_vertex& made = assets_model.vertices.emplace ( );

		made = source;

		for ( int32_t k = 0; k < 4; k++ ) {

			made.bones [ k ] = static_cast < uint16_t > ( assets_hold_bone );
			made.weights [ k ] = k == 0 ? 1.0f : 0.0f;

		}

	}

	for ( staple::list < float >& values : assets_model.uv_sets )
		if ( !values.empty ( ) )
			values.resize ( static_cast < size_t > ( assets_model.vertices.count ( ) ) * 2 );

	for ( const formats::model_part& source : weapon.parts ) {

		if ( !( source.lod_mask & 1u ) || !( source.group_mask & weapon.default_groups ) )
			continue;

		formats::model_part& made = assets_model.parts.emplace ( );

		made.material = source.material;
		made.mesh = source.mesh;
		made.lod_mask = ~0u;
		made.group_mask = ~0ull;
		made.first_index = static_cast < uint32_t > ( assets_model.indices.count ( ) );

		for ( uint32_t i = source.first_index; i < source.first_index + source.index_count && i < static_cast < uint32_t > ( weapon.indices.count ( ) ); i++ )
			assets_model.indices.push ( weapon.indices [ i ] + static_cast < uint32_t > ( vertex_start ) );

		made.index_count = static_cast < uint32_t > ( assets_model.indices.count ( ) ) - made.first_index;

	}

	assets_model.skinned = true;
	assets_vertices = assets_model.vertices.count ( );
	assets_faces = assets_model.indices.count ( ) / 3;

}

void browser::browser::assets_hold_set_weapon ( int32_t entry ) {

	assets_hold_weapon = entry;
	assets_hold_attach_weapon ( );
	assets_skins.clear ( );
	assets_skin_names.clear ( );
	assets_skin_rarity.clear ( );
	assets_skin = -1;
	assets_skin_pixels.clear ( );
	assets_skin_revision++;
	assets_paint_folder.set ( L"" );
	assets_weapon_folder.set ( L"" );

	if ( entry >= 0 && entry < assets_archive.entries.count ( ) ) {

		const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( entry ) ].path.get ( );
		int32_t start = staple::find_folded ( path, L"weapons/models/" );
		staple::writer folder;

		if ( start >= 0 ) {

			folder.add ( L"weapons/models/" );

			for ( const wchar_t* at = path + start + 15; *at && *at != L'/'; at++ )
				folder.add ( *at );

			folder.add ( L"/" );
			assets_paint_folder.set ( folder.text ( ) );
			assets_weapon_folder.set ( folder.text ( ) );

		}

		assets_collect_skins ( entry );

	}

	assets_fx_set ( assets_fx_pack_effect ( entry ) );
	assets_hold_pick_move ( assets_hold_move >= 0 ? assets_hold_move : 0 );

}

void browser::browser::assets_hold_stop ( ) {

	assets_hold_active = false;
	assets_hold_weapon = -1;
	assets_fx_set ( -1 );
	assets_hold_attach_weapon ( );
	assets_skins.clear ( );
	assets_skin_names.clear ( );
	assets_skin_rarity.clear ( );
	assets_skin = -1;
	assets_pose_world.clear ( );
	assets_model_uploaded = -1;

}

void browser::browser::assets_hold_step ( double elapsed ) {

	if ( !assets_hold_active || assets_hold_clip.parts.empty ( ) )
		return;

	const formats::nm_part& body = assets_hold_clip.parts [ 0 ];

	if ( body.frames <= 0 )
		return;

	if ( assets_hold_playing ) {

		assets_hold_time += elapsed * static_cast < double > ( assets_anim_speed );
		redraw ( 2 );

	}

	double rate = body.duration > 0.0f && body.frames > 1 ? static_cast < double > ( body.frames - 1 ) / static_cast < double > ( body.duration ) : 30.0;
	double position = assets_hold_time * rate;
	double span = static_cast < double > ( staple::max ( body.frames - 1, 1 ) );

	position -= span * static_cast < double > ( static_cast < int64_t > ( position / span ) );

	if ( position < 0.0 )
		position += span;

	int32_t frame = static_cast < int32_t > ( position );
	float amount = static_cast < float > ( position - static_cast < double > ( frame ) );
	int32_t next = staple::min ( frame + 1, body.frames - 1 );

	if ( frame == assets_hold_frame && amount == assets_hold_amount )
		return;

	assets_hold_frame = frame;
	assets_hold_amount = amount;

	staple::list < formats::nm_pose > from;
	staple::list < formats::nm_pose > to;
	staple::list < formats::nm_pose > pose;
	staple::list < formats::bone_pose > bones;

	formats::sample_nm_part ( body, frame, from );
	formats::sample_nm_part ( body, next, to );
	formats::blend_nm_poses ( from, to, amount, pose );

	if ( assets_hold_travel && assets_hold_root >= 0 && assets_hold_root < pose.count ( ) && next < body.root.count ( ) ) {

		staple::list < formats::nm_pose > root_from;
		staple::list < formats::nm_pose > root_to;
		staple::list < formats::nm_pose > root_now;

		root_from.push ( body.root [ static_cast < size_t > ( frame ) ] );
		root_to.push ( body.root [ static_cast < size_t > ( next ) ] );
		formats::blend_nm_poses ( root_from, root_to, amount, root_now );
		pose [ static_cast < size_t > ( assets_hold_root ) ] = root_now [ 0 ];

	}

	float pace = math::sqrt ( assets_hold_velocity [ 0 ] * assets_hold_velocity [ 0 ] + assets_hold_velocity [ 1 ] * assets_hold_velocity [ 1 ] );

	if ( assets_hold_travel && assets_hold_root >= 0 && assets_hold_root < pose.count ( ) && pace > 0.0f ) {

		double walked = assets_hold_time * static_cast < double > ( pace );

		walked -= hold_travel_span * static_cast < double > ( static_cast < int64_t > ( walked / hold_travel_span ) );

		float along = static_cast < float > ( walked - hold_travel_span * 0.5 ) / pace;

		pose [ static_cast < size_t > ( assets_hold_root ) ].position [ 0 ] += assets_hold_velocity [ 0 ] * along;
		pose [ static_cast < size_t > ( assets_hold_root ) ].position [ 1 ] += assets_hold_velocity [ 1 ] * along;
		assets_hold_frame = -1;

	}

	const formats::nm_clip* weapon_source = &assets_hold_clip;
	int32_t weapon_frame = frame;
	int32_t weapon_next = next;
	float weapon_amount = amount;

	if ( assets_hold_relaxed && !assets_hold_upper.parts.empty ( ) && assets_hold_upper.parts [ 0 ].frames > 0 && assets_hold_upper.parts [ 0 ].tracks.count ( ) == body.tracks.count ( ) ) {

		const formats::nm_part& upper = assets_hold_upper.parts [ 0 ];
		double upper_rate = upper.duration > 0.0f && upper.frames > 1 ? static_cast < double > ( upper.frames - 1 ) / static_cast < double > ( upper.duration ) : 30.0;
		double upper_span = static_cast < double > ( staple::max ( upper.frames - 1, 1 ) );
		double upper_at = assets_hold_time * upper_rate;
		staple::list < formats::nm_pose > upper_from;
		staple::list < formats::nm_pose > upper_to;
		staple::list < formats::nm_pose > upper_pose;

		upper_at -= upper_span * static_cast < double > ( static_cast < int64_t > ( upper_at / upper_span ) );
		weapon_frame = static_cast < int32_t > ( upper_at );
		weapon_amount = static_cast < float > ( upper_at - static_cast < double > ( weapon_frame ) );
		weapon_next = staple::min ( weapon_frame + 1, upper.frames - 1 );
		weapon_source = &assets_hold_upper;
		formats::sample_nm_part ( upper, weapon_frame, upper_from );
		formats::sample_nm_part ( upper, weapon_next, upper_to );
		formats::blend_nm_poses ( upper_from, upper_to, weapon_amount, upper_pose );

		for ( int32_t s = 0; s < pose.count ( ) && s < upper_pose.count ( ) && s < assets_hold_upper_mask.count ( ); s++ )
			if ( assets_hold_upper_mask [ static_cast < size_t > ( s ) ] )
				pose [ static_cast < size_t > ( s ) ] = upper_pose [ static_cast < size_t > ( s ) ];

		assets_hold_frame = -1;

	}

	for ( const formats::model_bone& bone : assets_model.bones ) {

		formats::bone_pose& made = bones.emplace ( );

		for ( int32_t k = 0; k < 3; k++ )
			made.position [ k ] = bone.position [ k ];

		for ( int32_t k = 0; k < 4; k++ )
			made.rotation [ k ] = bone.rotation [ k ];

	}

	staple::list < float > skeleton_world;

	skeleton_world.resize ( static_cast < size_t > ( pose.count ( ) ) * 16 );

	for ( int32_t s = 0; s < pose.count ( ) && s < assets_hold_skeleton.bones.count ( ); s++ ) {

		const formats::nm_pose& source = pose [ static_cast < size_t > ( s ) ];
		int32_t target = s < assets_hold_map.count ( ) ? assets_hold_map [ static_cast < size_t > ( s ) ] : -1;
		float local [ 16 ];
		int32_t parent = assets_hold_skeleton.parents [ static_cast < size_t > ( s ) ];
		float* out = skeleton_world.data ( ) + static_cast < size_t > ( s ) * 16;

		if ( target >= 0 ) {

			formats::bone_pose& made = bones [ static_cast < size_t > ( target ) ];

			made.position [ 0 ] = source.position [ 0 ];
			made.position [ 1 ] = source.position [ 2 ];
			made.position [ 2 ] = -source.position [ 1 ];
			made.rotation [ 0 ] = source.rotation [ 0 ];
			made.rotation [ 1 ] = source.rotation [ 2 ];
			made.rotation [ 2 ] = -source.rotation [ 1 ];
			made.rotation [ 3 ] = source.rotation [ 3 ];

		}

		hold_pose_matrix ( source, local );

		if ( parent < 0 || parent >= s ) {

			for ( int32_t k = 0; k < 16; k++ )
				out [ k ] = local [ k ];

		} else
			hold_multiply ( local, skeleton_world.data ( ) + static_cast < size_t > ( parent ) * 16, out );

	}

	formats::pose_matrices ( assets_model, bones, assets_pose_world );

	if ( assets_hold_bone >= 0 && assets_hold_bone < assets_model.bones.count ( ) && assets_pose_world.count ( ) >= ( assets_hold_bone + 1 ) * 16 ) {

		float grip [ 16 ];
		float* held = assets_pose_world.data ( ) + static_cast < size_t > ( assets_hold_bone ) * 16;

		for ( int32_t k = 0; k < 16; k++ )
			grip [ k ] = k % 5 == 0 ? 1.0f : 0.0f;

		if ( assets_hold_hand >= 0 && assets_hold_hand < pose.count ( ) )
			for ( int32_t k = 0; k < 16; k++ )
				grip [ k ] = skeleton_world [ static_cast < size_t > ( assets_hold_hand ) * 16 + static_cast < size_t > ( k ) ];

		for ( int32_t p = 1; p < weapon_source->parts.count ( ); p++ ) {

			const formats::nm_part& part = weapon_source->parts [ static_cast < size_t > ( p ) ];

			if ( !staple::contains_folded ( part.skeleton.get ( ), L"skeletons/weapons/" ) )
				continue;

			staple::list < formats::nm_pose > weapon_from;
			staple::list < formats::nm_pose > weapon_to;
			staple::list < formats::nm_pose > weapon_pose;

			formats::sample_nm_part ( part, staple::min ( weapon_frame, part.frames - 1 ), weapon_from );
			formats::sample_nm_part ( part, staple::min ( weapon_next, part.frames - 1 ), weapon_to );
			formats::blend_nm_poses ( weapon_from, weapon_to, weapon_amount, weapon_pose );

			float chain [ 16 ];

			for ( int32_t k = 0; k < 16; k++ )
				chain [ k ] = grip [ k ];

			for ( int32_t t = 0; t < 2 && t < weapon_pose.count ( ); t++ ) {

				float local [ 16 ];
				float joined [ 16 ];

				hold_pose_matrix ( weapon_pose [ static_cast < size_t > ( t ) ], local );
				hold_multiply ( local, chain, joined );

				for ( int32_t k = 0; k < 16; k++ )
					chain [ k ] = joined [ k ];

			}

			for ( int32_t k = 0; k < 16; k++ )
				grip [ k ] = chain [ k ];

			break;

		}

		for ( int32_t k = 0; k < 16; k++ )
			held [ k ] = grip [ k ];

	}

	formats::skin_vertices ( assets_model, assets_pose_world, assets_skinned_packed );
	gpu->scene_update_vertices ( assets_skinned_packed.data ( ), assets_model.vertices.count ( ) );

	if ( assets_show_bones )
		assets_overlay_revision++;

}