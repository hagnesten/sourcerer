#include "formats/particle_effect/particle_effect.h"
#include "staple/strings/strings.h"
#include "staple/writer/writer.h"
#include "staple/utility/utility.h"

void formats::effect_begin ( particle_effect& effect, const wchar_t* name ) {

	effect = particle_effect ( );
	effect.name.set ( name ? name : L"untitled" );

}

int32_t formats::effect_add_system ( particle_effect& effect, const wchar_t* path, bool linked, const kv3_document& document ) {

	effect_system& made = effect.systems.emplace ( );

	made.path.set ( path ? path : L"" );
	made.linked = linked;
	tree_from_document ( document, made.tree );

	return effect.systems.count ( ) - 1;

}

int32_t formats::effect_find_system ( const particle_effect& effect, const wchar_t* path ) {

	for ( int32_t i = 0; path && i < effect.systems.count ( ); i++ )
		if ( !staple::compare_folded ( effect.systems [ static_cast < size_t > ( i ) ].path.get ( ), path ) )
			return i;

	return -1;

}

void formats::effect_children ( const effect_system& system, staple::list < staple::text >& out ) {

	out.clear ( );

	int32_t children = tree_child ( system.tree, system.tree.root, L"m_Children" );

	if ( children < 0 )
		return;

	for ( int32_t child : system.tree.items [ static_cast < size_t > ( children ) ].children ) {

		if ( !system.tree.items [ static_cast < size_t > ( child ) ].alive )
			continue;

		staple::writer line;

		line.add ( tree_string ( system.tree, child, L"m_ChildRef" ) ).add ( L"|" ).number ( static_cast < int64_t > ( tree_number ( system.tree, child, L"m_bDisableChild", 0.0 ) ) ).add ( L"|" ).number ( static_cast < int64_t > ( tree_number ( system.tree, child, L"m_bEndCap", 0.0 ) ) );
		out.push ( staple::text ( line.text ( ) ) );

	}

}

bool formats::effect_same_children ( const staple::list < effect_system >& a, const staple::list < effect_system >& b ) {

	if ( a.count ( ) != b.count ( ) )
		return false;

	staple::list < staple::text > left;
	staple::list < staple::text > right;

	for ( int32_t i = 0; i < a.count ( ); i++ ) {

		if ( staple::compare_folded ( a [ static_cast < size_t > ( i ) ].path.get ( ), b [ static_cast < size_t > ( i ) ].path.get ( ) ) )
			return false;

		effect_children ( a [ static_cast < size_t > ( i ) ], left );
		effect_children ( b [ static_cast < size_t > ( i ) ], right );

		if ( left.count ( ) != right.count ( ) )
			return false;

		for ( int32_t k = 0; k < left.count ( ); k++ )
			if ( staple::compare_folded ( left [ static_cast < size_t > ( k ) ].get ( ), right [ static_cast < size_t > ( k ) ].get ( ) ) )
				return false;

	}

	return true;

}

void formats::effect_commit ( particle_effect& effect, const wchar_t* label, uint64_t merge ) {

	effect.revision++;

	if ( effect.history.empty ( ) ) {

		effect_state& first = effect.history.emplace ( );

		first.label.set ( label ? label : L"Open" );
		first.systems = effect.systems;
		effect.at = 0;
		effect.saved_at = 0;

		return;

	}

	effect.history.resize ( static_cast < size_t > ( effect.at + 1 ) );

	if ( merge && effect.at > 0 && effect.history [ static_cast < size_t > ( effect.at ) ].merge == merge ) {

		effect.history [ static_cast < size_t > ( effect.at ) ].systems = effect.systems;

		return;

	}

	effect_state& made = effect.history.emplace ( );

	made.label.set ( label ? label : L"Edit" );
	made.merge = merge;
	made.systems = effect.systems;
	effect.at = effect.history.count ( ) - 1;

	if ( effect.history.count ( ) > effect_history_limit ) {

		for ( int32_t i = 1; i + 1 < effect.history.count ( ); i++ )
			effect.history [ static_cast < size_t > ( i ) ] = effect.history [ static_cast < size_t > ( i + 1 ) ];

		effect.history.resize ( effect.history.count ( ) - 1 );
		effect.at = effect.history.count ( ) - 1;
		effect.saved_at = staple::max ( effect.saved_at - 1, -1 );

	}

}

bool formats::effect_jump ( particle_effect& effect, int32_t state ) {

	if ( state < 0 || state >= effect.history.count ( ) || state == effect.at )
		return false;

	effect.at = state;
	effect.systems = effect.history [ static_cast < size_t > ( state ) ].systems;
	effect.revision++;

	return true;

}

bool formats::effect_undo ( particle_effect& effect ) {

	return effect_jump ( effect, effect.at - 1 );

}

bool formats::effect_redo ( particle_effect& effect ) {

	return effect_jump ( effect, effect.at + 1 );

}

bool formats::effect_dirty ( const particle_effect& effect ) {

	return effect.at != effect.saved_at;

}

void formats::effect_entry ( const effect_system& system, particle_entry& out ) {

	tree_to_document ( system.tree, out.system.document );
	read_particle_definition ( out.system );
	out.path = system.path;

}

void formats::effect_scene ( const particle_effect& effect, particle_scene& scene, bool reset ) {

	staple::list < staple::list < texture_sheet > > sheets;
	staple::list < staple::list < int32_t > > slots;

	for ( const particle_entry& entry : scene.entries ) {

		sheets.push ( entry.sheets );
		slots.push ( entry.slots );

	}

	scene.entries.resize ( static_cast < size_t > ( effect.systems.count ( ) ) );

	for ( int32_t i = 0; i < effect.systems.count ( ); i++ ) {

		particle_entry& entry = scene.entries [ static_cast < size_t > ( i ) ];

		effect_entry ( effect.systems [ static_cast < size_t > ( i ) ], entry );

		if ( i == 0 )
			entry.path.set ( L"" );

		if ( i < sheets.count ( ) && sheets [ static_cast < size_t > ( i ) ].count ( ) == entry.system.renderers.count ( ) ) {

			entry.sheets = sheets [ static_cast < size_t > ( i ) ];
			entry.slots = slots [ static_cast < size_t > ( i ) ];

		} else {

			entry.sheets.clear ( );
			entry.slots.clear ( );

		}

	}

	if ( reset )
		reset_particle_scene ( scene );

}