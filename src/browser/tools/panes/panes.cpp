#include "browser/tools/panes/panes.h"
#include "machine/files/files.h"
#include "staple/files/files.h"
#include "staple/strings/strings.h"

bool browser::browser::assets_layout_file ( staple::writer& out ) const {

	wchar_t folder [ panes_path_room ] = { };

	if ( !owner || owner->argument ( L"--capture" ) || owner->argument ( L"--self-test" ) || owner->argument ( L"--script-file" ) || !machine::settings_folder ( folder, panes_path_room ) )
		return false;

	wchar_t separator = machine::path_separator ( );

	out.add ( folder ).add ( separator ).add ( L"vpk-layout.txt" );

	return true;

}

void browser::browser::assets_layout_setup ( ) {

	if ( assets_dock.count > 0 )
		return;

	layout::pane_spec preview = { "preview", L"Preview", layout::edge::RIGHT, 0, panes_preview_size, panes_preview_minimum, 30.0f, 420.0f, 220.0f };

	assets_dock.name = "vpk_dock";
	assets_dock.center_width = panes_list_minimum;
	assets_dock.center_height = 180.0f;
	assets_preview_pane = layout::add_pane ( assets_dock, preview );

	staple::writer path;
	staple::list < char > text;

	if ( assets_layout_file ( path ) && files::read_limited ( path.text ( ), text, layout::file_room ) && text.count ( ) > 1 ) {

		layout::read ( assets_dock, text.data ( ) );
		assets_dock.loaded = true;
		assets_preview_follows = false;

	}

	assets_dock.changed = false;

}

void browser::browser::assets_layout_save ( ) {

	if ( !assets_dock.changed || mouse_down || assets_dock.dragging >= 0 )
		return;

	assets_dock.changed = false;

	staple::writer path;
	staple::writer body;
	staple::list < char > bytes;

	if ( !assets_layout_file ( path ) )
		return;

	layout::write ( assets_dock, body );

	for ( const wchar_t* at = body.text ( ); *at; at++ )
		bytes.push ( static_cast < char > ( *at ) );

	files::write ( path.text ( ), bytes.data ( ), bytes.count ( ) );

}