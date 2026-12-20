#include "browser/views/showroom/showroom.h"
#include "browser/tools/showroom/showroom.h"
#include "frame/style/icons/icons.h"

void browser::browser::draw_showroom_panel ( float left, float right, float& y ) {

	link::painter& c = paint ( );
	float chip_h = metric::field - 4.0f;
	float row_h = metric::list_row;

	c.text ( L"Showroom", optics::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
	y += row_h + 2.0f;

	float x = left;
	const wchar_t* stage_label = L"Stage";
	float stage_w = chip_width ( stage_label );

	if ( !assets_is_map && gauge_chip ( make_id ( "showroom_stage" ), math::rect ( x, y, stage_w, chip_h ), stage_label, assets_stage_on, true ) ) {

		assets_stage_on = !assets_stage_on;
		redraw ( 2 );

	}

	if ( !assets_is_map )
		x += stage_w + 2.0f;

	const wchar_t* clear_label = L"Transparent";
	float clear_w = chip_width ( clear_label );

	if ( gauge_chip ( make_id ( "showroom_clear" ), math::rect ( x, y, clear_w, chip_h ), clear_label, assets_shot_clear, true ) )
		assets_shot_clear = !assets_shot_clear;

	y += chip_h + 4.0f;
	x = left;

	for ( int32_t s = 0; s < showroom_shot_count; s++ ) {

		float w = chip_width ( showroom_shot_names [ s ] );

		if ( x + w > right && x > left ) {

			x = left;
			y += chip_h + 4.0f;

		}

		if ( gauge_chip ( make_id ( "showroom_size", s ), math::rect ( x, y, w, chip_h ), showroom_shot_names [ s ], assets_shot_size == s, true ) )
			assets_shot_size = s;

		x += w + 2.0f;

	}

	y += chip_h + 6.0f;

	if ( button ( make_id ( "showroom_shot" ), math::rect ( left, y, staple::min ( showroom_button_width, right - left ), metric::field ), L"Save screenshot", icons::CAMERA, false ) ) {

		assets_shot_wanted = true;
		redraw ( 2 );

	}

	y += metric::field + 14.0f;

}