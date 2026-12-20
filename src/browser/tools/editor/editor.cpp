#include "browser/tools/editor/editor.h"
#include "formats/kv3_compile/kv3_compile.h"
#include "formats/reference_copy/reference_copy.h"
#include "formats/vpk_writer/vpk_writer.h"
#include "machine/desktop/desktop.h"
#include "machine/keys/keys.h"
#include "staple/strings/strings.h"
#include "staple/utf8/utf8.h"
#include "staple/utility/utility.h"

bool browser::edit_word_character ( wchar_t value ) {

	return ( value >= L'a' && value <= L'z' ) || ( value >= L'A' && value <= L'Z' ) || ( value >= L'0' && value <= L'9' ) || value == L'_' || value > 127;

}

bool browser::browser::assets_can_edit ( ) const {

	if ( assets_pick < 0 || assets_pick >= assets_archive.entries.count ( ) || assets_bytes.empty ( ) )
		return false;

	if ( assets_is_resource )
		return formats::resource_data_block ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_resource ) >= 0;

	return assets_has_source && assets_source_kind == formats::source_kind::TEXT;

}

void browser::browser::assets_edit_begin ( ) {

	if ( !assets_can_edit ( ) )
		return;

	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( assets_pick ) ].path.get ( );
	const staple::list < uint8_t >* source = &assets_bytes;

	for ( const edited_file& item : assets_edits )
		if ( staple::same_text ( item.archive.get ( ), assets_open_path.get ( ) ) && staple::same_text ( item.path.get ( ), path ) )
			source = &item.bytes;

	assets_edit_text.clear ( );
	assets_edit_kv3 = assets_is_resource;
	assets_edit_crlf = false;
	assets_edit_bom = false;

	if ( assets_edit_kv3 ) {

		staple::list < char > text;

		if ( !formats::resource_data_text ( source->data ( ), static_cast < uint64_t > ( source->count ( ) ), text ) ) {

			assets_note.set ( L"The DATA block could not be read as KeyValues3." );

			return;

		}

		formats::append_utf8 ( reinterpret_cast < const uint8_t* > ( text.data ( ) ), static_cast < uint64_t > ( text.count ( ) ), assets_edit_text );

	} else {

		const uint8_t* data = source->data ( );
		int32_t size = source->count ( );

		assets_edit_bom = size >= 3 && data [ 0 ] == 0xEF && data [ 1 ] == 0xBB && data [ 2 ] == 0xBF;

		for ( int32_t i = 0; i + 1 < size && !assets_edit_crlf; i++ )
			assets_edit_crlf = data [ i ] == '\r' && data [ i + 1 ] == '\n';

		formats::append_utf8 ( data, static_cast < uint64_t > ( size ), assets_edit_text );

	}

	assets_edit_original = assets_bytes;
	assets_edit_path.set ( path );
	assets_edit_entry = assets_pick;
	assets_edit_caret = 0;
	assets_edit_anchor = 0;
	assets_edit_goal = -1;
	assets_edit_column = 0;
	assets_edit_undo.clear ( );
	assets_edit_redo.clear ( );
	assets_edit_dirty = false;
	assets_edit_typing = false;
	assets_edit_problem.set ( L"" );
	assets_edit_scroll = scroller ( );
	assets_edit_on = true;
	assets_edit_focus = true;
	assets_edit_relines ( );
	redraw ( 2 );

}

void browser::browser::assets_edit_close ( bool keep ) {

	staple::list < uint8_t > kept;

	if ( keep && assets_edit_dirty && !assets_edit_commit ( kept ) )
		assets_note.set ( staple::writer ( ).add ( L"The edit of " ).add ( assets_edit_path.get ( ) ).add ( L" was dropped: " ).add ( assets_edit_problem.get ( ) ).text ( ) );

	assets_edit_on = false;
	assets_edit_focus = false;
	assets_edit_entry = -1;
	assets_edit_text.clear ( );
	assets_edit_lines.clear ( );
	assets_edit_undo.clear ( );
	assets_edit_redo.clear ( );
	redraw ( 2 );

}

void browser::browser::assets_edit_relines ( ) {

	assets_edit_lines.clear ( );
	assets_edit_lines.push ( 0 );

	for ( int32_t i = 0; i < assets_edit_text.count ( ); i++ )
		if ( assets_edit_text [ static_cast < size_t > ( i ) ] == L'\n' )
			assets_edit_lines.push ( i + 1 );

}

void browser::browser::assets_edit_remember ( bool typing ) {

	if ( typing && assets_edit_typing && !assets_edit_undo.empty ( ) )
		return;

	if ( assets_edit_undo.count ( ) >= edit_undo_limit )
		assets_edit_undo.remove_at ( 0 );

	edit_step& step = assets_edit_undo.emplace ( );

	step.text = assets_edit_text;
	step.caret = assets_edit_caret;
	step.anchor = assets_edit_anchor;
	assets_edit_redo.clear ( );
	assets_edit_typing = typing;

}

void browser::browser::assets_edit_restore ( bool redo ) {

	staple::list < edit_step >& from = redo ? assets_edit_redo : assets_edit_undo;
	staple::list < edit_step >& to = redo ? assets_edit_undo : assets_edit_redo;

	if ( from.empty ( ) )
		return;

	edit_step& now = to.emplace ( );

	now.text = assets_edit_text;
	now.caret = assets_edit_caret;
	now.anchor = assets_edit_anchor;
	assets_edit_text = staple::move ( from.back ( ).text );
	assets_edit_caret = staple::clamp ( from.back ( ).caret, 0, assets_edit_text.count ( ) );
	assets_edit_anchor = staple::clamp ( from.back ( ).anchor, 0, assets_edit_text.count ( ) );
	from.pop ( );
	assets_edit_typing = false;
	assets_edit_dirty = true;
	assets_edit_reveal = true;
	assets_edit_goal = -1;
	assets_edit_relines ( );

}

void browser::browser::assets_edit_erase ( int32_t from, int32_t to ) {

	int32_t low = staple::clamp ( staple::min ( from, to ), 0, assets_edit_text.count ( ) );
	int32_t high = staple::clamp ( staple::max ( from, to ), 0, assets_edit_text.count ( ) );

	if ( low == high )
		return;

	assets_edit_text.remove_range ( static_cast < size_t > ( low ), static_cast < size_t > ( high - low ) );
	assets_edit_problem.set ( L"" );
	assets_edit_caret = low;
	assets_edit_anchor = low;
	assets_edit_dirty = true;
	assets_edit_reveal = true;
	assets_edit_goal = -1;
	assets_edit_relines ( );

}

void browser::browser::assets_edit_insert ( const wchar_t* text, int32_t count ) {

	assets_edit_erase ( assets_edit_caret, assets_edit_anchor );

	staple::list < wchar_t > made;
	int32_t at = assets_edit_caret;

	made.reserve ( static_cast < size_t > ( assets_edit_text.count ( ) + count ) );

	for ( int32_t i = 0; i < at; i++ )
		made.push ( assets_edit_text [ static_cast < size_t > ( i ) ] );

	for ( int32_t i = 0; i < count; i++ )
		if ( text [ i ] != L'\r' )
			made.push ( text [ i ] );

	int32_t added = made.count ( ) - at;

	for ( int32_t i = at; i < assets_edit_text.count ( ); i++ )
		made.push ( assets_edit_text [ static_cast < size_t > ( i ) ] );

	assets_edit_text = staple::move ( made );
	assets_edit_problem.set ( L"" );
	assets_edit_caret = at + added;
	assets_edit_anchor = assets_edit_caret;
	assets_edit_dirty = true;
	assets_edit_reveal = true;
	assets_edit_goal = -1;
	assets_edit_relines ( );

}

int32_t browser::browser::assets_edit_line_of ( int32_t at ) const {

	int32_t low = 0;
	int32_t high = assets_edit_lines.count ( ) - 1;

	while ( low < high ) {

		int32_t middle = ( low + high + 1 ) / 2;

		if ( assets_edit_lines [ static_cast < size_t > ( middle ) ] <= at )
			low = middle;
		else
			high = middle - 1;

	}

	return low;

}

int32_t browser::browser::assets_edit_line_end ( int32_t line ) const {

	return line + 1 < assets_edit_lines.count ( ) ? assets_edit_lines [ static_cast < size_t > ( line + 1 ) ] - 1 : assets_edit_text.count ( );

}

int32_t browser::browser::assets_edit_column_of ( int32_t at ) const {

	int32_t from = assets_edit_lines [ static_cast < size_t > ( assets_edit_line_of ( at ) ) ];
	int32_t column = 0;

	for ( int32_t i = from; i < at && i < assets_edit_text.count ( ); i++ )
		column = assets_edit_text [ static_cast < size_t > ( i ) ] == L'\t' ? ( column / edit_tab_width + 1 ) * edit_tab_width : column + 1;

	return column;

}

int32_t browser::browser::assets_edit_at_column ( int32_t line, int32_t column ) const {

	line = staple::clamp ( line, 0, assets_edit_lines.count ( ) - 1 );

	int32_t at = assets_edit_lines [ static_cast < size_t > ( line ) ];
	int32_t end = assets_edit_line_end ( line );
	int32_t here = 0;

	while ( at < end ) {

		int32_t next = assets_edit_text [ static_cast < size_t > ( at ) ] == L'\t' ? ( here / edit_tab_width + 1 ) * edit_tab_width : here + 1;

		if ( next > column ) {

			if ( column - here > next - column )
				at++;

			break;

		}

		here = next;
		at++;

	}

	return at;

}

void browser::browser::assets_edit_move ( int32_t to, bool extend ) {

	assets_edit_caret = staple::clamp ( to, 0, assets_edit_text.count ( ) );

	if ( !extend )
		assets_edit_anchor = assets_edit_caret;

	assets_edit_typing = false;
	assets_edit_reveal = true;

}

void browser::browser::assets_edit_copy ( bool cut ) {

	int32_t low = staple::min ( assets_edit_caret, assets_edit_anchor );
	int32_t high = staple::max ( assets_edit_caret, assets_edit_anchor );

	if ( low == high )
		return;

	assets_edit_clip.clear ( );

	for ( int32_t i = low; i < high; i++ ) {

		if ( assets_edit_text [ static_cast < size_t > ( i ) ] == L'\n' && !owner->argument ( L"--script-file" ) )
			assets_edit_clip.push ( L'\r' );

		assets_edit_clip.push ( assets_edit_text [ static_cast < size_t > ( i ) ] );

	}

	if ( !owner->argument ( L"--script-file" ) )
		machine::clipboard_put ( nullptr, assets_edit_clip.data ( ), assets_edit_clip.count ( ) );

	if ( cut ) {

		assets_edit_remember ( false );
		assets_edit_erase ( low, high );

	}

}

void browser::browser::assets_edit_paste ( ) {

	staple::list < wchar_t > clip;

	if ( owner->argument ( L"--script-file" ) )
		clip = assets_edit_clip;
	else if ( machine::clipboard_take ( nullptr, clip ) ) {

		while ( !clip.empty ( ) && clip.back ( ) == 0 )
			clip.pop ( );

	}

	if ( clip.empty ( ) )
		return;

	assets_edit_remember ( false );
	assets_edit_insert ( clip.data ( ), clip.count ( ) );

}

bool browser::browser::assets_edit_key ( uint32_t code ) {

	const link::input& held = owner->now ( );
	bool shift = held.shift;
	bool control = held.control;
	int32_t low = staple::min ( assets_edit_caret, assets_edit_anchor );
	int32_t high = staple::max ( assets_edit_caret, assets_edit_anchor );
	int32_t count = assets_edit_text.count ( );
	int32_t line = assets_edit_line_of ( assets_edit_caret );
	auto word_left = [ & ] ( int32_t at ) {

		while ( at > 0 && !edit_word_character ( assets_edit_text [ static_cast < size_t > ( at - 1 ) ] ) )
			at--;

		while ( at > 0 && edit_word_character ( assets_edit_text [ static_cast < size_t > ( at - 1 ) ] ) )
			at--;

		return at;

	};
	auto word_right = [ & ] ( int32_t at ) {

		while ( at < count && !edit_word_character ( assets_edit_text [ static_cast < size_t > ( at ) ] ) )
			at++;

		while ( at < count && edit_word_character ( assets_edit_text [ static_cast < size_t > ( at ) ] ) )
			at++;

		return at;

	};
	auto vertical = [ & ] ( int32_t lines ) {

		int32_t goal = assets_edit_goal >= 0 ? assets_edit_goal : assets_edit_column_of ( assets_edit_caret );

		assets_edit_move ( assets_edit_at_column ( line + lines, goal ), shift );
		assets_edit_goal = goal;

	};

	switch ( code ) {

		case keys::LEFT:
			assets_edit_move ( !shift && low != high ? low : ( control ? word_left ( assets_edit_caret ) : assets_edit_caret - 1 ), shift );
			assets_edit_goal = -1;
			return true;

		case keys::RIGHT:
			assets_edit_move ( !shift && low != high ? high : ( control ? word_right ( assets_edit_caret ) : assets_edit_caret + 1 ), shift );
			assets_edit_goal = -1;
			return true;

		case keys::UP:
			vertical ( -1 );
			return true;

		case keys::DOWN:
			vertical ( 1 );
			return true;

		case keys::PRIOR:
			vertical ( -assets_edit_page );
			return true;

		case keys::NEXT:
			vertical ( assets_edit_page );
			return true;

		case keys::HOME: {

			int32_t start = assets_edit_lines [ static_cast < size_t > ( line ) ];
			int32_t text_start = start;

			while ( text_start < count && ( assets_edit_text [ static_cast < size_t > ( text_start ) ] == L' ' || assets_edit_text [ static_cast < size_t > ( text_start ) ] == L'\t' ) )
				text_start++;

			assets_edit_move ( control ? 0 : ( assets_edit_caret == text_start ? start : text_start ), shift );
			assets_edit_goal = -1;

			return true;

		}

		case keys::END:
			assets_edit_move ( control ? count : assets_edit_line_end ( line ), shift );
			assets_edit_goal = -1;
			return true;

		case keys::BACK:

			assets_edit_remember ( false );

			if ( low != high )
				assets_edit_erase ( low, high );
			else
				assets_edit_erase ( control ? word_left ( assets_edit_caret ) : assets_edit_caret - 1, assets_edit_caret );

			return true;

		case keys::DELETE_KEY:

			assets_edit_remember ( false );

			if ( low != high )
				assets_edit_erase ( low, high );
			else
				assets_edit_erase ( assets_edit_caret, control ? word_right ( assets_edit_caret ) : assets_edit_caret + 1 );

			return true;

		case keys::RETURN: {

			staple::list < wchar_t > fresh;
			int32_t start = assets_edit_lines [ static_cast < size_t > ( line ) ];

			fresh.push ( L'\n' );

			for ( int32_t i = start; i < low && ( assets_edit_text [ static_cast < size_t > ( i ) ] == L' ' || assets_edit_text [ static_cast < size_t > ( i ) ] == L'\t' ); i++ )
				fresh.push ( assets_edit_text [ static_cast < size_t > ( i ) ] );

			assets_edit_remember ( false );
			assets_edit_insert ( fresh.data ( ), fresh.count ( ) );

			return true;

		}

		case keys::ESCAPE:

			if ( low != high )
				assets_edit_anchor = assets_edit_caret;
			else
				assets_edit_focus = false;

			return true;

		default:
			break;

	}

	if ( !control )
		return false;

	if ( code == 'A' ) {

		assets_edit_anchor = 0;
		assets_edit_caret = count;
		assets_edit_typing = false;

		return true;

	}

	if ( code == 'C' || code == 'X' ) {

		assets_edit_copy ( code == 'X' );

		return true;

	}

	if ( code == 'V' ) {

		assets_edit_paste ( );

		return true;

	}

	if ( code == 'Z' || code == 'Y' ) {

		assets_edit_restore ( code == 'Y' || shift );

		return true;

	}

	if ( code == 'S' ) {

		assets_edit_save ( );

		return true;

	}

	return false;

}

bool browser::browser::assets_edit_commit ( staple::list < uint8_t >& out ) {

	staple::list < uint8_t > utf8;
	char bytes [ 8 ];

	out.clear ( );

	if ( assets_edit_bom ) {

		utf8.push ( 0xEF );
		utf8.push ( 0xBB );
		utf8.push ( 0xBF );

	}

	for ( int32_t i = 0; i < assets_edit_text.count ( ); i++ ) {

		if ( assets_edit_text [ static_cast < size_t > ( i ) ] == L'\n' && assets_edit_crlf )
			utf8.push ( '\r' );

		int32_t length = staple::utf8_from_wide ( &assets_edit_text [ static_cast < size_t > ( i ) ], 1, bytes, 8 );

		for ( int32_t k = 0; k < length; k++ )
			utf8.push ( static_cast < uint8_t > ( bytes [ k ] ) );

	}

	if ( assets_edit_kv3 ) {

		staple::text problem;

		if ( !formats::compile_kv3_resource ( assets_edit_original.data ( ), static_cast < uint64_t > ( assets_edit_original.count ( ) ), utf8.data ( ), static_cast < uint64_t > ( utf8.count ( ) ), out, problem ) ) {

			assets_edit_problem = problem;
			assets_note.set ( staple::writer ( ).add ( L"The KeyValues3 text does not compile: " ).add ( problem.get ( ) ).text ( ) );

			return false;

		}

	} else
		out = utf8;

	assets_edit_problem.set ( L"" );

	edited_file* slot = nullptr;

	for ( edited_file& item : assets_edits )
		if ( staple::same_text ( item.archive.get ( ), assets_open_path.get ( ) ) && staple::same_text ( item.path.get ( ), assets_edit_path.get ( ) ) )
			slot = &item;

	if ( !slot && assets_edit_dirty ) {

		slot = &assets_edits.emplace ( );
		slot->archive = assets_open_path;
		slot->path = assets_edit_path;

	}

	if ( slot )
		slot->bytes = out;

	assets_edit_dirty = false;

	return true;

}

void browser::browser::assets_edit_save ( ) {

	if ( !assets_folder.length ) {

		assets_note.set ( L"Type the folder to export into first." );

		return;

	}

	staple::list < uint8_t > bytes;
	staple::writer target;

	if ( !assets_edit_commit ( bytes ) )
		return;

	formats::disk_path_for ( assets_folder.text, assets_edit_path.get ( ), target );

	bool written = formats::make_parent_folders ( target.text ( ) ) && formats::write_bytes_file ( target.text ( ), bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ) );

	if ( !written )
		assets_note.set ( staple::writer ( ).add ( L"Could not write " ).add ( target.text ( ) ).text ( ) );
	else
		assets_note.set ( staple::writer ( ).add ( assets_edit_kv3 ? L"Compiled and saved " : L"Saved " ).add ( target.text ( ) ).text ( ) );

}