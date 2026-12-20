#include "formats/audio/events/events.h"
#include "formats/source2/source2.h"
#include "staple/strings/strings.h"
#include "staple/utility/utility.h"

bool formats::read_sound_events ( const uint8_t* data, uint64_t size, sound_event_set& out ) {

	out = sound_event_set ( );

	uint64_t offset = 0;
	uint64_t length = 0;

	if ( !find_resource_block ( data, size, "DATA", offset, length ) || length == 0 || !parse_kv3 ( data + offset, length, out.document ) )
		return false;

	return sound_events_from_document ( out );

}

bool formats::sound_events_from_document ( sound_event_set& set ) {

	set.events.clear ( );

	const kv3_document& document = set.document;

	if ( document.nodes.empty ( ) || document.nodes [ 0 ].kind != kv3_kind::OBJECT )
		return false;

	for ( int32_t i = 0; i < kv3_count ( document, 0 ); i++ ) {

		int32_t node = kv3_element ( document, 0, i );

		if ( node < 0 || document.nodes [ static_cast < size_t > ( node ) ].kind != kv3_kind::OBJECT )
			continue;

		sound_event& made = set.events.emplace ( );
		const wchar_t* type = kv3_string ( document, node, L"type" );
		const wchar_t* base = kv3_string ( document, node, L"base" );
		const wchar_t* mixgroup = kv3_string ( document, node, L"mixgroup" );

		made.name.set ( kv3_key ( document, node ) );
		made.node = node;

		if ( *type ) {

			made.type.set ( type );
			made.fields |= event_type;

		}

		if ( *mixgroup ) {

			made.mixgroup.set ( mixgroup );
			made.fields |= event_mixgroup;

		}

		made.base.set ( base );
		made.fields |= sound_event_number ( document, node, L"volume", made.volume ) ? event_volume : 0;
		made.fields |= sound_event_number ( document, node, L"pitch", made.pitch ) ? event_pitch : 0;
		made.fields |= sound_event_number ( document, node, L"volume_random_min", made.volume_low ) ? event_volume_low : 0;
		made.fields |= sound_event_number ( document, node, L"volume_random_max", made.volume_high ) ? event_volume_high : 0;
		made.fields |= sound_event_number ( document, node, L"pitch_random_min", made.pitch_low ) ? event_pitch_low : 0;
		made.fields |= sound_event_number ( document, node, L"pitch_random_max", made.pitch_high ) ? event_pitch_high : 0;
		made.fields |= sound_event_number ( document, node, L"delay", made.delay ) ? event_delay : 0;
		made.fields |= sound_event_number ( document, node, L"delay_random_min", made.delay_low ) ? event_delay_low : 0;
		made.fields |= sound_event_number ( document, node, L"delay_random_max", made.delay_high ) ? event_delay_high : 0;
		made.fields |= sound_event_number ( document, node, L"vsnd_duration", made.duration ) ? event_duration : 0;

		if ( kv3_child ( document, node, L"enable_child_events" ) >= 0 ) {

			made.child_events = kv3_integer ( document, node, L"enable_child_events", 0 ) != 0;
			made.fields |= event_children_on;

		}

		for ( int32_t k = 0; k < kv3_count ( document, node ); k++ ) {

			int32_t child = kv3_element ( document, node, k );
			const wchar_t* key = kv3_key ( document, child );
			int32_t key_length = staple::text_length ( key );

			if ( staple::starts_with ( key, key_length, L"vsnd_files" ) )
				sound_event_strings ( document, child, made.files );
			else if ( staple::starts_with ( key, key_length, L"soundevent_" ) )
				sound_event_strings ( document, child, made.children );

		}

		made.fields |= made.files.empty ( ) ? 0 : event_files;
		made.fields |= made.children.empty ( ) ? 0 : event_children;

	}

	return true;

}

void formats::sound_event_strings ( const kv3_document& document, int32_t node, staple::list < staple::text >& out ) {

	if ( node < 0 || node >= document.nodes.count ( ) )
		return;

	const kv3_node& item = document.nodes [ static_cast < size_t > ( node ) ];

	if ( item.kind == kv3_kind::STRING ) {

		const wchar_t* value = kv3_string ( document, node, nullptr );

		if ( *value )
			out.push ( staple::text ( value ) );

		return;

	}

	if ( item.kind != kv3_kind::ARRAY )
		return;

	for ( int32_t i = 0; i < item.count; i++ ) {

		const wchar_t* value = kv3_string ( document, kv3_element ( document, node, i ), nullptr );

		if ( *value )
			out.push ( staple::text ( value ) );

	}

}

bool formats::sound_event_number ( const kv3_document& document, int32_t node, const wchar_t* key, float& out ) {

	int32_t child = kv3_child ( document, node, key );

	if ( child < 0 )
		return false;

	kv3_kind kind = document.nodes [ static_cast < size_t > ( child ) ].kind;

	if ( kind != kv3_kind::REAL && kind != kv3_kind::INTEGER )
		return false;

	out = static_cast < float > ( kv3_real ( document, child, nullptr, 0.0 ) );

	return true;

}

int32_t formats::find_sound_event ( const sound_event_set& set, const wchar_t* name ) {

	for ( int32_t i = 0; i < set.events.count ( ); i++ )
		if ( !staple::compare_folded ( set.events [ static_cast < size_t > ( i ) ].name.get ( ), name ) )
			return i;

	return -1;

}

void formats::inherit_sound_event ( const sound_event& base, sound_event& event ) {

	uint32_t missing = base.fields & ~event.fields;

	if ( missing & event_type )
		event.type = base.type;

	if ( missing & event_mixgroup )
		event.mixgroup = base.mixgroup;

	if ( missing & event_volume )
		event.volume = base.volume;

	if ( missing & event_pitch )
		event.pitch = base.pitch;

	if ( missing & event_volume_low )
		event.volume_low = base.volume_low;

	if ( missing & event_volume_high )
		event.volume_high = base.volume_high;

	if ( missing & event_pitch_low )
		event.pitch_low = base.pitch_low;

	if ( missing & event_pitch_high )
		event.pitch_high = base.pitch_high;

	if ( missing & event_delay )
		event.delay = base.delay;

	if ( missing & event_delay_low )
		event.delay_low = base.delay_low;

	if ( missing & event_delay_high )
		event.delay_high = base.delay_high;

	if ( missing & event_duration )
		event.duration = base.duration;

	if ( missing & event_children_on )
		event.child_events = base.child_events;

	if ( missing & event_files )
		event.files = base.files;

	if ( missing & event_children )
		event.children = base.children;

	event.fields |= base.fields;

}

bool formats::sound_event_matches ( const sound_event& event, const wchar_t* filter ) {

	if ( !filter || !*filter || staple::contains_folded ( event.name.get ( ), filter ) || staple::contains_folded ( event.type.get ( ), filter ) )
		return true;

	for ( const staple::text& file : event.files )
		if ( staple::contains_folded ( file.get ( ), filter ) )
			return true;

	for ( const staple::text& child : event.children )
		if ( staple::contains_folded ( child.get ( ), filter ) )
			return true;

	return false;

}

void formats::pick_sound_event ( const sound_event& event, staple::random& random, sound_event_pick& out ) {

	out = sound_event_pick ( );

	if ( !event.files.empty ( ) )
		out.file = static_cast < int32_t > ( random.next ( ) % static_cast < uint64_t > ( event.files.count ( ) ) );

	float volume_low = staple::min ( event.volume_low, event.volume_high );
	float volume_high = staple::max ( event.volume_low, event.volume_high );
	float pitch_low = staple::min ( event.pitch_low, event.pitch_high );
	float pitch_high = staple::max ( event.pitch_low, event.pitch_high );
	float delay_low = staple::min ( event.delay_low, event.delay_high );
	float delay_high = staple::max ( event.delay_low, event.delay_high );

	out.gain = staple::max ( event.volume + volume_low + ( volume_high - volume_low ) * random.unit ( ), 0.0f );
	out.pitch = staple::max ( event.pitch + pitch_low + ( pitch_high - pitch_low ) * random.unit ( ), 0.05f );
	out.delay = staple::max ( event.delay + delay_low + ( delay_high - delay_low ) * random.unit ( ), 0.0f );

}

void formats::sound_file_entry ( const wchar_t* file, staple::writer& out ) {

	out.clear ( );
	out.add ( file );

	if ( !staple::ends_with_folded ( file, L"_c" ) )
		out.add ( L"_c" );

}

void formats::sound_export_name ( const wchar_t* event, int32_t index, int32_t count, staple::writer& out ) {

	out.clear ( );

	for ( const wchar_t* at = event; *at; at++ ) {

		wchar_t c = *at;
		bool bad = c < 32 || c == L'/' || c == L'\\' || c == L':' || c == L'*' || c == L'?' || c == L'"' || c == L'<' || c == L'>' || c == L'|';

		out.add ( bad ? L'_' : c );

	}

	if ( count <= 1 && index <= 1 )
		return;

	out.add ( L"_" );

	if ( index < 10 )
		out.add ( L"0" );

	out.number ( index );

}