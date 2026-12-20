#include "frame/widgets/hits/hits.h"
#include "staple/utility/utility.h"

link::widget& frame::studio::state ( uint64_t id ) {

	uint32_t slot = static_cast < uint32_t > ( id % static_cast < uint64_t > ( widget_room ) );

	for ( int32_t probe = 0; probe < widget_room; probe++ ) {

		link::widget& item = widgets [ slot ];

		if ( item.id == id ) {

			item.seen = frame_index;

			return item;

		}

		if ( item.id == 0 || item.seen + 600 < frame_index ) {

			item = link::widget ( );
			item.id = id;
			item.seen = frame_index;

			return item;

		}

		slot = ( slot + 1 ) % static_cast < uint32_t > ( widget_room );

	}

	return widgets [ id % static_cast < uint64_t > ( widget_room ) ];

}

bool frame::studio::interact ( uint64_t id, math::rect area, link::widget& item, zone kind ) {

	hit_area entry;

	entry.id = id;
	entry.area = area;
	entry.kind = kind;
	next_hits.push ( entry );
	item.hover = hot == id ? 1.0f : 0.0f;
	item.press = active_id == id && mouse_down && hot == id ? 1.0f : 0.0f;

	return clicked_id == id;

}

bool frame::studio::over ( math::rect area ) const {

	return mouse_inside && area.contains ( mouse );

}

void frame::studio::scroll_region ( uint64_t id, math::rect area ) {

	hit_area entry;

	entry.id = id;
	entry.area = area;
	next_scrolls.push ( entry );

}

float frame::studio::take_wheel ( uint64_t id ) {

	if ( scroll_hot != id || wheel_steps == 0.0f )
		return 0.0f;

	float value = wheel_steps;

	wheel_steps = 0.0f;

	return value;

}

void frame::studio::tip ( uint64_t id, const wchar_t* text, math::rect anchor ) {

	if ( hot != id || !text || !text [ 0 ] || mouse_down )
		return;

	tip_candidate = id;
	tip_candidate_text = text;
	tip_candidate_anchor = anchor;

	if ( tip_id == id ) {

		tip_text.set ( text );
		tip_anchor = anchor;

	}

}

void frame::studio::settle_scroll ( link::scroller& item, float limit, float unit ) {

	float pixels = staple::max ( unit * dpi, 0.001f );

	item.limit = staple::max ( limit, 0.0f );
	item.target = staple::clamp ( item.target, 0.0f, item.limit );
	item.offset = item.target;
	item.shown = math::round ( item.offset * pixels ) / pixels;

}