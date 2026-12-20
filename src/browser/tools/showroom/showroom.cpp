#include "browser/tools/showroom/showroom.h"
#include "browser/tools/map/map.h"
#include "optics/png/png.h"
#include "machine/files/files.h"
#include "staple/files/files.h"
#include "staple/strings/strings.h"

const wchar_t* const browser::showroom_shot_names [ showroom_shot_count ] = { L"1080p", L"1440p", L"4K", L"Square" };

void browser::showroom_unpremultiply ( staple::list < uint8_t >& bgra ) {

	for ( int32_t i = 0; i + 3 < bgra.count ( ); i += 4 ) {

		uint32_t alpha = bgra [ static_cast < size_t > ( i + 3 ) ];

		if ( !alpha || alpha == 255 )
			continue;

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t value = static_cast < uint32_t > ( bgra [ static_cast < size_t > ( i + k ) ] ) * 255u / alpha;

			bgra [ static_cast < size_t > ( i + k ) ] = static_cast < uint8_t > ( value > 255u ? 255u : value );

		}

	}

}

void browser::browser::assets_save_shot ( bool staged, const float* floor_center, float floor_half, optics::color background ) {

	if ( !assets_folder.length ) {

		assets_note.set ( L"Type the folder to save the screenshot into first." );

		return;

	}

	int32_t size = staple::clamp ( assets_shot_size, 0, showroom_shot_count - 1 );
	int32_t width = showroom_shot_sizes [ size ] [ 0 ];
	int32_t height = showroom_shot_sizes [ size ] [ 1 ];
	float extent = 0.0f;

	for ( int32_t i = 0; i < 3; i++ )
		extent = staple::max ( extent, assets_model.high [ i ] - assets_model.low [ i ] );

	float near_plane = assets_is_map ? staple::max ( extent * 0.0002f, 1.0f ) : staple::max ( assets_camera.distance * 0.01f, 0.05f );
	float far_plane = assets_is_map ? assets_camera.distance + extent * map_far_reach : assets_camera.distance * 20.0f + 100.0f;
	float matrix [ 16 ] = { };
	float eye [ 3 ] = { };
	float aspect = static_cast < float > ( width ) / static_cast < float > ( height );
	optics::orbit_camera camera = assets_camera;

	if ( !assets_is_map && staged ) {

		stage::frame_model ( assets_model, aspect, camera );
		camera.yaw = assets_camera.yaw;
		camera.pitch = assets_camera.pitch;
		camera.field = assets_camera.field;

	} else if ( !assets_is_map && aspect > 0.0f )
		camera.distance *= staple::max ( assets_view_aspect / aspect, 1.0f );

	optics::orbit_matrix ( camera, aspect, near_plane, far_plane, matrix, eye );
	gpu->scene_stage ( staged, floor_center, floor_half, background, assets_shot_clear );

	staple::list < uint8_t > pixels;
	int32_t read_width = 0;
	int32_t read_height = 0;

	pixels.resize_raw ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 4 );

	if ( !gpu->scene_render ( matrix, scene_light, eye, width, height, assets_shot_clear ? optics::color ( 0.0f, 0.0f, 0.0f, 0.0f ) : background ) || !gpu->scene_read ( pixels.data ( ), pixels.count ( ), read_width, read_height ) || read_width != width || read_height != height ) {

		assets_note.set ( L"The screenshot could not be rendered." );

		return;

	}

	if ( assets_shot_clear )
		showroom_unpremultiply ( pixels );
	else
		for ( int32_t i = 3; i < pixels.count ( ); i += 4 )
			pixels [ static_cast < size_t > ( i ) ] = 255;

	staple::list < uint8_t > png;
	staple::writer stem;
	const wchar_t* path = assets_pick >= 0 && assets_pick < assets_archive.entries.count ( ) ? assets_archive.entries [ static_cast < size_t > ( assets_pick ) ].path.get ( ) : L"model";
	const wchar_t* leaf = path;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
		stem.add ( *at );

	optics::encode_png ( pixels.data ( ), width, height, png );

	staple::writer target;

	for ( int32_t n = 1; n < 1000; n++ ) {

		target.clear ( );
		target.add ( assets_folder.text ).add ( L"\\" ).add ( stem.text ( ) ).add ( L"_" ).number ( width ).add ( L"x" ).number ( height );

		if ( n > 1 )
			target.add ( L"_" ).number ( n );

		target.add ( L".png" );

		if ( !machine::exists ( target.text ( ) ) )
			break;

	}

	bool written = !png.empty ( ) && files::write ( target.text ( ), reinterpret_cast < const char* > ( png.data ( ) ), png.count ( ) );

	assets_note.set ( written ? staple::writer ( ).add ( L"Saved " ).add ( target.text ( ) ).text ( ) : L"The screenshot could not be written. Check that the folder exists." );

}