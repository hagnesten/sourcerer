#include "frame/chrome/chrome.h"
#include "frame/style/icons/icons.h"
#include "browser/core/core.h"
#include "staple/writer/writer.h"
#include "staple/utility/utility.h"

uint32_t frame::note_glyph ( link::note kind ) {

	if ( kind == link::note::GOOD )
		return icons::CHECK;

	if ( kind == link::note::WARN )
		return icons::WARNING;

	if ( kind == link::note::FAIL )
		return icons::FAILURE;

	return icons::INFO;

}

link::tone frame::note_tone ( link::note kind ) {

	if ( kind == link::note::GOOD )
		return link::tone::SUCCESS;

	if ( kind == link::note::WARN )
		return link::tone::WARNING;

	if ( kind == link::note::FAIL )
		return link::tone::DANGER;

	return link::tone::INK_SOFT;

}

void frame::studio::draw_mark ( math::vec2 center, float size ) {

	float r = size * 0.5f;
	float girdle = center.y - r * 0.30f;
	optics::color gem = ink ( link::tone::INK );
	optics::color cut = ink ( link::tone::PANEL );
	math::vec2 top ( center.x, center.y - r );
	math::vec2 right ( center.x + r * 0.86f, girdle );
	math::vec2 bottom ( center.x, center.y + r );
	math::vec2 left ( center.x - r * 0.86f, girdle );
	math::vec2 inner_left ( center.x - r * 0.30f, girdle );
	math::vec2 inner_right ( center.x + r * 0.30f, girdle );

	canvas.polygon ( top, right, bottom, left, 0.5f, gem );
	draw_cut ( left, right, cut );
	draw_cut ( inner_left, bottom, cut );
	draw_cut ( inner_right, bottom, cut );

}

void frame::studio::draw_cut ( math::vec2 from, math::vec2 to, optics::color tint ) {

	math::vec2 along ( to.x - from.x, to.y - from.y );
	float length = math::sqrt ( along.x * along.x + along.y * along.y );

	if ( length < 0.01f )
		return;

	float half = 0.55f;
	math::vec2 side ( -along.y / length * half, along.x / length * half );

	canvas.polygon ( math::vec2 ( from.x + side.x, from.y + side.y ), math::vec2 ( to.x + side.x, to.y + side.y ), math::vec2 ( to.x - side.x, to.y - side.y ), math::vec2 ( from.x - side.x, from.y - side.y ), 0.0f, tint );

}

void frame::studio::draw_header ( ) {

	math::rect area = header_area;

	canvas.fill ( area, 0.0f, ink ( link::tone::PANEL ) );
	canvas.fill ( math::rect ( area.x, area.bottom ( ) - 1.0f, area.w, 1.0f ), 0.0f, ink ( link::tone::LINE ) );
	draw_mark ( math::vec2 ( 22.0f, area.center ( ).y ), 20.0f );

	float x = 42.0f;
	const wchar_t* title = archive_name.empty ( ) ? L"No archive open" : archive_name.get ( );

	canvas.text ( title, optics::font::UI_STRONG, math::vec2 ( x, area.center ( ).y ), archive_name.empty ( ) ? ink ( link::tone::INK_FAINT ) : ink ( link::tone::INK ), optics::align::LEFT, staple::max ( area.w * 0.45f, 120.0f ) );

	float right = area.right ( ) - window_button_width * 3.0f;
	math::vec2 at ( right - 24.0f, area.center ( ).y );

	if ( icon_button ( make_id ( "header_theme" ), at, 30.0f, light ? icons::MOON : icons::SUN, 14.0f, light ? L"Dark theme (Ctrl+Shift+T)" : L"Light theme (Ctrl+Shift+T)" ) )
		set_theme ( !light );

	at.x -= 34.0f;

	if ( icon_button ( make_id ( "header_log" ), at, 30.0f, icons::CONSOLE, 14.0f, L"Log (Ctrl+L)" ) ) {

		log_open = !log_open;
		pending = staple::max ( pending, 2 );

	}

	at.x -= 34.0f;

	if ( icon_button ( make_id ( "header_open" ), at, 30.0f, icons::FOLDER_OPEN, 14.0f, L"Open an archive (Ctrl+O)" ) && viewer )
		viewer->run ( browser::command_open );

	const uint32_t glyphs [ 3 ] = { icons::MINIMIZE, maximized ? icons::RESTORE : icons::MAXIMIZE, icons::CLOSE };
	const zone kinds [ 3 ] = { zone::MINIMIZE, zone::MAXIMIZE, zone::CLOSE };
	const char* names [ 3 ] = { "header_minimize", "header_maximize", "header_close" };

	for ( int32_t i = 0; i < 3; i++ ) {

		math::rect cell ( right + window_button_width * static_cast < float > ( i ), area.y, window_button_width, area.h - 1.0f );
		uint64_t id = make_id ( names [ i ] );
		link::widget& item = state ( id );
		bool clicked = interact ( id, cell, item, kinds [ i ] );
		bool closing = i == 2;

		if ( item.hover > 0.0f )
			canvas.fill ( cell, 0.0f, closing ? ink ( link::tone::DANGER ) : ink ( link::tone::HOVER ) );

		canvas.icon ( glyphs [ i ], cell.center ( ), 10.0f, closing && item.hover > 0.0f ? optics::rgb ( 0xFFFFFF ) : ink ( link::tone::INK_SOFT ) );

		if ( clicked )
			wanted = i == 0 ? wish::MINIMIZE : ( i == 1 ? wish::MAXIMIZE : wish::CLOSE );

	}

}

void frame::studio::draw_footer ( ) {

	math::rect area = footer_area;

	canvas.fill ( area, 0.0f, ink ( link::tone::PANEL ) );
	canvas.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( link::tone::LINE ) );

	float y = area.center ( ).y + 0.5f;
	float fade = notice.empty ( ) ? 0.0f : notice.alpha ( clock );

	if ( fade > 0.01f ) {

		canvas.push_alpha ( fade );
		canvas.icon ( note_glyph ( notice_kind ), math::vec2 ( 16.0f, y ), 12.0f, ink ( note_tone ( notice_kind ) ) );
		canvas.text ( notice.get ( ), optics::font::SMALL, math::vec2 ( 30.0f, y ), ink ( link::tone::INK_SOFT ), optics::align::LEFT, area.w - 200.0f );
		canvas.pop ( );

	} else {

		canvas.text ( archive_name.empty ( ) ? L"Open a VPK, Unreal pak or Unity bundle with Ctrl+O, or drop one on the window" : archive_name.get ( ), optics::font::SMALL, math::vec2 ( 12.0f, y ), ink ( link::tone::INK_FAINT ), optics::align::LEFT, area.w - 200.0f );

	}

	staple::writer line;

	line.number ( logs.count ( ) ).add ( logs.count ( ) == 1 ? L" message" : L" messages" );

	uint64_t id = make_id ( "footer_log" );
	link::widget& item = state ( id );
	float text_w = canvas.measure ( line.text ( ), optics::font::SMALL );
	math::rect cell ( area.right ( ) - text_w - 22.0f, area.y + 3.0f, text_w + 14.0f, area.h - 6.0f );

	if ( interact ( id, cell, item ) ) {

		log_open = !log_open;
		pending = staple::max ( pending, 2 );

	}

	if ( item.hover > 0.0f ) {

		canvas.fill ( cell, corner, ink ( link::tone::HOVER ) );
		wanted_cursor = link::pointer::HAND;

	}

	canvas.text ( line.text ( ), optics::font::SMALL, math::vec2 ( cell.x + 7.0f, y ), log_open ? ink ( link::tone::INK ) : ink ( link::tone::INK_FAINT ) );

}

void frame::studio::draw_log ( math::rect area ) {

	canvas.fill ( area, 0.0f, ink ( link::tone::PANEL ) );
	canvas.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( link::tone::LINE_STRONG ) );

	math::rect bar ( area.x, area.y + 1.0f, area.w, 28.0f );

	canvas.text ( L"LOG", optics::font::TINY, math::vec2 ( bar.x + 12.0f, bar.center ( ).y ), ink ( link::tone::INK_SOFT ) );

	if ( icon_button ( make_id ( "log_close" ), math::vec2 ( bar.right ( ) - 18.0f, bar.center ( ).y ), 24.0f, icons::CLOSE, 9.0f, L"Close the log (Esc)" ) ) {

		log_open = false;
		pending = staple::max ( pending, 2 );

	}

	if ( icon_button ( make_id ( "log_clear" ), math::vec2 ( bar.right ( ) - 46.0f, bar.center ( ).y ), 24.0f, icons::REMOVE, 11.0f, L"Clear the log" ) )
		logs.clear ( );

	math::rect rows ( area.x, bar.bottom ( ), area.w, area.bottom ( ) - bar.bottom ( ) );
	uint64_t id = make_id ( "log_rows" );
	float visible = rows.h / log_row_height;

	scroll_region ( id, rows );
	log_scroll.target -= take_wheel ( id ) * 3.0f;
	settle_scroll ( log_scroll, static_cast < float > ( logs.count ( ) ) - visible + 0.5f, log_row_height );

	float offset = staple::max ( log_scroll.shown, 0.0f );
	int32_t first = static_cast < int32_t > ( offset );
	float shift = ( offset - static_cast < float > ( first ) ) * log_row_height;

	canvas.push_clip ( rows );

	if ( logs.empty ( ) )
		canvas.text ( L"Nothing logged yet.", optics::font::SMALL, math::vec2 ( rows.x + 12.0f, rows.y + 12.0f ), ink ( link::tone::INK_FAINT ) );

	for ( int32_t i = first; i < logs.count ( ); i++ ) {

		float y = rows.y + static_cast < float > ( i - first ) * log_row_height - shift;

		if ( y > rows.bottom ( ) )
			break;

		const log_entry& entry = logs [ static_cast < size_t > ( i ) ];
		float middle = y + log_row_height * 0.5f;
		staple::writer stamp;
		int64_t seconds = static_cast < int64_t > ( entry.at );

		stamp.number ( seconds / 60 ).add ( L":" );

		if ( seconds % 60 < 10 )
			stamp.add ( L"0" );

		stamp.number ( seconds % 60 );
		canvas.text ( stamp.text ( ), optics::font::MONO_SMALL, math::vec2 ( rows.x + 12.0f, middle ), ink ( link::tone::INK_FAINT ) );
		canvas.icon ( note_glyph ( entry.kind ), math::vec2 ( rows.x + 62.0f, middle ), 11.0f, ink ( note_tone ( entry.kind ) ) );
		canvas.text ( entry.words.get ( ), optics::font::SMALL, math::vec2 ( rows.x + 76.0f, middle ), ink ( link::tone::INK ), optics::align::LEFT, rows.w - 92.0f );

	}

	canvas.pop_clip ( );
	scrollbar ( make_id ( "log_bar" ), rows, log_scroll, static_cast < float > ( logs.count ( ) ), visible );

}

void frame::studio::draw_tip ( ) {

	if ( !tip_id || tip_text.empty ( ) || clock - tip_since < 0.6 || mouse_down )
		return;

	float text_w = canvas.measure ( tip_text.get ( ), optics::font::SMALL );
	float bw = text_w + 16.0f;
	float bh = 24.0f;
	float x = staple::clamp ( tip_anchor.center ( ).x - bw * 0.5f, 4.0f, w - bw - 4.0f );
	float y = tip_anchor.bottom ( ) + 6.0f;

	if ( y + bh > h - 4.0f )
		y = tip_anchor.y - bh - 6.0f;

	x = math::round ( x );
	y = math::round ( y );
	canvas.shadow ( math::rect ( x, y, bw, bh ), corner, 6.0f, ink ( link::tone::SHADOW ).fade ( 0.6f ), math::vec2 ( 0.0f, 2.0f ) );
	canvas.outline ( math::rect ( x, y, bw, bh ), corner, ink ( link::tone::RAISED ), 1.0f, ink ( link::tone::LINE_STRONG ) );
	canvas.text ( tip_text.get ( ), optics::font::SMALL, math::vec2 ( x + 8.0f, y + bh * 0.5f ), ink ( link::tone::INK ) );

}