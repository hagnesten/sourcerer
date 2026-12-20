#include "browser/tools/events/events.h"
#include "staple/files/files.h"
#include "staple/clock/clock.h"
#include "staple/strings/strings.h"
#include "staple/utility/utility.h"

bool browser::browser::assets_load_events_view ( ) {

	assets_is_events = false;
	assets_event = -1;
	assets_event_rows.clear ( );
	assets_event_voices.clear ( );
	assets_event_scroll = scroller ( );
	assets_event_detail_scroll = scroller ( );
	assets_events_export_at = -1;
	assets_event_peak = 0.0f;
	assets_pcm = formats::sound_pcm ( );
	assets_wave.clear ( );
	assets_has_pcm = false;
	assets_play_at = 0;

	if ( !formats::read_sound_events ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_events ) || assets_events.events.empty ( ) ) {

		assets_events = formats::sound_event_set ( );

		return false;

	}

	assets_is_events = true;
	assets_event_random.seed ( staple::ticks ( ) );
	set_field_text ( assets_event_filter, L"" );
	assets_events_refilter ( );

	int32_t wanted = assets_event_wanted.empty ( ) ? -1 : formats::find_sound_event ( assets_events, assets_event_wanted.get ( ) );

	assets_event_wanted.set ( L"" );
	assets_event_pick ( wanted >= 0 ? wanted : assets_event_rows [ 0 ] );

	for ( int32_t r = 0; wanted >= 0 && r < assets_event_rows.count ( ); r++ )
		if ( assets_event_rows [ static_cast < size_t > ( r ) ] == wanted )
			assets_event_scroll.target = static_cast < float > ( staple::max ( r - events_reveal_margin, 0 ) );

	return true;

}

void browser::browser::assets_events_refilter ( ) {

	assets_event_rows.clear ( );
	assets_event_filter_revision = assets_event_filter.revision;

	for ( int32_t i = 0; i < assets_events.events.count ( ); i++ )
		if ( formats::sound_event_matches ( assets_events.events [ static_cast < size_t > ( i ) ], assets_event_filter.text ) )
			assets_event_rows.push ( i );

	assets_event_scroll = scroller ( );

}

void browser::browser::assets_event_pick ( int32_t event ) {

	assets_sound_stop ( );
	assets_event = event >= 0 && event < assets_events.events.count ( ) ? event : -1;
	assets_event_voices.clear ( );
	assets_event_detail_scroll = scroller ( );
	assets_pcm = formats::sound_pcm ( );
	assets_wave.clear ( );
	assets_has_pcm = false;
	assets_play_at = 0;
	assets_event_peak = 0.0f;
	assets_event_shown = formats::sound_event ( );

	if ( assets_event >= 0 )
		assets_event_resolve ( assets_events.events [ static_cast < size_t > ( assets_event ) ], assets_event_shown );

}

bool browser::browser::assets_event_find ( const wchar_t* name, formats::sound_event& out ) {

	int32_t own = formats::find_sound_event ( assets_events, name );

	if ( own >= 0 ) {

		out = assets_events.events [ static_cast < size_t > ( own ) ];

		return true;

	}

	assets_event_foreign_load ( );

	for ( const formats::sound_event& item : assets_event_foreign ) {

		if ( !staple::compare_folded ( item.name.get ( ), name ) ) {

			out = item;

			return true;

		}

	}

	return false;

}

void browser::browser::assets_event_foreign_load ( ) {

	if ( assets_event_foreign_loaded || assets_pick < 0 || assets_pick >= assets_archive.entries.count ( ) )
		return;

	assets_event_foreign_loaded = true;
	assets_event_foreign.clear ( );
	assets_event_foreign_files.clear ( );

	const wchar_t* own = assets_archive.entries [ static_cast < size_t > ( assets_pick ) ].path.get ( );
	int32_t own_folder = 0;

	for ( int32_t i = 0; own [ i ]; i++ )
		own_folder = own [ i ] == L'/' ? i : own_folder;

	for ( int32_t i = 0; i < assets_archive.entries.count ( ); i++ ) {

		const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( i ) ].path.get ( );
		int32_t folder = 0;

		for ( int32_t k = 0; path [ k ]; k++ )
			folder = path [ k ] == L'/' ? k : folder;

		bool top = folder == 11 && staple::starts_with ( path, folder, L"soundevents" );
		bool sibling = folder == own_folder;

		for ( int32_t k = 0; sibling && k < folder; k++ )
			sibling = staple::fold_case ( path [ k ] ) == staple::fold_case ( own [ k ] );

		if ( i == assets_pick || ( !top && !sibling ) || !formats::ends_with_folded ( path, L".vsndevts_c" ) )
			continue;

		staple::list < uint8_t > bytes;
		formats::sound_event_set set;

		if ( !formats::extract_asset ( assets_archive, i, bytes ) || !formats::read_sound_events ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), set ) )
			continue;

		for ( formats::sound_event& item : set.events ) {

			assets_event_foreign.push ( staple::move ( item ) );
			assets_event_foreign_files.push ( i );

		}

	}

}

void browser::browser::assets_event_resolve ( const formats::sound_event& source, formats::sound_event& out ) {

	out = source;

	staple::text next = source.base;

	for ( int32_t depth = 0; depth < formats::sound_event_depth && !next.empty ( ); depth++ ) {

		formats::sound_event base;

		if ( !assets_event_find ( next.get ( ), base ) )
			break;

		formats::inherit_sound_event ( base, out );
		next = base.base;

	}

}

bool browser::browser::assets_event_decode ( const wchar_t* file, formats::sound_pcm& out, formats::vsnd_info& info, staple::list < uint8_t >& raw ) {

	staple::writer entry;

	formats::sound_file_entry ( file, entry );

	int32_t index = assets_find_entry ( entry.text ( ) );

	return index >= 0 && formats::extract_asset ( assets_archive, index, raw ) && formats::read_vsnd ( raw.data ( ), static_cast < uint64_t > ( raw.count ( ) ), info ) && info.format != formats::vsnd_format::GRAPH && formats::decode_vsnd ( raw.data ( ), static_cast < uint64_t > ( raw.count ( ) ), info, out );

}

void browser::browser::assets_event_gather ( const formats::sound_event& event, float delay, int32_t depth, staple::list < formats::sound_pcm >& sounds ) {

	if ( depth > formats::sound_event_depth )
		return;

	formats::sound_event_pick pick;

	formats::pick_sound_event ( event, assets_event_random, pick );

	if ( pick.file >= 0 ) {

		event_voice& voice = assets_event_voices.emplace ( );
		formats::vsnd_info info;
		staple::list < uint8_t > raw;
		formats::sound_pcm decoded;

		voice.event = event.name;
		voice.file = event.files [ static_cast < size_t > ( pick.file ) ];
		voice.gain = pick.gain;
		voice.pitch = pick.pitch;
		voice.delay = delay + pick.delay;

		if ( assets_event_decode ( voice.file.get ( ), decoded, info, raw ) ) {

			sounds.push ( staple::move ( decoded ) );
			voice.sound = sounds.count ( ) - 1;

		}

	}

	if ( !event.child_events )
		return;

	for ( const staple::text& name : event.children ) {

		formats::sound_event child;
		formats::sound_event resolved;

		if ( !assets_event_find ( name.get ( ), child ) )
			continue;

		assets_event_resolve ( child, resolved );
		assets_event_gather ( resolved, delay + pick.delay, depth + 1, sounds );

	}

}

bool browser::browser::assets_event_mix ( ) {

	assets_sound_stop ( );
	assets_event_voices.clear ( );
	assets_has_pcm = false;
	assets_play_at = 0;

	if ( assets_event < 0 )
		return false;

	staple::list < formats::sound_pcm > sounds;
	staple::list < formats::sound_layer > layers;

	assets_event_gather ( assets_event_shown, 0.0f, 0, sounds );

	for ( const event_voice& voice : assets_event_voices ) {

		if ( voice.sound < 0 )
			continue;

		formats::sound_layer& layer = layers.emplace ( );

		layer.sound = &sounds [ static_cast < size_t > ( voice.sound ) ];
		layer.gain = voice.gain;
		layer.pitch = voice.pitch;
		layer.delay = voice.delay;

	}

	assets_has_pcm = formats::mix_sound_layers ( layers, formats::mix_rate, assets_pcm, assets_event_peak );

	if ( assets_has_pcm )
		assets_sound_wave ( );
	else
		assets_wave.clear ( );

	return assets_has_pcm;

}

void browser::browser::assets_event_play ( ) {

	if ( assets_event_mix ( ) )
		assets_sound_play ( 0 );
	else
		assets_note.set ( L"This event has no sound that could be decoded." );

}

void browser::browser::assets_event_open_child ( const wchar_t* name ) {

	int32_t own = formats::find_sound_event ( assets_events, name );

	if ( own >= 0 ) {

		bool listed = false;

		for ( int32_t row : assets_event_rows )
			listed = listed || row == own;

		if ( !listed ) {

			set_field_text ( assets_event_filter, L"" );
			assets_events_refilter ( );

		}

		for ( int32_t r = 0; r < assets_event_rows.count ( ); r++ )
			if ( assets_event_rows [ static_cast < size_t > ( r ) ] == own )
				assets_event_scroll.target = static_cast < float > ( staple::max ( r - events_reveal_margin, 0 ) );

		assets_event_pick ( own );

		return;

	}

	assets_event_foreign_load ( );

	for ( int32_t i = 0; i < assets_event_foreign.count ( ); i++ ) {

		if ( staple::compare_folded ( assets_event_foreign [ static_cast < size_t > ( i ) ].name.get ( ), name ) )
			continue;

		int32_t file = assets_event_foreign_files [ static_cast < size_t > ( i ) ];

		assets_event_wanted.set ( assets_event_foreign [ static_cast < size_t > ( i ) ].name.get ( ) );
		assets_reveal ( file );
		assets_select ( file );

		return;

	}

	assets_note.set ( L"That event is not defined in the soundevents files Sourcerer looked in." );

}

int32_t browser::browser::assets_event_export_one ( int32_t event ) {

	if ( event < 0 || event >= assets_events.events.count ( ) )
		return 0;

	formats::sound_event resolved;
	int32_t written = 0;

	assets_event_resolve ( assets_events.events [ static_cast < size_t > ( event ) ], resolved );

	for ( int32_t k = 0; k < resolved.files.count ( ); k++ ) {

		formats::sound_pcm decoded;
		formats::vsnd_info info;
		staple::list < uint8_t > raw;
		staple::list < uint8_t > wav;
		staple::writer name;
		staple::writer target;

		if ( !assets_event_decode ( resolved.files [ static_cast < size_t > ( k ) ].get ( ), decoded, info, raw ) )
			continue;

		formats::sound_export_name ( resolved.name.get ( ), k + 1, resolved.files.count ( ), name );
		formats::build_wav ( decoded, wav );
		target.add ( assets_folder.text ).add ( L"\\" ).add ( name.text ( ) ).add ( L".wav" );

		if ( files::write ( target.text ( ), reinterpret_cast < const char* > ( wav.data ( ) ), static_cast < int32_t > ( wav.count ( ) ) ) )
			written++;

		if ( info.format != formats::vsnd_format::MP3 )
			continue;

		target.clear ( );
		target.add ( assets_folder.text ).add ( L"\\" ).add ( name.text ( ) ).add ( L".mp3" );

		if ( files::write ( target.text ( ), reinterpret_cast < const char* > ( raw.data ( ) + info.payload ), static_cast < int32_t > ( info.payload_size ) ) )
			written++;

	}

	return written;

}

void browser::browser::assets_events_export_start ( ) {

	if ( !assets_folder.length ) {

		assets_note.set ( L"Type the folder to export into first." );

		return;

	}

	assets_events_export_at = assets_events.events.empty ( ) ? -1 : 0;
	assets_events_export_files = 0;

}

void browser::browser::assets_events_export_step ( ) {

	if ( assets_events_export_at < 0 )
		return;

	double started = staple::seconds ( );
	int32_t total = assets_events.events.count ( );

	while ( assets_events_export_at < total && staple::seconds ( ) - started < events_export_budget )
		assets_events_export_files += assets_event_export_one ( assets_events_export_at++ );

	if ( assets_events_export_at >= total ) {

		assets_note.set ( assets_events_export_files ? staple::writer ( ).add ( L"Exported " ).number ( assets_events_export_files ).add ( L" files from " ).number ( total ).add ( total == 1 ? L" event." : L" events." ).text ( ) : L"Nothing was exported. Check that the folder exists." );
		assets_events_export_at = -1;

		return;

	}

	assets_note.set ( staple::writer ( ).add ( L"Exporting events, " ).number ( assets_events_export_at ).add ( L" of " ).number ( total ).text ( ) );
	redraw ( 2 );

}