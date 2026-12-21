#include "browser/views/hold/hold.h"
#include "browser/tools/hold/hold.h"
#include "browser/views/browser/browser.h"
#include "frame/style/icons/icons.h"
#include "staple/strings/strings.h"

void browser::browser::assets_find_hold ( ) {

	assets_hold_collect ( );
	assets_hold_weapon_matches.clear ( );
	assets_hold_clip_matches.clear ( );

	for ( int32_t k = 0; assets_hold_weapon_field.length && k < assets_hold_weapons.count ( ) && assets_hold_weapon_matches.count ( ) < hold_match_limit; k++ )
		if ( staple::contains_folded ( assets_archive.entries [ static_cast < size_t > ( assets_hold_weapons [ static_cast < size_t > ( k ) ] ) ].path.get ( ), assets_hold_weapon_field.text ) )
			assets_hold_weapon_matches.push ( assets_hold_weapons [ static_cast < size_t > ( k ) ] );

	for ( int32_t k = 0; assets_hold_clip_field.length && k < assets_hold_clips.count ( ) && assets_hold_clip_matches.count ( ) < hold_match_limit; k++ )
		if ( staple::contains_folded ( assets_archive.entries [ static_cast < size_t > ( assets_hold_clips [ static_cast < size_t > ( k ) ] ) ].path.get ( ), assets_hold_clip_field.text ) )
			assets_hold_clip_matches.push ( assets_hold_clips [ static_cast < size_t > ( k ) ] );

}

void browser::browser::assets_find_fx ( ) {

	if ( assets_fx_listed != assets_archive.entries.count ( ) ) {

		assets_fx_listed = assets_archive.entries.count ( );
		assets_fx_effects.clear ( );

		for ( int32_t e = 0; e < assets_archive.entries.count ( ); e++ )
			if ( staple::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( e ) ].path.get ( ), L".vpcf_c" ) )
				assets_fx_effects.push ( e );

	}

	assets_fx_matches.clear ( );

	for ( int32_t k = 0; assets_fx_field.length && k < assets_fx_effects.count ( ) && assets_fx_matches.count ( ) < hold_match_limit; k++ )
		if ( staple::contains_folded ( assets_archive.entries [ static_cast < size_t > ( assets_fx_effects [ static_cast < size_t > ( k ) ] ) ].path.get ( ), assets_fx_field.text ) )
			assets_fx_matches.push ( assets_fx_effects [ static_cast < size_t > ( k ) ] );

}

void browser::browser::draw_hold_fx ( float left, float right, float& y ) {

	link::painter& c = paint ( );
	float row_h = metric::list_row;

	if ( assets_fx_entry >= 0 && assets_fx_entry < assets_archive.entries.count ( ) ) {

		const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( assets_fx_entry ) ].path.get ( );
		const wchar_t* leaf = path;

		for ( const wchar_t* at = path; *at; at++ )
			leaf = *at == L'/' ? at + 1 : leaf;

		c.text ( leaf, optics::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK ), optics::align::LEFT, right - left - assets_tool_button - 6.0f );

		if ( icon_button ( make_id ( "hold_fx_drop" ), math::vec2 ( right - assets_tool_button * 0.5f, y + row_h * 0.5f ), assets_tool_button, icons::REMOVE, 10.0f, L"Take the effect off the weapon" ) )
			assets_fx_set ( -1 );

		y += row_h + 2.0f;

	}

	text_field ( make_id ( "hold_fx_find" ), assets_fx_field, math::rect ( left, y, right - left, metric::field ), L"Find an effect for the weapon", icons::FILTER, optics::font::UI );

	if ( assets_fx_field.revision != assets_fx_revision ) {

		assets_fx_revision = assets_fx_field.revision;
		assets_find_fx ( );

	}

	y += metric::field + 4.0f;

	for ( int32_t m = 0; m < assets_fx_matches.count ( ); m++ ) {

		int32_t entry = assets_fx_matches [ static_cast < size_t > ( m ) ];
		const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( entry ) ].path.get ( );
		const wchar_t* leaf = path;
		math::rect line ( left - 4.0f, y, right - left + 8.0f, hold_row_height );
		uint64_t id = make_id ( "hold_fx_match", m );
		widget& row = state ( id );

		for ( const wchar_t* at = path; *at; at++ )
			leaf = *at == L'/' ? at + 1 : leaf;

		if ( interact ( id, line, row ) )
			assets_fx_set ( entry );

		if ( row.hover > 0.01f )
			c.fill ( line, metric::radius, ink ( tone::HOVER ).fade ( row.hover ) );

		c.text ( leaf, optics::font::SMALL, math::vec2 ( left, line.center ( ).y ), ink ( tone::INK ), optics::align::LEFT, right - left );
		y += hold_row_height;

	}

	y += 4.0f;

}

void browser::browser::draw_hold_panel ( float left, float right, float& y ) {

	if ( !assets_hold_ready ( ) )
		return;

	link::painter& c = paint ( );
	float row_h = metric::list_row;
	float chip_h = metric::field - 4.0f;
	float x = left;

	c.text ( L"Pose and weapon", optics::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
	y += row_h + 2.0f;

	if ( assets_hold_weapon >= 0 && assets_hold_weapon < assets_archive.entries.count ( ) ) {

		const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( assets_hold_weapon ) ].path.get ( );
		const wchar_t* leaf = path;

		for ( const wchar_t* at = path; *at; at++ )
			leaf = *at == L'/' ? at + 1 : leaf;

		c.text ( leaf, optics::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK ), optics::align::LEFT, right - left - assets_tool_button - 6.0f );

		if ( icon_button ( make_id ( "hold_drop" ), math::vec2 ( right - assets_tool_button * 0.5f, y + row_h * 0.5f ), assets_tool_button, icons::REMOVE, 10.0f, L"Put the weapon away" ) )
			assets_hold_set_weapon ( -1 );

		y += row_h + 2.0f;

	}

	text_field ( make_id ( "hold_weapon_find" ), assets_hold_weapon_field, math::rect ( left, y, right - left, metric::field ), L"Find a weapon to hold", icons::FILTER, optics::font::UI );

	if ( assets_hold_weapon_field.revision != assets_hold_weapon_revision ) {

		assets_hold_weapon_revision = assets_hold_weapon_field.revision;
		assets_find_hold ( );

	}

	y += metric::field + 4.0f;

	for ( int32_t m = 0; m < assets_hold_weapon_matches.count ( ); m++ ) {

		int32_t entry = assets_hold_weapon_matches [ static_cast < size_t > ( m ) ];
		const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( entry ) ].path.get ( );
		const wchar_t* leaf = path;
		math::rect line ( left - 4.0f, y, right - left + 8.0f, hold_row_height );
		uint64_t id = make_id ( "hold_weapon_match", m );
		widget& row = state ( id );

		for ( const wchar_t* at = path; *at; at++ )
			leaf = *at == L'/' ? at + 1 : leaf;

		if ( interact ( id, line, row ) )
			assets_hold_set_weapon ( entry );

		if ( row.hover > 0.01f )
			c.fill ( line, metric::radius, ink ( tone::HOVER ).fade ( row.hover ) );

		c.text ( leaf, optics::font::SMALL, math::vec2 ( left, line.center ( ).y ), ink ( tone::INK ), optics::align::LEFT, right - left );
		y += hold_row_height;

	}

	y += 4.0f;

	if ( assets_hold_weapon >= 0 )
		draw_hold_fx ( left, right, y );

	for ( int32_t move = 0; move < hold_move_count; move++ ) {

		float w = chip_width ( hold_move_names [ move ] );

		if ( x + w > right && x > left ) {

			x = left;
			y += chip_h + 4.0f;

		}

		if ( gauge_chip ( make_id ( "hold_move", move ), math::rect ( x, y, w, chip_h ), hold_move_names [ move ], assets_hold_active && assets_hold_move == move, true ) )
			assets_hold_pick_move ( move );

		x += w + 2.0f;

	}

	y += chip_h + 6.0f;

	if ( assets_hold_active ) {

		const wchar_t* label = assets_hold_playing ? L"Pause" : L"Play";
		float w = chip_width ( label );

		if ( gauge_chip ( make_id ( "hold_play" ), math::rect ( left, y, w, chip_h ), label, false, true ) )
			assets_hold_playing = !assets_hold_playing;

		float travel_w = chip_width ( L"Move along" );

		if ( gauge_chip ( make_id ( "hold_travel" ), math::rect ( left + w + 2.0f, y, travel_w, chip_h ), L"Move along", assets_hold_travel, true ) ) {

			assets_hold_travel = !assets_hold_travel;
			assets_hold_frame = -1;

		}

		w += travel_w + 2.0f;

		float relaxed_w = chip_width ( L"Relaxed" );

		if ( gauge_chip ( make_id ( "hold_relaxed" ), math::rect ( left + w, y, relaxed_w, chip_h ), L"Relaxed", assets_hold_relaxed, true ) ) {

			assets_hold_relaxed = !assets_hold_relaxed;
			assets_hold_load_upper ( );

		}

		w += relaxed_w + 2.0f;

		if ( assets_hold_clip_entry >= 0 && assets_hold_clip_entry < assets_archive.entries.count ( ) ) {

			const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( assets_hold_clip_entry ) ].path.get ( );
			const wchar_t* leaf = path;

			for ( const wchar_t* at = path; *at; at++ )
				leaf = *at == L'/' ? at + 1 : leaf;

			c.text ( leaf, optics::font::SMALL, math::vec2 ( left + w + 8.0f, y + chip_h * 0.5f ), ink ( tone::INK_SOFT ), optics::align::LEFT, right - left - w - 8.0f );

		}

		y += chip_h + 6.0f;

	}

	text_field ( make_id ( "hold_clip_find" ), assets_hold_clip_field, math::rect ( left, y, right - left, metric::field ), L"Find any move, idle or menu pose", icons::FILTER, optics::font::UI );

	if ( assets_hold_clip_field.revision != assets_hold_clip_revision ) {

		assets_hold_clip_revision = assets_hold_clip_field.revision;
		assets_find_hold ( );

	}

	y += metric::field + 4.0f;

	for ( int32_t m = 0; m < assets_hold_clip_matches.count ( ); m++ ) {

		int32_t entry = assets_hold_clip_matches [ static_cast < size_t > ( m ) ];
		const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( entry ) ].path.get ( );
		const wchar_t* leaf = path;
		math::rect line ( left - 4.0f, y, right - left + 8.0f, hold_row_height );
		uint64_t id = make_id ( "hold_clip_match", m );
		widget& row = state ( id );

		for ( const wchar_t* at = path; *at; at++ )
			leaf = *at == L'/' ? at + 1 : leaf;

		if ( interact ( id, line, row ) && assets_hold_load_clip ( entry ) )
			assets_hold_move = -1;

		if ( row.hover > 0.01f )
			c.fill ( line, metric::radius, ink ( tone::HOVER ).fade ( row.hover ) );

		c.text ( leaf, optics::font::SMALL, math::vec2 ( left, line.center ( ).y ), ink ( tone::INK ), optics::align::LEFT, right - left );
		y += hold_row_height;

	}

	y += 10.0f;

}