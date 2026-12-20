#ifdef SOURCERER_HARNESS

#include "formats/source1_tests/source1_tests.h"
#include "formats/vtf/vtf.h"
#include "formats/vmt/vmt.h"
#include "formats/mdl/mdl.h"
#include "formats/bsp/bsp.h"
#include "formats/zip/zip.h"
#include "formats/vpk/vpk.h"
#include "machine/files/files.h"
#include "staple/math/math.h"
#include "staple/strings/strings.h"

void formats::source1_tally::check ( bool ok, const wchar_t* what ) {

	if ( ok ) {

		passed++;

		return;

	}

	failed++;

	if ( notes )
		notes->add ( L"assets fail " ).add ( what ).add ( L"\n" );

}

void formats::source1_self_test ( source1_tally& tally ) {

	source1_synthetic_tests ( tally );
	source1_real_tests ( tally );

}

void formats::source1_synthetic_tests ( source1_tally& tally ) {

	auto put16 = [ ] ( staple::list < uint8_t >& out, uint32_t value ) {

		out.push ( static_cast < uint8_t > ( value ) );
		out.push ( static_cast < uint8_t > ( value >> 8 ) );

	};

	auto put32 = [ ] ( staple::list < uint8_t >& out, uint32_t value ) {

		for ( int32_t i = 0; i < 4; i++ )
			out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

	};

	auto vtf_header = [ & ] ( staple::list < uint8_t >& out, int32_t minor, uint32_t header, int32_t width, int32_t height, uint32_t flags, int32_t frames, int32_t first, int32_t format, int32_t mips ) {

		out.clear ( );
		put32 ( out, vtf_signature );
		put32 ( out, 7 );
		put32 ( out, static_cast < uint32_t > ( minor ) );
		put32 ( out, header );
		put16 ( out, static_cast < uint32_t > ( width ) );
		put16 ( out, static_cast < uint32_t > ( height ) );
		put32 ( out, flags );
		put16 ( out, static_cast < uint32_t > ( frames ) );
		put16 ( out, static_cast < uint32_t > ( first ) );

		for ( int32_t i = 0; i < 20; i++ )
			out.push ( 0 );

		put32 ( out, 0x3F800000 );
		put32 ( out, static_cast < uint32_t > ( format ) );
		out.push ( static_cast < uint8_t > ( mips ) );
		put32 ( out, 0xFFFFFFFFu );
		out.push ( 0 );
		out.push ( 0 );

		if ( minor >= 2 )
			put16 ( out, 1 );

		while ( out.count ( ) < static_cast < int32_t > ( header ) )
			out.push ( 0 );

	};

	staple::list < uint8_t > vtf;
	vtf_layout layout;
	texture_image image;
	staple::text problem;

	vtf_header ( vtf, 5, 96, 4, 4, 0, 2, 0, vtf_bgra8888, 3 );
	vtf [ 68 ] = 1;
	vtf [ 80 ] = static_cast < uint8_t > ( vtf_resource_high );
	vtf [ 84 ] = 96;

	for ( int32_t mip = 2; mip >= 0; mip-- ) {

		int32_t side = 4 >> mip;

		for ( int32_t frame = 0; frame < 2; frame++ ) {

			for ( int32_t p = 0; p < side * side; p++ ) {

				vtf.push ( static_cast < uint8_t > ( p ) );
				vtf.push ( static_cast < uint8_t > ( frame ) );
				vtf.push ( static_cast < uint8_t > ( mip ) );
				vtf.push ( 200 );

			}

		}

	}

	bool vtf_ok = read_vtf_layout ( vtf.data ( ), static_cast < uint64_t > ( vtf.count ( ) ), layout ) && layout.mips == 3 && layout.frames == 2 && layout.faces == 1 && layout.data_at == 96;

	vtf_ok = vtf_ok && decode_vtf_image ( vtf.data ( ), static_cast < uint64_t > ( vtf.count ( ) ), layout, 0, 1, image, problem ) && image.width == 4 && image.rgba [ 5 * 4 ] == 0 && image.rgba [ 5 * 4 + 1 ] == 1 && image.rgba [ 5 * 4 + 2 ] == 5 && image.rgba [ 5 * 4 + 3 ] == 200;
	vtf_ok = vtf_ok && decode_vtf_image ( vtf.data ( ), static_cast < uint64_t > ( vtf.count ( ) ), layout, 2, 0, image, problem ) && image.width == 1 && image.rgba [ 0 ] == 2 && image.rgba [ 2 ] == 0;
	tally.check ( vtf_ok, L"VTF 7.5 reads its resource table, mips and frames" );

	vtf_header ( vtf, 1, 64, 2, 2, vtf_flag_envmap, 1, 0, vtf_rgb888, 1 );

	for ( int32_t face = 0; face < 7; face++ ) {

		for ( int32_t p = 0; p < 4; p++ ) {

			vtf.push ( static_cast < uint8_t > ( face * 10 ) );
			vtf.push ( 0 );
			vtf.push ( 0 );

		}

	}

	bool cube_ok = read_vtf_layout ( vtf.data ( ), static_cast < uint64_t > ( vtf.count ( ) ), layout ) && layout.faces == 7 && vtf_surface_count ( layout, 0 ) == 7;

	cube_ok = cube_ok && decode_vtf_image ( vtf.data ( ), static_cast < uint64_t > ( vtf.count ( ) ), layout, 0, 5, image, problem ) && image.rgba [ 0 ] == 50 && image.rgba [ 3 ] == 255;
	vtf_header ( vtf, 5, 80, 2, 2, vtf_flag_envmap, 1, 0xFFFF, vtf_rgb888, 1 );

	for ( int32_t i = 0; i < 6 * 4 * 3; i++ )
		vtf.push ( 1 );

	cube_ok = cube_ok && read_vtf_layout ( vtf.data ( ), static_cast < uint64_t > ( vtf.count ( ) ), layout ) && layout.faces == 6;
	tally.check ( cube_ok, L"VTF cube maps get 7 faces with a sphere map and 6 without" );

	uint8_t pixel [ 4 ];
	const uint8_t red565 [ 2 ] = { 0x00, 0xF8 };
	const uint8_t blue4444 [ 2 ] = { 0x0F, 0xF0 };
	const uint8_t gray_alpha [ 2 ] = { 10, 20 };
	const uint8_t argb [ 4 ] = { 1, 2, 3, 4 };
	bool pixels_ok = true;

	vtf_unpack_pixel ( vtf_bgr565, red565, pixel );
	pixels_ok = pixels_ok && pixel [ 0 ] == 255 && pixel [ 1 ] == 0 && pixel [ 2 ] == 0 && pixel [ 3 ] == 255;
	vtf_unpack_pixel ( vtf_bgra4444, blue4444, pixel );
	pixels_ok = pixels_ok && pixel [ 2 ] == 255 && pixel [ 0 ] == 0 && pixel [ 3 ] == 255;
	vtf_unpack_pixel ( vtf_ia88, gray_alpha, pixel );
	pixels_ok = pixels_ok && pixel [ 0 ] == 10 && pixel [ 2 ] == 10 && pixel [ 3 ] == 20;
	vtf_unpack_pixel ( vtf_argb8888, argb, pixel );
	pixels_ok = pixels_ok && pixel [ 3 ] == 1 && pixel [ 0 ] == 2 && pixel [ 2 ] == 4;
	vtf_unpack_pixel ( vtf_a8, gray_alpha, pixel );
	pixels_ok = pixels_ok && pixel [ 0 ] == 0 && pixel [ 3 ] == 10;
	tally.check ( pixels_ok, L"VTF uncompressed pixel formats unpack in the right channel order" );

	staple::list < uint8_t > half;

	for ( int32_t i = 0; i < 4; i++ )
		put16 ( half, 0x3C00 );

	bool half_ok = decode_vtf_surface ( vtf_rgba16161616f, half.data ( ), static_cast < uint64_t > ( half.count ( ) ), 1, 1, image, problem ) && image.hdr && image.rgbaf [ 0 ] == 1.0f && image.rgbaf [ 3 ] == 1.0f;

	tally.check ( half_ok, L"VTF RGBA16161616F decodes to floats" );

	uint8_t dxt3 [ 16 ] = { 0xF0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x0F, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0 };
	bool dxt3_ok = decode_vtf_surface ( vtf_dxt3, dxt3, 16, 4, 4, image, problem ) && image.rgba [ 3 ] == 0 && image.rgba [ 7 ] == 255 && image.rgba [ 15 * 4 + 3 ] == 0 && image.rgba [ 0 ] == 255;

	tally.check ( dxt3_ok, L"VTF DXT3 explicit alpha decodes" );

	const char* vmt_text = "\"VertexLitGeneric\"\n{\n\t\"$basetexture\" \"models\\props\\foo\"\n\t$alphatest 1\n\t\"$color\" \"[1 0.5 0]\"\n\t\"$envmap\" \"env_cubemap\"\n\t\"Proxies\" { \"Sine\" { \"resultvar\" \"$alpha\" } }\n}\n";
	const char* patch_text = "patch\n{\n\tinclude \"materials\\models\\base.vmt\"\n\treplace { \"$basetexture\" \"new\\tex\" }\n\tinsert { \"$translucent\" 1 }\n}\n";
	vmt_material base;
	vmt_material patch;
	staple::text texture;

	bool vmt_ok = parse_vmt ( reinterpret_cast < const uint8_t* > ( vmt_text ), static_cast < uint64_t > ( staple::text_length ( vmt_text ) ), base ) && !staple::compare_folded ( base.shader.get ( ), L"vertexlitgeneric" ) && base.params.count ( ) == 4;

	vmt_ok = vmt_ok && vmt_texture ( base, L"$basetexture", texture ) && staple::same_text ( texture.get ( ), L"materials/models/props/foo.vtf" ) && vmt_flag ( base, L"$alphatest" ) && !vmt_texture ( base, L"$envmap", texture );
	vmt_ok = vmt_ok && vmt_value_kind ( L"$color", L"[1 0.5 0]" ) == material_param_vector && vmt_value_kind ( L"$alpha", L"0.5" ) == material_param_float && vmt_value_kind ( L"$nocull", L"1" ) == material_param_int;
	vmt_ok = vmt_ok && parse_vmt ( reinterpret_cast < const uint8_t* > ( patch_text ), static_cast < uint64_t > ( staple::text_length ( patch_text ) ), patch ) && patch.patch && patch.params.count ( ) == 2;

	staple::text include;

	vmt_file_path ( patch.include.get ( ), L"materials/", L".vmt", include );
	vmt_apply_patch ( base, patch );
	vmt_ok = vmt_ok && staple::same_text ( include.get ( ), L"materials/models/base.vmt" ) && vmt_texture ( base, L"$basetexture", texture ) && staple::same_text ( texture.get ( ), L"materials/new/tex.vtf" ) && vmt_flag ( base, L"$translucent" ) && vmt_flag ( base, L"$alphatest" );
	tally.check ( vmt_ok, L"VMT parses keys, keeps backslash paths and applies patch includes" );

	staple::list < uint8_t > zip;
	const char* zip_name = "maps/test.txt";
	const char* zip_body = "hello pakfile";
	int32_t name_length = staple::text_length ( zip_name );
	int32_t body_length = staple::text_length ( zip_body );
	uint32_t local_at = 0;

	put32 ( zip, zip_local_magic );
	put16 ( zip, 10 );
	put16 ( zip, 0 );
	put16 ( zip, 0 );
	put32 ( zip, 0 );
	put32 ( zip, 0 );
	put32 ( zip, static_cast < uint32_t > ( body_length ) );
	put32 ( zip, static_cast < uint32_t > ( body_length ) );
	put16 ( zip, static_cast < uint32_t > ( name_length ) );
	put16 ( zip, 0 );

	for ( int32_t i = 0; i < name_length; i++ )
		zip.push ( static_cast < uint8_t > ( zip_name [ i ] ) );

	for ( int32_t i = 0; i < body_length; i++ )
		zip.push ( static_cast < uint8_t > ( zip_body [ i ] ) );

	uint32_t central_at = static_cast < uint32_t > ( zip.count ( ) );

	put32 ( zip, zip_central_magic );
	put16 ( zip, 20 );
	put16 ( zip, 10 );
	put16 ( zip, 0 );
	put16 ( zip, 0 );
	put32 ( zip, 0 );
	put32 ( zip, 0 );
	put32 ( zip, static_cast < uint32_t > ( body_length ) );
	put32 ( zip, static_cast < uint32_t > ( body_length ) );
	put16 ( zip, static_cast < uint32_t > ( name_length ) );
	put16 ( zip, 0 );
	put16 ( zip, 0 );
	put16 ( zip, 0 );
	put16 ( zip, 0 );
	put32 ( zip, 0 );
	put32 ( zip, local_at );

	for ( int32_t i = 0; i < name_length; i++ )
		zip.push ( static_cast < uint8_t > ( zip_name [ i ] ) );

	uint32_t central_size = static_cast < uint32_t > ( zip.count ( ) ) - central_at;

	put32 ( zip, zip_end_magic );
	put16 ( zip, 0 );
	put16 ( zip, 0 );
	put16 ( zip, 1 );
	put16 ( zip, 1 );
	put32 ( zip, central_size );
	put32 ( zip, central_at );
	put16 ( zip, 0 );

	asset_archive zipped;
	staple::list < uint8_t > pulled;

	bool zip_ok = open_archive ( zip.data ( ), static_cast < uint64_t > ( zip.count ( ) ), L"test.zip", zipped ) && zipped.format == archive_format::ZIP && zipped.entries.count ( ) == 1 && staple::same_text ( zipped.entries [ 0 ].path.get ( ), L"maps/test.txt" );

	zip_ok = zip_ok && extract_asset ( zipped, 0, pulled ) && pulled.count ( ) == body_length && pulled [ 0 ] == 'h' && pulled [ static_cast < size_t > ( body_length - 1 ) ] == 'e';
	tally.check ( zip_ok, L"a stored zip lists and extracts like a pakfile" );

	staple::list < uint8_t > plain;
	staple::list < uint8_t > packed;
	staple::list < uint16_t > probabilities;
	uint16_t is_match [ 4 ] = { 1024, 1024, 1024, 1024 };
	uint64_t low = 0;
	uint32_t range = 0xFFFFFFFFu;
	uint8_t cache = 0;
	uint64_t cache_size = 1;

	for ( int32_t i = 0; i < 300; i++ )
		plain.push ( static_cast < uint8_t > ( "source lzma lump " [ i % 17 ] ) );

	probabilities.fill ( 0x300 * 8, 1024 );

	auto shift_low = [ & ] ( ) {

		if ( static_cast < uint32_t > ( low ) < 0xFF000000u || ( low >> 32 ) != 0 ) {

			uint8_t carry = static_cast < uint8_t > ( low >> 32 );
			uint8_t temp = cache;

			do {

				packed.push ( static_cast < uint8_t > ( temp + carry ) );
				temp = 0xFF;

			} while ( --cache_size != 0 );

			cache = static_cast < uint8_t > ( low >> 24 );

		}

		cache_size++;
		low = ( low & 0x00FFFFFFull ) << 8;

	};

	auto encode_bit = [ & ] ( uint16_t& probability, uint32_t bit ) {

		uint32_t bound = ( range >> 11 ) * probability;

		if ( !bit ) {

			range = bound;
			probability = static_cast < uint16_t > ( probability + ( ( 2048 - probability ) >> 5 ) );

		} else {

			low += bound;
			range -= bound;
			probability = static_cast < uint16_t > ( probability - ( probability >> 5 ) );

		}

		while ( range < ( 1u << 24 ) ) {

			range <<= 8;
			shift_low ( );

		}

	};

	put32 ( packed, 0x414D5A4C );
	put32 ( packed, static_cast < uint32_t > ( plain.count ( ) ) );
	put32 ( packed, 0 );
	packed.push ( 0x5D );
	put32 ( packed, 0x10000 );

	for ( int32_t i = 0; i < plain.count ( ); i++ ) {

		uint32_t previous = i ? plain [ static_cast < size_t > ( i - 1 ) ] : 0;
		uint16_t* literal = probabilities.data ( ) + 0x300 * ( previous >> 5 );
		uint32_t symbol = 1;

		encode_bit ( is_match [ i & 3 ], 0 );

		for ( int32_t b = 7; b >= 0; b-- ) {

			uint32_t bit = ( plain [ static_cast < size_t > ( i ) ] >> b ) & 1;

			encode_bit ( literal [ symbol ], bit );
			symbol = ( symbol << 1 ) | bit;

		}

	}

	for ( int32_t i = 0; i < 5; i++ )
		shift_low ( );

	uint32_t lzma_size = static_cast < uint32_t > ( packed.count ( ) ) - 17;

	for ( int32_t i = 0; i < 4; i++ )
		packed [ static_cast < size_t > ( 8 + i ) ] = static_cast < uint8_t > ( lzma_size >> ( i * 8 ) );

	staple::list < uint8_t > unpacked;
	bool lzma_ok = unpack_source_lzma ( packed.data ( ), static_cast < uint64_t > ( packed.count ( ) ), unpacked ) && unpacked.count ( ) == plain.count ( );

	for ( int32_t i = 0; lzma_ok && i < plain.count ( ); i++ )
		lzma_ok = unpacked [ static_cast < size_t > ( i ) ] == plain [ static_cast < size_t > ( i ) ];

	tally.check ( lzma_ok, L"Source LZMA lump headers unpack" );

	bool vpk_ok = true;

	for ( int32_t version = 1; version <= 2; version++ ) {

		staple::list < uint8_t > tree;
		staple::list < uint8_t > vpk;
		const char* names [ 3 ] = { "txt", "scripts", "inline" };
		asset_archive opened;
		staple::list < uint8_t > content;

		for ( const char* name : names ) {

			for ( const char* c = name; *c; c++ )
				tree.push ( static_cast < uint8_t > ( *c ) );

			tree.push ( 0 );

		}

		put32 ( tree, 0x12345678 );
		put16 ( tree, 3 );
		put16 ( tree, static_cast < uint32_t > ( vpk_inline_archive ) );
		put32 ( tree, 0 );
		put32 ( tree, 4 );
		put16 ( tree, 0xFFFF );
		tree.push ( 'p' );
		tree.push ( 'r' );
		tree.push ( 'e' );
		tree.push ( 0 );
		tree.push ( 0 );
		tree.push ( 0 );
		put32 ( vpk, vpk_signature );
		put32 ( vpk, static_cast < uint32_t > ( version ) );
		put32 ( vpk, static_cast < uint32_t > ( tree.count ( ) ) );

		if ( version == 2 ) {

			put32 ( vpk, 4 );
			put32 ( vpk, 0 );
			put32 ( vpk, 0 );
			put32 ( vpk, 0 );

		}

		for ( uint8_t b : tree )
			vpk.push ( b );

		vpk.push ( 'l' );
		vpk.push ( 'o' );
		vpk.push ( 'a' );
		vpk.push ( 'd' );

		vpk_ok = vpk_ok && open_archive ( vpk.data ( ), static_cast < uint64_t > ( vpk.count ( ) ), L"test_dir.vpk", opened ) && opened.entries.count ( ) == 1 && staple::same_text ( opened.entries [ 0 ].path.get ( ), L"scripts/inline.txt" );
		vpk_ok = vpk_ok && extract_asset ( opened, 0, content ) && content.count ( ) == 7 && content [ 0 ] == 'p' && content [ 2 ] == 'e' && content [ 3 ] == 'l' && content [ 6 ] == 'd';

	}

	tally.check ( vpk_ok, L"VPK v1 and v2 directories read preload bytes and data stored in the _dir file" );

	map_prop prop;

	prop.angles [ 1 ] = 90.0f;
	prop.position [ 0 ] = 10.0f;
	prop.position [ 1 ] = 20.0f;
	prop.position [ 2 ] = 30.0f;
	map_prop_matrix ( prop );

	bool matrix_ok = math::abs ( prop.matrix [ 0 ] ) < 1e-4f && math::abs ( prop.matrix [ 2 ] + 1.0f ) < 1e-4f && math::abs ( prop.matrix [ 5 ] - 1.0f ) < 1e-4f && prop.matrix [ 12 ] == 10.0f && prop.matrix [ 13 ] == 30.0f && prop.matrix [ 14 ] == -20.0f;

	tally.check ( matrix_ok, L"static prop angles and origin turn into a view-space matrix" );

}

bool formats::source1_game_folder ( staple::writer& out ) {

	wchar_t value [ 400 ] = { };

	out.clear ( );

	if ( machine::environment ( L"SOURCERER_CSS", value, 400 ) > 0 )
		out.add ( value );
	else if ( machine::environment ( L"USERPROFILE", value, 400 ) > 0 )
		out.add ( value ).add ( L"\\Documents\\depotdownloader\\css\\cstrike" );
	else
		return false;

	return machine::exists ( staple::writer ( ).add ( out.text ( ) ).add ( L"\\cstrike_pak_dir.vpk" ).text ( ) );

}

bool formats::source1_map_file ( const wchar_t* path, asset_archive& holder, const uint8_t*& data, uint64_t& size ) {

	machine::mapping map;

	data = nullptr;
	size = 0;

	if ( !machine::map_file ( path, false, map ) || !map.data )
		return false;

	holder.maps.push ( map );
	data = map.data;
	size = map.size;

	return true;

}

bool formats::source1_open_vpk ( const wchar_t* path, asset_archive& out ) {

	const uint8_t* data = nullptr;
	uint64_t size = 0;

	if ( !source1_map_file ( path, out, data, size ) || !open_archive_view ( data, size, L"cstrike_pak_dir.vpk", out ) )
		return false;

	int32_t length = staple::text_length ( path );

	for ( int32_t part = 0; part < 1000; part++ ) {

		staple::writer sibling;
		data_view& view = out.part_views.emplace ( );

		for ( int32_t i = 0; i < length - 8; i++ )
			sibling.add ( path [ i ] );

		sibling.add ( L"_" ).add ( part < 100 ? L"0" : L"" ).add ( part < 10 ? L"0" : L"" ).number ( part ).add ( L".vpk" );

		if ( !machine::exists ( sibling.text ( ) ) )
			break;

		source1_map_file ( sibling.text ( ), out, view.data, view.size );

	}

	return true;

}

int32_t formats::source1_find ( const asset_archive& archive, const wchar_t* path ) {

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		if ( !staple::compare_folded ( archive.entries [ static_cast < size_t > ( i ) ].path.get ( ), path ) )
			return i;

	}

	return -1;

}

bool formats::source1_read ( const asset_archive& archive, const wchar_t* path, staple::list < uint8_t >& out ) {

	int32_t index = source1_find ( archive, path );

	return index >= 0 && extract_asset ( archive, index, out );

}

void formats::source1_real_tests ( source1_tally& tally ) {

	staple::writer folder;

	if ( !source1_game_folder ( folder ) ) {

		tally.skipped++;

		return;

	}

	asset_archive archive;

	bool vpk_ok = source1_open_vpk ( staple::writer ( ).add ( folder.text ( ) ).add ( L"\\cstrike_pak_dir.vpk" ).text ( ), archive ) && archive.entries.count ( ) > 10000 && source1_find ( archive, L"models/player/ct_urban.mdl" ) >= 0;

	tally.check ( vpk_ok, L"the CS:S content VPK opens with its parts" );

	if ( !vpk_ok ) {

		release_archive ( archive );

		return;

	}

	staple::list < uint8_t > bytes;
	vtf_layout layout;
	texture_image image;
	staple::text problem;

	bool texture_ok = source1_read ( archive, L"materials/models/weapons/v_models/rif_ak47/rif_ak47skin1.vtf", bytes ) && read_vtf_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) && layout.format == vtf_dxt1 && layout.width == 1024 && layout.mips > 5;

	texture_ok = texture_ok && decode_vtf_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, 0, 0, image, problem ) && image.width == 1024 && image.height == 512;
	texture_ok = texture_ok && source1_read ( archive, L"materials/environment maps/cs_office.vtf", bytes ) && read_vtf_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) && layout.faces >= 6 && decode_vtf_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, 0, 5, image, problem );
	texture_ok = texture_ok && source1_read ( archive, L"materials/decals/siteb.vtf", bytes ) && read_vtf_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) && decode_vtf_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, 0, 0, image, problem ) && image.rgba [ 3 ] == 0;
	tally.check ( texture_ok, L"CS:S VTFs decode: a DXT1 weapon skin, a cube map and an alpha decal" );

	vmt_material material;
	staple::text texture;

	bool material_ok = source1_read ( archive, L"materials/models/weapons/v_models/rif_ak47/rif_ak47skin1.vmt", bytes ) && parse_vmt ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), material ) && vmt_texture ( material, L"$basetexture", texture ) && source1_find ( archive, texture.get ( ) ) >= 0;

	tally.check ( material_ok, L"a CS:S VMT base texture resolves to a VTF in the VPK" );

	staple::list < uint8_t > mdl;
	staple::list < uint8_t > vvd;
	staple::list < uint8_t > vtx;
	model_mesh mesh;
	studio_info info;

	bool model_ok = source1_read ( archive, L"models/player/ct_urban.mdl", mdl ) && source1_read ( archive, L"models/player/ct_urban.vvd", vvd ) && source1_read ( archive, L"models/player/ct_urban.dx90.vtx", vtx );

	model_ok = model_ok && load_studio_model ( mdl.data ( ), static_cast < uint64_t > ( mdl.count ( ) ), vvd.data ( ), static_cast < uint64_t > ( vvd.count ( ) ), vtx.data ( ), static_cast < uint64_t > ( vtx.count ( ) ), mesh, info, problem );
	model_ok = model_ok && mesh.vertices.count ( ) > 1000 && mesh.bones.count ( ) > 20 && mesh.parts.count ( ) > 0 && mesh.high [ 1 ] - mesh.low [ 1 ] > 60.0f && mesh.high [ 1 ] - mesh.low [ 1 ] < 90.0f;

	staple::list < staple::text > candidates;
	bool resolved = false;

	for ( int32_t t = 0; t < info.textures.count ( ); t++ ) {

		studio_material_candidates ( info, t, candidates );

		for ( const staple::text& candidate : candidates )
			resolved = resolved || source1_find ( archive, candidate.get ( ) ) >= 0;

	}

	tally.check ( model_ok && resolved, L"the CS:S CT player model loads upright with bones and resolvable materials" );

	release_archive ( archive );

	const wchar_t* maps [ 2 ] = { L"de_dust2", L"cs_office" };

	for ( const wchar_t* map : maps ) {

		asset_archive holder;
		const uint8_t* data = nullptr;
		uint64_t size = 0;
		map_scene scene;
		asset_archive listing;
		staple::writer path;
		staple::writer what;

		path.add ( folder.text ( ) ).add ( L"\\maps\\" ).add ( map ).add ( L".bsp" );
		what.add ( L"the " ).add ( map ).add ( L" BSP gives sane face, displacement and prop counts" );

		bool map_ok = source1_map_file ( path.text ( ), holder, data, size ) && load_bsp ( data, size, scene, problem );
		int32_t models_named = 0;

		for ( const map_prop& prop : scene.props )
			models_named += staple::ends_with_folded ( prop.model.get ( ), L".mdl" ) ? 1 : 0;

		map_ok = map_ok && scene.brush_faces > 2000 && scene.static_props > 50 && models_named == scene.props.count ( ) && scene.meshes.count ( ) > 30 && map_scene_triangles ( scene ) > 10000;
		map_ok = map_ok && scene.high [ 0 ] - scene.low [ 0 ] > 1000.0f && scene.high [ 0 ] - scene.low [ 0 ] < 65536.0f && !scene.sky.empty ( );
		map_ok = map_ok && ( staple::same_text ( map, L"de_dust2" ) ? scene.displacements > 20 : true );
		map_ok = map_ok && open_archive_view ( data, size, L"map.bsp", listing ) && listing.format == archive_format::BSP && listing.entries.count ( ) > 10;

		staple::list < uint8_t > inner;

		map_ok = map_ok && extract_asset ( listing, listing.entries.count ( ) - 1, inner ) && !inner.empty ( );
		tally.check ( map_ok, what.text ( ) );
		release_archive ( listing );
		release_archive ( holder );

	}

}

#endif