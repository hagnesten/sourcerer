#include "browser/views/pack/pack.h"
#include "browser/views/browser/browser.h"
#include "browser/tools/pack/pack.h"
#include "frame/style/icons/icons.h"
#include "staple/utility/utility.h"

void browser::browser::draw_pack_bar ( math::rect bar ) {

	link::painter& c = paint ( );
	float chip_h = metric::field - 4.0f;
	float cy = bar.center ( ).y;
	float x = bar.x + 10.0f;
	float y = bar.y + 4.0f;
	float field_w = staple::min ( pack_field_most, staple::max ( bar.w - 330.0f, pack_field_least ) );

	assets_kiln_setup ( );
	text_field ( make_id ( "assets_pack_path" ), assets_pack_path, math::rect ( x, y, field_w, metric::field ), L"Pack this folder into a VPK", 0, optics::font::MONO );
	x += field_w + 4.0f + assets_tool_button * 0.5f;

	if ( icon_button ( make_id ( "assets_pack_browse" ), math::vec2 ( x, cy ), assets_tool_button, icons::FOLDER_OPEN, 13.0f, L"Browse for a folder to pack" ) ) {

		assets_pick_target = pick_pack;
		ask ( link::request::PICK_FOLDER );

	}

	x += assets_tool_button * 0.5f + 6.0f;

	const wchar_t* versions [ 2 ] = { L"v1", L"v2" };
	const wchar_t* version_tips [ 2 ] = { L"Source 1 layout (VPK version 1)", L"Source 2 layout with MD5 sections (VPK version 2)" };

	for ( int32_t v = 0; v < 2; v++ ) {

		float w = chip_width ( versions [ v ] );
		math::rect area ( x, y + 2.0f, w, chip_h );

		if ( gauge_chip ( make_id ( "assets_pack_version", v ), area, versions [ v ], assets_pack_version == v + 1, true ) )
			assets_pack_version = v + 1;

		tip ( make_id ( "assets_pack_version", v ), version_tips [ v ], area );

		x += w + 2.0f;

	}

	const wchar_t* pack_label = L"Pack VPK";
	float pack_w = chip_width ( pack_label );

	x += 2.0f;

	if ( gauge_chip ( make_id ( "assets_pack" ), math::rect ( x, y + 2.0f, pack_w, chip_h ), pack_label, false, assets_pack_path.length > 0 ) )
		assets_pack_folder ( );

	x += pack_w + 10.0f;

	float kiln_w = staple::min ( kiln_field_most, bar.right ( ) - x - 26.0f - assets_tool_button );

	if ( kiln_w < kiln_field_least )
		return;

	c.fill ( math::rect ( x, y + 6.0f, 1.0f, metric::field - 12.0f ), 0.0f, ink ( tone::LINE ) );
	x += 10.0f;
	text_field ( make_id ( "assets_kiln_path" ), assets_kiln_path, math::rect ( x, y, kiln_w, metric::field ), L"Kiln.exe when not in the default place", 0, optics::font::MONO );
	assets_kiln_save ( );
	x += kiln_w + 4.0f + assets_tool_button * 0.5f;

	if ( icon_button ( make_id ( "assets_kiln_browse" ), math::vec2 ( x, cy ), assets_tool_button, icons::FOLDER_OPEN, 13.0f, L"Browse for Kiln.exe" ) ) {

		assets_pick_target = pick_kiln;
		ask ( link::request::PICK_FILE, L"Programs\x0001*.exe\x0001" L"All files\x0001*.*" );

	}

}