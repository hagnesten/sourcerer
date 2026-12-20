#include "browser/views/map/map.h"
#include "frame/style/icons/icons.h"
#include "staple/strings/strings.h"

void browser::map_object_title ( const formats::map_object& object, staple::writer& out ) {

	const wchar_t* model = object.model.get ( );
	const wchar_t* leaf = model;

	for ( const wchar_t* at = model; *at; at++ )
		leaf = *at == L'/' || *at == L'\\' ? at + 1 : leaf;

	if ( object.kind == formats::map_object_kind::ENTITY && !object.label.empty ( ) )
		out.add ( object.label.get ( ) ).add ( L"  \x00B7  " );

	out.add ( leaf );

}

void browser::browser::draw_map_bar ( math::rect bar, float x, float right ) {

	link::painter& c = paint ( );
	float cy = bar.center ( ).y;
	float room = right - x;

	if ( room < 60.0f )
		return;

	if ( assets_map_picked >= 0 && assets_map_picked < assets_map.objects.count ( ) && room > map_open_button_width + 120.0f ) {

		const formats::map_object& object = assets_map.objects [ static_cast < size_t > ( assets_map_picked ) ];
		staple::writer title;
		math::rect open ( right - map_open_button_width, bar.y + 4.0f, map_open_button_width, metric::field );

		map_object_title ( object, title );

		if ( button ( make_id ( "map_open_picked" ), open, L"Open model", icons::OPEN_FILE, false ) )
			assets_map_open_picked ( );

		c.text ( title.text ( ), optics::font::UI, math::vec2 ( x, cy ), ink ( tone::FUNCTION ), optics::align::LEFT, open.x - x - 12.0f );

		return;

	}

	staple::writer summary;

	summary.number ( assets_map_loaded ).add ( L" objects, " ).grouped ( static_cast < uint64_t > ( assets_faces ) ).add ( L" triangles, " ).number ( assets_model_textures.count ( ) ).add ( L" materials" );

	if ( assets_map_missing )
		summary.add ( L", " ).number ( assets_map_missing ).add ( L" missing" );

	float name_w = c.text ( assets_map.name.get ( ), optics::font::UI, math::vec2 ( x, cy ), ink ( tone::INK ), optics::align::LEFT, room * 0.4f );

	c.text ( summary.text ( ), optics::font::SMALL, math::vec2 ( x + name_w + 12.0f, cy ), ink ( tone::INK_FAINT ), optics::align::LEFT, right - x - name_w - 12.0f );

}