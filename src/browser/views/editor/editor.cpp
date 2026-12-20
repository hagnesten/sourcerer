#include "browser/views/editor/editor.h"
#include "browser/views/browser/browser.h"
#include "browser/tools/editor/editor.h"
#include "frame/style/icons/icons.h"
#include "staple/math/math.h"
#include "staple/utility/utility.h"

void browser::browser::draw_source_editor ( math::rect body ) {

	link::painter& c = paint ( );
	math::rect bar ( body.x, body.y, body.w, metric::field + 8.0f );
	math::rect view ( body.x, bar.bottom ( ), body.w, body.bottom ( ) - bar.bottom ( ) );
	float cy = bar.center ( ).y;
	float chip_h = metric::field - 4.0f;
	float row_h = metric::list_row;
	float right = bar.right ( ) - 10.0f;

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	const wchar_t* close_label = L"Close";
	const wchar_t* repack_label = L"Repack";
	const wchar_t* save_label = L"Save into folder";
	float w = chip_width ( close_label );

	right -= w;

	if ( gauge_chip ( make_id ( "edit_close" ), math::rect ( right, bar.y + 6.0f, w, chip_h ), close_label, false, true ) ) {

		staple::list < uint8_t > kept;

		if ( !assets_edit_dirty || assets_edit_commit ( kept ) ) {

			assets_edit_close ( false );

			return;

		}

	}

	w = chip_width ( repack_label );
	right -= w + 2.0f;

	if ( gauge_chip ( make_id ( "edit_repack" ), math::rect ( right, bar.y + 6.0f, w, chip_h ), repack_label, false, assets_folder.length > 0 ) ) {

		assets_repack ( );

		return;

	}

	w = chip_width ( save_label );
	right -= w + 2.0f;

	if ( gauge_chip ( make_id ( "edit_save" ), math::rect ( right, bar.y + 6.0f, w, chip_h ), save_label, false, assets_folder.length > 0 ) )
		assets_edit_save ( );

	right -= 4.0f + assets_tool_button * 0.5f;

	if ( icon_button ( make_id ( "edit_redo" ), math::vec2 ( right, cy ), assets_tool_button, icons::REDO, 11.0f, L"Redo (Ctrl+Y)" ) )
		assets_edit_restore ( true );

	right -= assets_tool_button;

	if ( icon_button ( make_id ( "edit_undo" ), math::vec2 ( right, cy ), assets_tool_button, icons::UNDO, 11.0f, L"Undo (Ctrl+Z)" ) )
		assets_edit_restore ( false );

	right -= assets_tool_button * 0.5f + 10.0f;

	staple::writer label;
	bool troubled = !assets_edit_problem.empty ( );

	if ( troubled )
		label.add ( assets_edit_problem.get ( ) );
	else {

		label.add ( assets_edit_kv3 ? L"Editing KeyValues3, compiled to _c on save" : L"Editing text" );

		if ( assets_edit_dirty )
			label.add ( L", modified" );

	}

	c.text ( label.text ( ), optics::font::SMALL, math::vec2 ( bar.x + 12.0f, cy ), ink ( troubled ? tone::WARNING : tone::INK_SOFT ), optics::align::LEFT, staple::max ( right - bar.x - 12.0f, 10.0f ) );

	float adv = staple::max ( c.measure ( L"0", optics::font::MONO ), 1.0f );
	int32_t total = assets_edit_lines.count ( );
	int32_t digits = 1;

	for ( int32_t n = total; n >= 10; n /= 10 )
		digits++;

	float gutter = adv * static_cast < float > ( staple::max ( digits, 3 ) ) + edit_gutter_pad * 2.0f;
	float text_x = view.x + gutter + 10.0f;
	int32_t visible = staple::max ( static_cast < int32_t > ( view.h / row_h ), 1 );
	int32_t columns = staple::clamp ( static_cast < int32_t > ( ( view.right ( ) - text_x - edit_scroll_room ) / adv ), 4, edit_line_shown );
	uint64_t id = make_id ( "assets_editor" );
	widget& surface = state ( id );

	assets_edit_page = staple::max ( visible - 1, 1 );
	scroll_region ( id, view );
	assets_edit_scroll.target -= take_wheel ( id ) * 3.0f;

	if ( assets_edit_reveal ) {

		int32_t line = assets_edit_line_of ( assets_edit_caret );
		int32_t column = assets_edit_column_of ( assets_edit_caret );

		if ( static_cast < float > ( line ) < assets_edit_scroll.target )
			assets_edit_scroll.target = static_cast < float > ( line );
		else if ( static_cast < float > ( line ) > assets_edit_scroll.target + static_cast < float > ( visible - 2 ) )
			assets_edit_scroll.target = static_cast < float > ( line - visible + 2 );

		if ( column < assets_edit_column )
			assets_edit_column = staple::max ( column - 8, 0 );
		else if ( column > assets_edit_column + columns - 2 )
			assets_edit_column = column - columns + 8;

		assets_edit_reveal = false;

	}

	assets_edit_scroll.limit = static_cast < float > ( staple::max ( total - visible + 1, 0 ) );
	assets_edit_scroll.target = math::floor ( staple::clamp ( assets_edit_scroll.target, 0.0f, assets_edit_scroll.limit ) );
	assets_edit_scroll.offset = assets_edit_scroll.target;
	assets_edit_scroll.shown = assets_edit_scroll.target;

	int32_t first = static_cast < int32_t > ( assets_edit_scroll.target );

	interact ( id, view, surface );

	if ( surface.hover > 0.0f )
		cursor ( link::pointer::TEXT );

	if ( press_event && !body.contains ( press_at ) )
		assets_edit_focus = false;

	if ( active_id ( ) == id && mouse_down && total > 0 ) {

		int32_t row = first + static_cast < int32_t > ( math::floor ( ( mouse.y - view.y ) / row_h ) );
		int32_t column = assets_edit_column + static_cast < int32_t > ( math::floor ( ( mouse.x - text_x ) / adv + 0.5f ) );
		int32_t at = assets_edit_at_column ( staple::clamp ( row, 0, total - 1 ), staple::max ( column, 0 ) );

		if ( press_event ) {

			assets_edit_focus = true;
			assets_edit_caret = at;

			if ( !key_shift )
				assets_edit_anchor = at;

		} else
			assets_edit_caret = at;

		assets_edit_typing = false;
		assets_edit_goal = -1;

		if ( !press_event && ( mouse.y < view.y || mouse.y > view.bottom ( ) ) ) {

			assets_edit_reveal = true;
			redraw ( 2 );

		}

	}

	c.fill ( view, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( view.x, view.y, gutter, view.h ), 0.0f, ink ( tone::PANEL ) );
	c.push_clip ( view );

	int32_t low = staple::min ( assets_edit_caret, assets_edit_anchor );
	int32_t high = staple::max ( assets_edit_caret, assets_edit_anchor );
	int32_t caret_line = assets_edit_line_of ( assets_edit_caret );
	float text_room = view.right ( ) - text_x - edit_scroll_room;

	for ( int32_t k = 0; k <= visible && first + k < total; k++ ) {

		int32_t line = first + k;
		int32_t from = assets_edit_lines [ static_cast < size_t > ( line ) ];
		int32_t to = assets_edit_line_end ( line );
		float top = view.y + static_cast < float > ( k ) * row_h;
		float y = top + row_h * 0.5f;

		if ( low != high && high > from && low <= to ) {

			int32_t a = staple::max ( low, from );
			int32_t b = staple::min ( high, to );
			float left = static_cast < float > ( assets_edit_column_of ( a ) - assets_edit_column );
			float span = static_cast < float > ( assets_edit_column_of ( b ) - assets_edit_column ) + ( high > to ? 0.6f : 0.0f );
			float x0 = text_x + staple::max ( left, 0.0f ) * adv;
			float x1 = text_x + staple::min ( span, static_cast < float > ( columns ) ) * adv;

			if ( x1 > x0 )
				c.fill ( math::rect ( x0, top, x1 - x0, row_h ), 0.0f, ink ( tone::SELECT ) );

		}

		c.text ( staple::writer ( ).number ( line + 1 ).text ( ), optics::font::MONO, math::vec2 ( view.x + gutter - edit_gutter_pad, y ), ink ( line == caret_line && assets_edit_focus ? tone::INK : tone::INK_FAINT ), optics::align::RIGHT );

		staple::writer shown;
		int32_t column = 0;

		for ( int32_t i = from; i < to && column < assets_edit_column + columns; i++ ) {

			wchar_t ch = assets_edit_text [ static_cast < size_t > ( i ) ];
			int32_t next = ch == L'\t' ? ( column / edit_tab_width + 1 ) * edit_tab_width : column + 1;

			for ( int32_t k2 = column; k2 < next; k2++ )
				if ( k2 >= assets_edit_column && k2 < assets_edit_column + columns )
					shown.add ( ch == L'\t' || ch < 32 ? L' ' : ch );

			column = next;

		}

		c.text ( shown.text ( ), optics::font::MONO, math::vec2 ( text_x, y ), ink ( tone::INK ), optics::align::LEFT, text_room );

		if ( assets_edit_focus && line == caret_line ) {

			float caret_x = text_x + static_cast < float > ( assets_edit_column_of ( assets_edit_caret ) - assets_edit_column ) * adv;

			if ( caret_x >= text_x - 1.0f && caret_x <= view.right ( ) - edit_scroll_room )
				c.fill ( math::rect ( math::round ( caret_x ), top + 3.0f, 1.0f, row_h - 6.0f ), 0.0f, ink ( tone::INK ) );

		}

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "assets_editor_bar" ), view, assets_edit_scroll, static_cast < float > ( total ) + 1.0f, static_cast < float > ( visible ) );

}