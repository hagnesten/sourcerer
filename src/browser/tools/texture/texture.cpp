#include "browser/tools/texture/texture.h"
#include "browser/views/texture/texture.h"
#include "formats/exr/exr.h"
#include "optics/png/png.h"
#include "staple/files/files.h"

void browser::browser::assets_load_texture_view ( ) {

	assets_is_texture = false;
	assets_tex_vtf = formats::read_vtf_layout ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_vtf );
	assets_tex_vtex = assets_tex_vtf || formats::read_vtex_layout ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_vtex );
	assets_tex_surface = 0;
	assets_tex_mip = 0;
	assets_tex_channels = formats::channel_red | formats::channel_green | formats::channel_blue;
	assets_tex_zoom = 0.0f;
	assets_tex_center = math::vec2 ( 0.5f, 0.5f );

	if ( assets_tex_vtf && ( formats::vtf_block_format ( assets_vtf.format ) ? assets_vtf.format != formats::vtf_dxt1 : formats::vtf_pixel_bytes ( assets_vtf.format ) == 4 || assets_vtf.format == formats::vtf_ia88 || assets_vtf.format == formats::vtf_a8 || assets_vtf.format == formats::vtf_bgra4444 || assets_vtf.format == formats::vtf_bgra5551 ) )
		assets_tex_channels |= formats::channel_alpha;

	if ( !assets_tex_vtex ) {

		assets_tex_problem.set ( L"Not a compiled Source 2 texture or a Source VTF." );
		assets_is_texture = true;
		assets_tex_image = formats::texture_image ( );
		assets_tex_revision++;

		return;

	}

	while ( assets_tex_mip + 1 < assets_tex_mips ( ) && assets_tex_level_width ( assets_tex_mip ) > assets_texture_start )
		assets_tex_mip++;

	assets_is_texture = true;
	assets_decode_texture ( );

}

void browser::browser::assets_picture_texture ( const decoders::picture& picture ) {

	assets_is_texture = true;
	assets_tex_vtex = false;
	assets_tex_vtf = false;
	assets_tex_mip = 0;
	assets_tex_surface = 0;
	assets_tex_zoom = 0.0f;
	assets_tex_center = math::vec2 ( 0.5f, 0.5f );
	assets_tex_problem.set ( L"" );
	assets_tex_image = formats::texture_image ( );
	assets_tex_image.width = picture.width;
	assets_tex_image.height = picture.height;
	assets_tex_image.rgba.resize_raw ( static_cast < size_t > ( picture.width ) * picture.height * 4 );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {

		assets_tex_image.rgba [ static_cast < size_t > ( i * 4 ) ] = picture.bgra [ static_cast < size_t > ( i * 4 + 2 ) ];
		assets_tex_image.rgba [ static_cast < size_t > ( i * 4 + 1 ) ] = picture.bgra [ static_cast < size_t > ( i * 4 + 1 ) ];
		assets_tex_image.rgba [ static_cast < size_t > ( i * 4 + 2 ) ] = picture.bgra [ static_cast < size_t > ( i * 4 ) ];
		assets_tex_image.rgba [ static_cast < size_t > ( i * 4 + 3 ) ] = picture.bgra [ static_cast < size_t > ( i * 4 + 3 ) ];

	}

	assets_texture_display ( );

}

void browser::browser::assets_decode_texture ( ) {

	assets_tex_problem.set ( L"" );

	bool decoded = assets_tex_vtf ? formats::decode_vtf_image ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_vtf, assets_tex_mip, assets_tex_surface, assets_tex_image, assets_tex_problem ) : formats::decode_vtex_image ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_vtex, assets_tex_mip, assets_tex_surface, assets_tex_image, assets_tex_problem );

	if ( !decoded )
		assets_tex_image = formats::texture_image ( );

	assets_texture_display ( );

}

int32_t browser::browser::assets_tex_mips ( ) const {

	if ( !assets_tex_vtex )
		return 1;

	return assets_tex_vtf ? assets_vtf.mips : assets_vtex.info.mips;

}

int32_t browser::browser::assets_tex_level_width ( int32_t mip ) const {

	return assets_tex_vtf ? formats::vtf_level_width ( assets_vtf, mip ) : formats::vtex_level_width ( assets_vtex, mip );

}

int32_t browser::browser::assets_tex_level_height ( int32_t mip ) const {

	return assets_tex_vtf ? formats::vtf_level_height ( assets_vtf, mip ) : formats::vtex_level_height ( assets_vtex, mip );

}

int32_t browser::browser::assets_tex_surfaces ( ) const {

	if ( !assets_tex_vtex )
		return 1;

	if ( assets_tex_vtf )
		return formats::vtf_surface_count ( assets_vtf, assets_tex_mip );

	return formats::vtex_level_depth ( assets_vtex, assets_tex_mip ) * assets_vtex.faces;

}

void browser::browser::assets_tex_surface_label ( staple::writer& out ) const {

	int32_t surfaces = assets_tex_surfaces ( );

	if ( assets_tex_vtf ) {

		int32_t depth = formats::vtf_level_depth ( assets_vtf, assets_tex_mip );
		int32_t slice = assets_tex_surface % depth;
		int32_t face = ( assets_tex_surface / depth ) % assets_vtf.faces;
		int32_t frame = assets_tex_surface / ( depth * assets_vtf.faces );

		if ( assets_vtf.frames > 1 )
			out.add ( L"Frame " ).number ( frame + 1 ).add ( L" of " ).number ( assets_vtf.frames );

		if ( assets_vtf.faces > 1 )
			out.add ( assets_vtf.frames > 1 ? L", face " : L"Face " ).add ( face < 6 ? texture_face_names [ face ] : L"sphere" );

		if ( depth > 1 )
			out.add ( assets_vtf.frames > 1 || assets_vtf.faces > 1 ? L", depth " : L"Depth " ).number ( slice + 1 ).add ( L" of " ).number ( depth );

		return;

	}

	if ( assets_vtex.faces == 6 && surfaces == 6 )
		out.add ( L"Face " ).add ( texture_face_names [ assets_tex_surface % 6 ] );
	else
		out.add ( assets_vtex.flags & formats::vtex_flag_volume ? L"Depth " : L"Slice " ).number ( assets_tex_surface + 1 ).add ( L" of " ).number ( surfaces );

}

void browser::browser::assets_tex_describe ( staple::writer& out ) const {

	if ( assets_tex_vtf ) {

		out.add ( L"VTF " ).number ( assets_vtf.major ).add ( L"." ).number ( assets_vtf.minor ).add ( L", " ).add ( formats::vtf_format_name ( assets_vtf.format ) ).add ( L", " ).number ( assets_vtf.width ).add ( L" \x00D7 " ).number ( assets_vtf.height ).add ( L", " ).number ( assets_vtf.mips ).add ( assets_vtf.mips == 1 ? L" mip" : L" mips" );

		if ( assets_vtf.frames > 1 )
			out.add ( L", " ).number ( assets_vtf.frames ).add ( L" frames" );

		if ( assets_vtf.faces > 1 )
			out.add ( L", cube map" );

		if ( assets_vtf.depth > 1 )
			out.add ( L", volume " ).number ( assets_vtf.depth );

		return;

	}

	if ( assets_tex_vtex ) {

		out.add ( formats::texture_format_name ( assets_vtex.info.format ) ).add ( L", " ).number ( assets_vtex.info.width ).add ( L" \x00D7 " ).number ( assets_vtex.info.height ).add ( L", " ).number ( assets_vtex.info.mips ).add ( assets_vtex.info.mips == 1 ? L" mip" : L" mips" );

		if ( assets_vtex.flags & formats::vtex_flag_cube )
			out.add ( L", cube map" );

		if ( assets_vtex.depth > 1 )
			out.add ( assets_vtex.flags & formats::vtex_flag_volume ? L", volume " : L", array " ).number ( assets_vtex.depth );

		if ( assets_vtex.ycocg )
			out.add ( L", YCoCg" );

		if ( assets_vtex.hemi_normal )
			out.add ( L", hemi-octahedral normal" );

		if ( assets_vtex.crop_width )
			out.add ( L", used area " ).number ( assets_vtex.crop_width ).add ( L" \x00D7 " ).number ( assets_vtex.crop_height );

	} else if ( assets_tex_image.width )
		out.number ( assets_tex_image.width ).add ( L" \x00D7 " ).number ( assets_tex_image.height );

}

void browser::browser::assets_texture_display ( ) {

	assets_tex_bgra.clear ( );

	if ( assets_tex_image.width > 0 && assets_tex_image.height > 0 )
		formats::texture_display ( assets_tex_image, assets_tex_channels, assets_tex_exposure, assets_tex_bgra );

	assets_tex_revision++;
	redraw ( 2 );

}

void browser::browser::assets_export_texture ( ) {

	if ( assets_pick < 0 || assets_pick >= assets_archive.entries.count ( ) || !assets_tex_image.width ) {

		assets_note.set ( L"There is no decoded texture to export." );

		return;

	}

	if ( !assets_folder.length ) {

		assets_note.set ( L"Type the folder to export into first." );

		return;

	}

	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( assets_pick ) ].path.get ( );
	const wchar_t* leaf = path;
	staple::writer target;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	target.add ( assets_folder.text ).add ( L"\\" );

	for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
		target.add ( *at );

	if ( assets_tex_mip > 0 )
		target.add ( L"_mip" ).number ( assets_tex_mip );

	if ( assets_tex_surface > 0 )
		target.add ( L"_" ).number ( assets_tex_surface );

	bool written = false;

	if ( assets_tex_image.hdr ) {

		staple::list < uint8_t > exr;

		target.add ( L".exr" );
		written = formats::build_exr ( assets_tex_image.rgbaf.data ( ), assets_tex_image.width, assets_tex_image.height, exr ) && files::write ( target.text ( ), reinterpret_cast < const char* > ( exr.data ( ) ), exr.count ( ) );

	} else {

		staple::list < uint8_t > bgra;

		target.add ( L".png" );
		formats::texture_display ( assets_tex_image, assets_tex_channels, 0.0f, bgra );
		written = optics::write_png ( target.text ( ), bgra.data ( ), assets_tex_image.width, assets_tex_image.height );

	}

	assets_note.set ( written ? staple::writer ( ).add ( L"Saved " ).add ( target.text ( ) ).text ( ) : L"The texture could not be written. Check that the folder exists." );

}