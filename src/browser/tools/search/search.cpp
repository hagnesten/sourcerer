#include "browser/tools/search/search.h"
#include "staple/clock/clock.h"
#include "staple/strings/strings.h"
#include "staple/utility/utility.h"

uint32_t browser::content_master_run ( void* argument ) {

	browser::content_job& job = *static_cast < browser::content_job* > ( argument );
	int32_t total = job.total;
	int32_t chunks = ( total + content_chunk - 1 ) / content_chunk;
	int32_t threads = staple::clamp ( machine::processors ( ) - 1, 1, content_threads );
	staple::list < void* > handles;

	formats::content_map_paths ( *job.archive, *job.index );
	job.parts.resize ( static_cast < size_t > ( chunks ) );
	job.workers.resize ( static_cast < size_t > ( threads ) );

	for ( int32_t i = 0; i < chunks; i++ ) {

		job.parts [ static_cast < size_t > ( i ) ].first = i * content_chunk;
		job.parts [ static_cast < size_t > ( i ) ].last = staple::min ( ( i + 1 ) * content_chunk, total );

	}

	for ( browser::content_worker& worker : job.workers ) {

		worker.job = &job;

		void* handle = machine::start_thread ( &content_worker_run, &worker );

		if ( handle )
			handles.push ( handle );

	}

	if ( handles.empty ( ) )
		content_worker_run ( &job.workers [ 0 ] );
	else
		machine::join_threads ( handles.data ( ), handles.count ( ) );

	if ( !__atomic_load_n ( &job.cancel, __ATOMIC_ACQUIRE ) ) {

		formats::content_finish ( *job.index, job.parts, total );
		job.seconds = staple::seconds ( ) - job.started;

	}

	job.parts.clear ( );
	job.workers.clear ( );
	__atomic_store_n ( &job.ready, __atomic_load_n ( &job.cancel, __ATOMIC_ACQUIRE ) ? 2 : 1, __ATOMIC_RELEASE );

	return 0;

}

uint32_t browser::content_worker_run ( void* argument ) {

	browser::content_worker& worker = *static_cast < browser::content_worker* > ( argument );
	browser::content_job& job = *worker.job;
	staple::list < uint8_t > scratch;
	staple::list < int32_t > refs;
	formats::content_lines lines;
	int32_t chunks = job.parts.count ( );

	while ( !__atomic_load_n ( &job.cancel, __ATOMIC_ACQUIRE ) ) {

		int32_t chunk = __atomic_fetch_add ( &job.next, 1, __ATOMIC_ACQ_REL );

		if ( chunk >= chunks )
			break;

		formats::content_part& part = job.parts [ static_cast < size_t > ( chunk ) ];

		for ( int32_t entry = part.first; entry < part.last; entry++ ) {

			bool resource = false;

			part.text_from.push ( part.text_ids.count ( ) );
			part.uses_from.push ( part.uses.count ( ) );

			if ( __atomic_load_n ( &job.cancel, __ATOMIC_ACQUIRE ) || ( job.within && !staple::contains_folded ( job.archive->entries [ static_cast < size_t > ( entry ) ].path.get ( ), job.within ) ) )
				continue;

			formats::content_scan ( *job.archive, *job.index, entry, scratch, lines, refs, resource );

			for ( int32_t used : refs ) {

				if ( used < 0 )
					part.unresolved++;
				else
					part.uses.push ( used );

			}

			part.resources += resource ? 1 : 0;

			if ( !lines.starts.empty ( ) ) {

				part.texts++;
				job.lock.enter ( );

				for ( int32_t start : lines.starts ) {

					const char* text = lines.bytes.data ( ) + start;
					int32_t id = formats::content_intern ( *job.index, text, staple::text_length ( text ) );

					if ( id >= worker.seen.count ( ) )
						worker.seen.resize ( static_cast < size_t > ( staple::max ( id + 1, worker.seen.count ( ) * 2 ) ) );

					if ( worker.seen [ static_cast < size_t > ( id ) ] == entry + 1 )
						continue;

					worker.seen [ static_cast < size_t > ( id ) ] = entry + 1;
					part.text_ids.push ( id );

				}

				job.lock.leave ( );

			}

			__atomic_fetch_add ( &job.done, 1, __ATOMIC_RELAXED );

		}

	}

	return 0;

}

int32_t browser::content_line_of ( const staple::list < wchar_t >& text, const staple::list < int32_t >& lines, const wchar_t* query ) {

	int32_t length = staple::text_length ( query );

	if ( !length )
		return -1;

	for ( int32_t line = 0; line < lines.count ( ); line++ ) {

		int32_t from = lines [ static_cast < size_t > ( line ) ];
		int32_t to = line + 1 < lines.count ( ) ? lines [ static_cast < size_t > ( line ) + 1 ] : text.count ( );

		for ( int32_t i = from; i + length <= to; i++ ) {

			int32_t k = 0;

			while ( k < length && staple::fold_case ( text [ static_cast < size_t > ( i + k ) ] ) == staple::fold_case ( query [ k ] ) )
				k++;

			if ( k == length )
				return line;

		}

	}

	return -1;

}

void browser::browser::assets_index_stop ( ) {

	if ( assets_index_job.master ) {

		__atomic_store_n ( &assets_index_job.cancel, 1, __ATOMIC_RELEASE );
		machine::join_threads ( &assets_index_job.master, 1 );
		assets_index_job.master = nullptr;

	}

	assets_index_job.ready = 0;
	assets_index_job.cancel = 0;
	assets_index_job.done = 0;
	assets_index_job.next = 0;
	assets_index = formats::content_index ( );
	assets_content_hits.clear ( );
	assets_index_seen = false;

}

void browser::browser::assets_index_start ( ) {

	assets_index_stop ( );

	if ( assets_archive.entries.empty ( ) )
		return;

	assets_index_job.archive = &assets_archive;
	assets_index_job.index = &assets_index;
	assets_index_job.total = assets_archive.entries.count ( );
	assets_index_job.started = staple::seconds ( );
	assets_index_job.seconds = 0.0;
	assets_index_job.master = machine::start_thread ( &content_master_run, &assets_index_job );

}

bool browser::browser::assets_index_ready ( ) const {

	return __atomic_load_n ( &assets_index_job.ready, __ATOMIC_ACQUIRE ) == 1;

}

bool browser::browser::assets_indexing ( ) const {

	return assets_index_job.master && !__atomic_load_n ( &assets_index_job.ready, __ATOMIC_ACQUIRE );

}

int32_t browser::browser::assets_index_percent ( ) const {

	return static_cast < int32_t > ( static_cast < int64_t > ( __atomic_load_n ( &assets_index_job.done, __ATOMIC_RELAXED ) ) * 100 / staple::max ( assets_index_job.total, 1 ) );

}

void browser::browser::assets_index_poll ( ) {

	if ( assets_index_seen || !assets_index_ready ( ) )
		return;

	assets_index_seen = true;

	if ( assets_contents && assets_filter.length )
		assets_refilter ( );

	redraw ( 2 );

}

void browser::browser::assets_show_match ( ) {

	const wchar_t* query = assets_filter.text;

	if ( !assets_contents || !assets_filter.length )
		return;

	if ( assets_is_events ) {

		set_field_text ( assets_event_filter, query );
		assets_events_refilter ( );

		int32_t exact = formats::find_sound_event ( assets_events, query );

		if ( exact >= 0 )
			assets_event_pick ( exact );
		else if ( !assets_event_rows.empty ( ) )
			assets_event_pick ( assets_event_rows [ 0 ] );

		return;

	}

	if ( assets_has_source ) {

		assets_source_goto = content_line_of ( assets_source, assets_source_lines, query );
		assets_source_mark = assets_source_goto;

		return;

	}

	if ( assets_is_resource && assets_kv3_ready ) {

		assets_kv3_text = true;
		assets_kv3_mark = content_line_of ( assets_kv3_flat, assets_kv3_lines, query );

		if ( assets_kv3_mark >= 0 ) {

			assets_inspect = 2;
			assets_inspect_scroll = scroller ( );
			assets_inspect_scroll.target = static_cast < float > ( staple::max ( assets_kv3_mark - content_reveal_margin, 0 ) );

		}

	}

}

int32_t browser::browser::assets_uses_count ( ) const {

	if ( !assets_index_ready ( ) )
		return assets_resource.references.count ( );

	int32_t count = formats::content_count ( assets_index.uses_from, assets_pick );

	for ( const formats::resource_reference& reference : assets_resource.references )
		count += formats::content_find_reference ( assets_archive, assets_index, reference.name.get ( ) ) < 0 ? 1 : 0;

	return count;

}

int32_t browser::browser::assets_users_count ( int32_t entry ) const {

	return assets_index_ready ( ) ? formats::content_count ( assets_index.users_from, entry ) : -1;

}