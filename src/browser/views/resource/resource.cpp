#include "browser/views/resource/resource.h"
#include "browser/views/browser/browser.h"
#include "formats/kv3_compile/kv3_compile.h"
#include "frame/style/icons/icons.h"
#include "staple/strings/strings.h"

void browser::browser::draw_assets_inspector ( math::rect body, bool viewer ) {

	if ( assets_inspect == 1 )
		draw_inspect_blocks ( body );
	else if ( assets_inspect == 2 )
		draw_inspect_data ( body );
	else if ( assets_inspect == 3 )
		draw_inspect_references ( body );
	else if ( assets_inspect == 4 || !viewer )
		draw_inspect_hex ( body );

}

void browser::browser::draw_inspect_blocks ( math::rect body ) {

	link::painter& c = paint ( );
	float row_h = metric::list_row;
	float adv = c.measure ( L"0000000000", optics::font::MONO ) * 0.1f;
	math::rect heads ( body.x, body.y, body.w, row_h + 4.0f );
	math::rect list ( body.x, heads.bottom ( ), body.w, body.bottom ( ) - heads.bottom ( ) );
	float x_name = list.x + 12.0f;
	float x_offset = x_name + adv * 7.0f;
	float x_size = x_offset + adv * 12.0f;
	float x_kind = x_size + adv * 12.0f;

	c.fill ( heads, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( L"Block", optics::font::SMALL, math::vec2 ( x_name, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Offset", optics::font::SMALL, math::vec2 ( x_offset, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Size", optics::font::SMALL, math::vec2 ( x_size, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Contents", optics::font::SMALL, math::vec2 ( x_kind, heads.center ( ).y ), ink ( tone::INK_FAINT ) );

	int32_t total = assets_resource.blocks.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "inspect_blocks", list, assets_inspect_scroll, total, first, shift, doubled );

	if ( picked >= 0 ) {

		assets_pick_block ( picked );
		assets_inspect = assets_kv3_ready ? 2 : 4;

	}

	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		const formats::resource_block& block = assets_resource.blocks [ static_cast < size_t > ( first + k ) ];
		float ry = list.y + static_cast < float > ( k ) * row_h - shift;
		float cy = ry + row_h * 0.5f;
		math::rect line ( list.x, ry, list.w, row_h );
		int32_t version = formats::kv3_version ( assets_bytes.data ( ) + block.offset, block.size );
		staple::writer kind;
		wchar_t name [ 5 ] = { };

		for ( int32_t i = 0; i < 4; i++ )
			name [ i ] = static_cast < wchar_t > ( static_cast < uint8_t > ( block.name [ i ] ) );

		if ( first + k == assets_block )
			c.fill ( line, 0.0f, ink ( tone::SELECT ) );
		else if ( line.contains ( mouse ) && list.contains ( mouse ) )
			c.fill ( line, 0.0f, ink ( tone::HOVER ) );

		kind.add ( formats::block_description ( block ) );

		if ( version == formats::kv3_version_legacy )
			kind.add ( L", KeyValues3 legacy" );
		else if ( version )
			kind.add ( L", KeyValues3 v" ).number ( version );

		c.text ( name, optics::font::MONO, math::vec2 ( x_name, cy ), ink ( tone::FUNCTION ) );
		c.text ( staple::writer ( ).hex ( block.offset, 8 ).text ( ), optics::font::MONO, math::vec2 ( x_offset, cy ), ink ( tone::ADDRESS ) );
		c.text ( staple::writer ( ).bytes ( block.size ).text ( ), optics::font::SMALL, math::vec2 ( x_size, cy ), ink ( tone::INK_SOFT ) );
		c.text ( kind.text ( ), optics::font::SMALL, math::vec2 ( x_kind, cy ), version ? ink ( tone::INK_SOFT ) : ink ( tone::INK_FAINT ), optics::align::LEFT, list.right ( ) - x_kind - 12.0f );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "inspect_blocks_bar" ), list, assets_inspect_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}

void browser::browser::draw_inspect_data ( math::rect body ) {

	if ( assets_edit_on && assets_edit_entry == assets_pick ) {

		draw_source_editor ( body );

		return;

	}

	link::painter& c = paint ( );
	float row_h = metric::list_row;
	float chip_h = metric::field - 4.0f;
	math::rect bar ( body.x, body.y, body.w, metric::field + 8.0f );
	math::rect list ( body.x, bar.bottom ( ), body.w, body.bottom ( ) - bar.bottom ( ) );
	float x = bar.x + 10.0f;
	bool editable = assets_kv3_ready && assets_block >= 0 && assets_block == formats::resource_data_block ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_resource );
	float tools_w = assets_tool_button * ( editable ? 2.0f : 1.0f );

	c.fill ( bar, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	for ( int32_t i = 0; i < assets_resource.blocks.count ( ); i++ ) {

		const formats::resource_block& block = assets_resource.blocks [ static_cast < size_t > ( i ) ];
		wchar_t name [ 5 ] = { };

		if ( !formats::block_is_kv3 ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), block ) )
			continue;

		for ( int32_t k = 0; k < 4; k++ )
			name [ k ] = static_cast < wchar_t > ( static_cast < uint8_t > ( block.name [ k ] ) );

		float w = chip_width ( name );

		if ( x + w > bar.right ( ) - tools_w - 16.0f )
			break;

		if ( gauge_chip ( make_id ( "inspect_data_block", i ), math::rect ( x, bar.y + 6.0f, w, chip_h ), name, assets_block == i, true ) && assets_block != i )
			assets_pick_block ( i );

		x += w + 2.0f;

	}

	math::vec2 toggle_at ( bar.right ( ) - 10.0f - assets_tool_button * 0.5f, bar.center ( ).y );

	if ( assets_kv3_text )
		c.fill ( math::rect ( toggle_at.x - assets_tool_button * 0.5f, toggle_at.y - assets_tool_button * 0.5f, assets_tool_button, assets_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "inspect_text_toggle" ), toggle_at, assets_tool_button, icons::FORM, 12.0f, assets_kv3_text ? L"Show as tree" : L"Show as text" ) ) {

		assets_kv3_text = !assets_kv3_text;
		assets_inspect_scroll = scroller ( );

	}

	if ( editable && icon_button ( make_id ( "inspect_edit" ), math::vec2 ( toggle_at.x - assets_tool_button, toggle_at.y ), assets_tool_button, icons::PENCIL, 12.0f, L"Edit as KeyValues3 text and compile back to _c" ) )
		assets_edit_begin ( );

	if ( !assets_kv3_ready ) {

		c.text ( L"This block is not KeyValues3. Open it in the hex view.", optics::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 16.0f ), ink ( tone::INK_FAINT ) );

		return;

	}

	int32_t total = assets_kv3_text ? assets_kv3_lines.count ( ) : assets_kv3_rows.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "inspect_data", list, assets_inspect_scroll, total, first, shift, doubled );

	if ( picked >= 0 && !assets_kv3_text ) {

		int32_t node = assets_kv3_rows [ static_cast < size_t > ( picked ) ];

		if ( assets_kv3.nodes [ static_cast < size_t > ( node ) ].count > 0 ) {

			assets_kv3_closed [ static_cast < size_t > ( node ) ] = assets_kv3_closed [ static_cast < size_t > ( node ) ] ? 0 : 1;
			assets_kv3_refresh ( );
			total = assets_kv3_rows.count ( );

		}

	}

	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		float ry = list.y + static_cast < float > ( k ) * row_h - shift;
		float cy = ry + row_h * 0.5f;
		math::rect line ( list.x, ry, list.w, row_h );

		if ( assets_kv3_text && first + k == assets_kv3_mark )
			c.fill ( line, 0.0f, ink ( tone::SELECT ) );
		else if ( line.contains ( mouse ) && list.contains ( mouse ) )
			c.fill ( line, 0.0f, ink ( tone::HOVER ) );

		if ( assets_kv3_text ) {

			c.text ( assets_kv3_flat.data ( ) + assets_kv3_lines [ static_cast < size_t > ( first + k ) ], optics::font::MONO, math::vec2 ( list.x + 12.0f, cy ), ink ( tone::INK ), optics::align::LEFT, list.w - 24.0f );

			continue;

		}

		int32_t node = assets_kv3_rows [ static_cast < size_t > ( first + k ) ];
		int32_t depth = assets_kv3_depths [ static_cast < size_t > ( first + k ) ];
		const formats::kv3_node& item = assets_kv3.nodes [ static_cast < size_t > ( node ) ];
		float indent = list.x + 12.0f + inspect_tree_indent * static_cast < float > ( depth );
		float tx = indent + 14.0f;
		staple::writer value;
		tone value_tone = tone::INK;

		for ( int32_t d = 0; d < depth; d++ )
			c.fill ( math::rect ( math::floor ( list.x + 12.0f + inspect_tree_indent * static_cast < float > ( d ) + 5.0f ), ry, 1.0f, row_h ), 0.0f, ink ( tone::LINE ) );

		if ( item.count > 0 )
			c.icon ( assets_kv3_closed [ static_cast < size_t > ( node ) ] ? icons::CHEVRON_RIGHT : icons::CHEVRON_DOWN, math::vec2 ( indent + 5.0f, cy ), 9.0f, ink ( tone::INK_FAINT ) );

		if ( item.key >= 0 ) {

			float key_w = c.text ( formats::kv3_key ( assets_kv3, node ), optics::font::MONO, math::vec2 ( tx, cy ), ink ( tone::NAME ), optics::align::LEFT, list.right ( ) - tx - 12.0f );

			tx += key_w;
			tx += c.text ( L" = ", optics::font::MONO, math::vec2 ( tx, cy ), ink ( tone::INK_FAINT ) );

		} else {

			float index_w = c.text ( staple::writer ( ).add ( L"[" ).number ( assets_kv3_slots [ static_cast < size_t > ( first + k ) ] ).add ( L"]" ).text ( ), optics::font::MONO, math::vec2 ( tx, cy ), ink ( tone::INK_FAINT ) );

			tx += index_w + 6.0f;

		}

		formats::kv3_value_text ( assets_kv3, node, value );

		if ( item.kind == formats::kv3_kind::STRING )
			value_tone = tone::STRING;
		else if ( item.kind == formats::kv3_kind::INTEGER || item.kind == formats::kv3_kind::REAL )
			value_tone = tone::NUMBER;
		else if ( item.kind == formats::kv3_kind::BOOLEAN )
			value_tone = tone::KEYWORD;
		else if ( item.kind == formats::kv3_kind::OBJECT || item.kind == formats::kv3_kind::ARRAY || item.kind == formats::kv3_kind::NONE || item.kind == formats::kv3_kind::BLOB )
			value_tone = tone::INK_FAINT;

		c.text ( value.text ( ), optics::font::MONO, math::vec2 ( tx, cy ), ink ( value_tone ), optics::align::LEFT, staple::max ( list.right ( ) - tx - 12.0f, 10.0f ) );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "inspect_data_bar" ), list, assets_inspect_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}

void browser::browser::draw_inspect_references ( math::rect body ) {

	link::painter& c = paint ( );
	float row_h = metric::list_row;
	math::rect list = body;
	bool ready = assets_index_ready ( );
	staple::list < const wchar_t* > names;
	staple::list < int32_t > targets;

	if ( ready && assets_pick >= 0 && assets_pick + 1 < assets_index.uses_from.count ( ) ) {

		for ( int32_t k = assets_index.uses_from [ static_cast < size_t > ( assets_pick ) ]; k < assets_index.uses_from [ static_cast < size_t > ( assets_pick ) + 1 ]; k++ ) {

			int32_t used = assets_index.uses [ static_cast < size_t > ( k ) ];

			names.push ( assets_archive.entries [ static_cast < size_t > ( used ) ].path.get ( ) );
			targets.push ( used );

		}

	}

	for ( const formats::resource_reference& reference : assets_resource.references ) {

		if ( ready && formats::content_find_reference ( assets_archive, assets_index, reference.name.get ( ) ) >= 0 )
			continue;

		names.push ( reference.name.get ( ) );
		targets.push ( ready ? -2 : -1 );

	}

	int32_t refs = names.count ( );
	int32_t users_at = ready && assets_pick >= 0 && assets_pick + 1 < assets_index.users_from.count ( ) ? assets_index.users_from [ static_cast < size_t > ( assets_pick ) ] : 0;
	int32_t users = ready ? staple::max ( assets_users_count ( assets_pick ), 0 ) : 0;
	int32_t uses_rows = staple::max ( refs, 1 );
	int32_t users_rows = ready ? staple::max ( users, 1 ) : 1;
	int32_t users_head = 1 + uses_rows;
	int32_t total = 1 + uses_rows + 1 + users_rows;
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;

	c.fill ( list, 0.0f, ink ( tone::BASE ) );

	int32_t picked = gauge_list ( "inspect_refs", list, assets_inspect_scroll, total, first, shift, doubled );

	if ( picked >= 1 && picked - 1 < refs ) {

		int32_t target = targets [ static_cast < size_t > ( picked - 1 ) ];

		if ( target >= 0 ) {

			assets_reveal ( target );
			assets_select ( target );
			assets_inspect = 3;

		} else if ( target == -1 )
			assets_open_reference ( names [ static_cast < size_t > ( picked - 1 ) ] );
		else
			assets_note.set ( L"That file is not in this archive." );

		return;

	}

	if ( picked > users_head && picked - users_head - 1 < users ) {

		int32_t target = assets_index.users [ static_cast < size_t > ( users_at + picked - users_head - 1 ) ];

		assets_reveal ( target );
		assets_select ( target );
		assets_inspect = 3;

		return;

	}

	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t row = first + k;
		float ry = list.y + static_cast < float > ( k ) * row_h - shift;
		float cy = ry + row_h * 0.5f;
		math::rect line ( list.x, ry, list.w, row_h );

		if ( row == 0 || row == users_head ) {

			bool uses = row == 0;
			float head_w = c.text ( uses ? L"Uses" : L"Used by", optics::font::SMALL_STRONG, math::vec2 ( list.x + 12.0f, cy ), ink ( tone::INK_SOFT ) );
			staple::writer count;

			if ( uses || ready )
				count.number ( uses ? refs : users );
			else
				count.add ( L"indexing the archive, " ).number ( assets_index_percent ( ) ).add ( L"%" );

			c.text ( count.text ( ), optics::font::SMALL, math::vec2 ( list.x + 12.0f + head_w + 8.0f, cy ), ink ( tone::INK_FAINT ) );

			continue;

		}

		bool in_uses = row < users_head;
		int32_t slot = in_uses ? row - 1 : row - users_head - 1;

		if ( ( in_uses && slot >= refs ) || ( !in_uses && slot >= users ) ) {

			const wchar_t* none = in_uses ? L"This file does not reference any other file." : ( ready ? L"No file in this archive uses this one." : L"The list fills in when indexing finishes." );

			c.text ( none, optics::font::SMALL, math::vec2 ( list.x + 34.0f, cy ), ink ( tone::INK_FAINT ), optics::align::LEFT, list.w - 46.0f );

			continue;

		}

		if ( line.contains ( mouse ) && list.contains ( mouse ) )
			c.fill ( line, 0.0f, ink ( tone::HOVER ) );

		const wchar_t* name = in_uses ? names [ static_cast < size_t > ( slot ) ] : assets_archive.entries [ static_cast < size_t > ( assets_index.users [ static_cast < size_t > ( users_at + slot ) ] ) ].path.get ( );
		bool present = !in_uses || targets [ static_cast < size_t > ( slot ) ] != -2;

		c.icon ( in_uses ? icons::LINK : icons::BACK, math::vec2 ( list.x + 20.0f, cy ), 11.0f, ink ( tone::INK_FAINT ) );
		c.text ( name, optics::font::MONO, math::vec2 ( list.x + 34.0f, cy ), ink ( present ? tone::FUNCTION : tone::INK_FAINT ), optics::align::LEFT, list.w - 46.0f );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "inspect_refs_bar" ), list, assets_inspect_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}

void browser::browser::draw_inspect_hex ( math::rect body ) {

	link::painter& c = paint ( );
	float row_h = metric::list_row;
	float chip_h = metric::field - 4.0f;
	float adv = c.measure ( L"0000000000", optics::font::MONO ) * 0.1f;
	math::rect bar ( body.x, body.y, body.w, metric::field + 8.0f );
	math::rect list ( body.x, bar.bottom ( ), body.w, body.bottom ( ) - bar.bottom ( ) );
	float x = bar.x + 10.0f;
	uint64_t from = 0;
	uint64_t length = static_cast < uint64_t > ( assets_bytes.count ( ) );

	c.fill ( bar, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	float whole_w = chip_width ( L"Whole file" );

	if ( gauge_chip ( make_id ( "inspect_hex_whole" ), math::rect ( x, bar.y + 6.0f, whole_w, chip_h ), L"Whole file", assets_block < 0, true ) ) {

		assets_block = -1;
		assets_inspect_scroll = scroller ( );

	}

	x += whole_w + 2.0f;

	for ( int32_t i = 0; assets_is_resource && i < assets_resource.blocks.count ( ); i++ ) {

		const formats::resource_block& block = assets_resource.blocks [ static_cast < size_t > ( i ) ];
		wchar_t name [ 5 ] = { };

		for ( int32_t k = 0; k < 4; k++ )
			name [ k ] = static_cast < wchar_t > ( static_cast < uint8_t > ( block.name [ k ] ) );

		float w = chip_width ( name );

		if ( x + w > bar.right ( ) - 10.0f )
			break;

		if ( gauge_chip ( make_id ( "inspect_hex_block", i ), math::rect ( x, bar.y + 6.0f, w, chip_h ), name, assets_block == i, true ) && assets_block != i )
			assets_pick_block ( i );

		x += w + 2.0f;

	}

	if ( assets_block >= 0 && assets_block < assets_resource.blocks.count ( ) ) {

		from = assets_resource.blocks [ static_cast < size_t > ( assets_block ) ].offset;
		length = assets_resource.blocks [ static_cast < size_t > ( assets_block ) ].size;

	}

	int32_t total = static_cast < int32_t > ( ( length + inspect_hex_row - 1 ) / inspect_hex_row );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;

	gauge_list ( "inspect_hex", list, assets_inspect_scroll, total, first, shift, doubled );
	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		uint64_t row_at = static_cast < uint64_t > ( first + k ) * inspect_hex_row;
		float cy = list.y + static_cast < float > ( k ) * row_h - shift + row_h * 0.5f;
		staple::writer hex;
		staple::writer text;

		for ( uint64_t i = 0; i < inspect_hex_row && row_at + i < length; i++ ) {

			uint8_t b = assets_bytes [ static_cast < size_t > ( from + row_at + i ) ];

			hex.hex ( b, 2 ).add ( i == 7 ? L"  " : L" " );
			text.add ( b >= 32 && b < 127 ? static_cast < wchar_t > ( b ) : L'.' );

		}

		c.text ( staple::writer ( ).hex ( from + row_at, 8 ).text ( ), optics::font::MONO, math::vec2 ( list.x + 12.0f, cy ), ink ( tone::ADDRESS ) );
		c.text ( hex.text ( ), optics::font::MONO, math::vec2 ( list.x + 12.0f + adv * 10.0f, cy ), ink ( tone::INK ) );
		c.text ( text.text ( ), optics::font::MONO, math::vec2 ( list.x + 12.0f + adv * ( 11.0f + 3.0f * inspect_hex_row + 1.0f ), cy ), ink ( tone::INK_SOFT ) );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "inspect_hex_bar" ), list, assets_inspect_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}