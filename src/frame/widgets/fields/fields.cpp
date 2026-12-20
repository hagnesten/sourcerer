#include "frame/widgets/fields/fields.h"
#include "machine/keys/keys.h"
#include "machine/desktop/desktop.h"
#include "staple/utility/utility.h"

bool frame::word_character ( wchar_t value ) {

	return ( value >= L'a' && value <= L'z' ) || ( value >= L'A' && value <= L'Z' ) || ( value >= L'0' && value <= L'9' ) || value == L'_' || value > 127;

}

void frame::studio::field_erase ( link::field& value, int32_t from, int32_t to ) {

	int32_t low = staple::clamp ( staple::min ( from, to ), 0, value.length );
	int32_t high = staple::clamp ( staple::max ( from, to ), 0, value.length );

	if ( low == high )
		return;

	for ( int32_t i = high; i <= value.length; i++ )
		value.text [ low + i - high ] = value.text [ i ];

	value.length -= high - low;
	value.caret = low;
	value.anchor = low;
	value.revision++;

}

void frame::studio::field_insert ( link::field& value, const wchar_t* text ) {

	field_erase ( value, value.caret, value.anchor );

	int32_t count = 0;

	while ( text && text [ count ] && text [ count ] != L'\r' && text [ count ] != L'\n' )
		count++;

	count = staple::min ( count, field_room - value.length );

	if ( count <= 0 )
		return;

	for ( int32_t i = value.length; i >= value.caret; i-- )
		value.text [ i + count ] = value.text [ i ];

	for ( int32_t i = 0; i < count; i++ )
		value.text [ value.caret + i ] = text [ i ];

	value.length += count;
	value.caret += count;
	value.anchor = value.caret;
	value.revision++;

}

void frame::studio::set_field_text ( link::field& value, const wchar_t* text ) {

	int32_t length = 0;

	for ( ; text && text [ length ] && length < field_room; length++ )
		value.text [ length ] = text [ length ];

	value.text [ length ] = 0;
	value.length = length;
	value.caret = length;
	value.anchor = length;
	value.scroll = 0.0f;
	value.revision++;

}

void frame::studio::focus_field ( uint64_t id, link::field& value, bool select ) {

	focus_id = id;
	focused_field = &value;
	caret_time = clock;
	value.caret = value.length;
	value.anchor = select ? 0 : value.length;
	pending = staple::max ( pending, 2 );

}

float frame::studio::field_width ( const link::field& value, int32_t count, optics::font role ) {

	wchar_t prefix [ field_room + 1 ];

	count = staple::clamp ( count, 0, value.length );

	for ( int32_t k = 0; k < count; k++ )
		prefix [ k ] = value.text [ k ];

	prefix [ count ] = 0;

	return count ? canvas.measure ( prefix, role ) : 0.0f;

}

int32_t frame::studio::field_index ( const link::field& value, float local, optics::font role ) {

	if ( local <= 0.0f )
		return 0;

	float before = 0.0f;

	for ( int32_t i = 1; i <= value.length; i++ ) {

		float here = field_width ( value, i, role );

		if ( here >= local )
			return local - before < here - local ? i - 1 : i;

		before = here;

	}

	return value.length;

}

bool frame::studio::edit_keys ( link::field& value, uint32_t code ) {

	int32_t low = staple::min ( value.caret, value.anchor );
	int32_t high = staple::max ( value.caret, value.anchor );
	auto move_to = [ & ] ( int32_t target ) {

		value.caret = staple::clamp ( target, 0, value.length );

		if ( !shift )
			value.anchor = value.caret;

	};
	auto word_left = [ & ] ( int32_t at ) {

		while ( at > 0 && !word_character ( value.text [ at - 1 ] ) )
			at--;

		while ( at > 0 && word_character ( value.text [ at - 1 ] ) )
			at--;

		return at;

	};
	auto word_right = [ & ] ( int32_t at ) {

		while ( at < value.length && !word_character ( value.text [ at ] ) )
			at++;

		while ( at < value.length && word_character ( value.text [ at ] ) )
			at++;

		return at;

	};

	switch ( code ) {

		case keys::LEFT:
			move_to ( !shift && low != high ? low : ( control ? word_left ( value.caret ) : value.caret - 1 ) );
			return true;

		case keys::RIGHT:
			move_to ( !shift && low != high ? high : ( control ? word_right ( value.caret ) : value.caret + 1 ) );
			return true;

		case keys::HOME:
			move_to ( 0 );
			return true;

		case keys::END:
			move_to ( value.length );
			return true;

		case keys::BACK:

			if ( low != high )
				field_erase ( value, low, high );
			else
				field_erase ( value, control ? word_left ( value.caret ) : value.caret - 1, value.caret );

			return true;

		case keys::DELETE_KEY:

			if ( low != high )
				field_erase ( value, low, high );
			else
				field_erase ( value, value.caret, control ? word_right ( value.caret ) : value.caret + 1 );

			return true;

		case keys::RETURN:
			field_submit = true;
			return true;

		case keys::ESCAPE:
			focus_id = 0;
			focused_field = nullptr;
			return true;

		default:
			break;

	}

	if ( !control )
		return false;

	if ( code == 'A' ) {

		value.anchor = 0;
		value.caret = value.length;

		return true;

	}

	if ( ( code == 'C' || code == 'X' ) && low != high ) {

		machine::clipboard_put ( window, value.text + low, high - low );

		if ( code == 'X' )
			field_erase ( value, low, high );

		return true;

	}

	if ( code == 'V' ) {

		staple::list < wchar_t > clip;

		if ( machine::clipboard_take ( window, clip ) ) {

			clip.push ( 0 );
			field_insert ( value, clip.data ( ) );

		}

		return true;

	}

	return false;

}

bool frame::studio::text_field ( uint64_t id, link::field& value, math::rect area, const wchar_t* placeholder, uint32_t glyph, optics::font role ) {

	link::widget& item = state ( id );
	bool focused_now = focus_id == id;

	interact ( id, area, item );

	if ( item.hover > 0.0f )
		wanted_cursor = link::pointer::TEXT;

	float pad = glyph ? 26.0f : 9.0f;
	float inner = area.w - pad - 9.0f;
	math::vec2 base_at ( area.x + pad, area.center ( ).y );

	if ( active_id == id && press_event ) {

		bool again = focused_now && clock - value.press_time < field_double_click && math::abs ( mouse.x - value.press_x ) < field_drag_start + 1.0f;

		if ( !focused_now )
			focus_field ( id, value, false );

		int32_t best = field_index ( value, mouse.x - base_at.x + value.scroll, role );

		if ( again ) {

			int32_t from = best;
			int32_t to = best;

			while ( from > 0 && ( word_character ( value.text [ from - 1 ] ) || value.text [ from - 1 ] == L'.' ) )
				from--;

			while ( to < value.length && ( word_character ( value.text [ to ] ) || value.text [ to ] == L'.' ) )
				to++;

			if ( from == to ) {

				from = 0;
				to = value.length;

			}

			value.anchor = from;
			value.caret = to;
			value.press_time = -10.0;

		} else {

			value.caret = best;

			if ( !shift )
				value.anchor = best;

			value.press_time = clock;
			value.press_x = mouse.x;

		}

		focused_now = true;
		caret_time = clock;

	} else if ( active_id == id && mouse_down && focused_now && value.press_time > 0.0 && math::abs ( mouse.x - value.press_x ) >= field_drag_start ) {

		value.caret = field_index ( value, mouse.x - base_at.x + value.scroll, role );
		caret_time = clock;

	}

	if ( focused_now )
		focus_drawn = true;

	optics::color border = focused_now ? ink ( link::tone::ACCENT ) : ( item.hover > 0.0f ? ink ( link::tone::LINE_STRONG ) : ink ( link::tone::LINE ) );

	canvas.outline ( area, corner, ink ( link::tone::SUNKEN ), 1.0f, border );

	if ( glyph )
		canvas.icon ( glyph, math::vec2 ( area.x + 13.0f, area.center ( ).y ), 12.0f, ink ( link::tone::INK_FAINT ) );

	canvas.push_clip ( math::rect ( area.x + pad - 2.0f, area.y, inner + 4.0f, area.h ) );

	if ( !value.length ) {

		canvas.text ( placeholder, optics::font::UI, base_at, ink ( link::tone::INK_FAINT ) );
		value.scroll = 0.0f;

	} else {

		float caret_x = focused_now ? field_width ( value, value.caret, role ) : 0.0f;

		if ( caret_x - value.scroll > inner )
			value.scroll = caret_x - inner;
		else if ( caret_x - value.scroll < 0.0f )
			value.scroll = caret_x;

		if ( !focused_now )
			value.scroll = 0.0f;

		if ( focused_now && value.caret != value.anchor ) {

			float a = field_width ( value, staple::min ( value.caret, value.anchor ), role );
			float b = field_width ( value, staple::max ( value.caret, value.anchor ), role );

			float select_h = staple::min ( math::round ( gpu ? gpu->cap_height ( role ) : 9.0f ) + 6.0f, area.h - 2.0f );

			canvas.fill ( math::rect ( base_at.x + a - value.scroll, math::round ( area.center ( ).y - select_h * 0.5f ), b - a, select_h ), 0.0f, ink ( link::tone::SELECT ) );

		}

		canvas.text ( value.text, role, math::vec2 ( base_at.x - value.scroll, base_at.y ), ink ( link::tone::INK ) );

	}

	if ( focused_now ) {

		float caret_x = field_width ( value, value.caret, role );
		double since = clock - caret_time;
		bool lit = since < field_caret_hold || since >= field_caret_rest || static_cast < int64_t > ( ( since - field_caret_hold ) / field_caret_blink ) % 2 == 1;
		float caret_h = staple::min ( math::round ( gpu ? gpu->cap_height ( role ) : 9.0f ) + 2.0f, area.h - 2.0f );

		if ( static_cast < int32_t > ( caret_h ) % 2 == 0 )
			caret_h += 1.0f;

		if ( lit )
			canvas.fill ( math::rect ( math::round ( base_at.x + caret_x - value.scroll - 0.5f ), math::round ( area.center ( ).y - caret_h * 0.5f ), 1.0f, caret_h ), 0.0f, ink ( link::tone::INK ) );

		if ( since < field_caret_rest )
			pending = staple::max ( pending, 1 );

	}

	canvas.pop_clip ( );

	bool submitted = focused_now && field_submit;

	if ( submitted )
		field_submit = false;

	return submitted;

}