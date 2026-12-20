#include "frame/widgets/controls/controls.h"
#include "staple/utility/utility.h"

bool frame::studio::icon_button ( uint64_t id, math::vec2 center, float size, uint32_t glyph, float glyph_size, const wchar_t* text, zone kind ) {

	link::widget& item = state ( id );
	math::rect area ( center.x - size * 0.5f, center.y - size * 0.5f, size, size );
	bool clicked = interact ( id, area, item, kind );
	float lit = staple::max ( item.hover, item.press );

	if ( lit > 0.0f )
		canvas.fill ( area, corner, ink ( item.press > 0.0f ? link::tone::PRESS : link::tone::HOVER ) );

	canvas.icon ( glyph, center, glyph_size, item.hover > 0.0f ? ink ( link::tone::INK ) : ink ( link::tone::INK_SOFT ) );
	tip ( id, text, area );

	return clicked;

}

bool frame::studio::button ( uint64_t id, math::rect area, const wchar_t* label, uint32_t glyph, bool primary ) {

	link::widget& item = state ( id );
	bool clicked = interact ( id, area, item );
	optics::color face = primary ? ink ( link::tone::ACCENT ) : ink ( link::tone::RAISED );
	optics::color words = primary ? ink ( link::tone::ACCENT_INK ) : ink ( link::tone::INK );

	if ( primary )
		face = optics::mix ( face, light ? optics::rgb ( 0x000000 ) : optics::rgb ( 0xFFFFFF ), 0.1f * item.hover - 0.12f * item.press );

	canvas.outline ( area, corner, face, 1.0f, primary ? face : ink ( link::tone::LINE_STRONG ) );

	if ( !primary && ( item.hover > 0.0f || item.press > 0.0f ) )
		canvas.fill ( area, corner, ink ( item.press > 0.0f ? link::tone::PRESS : link::tone::HOVER ) );

	float label_w = canvas.measure ( label, optics::font::UI_STRONG );
	float glyph_w = glyph ? 20.0f : 0.0f;
	float x = math::round ( area.center ( ).x - ( label_w + glyph_w ) * 0.5f );

	if ( glyph )
		canvas.icon ( glyph, math::vec2 ( x + 7.0f, area.center ( ).y ), 13.0f, words );

	canvas.text ( label, optics::font::UI_STRONG, math::vec2 ( x + glyph_w, area.center ( ).y ), words );

	if ( item.hover > 0.0f )
		wanted_cursor = link::pointer::HAND;

	return clicked;

}

bool frame::studio::chip ( uint64_t id, math::rect area, const wchar_t* label, bool picked, bool enabled ) {

	link::widget& item = state ( id );

	area = math::rect ( math::round ( area.x ), math::round ( area.y ), math::round ( area.w ), math::round ( area.h ) );

	bool clicked = interact ( id, area, item ) && enabled;
	float text_w = canvas.measure ( label, optics::font::SMALL );

	if ( picked )
		canvas.outline ( area, corner, ink ( link::tone::ACCENT_SOFT ), 1.0f, ink ( link::tone::ACCENT ).fade ( 0.55f ) );
	else if ( item.hover > 0.0f && enabled )
		canvas.fill ( area, corner, ink ( link::tone::HOVER ) );

	optics::color words = picked ? ink ( link::tone::INK ) : ( enabled ? ink ( link::tone::INK_SOFT ) : ink ( link::tone::INK_FAINT ) );

	canvas.text ( label, optics::font::SMALL, math::vec2 ( area.x + math::floor ( ( area.w - text_w ) * 0.5f + 0.5f ), area.center ( ).y ), words );

	if ( item.hover > 0.0f && enabled )
		wanted_cursor = link::pointer::HAND;

	return clicked;

}

float frame::studio::chip_width ( const wchar_t* label ) {

	return math::round ( canvas.measure ( label, optics::font::SMALL ) + chip_pad * 2.0f );

}

int32_t frame::studio::list ( const char* name, math::rect area, link::scroller& scroll, int32_t total, int32_t& first, float& shift, bool& doubled ) {

	uint64_t id = make_id ( name );
	link::widget& surface = state ( id );
	float visible = area.h / list_row_height;

	scroll_region ( id, area );
	scroll.target -= take_wheel ( id ) * 3.0f;
	settle_scroll ( scroll, static_cast < float > ( total ) - visible + 1.0f, list_row_height );

	float offset = staple::max ( scroll.shown, 0.0f );

	first = static_cast < int32_t > ( offset );
	shift = ( offset - static_cast < float > ( first ) ) * list_row_height;
	doubled = false;
	interact ( id, area, surface );

	if ( active_id == id && press_event ) {

		int32_t row = first + static_cast < int32_t > ( ( mouse.y - area.y + shift ) / list_row_height );

		if ( row >= 0 && row < total ) {

			doubled = double_event;

			return row;

		}

	}

	return -1;

}

void frame::studio::scrollbar ( uint64_t id, math::rect track, link::scroller& item, float content, float page ) {

	if ( content <= page + 0.5f || track.h < 20.0f )
		return;

	link::widget& bar = state ( id );
	float ratio = staple::clamp ( page / content, 0.04f, 1.0f );
	float thumb_h = staple::max ( track.h * ratio, 24.0f );
	float limit = staple::max ( content - page, 1.0f );
	float travel = track.h - thumb_h;
	float thumb_y = track.y + travel * staple::clamp ( item.offset / limit, 0.0f, 1.0f );
	math::rect grip ( track.right ( ) - 12.0f, track.y, 12.0f, track.h );

	interact ( id, grip, bar );

	bool dragging = active_id == id && mouse_down;

	if ( dragging ) {

		if ( press_event )
			bar.value = mouse.y - thumb_y;

		float place = staple::clamp ( ( mouse.y - bar.value - track.y ) / staple::max ( travel, 1.0f ), 0.0f, 1.0f );

		item.target = place * limit;
		item.offset = item.target;

	} else if ( clicked_id == id && !( mouse.y >= thumb_y && mouse.y < thumb_y + thumb_h ) ) {

		item.target += mouse.y < thumb_y ? -page : page;

	}

	bool lit = bar.hover > 0.0f || dragging;
	float bar_w = lit ? 6.0f : 4.0f;

	canvas.fill ( math::rect ( track.right ( ) - bar_w - 3.0f, thumb_y + 2.0f, bar_w, thumb_h - 4.0f ), bar_w * 0.5f, ink ( link::tone::INK_FAINT ).fade ( lit ? 0.8f : 0.45f ) );

}

bool frame::studio::splitter ( uint64_t id, math::rect area, bool vertical ) {

	link::widget& item = state ( id );

	interact ( id, area, item );

	bool dragging = active_id == id && mouse_down;

	if ( item.hover > 0.0f || dragging )
		wanted_cursor = vertical ? link::pointer::SIZE_WE : link::pointer::SIZE_NS;

	if ( item.hover > 0.0f || dragging ) {

		math::rect line = vertical ? math::rect ( area.center ( ).x - 1.0f, area.y, 2.0f, area.h ) : math::rect ( area.x, area.center ( ).y - 1.0f, area.w, 2.0f );

		canvas.fill ( line, 0.0f, ink ( link::tone::ACCENT ).fade ( dragging ? 0.9f : 0.6f ) );

	}

	return dragging;

}