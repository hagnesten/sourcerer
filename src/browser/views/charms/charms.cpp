#include "browser/views/charms/charms.h"
#include "browser/tools/charms/charms.h"
#include "browser/views/browser/browser.h"
#include "frame/style/icons/icons.h"
#include "staple/strings/strings.h"

void browser::browser::assets_find_charms ( ) {

	assets_charm_matches.clear ( );

	for ( int32_t k = 0; k < assets_catalog.charms.count ( ) && assets_charm_matches.count ( ) < charm_match_limit; k++ ) {

		const formats::charm_kit& kit = assets_catalog.charms [ static_cast < size_t > ( k ) ];

		if ( !assets_charm_field.length || staple::contains_folded ( kit.display.get ( ), assets_charm_field.text ) || staple::contains_folded ( kit.name.get ( ), assets_charm_field.text ) )
			assets_charm_matches.push ( k );

	}

}

void browser::browser::draw_charms_panel ( float left, float right, float& y ) {

	if ( assets_is_map )
		return;

	bool attachable = false;

	for ( const formats::model_attachment& item : assets_model.attachments )
		attachable = attachable || staple::same_text ( item.name.get ( ), L"keychain" );

	if ( !attachable )
		return;

	assets_load_catalog ( );

	if ( !assets_catalog.ready || assets_catalog.charms.empty ( ) )
		return;

	link::painter& c = paint ( );
	float row_h = metric::list_row;

	c.text ( L"Charm", optics::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
	y += row_h + 2.0f;

	if ( assets_charm_choice >= 0 && assets_charm_choice < assets_catalog.charms.count ( ) ) {

		float remove_x = right - assets_tool_button * 0.5f;

		c.text ( assets_catalog.charms [ static_cast < size_t > ( assets_charm_choice ) ].display.get ( ), optics::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK ), optics::align::LEFT, right - left - assets_tool_button - 6.0f );

		if ( icon_button ( make_id ( "charm_remove" ), math::vec2 ( remove_x, y + row_h * 0.5f ), assets_tool_button, icons::REMOVE, 10.0f, L"Remove the charm" ) ) {

			assets_charm_choice = -1;
			assets_attach_charm ( );

		}

		y += row_h + 2.0f;

		float chip_h = metric::field - 4.0f;
		float x = left;
		const wchar_t* place_label = assets_charm_placing ? L"Click the gun" : L"Place";
		float place_w = chip_width ( place_label );

		if ( gauge_chip ( make_id ( "charm_place" ), math::rect ( x, y, place_w, chip_h ), place_label, assets_charm_placing, true ) )
			assets_charm_placing = !assets_charm_placing;

		x += place_w + 2.0f;

		if ( assets_charm_custom ) {

			float reset_w = chip_width ( L"Default spot" );

			if ( gauge_chip ( make_id ( "charm_reset" ), math::rect ( x, y, reset_w, chip_h ), L"Default spot", false, true ) ) {

				assets_charm_custom = false;
				assets_charm_placing = false;
				assets_attach_charm ( );

			}

		}

		y += chip_h + 6.0f;

	}

	text_field ( make_id ( "charm_find" ), assets_charm_field, math::rect ( left, y, right - left, metric::field ), L"Find a charm", icons::FILTER, optics::font::UI );

	if ( assets_charm_field.revision != assets_charm_field_revision ) {

		assets_charm_field_revision = assets_charm_field.revision;
		assets_find_charms ( );

	}

	y += metric::field + 4.0f;

	for ( int32_t m = 0; assets_charm_field.length && m < assets_charm_matches.count ( ); m++ ) {

		int32_t kit = assets_charm_matches [ static_cast < size_t > ( m ) ];
		math::rect line ( left - 4.0f, y, right - left + 8.0f, charm_row_height );
		uint64_t id = make_id ( "charm_match", m );
		widget& row = state ( id );

		if ( interact ( id, line, row ) ) {

			assets_charm_choice = kit;
			assets_attach_charm ( );

		}

		if ( row.hover > 0.01f )
			c.fill ( line, metric::radius, ink ( tone::HOVER ).fade ( row.hover ) );

		c.text ( assets_catalog.charms [ static_cast < size_t > ( kit ) ].display.get ( ), optics::font::SMALL, math::vec2 ( left, line.center ( ).y ), ink ( tone::INK ), optics::align::LEFT, right - left );
		y += charm_row_height;

	}

	y += 10.0f;

}