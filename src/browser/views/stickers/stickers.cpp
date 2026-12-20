#include "browser/views/stickers/stickers.h"
#include "browser/tools/stickers/stickers.h"
#include "browser/views/browser/browser.h"
#include "frame/style/icons/icons.h"
#include "staple/strings/strings.h"

void browser::browser::assets_find_stickers ( ) {

	assets_sticker_matches.clear ( );

	if ( !assets_sticker_field.length )
		return;

	for ( int32_t k = 0; k < assets_catalog.stickers.count ( ) && assets_sticker_matches.count ( ) < sticker_match_limit; k++ ) {

		const formats::sticker_kit& kit = assets_catalog.stickers [ static_cast < size_t > ( k ) ];

		if ( staple::contains_folded ( kit.display.get ( ), assets_sticker_field.text ) || staple::contains_folded ( kit.name.get ( ), assets_sticker_field.text ) )
			assets_sticker_matches.push ( k );

	}

}

void browser::browser::draw_stickers_panel ( float left, float right, float& y ) {

	if ( assets_sticker_slots.empty ( ) || assets_is_map )
		return;

	assets_load_catalog ( );

	if ( !assets_catalog.ready || assets_catalog.stickers.empty ( ) )
		return;

	link::painter& c = paint ( );
	float row_h = metric::list_row;
	float chip_h = metric::field - 4.0f;
	float x = left;

	c.text ( L"Stickers", optics::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
	y += row_h + 2.0f;

	int32_t shown = 0;
	int32_t first = -1;

	for ( int32_t s = 0; s < assets_sticker_slots.count ( ); s++ )
		if ( assets_sticker_shown ( s ) && first < 0 )
			first = s;

	if ( first < 0 )
		return;

	if ( !assets_sticker_shown ( assets_sticker_slot ) )
		assets_sticker_slot = first;

	for ( int32_t s = 0; s < assets_sticker_slots.count ( ); s++ ) {

		if ( !assets_sticker_shown ( s ) )
			continue;

		staple::writer label;
		bool used = s < assets_sticker_choice.count ( ) && assets_sticker_choice [ static_cast < size_t > ( s ) ] >= 0;

		label.number ( ++shown );

		if ( used )
			label.add ( L" \x2022" );

		float w = chip_width ( label.text ( ) );

		if ( x + w > right && x > left ) {

			x = left;
			y += chip_h + 4.0f;

		}

		if ( gauge_chip ( make_id ( "sticker_slot", s ), math::rect ( x, y, w, chip_h ), label.text ( ), assets_sticker_slot == s, true ) )
			assets_sticker_slot = s;

		x += w + 2.0f;

	}

	y += chip_h + 6.0f;

	int32_t slot = staple::clamp ( assets_sticker_slot, 0, assets_sticker_slots.count ( ) - 1 );
	int32_t current = slot < assets_sticker_choice.count ( ) ? assets_sticker_choice [ static_cast < size_t > ( slot ) ] : -1;

	if ( current >= 0 && current < assets_catalog.stickers.count ( ) ) {

		float remove_x = right - assets_tool_button * 0.5f;

		c.text ( assets_catalog.stickers [ static_cast < size_t > ( current ) ].display.get ( ), optics::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK ), optics::align::LEFT, right - left - assets_tool_button - 6.0f );

		if ( icon_button ( make_id ( "sticker_remove" ), math::vec2 ( remove_x, y + row_h * 0.5f ), assets_tool_button, icons::REMOVE, 10.0f, L"Remove this sticker" ) ) {

			assets_sticker_choice [ static_cast < size_t > ( slot ) ] = -1;
			assets_apply_stickers ( );

		}

		y += row_h + 2.0f;

	}

	text_field ( make_id ( "sticker_find" ), assets_sticker_field, math::rect ( left, y, right - left, metric::field ), L"Find a sticker", icons::FILTER, optics::font::UI );

	if ( assets_sticker_field.revision != assets_sticker_field_revision ) {

		assets_sticker_field_revision = assets_sticker_field.revision;
		assets_find_stickers ( );

	}

	y += metric::field + 4.0f;

	for ( int32_t m = 0; m < assets_sticker_matches.count ( ); m++ ) {

		int32_t kit = assets_sticker_matches [ static_cast < size_t > ( m ) ];
		math::rect line ( left - 4.0f, y, right - left + 8.0f, sticker_row_height );
		uint64_t id = make_id ( "sticker_match", m );
		widget& row = state ( id );

		if ( interact ( id, line, row ) && slot < assets_sticker_choice.count ( ) ) {

			assets_sticker_choice [ static_cast < size_t > ( slot ) ] = kit;
			assets_apply_stickers ( );

		}

		if ( row.hover > 0.01f )
			c.fill ( line, metric::radius, ink ( tone::HOVER ).fade ( row.hover ) );

		c.text ( assets_catalog.stickers [ static_cast < size_t > ( kit ) ].display.get ( ), optics::font::SMALL, math::vec2 ( left, line.center ( ).y ), ink ( tone::INK ), optics::align::LEFT, right - left );
		y += sticker_row_height;

	}

	y += 10.0f;

}