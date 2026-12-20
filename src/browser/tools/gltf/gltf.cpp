#include "browser/tools/gltf/gltf.h"
#include "formats/gltf/gltf.h"
#include "formats/vmat/vmat.h"
#include "optics/png/png.h"
#include "staple/files/files.h"
#include "staple/strings/strings.h"
#include "staple/writer/writer.h"
#include "staple/utility/utility.h"

bool browser::browser::assets_texture_png ( const wchar_t* texture, int32_t kind, staple::list < uint8_t >& png ) {

	png.clear ( );

	if ( !texture || !*texture )
		return false;

	bool vtf = staple::ends_with_folded ( texture, L".vtf" );
	int32_t cap = assets_is_map ? gltf_map_texture_limit : gltf_texture_limit;
	staple::list < uint8_t > bytes;
	formats::vtex_layout layout;
	formats::vtf_layout vtf_layout;
	formats::texture_image image;
	staple::text problem;

	if ( !assets_read_any ( vtf ? texture : staple::writer ( ).add ( texture ).add ( staple::ends_with_folded ( texture, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) )
		return false;

	if ( vtf ) {

		if ( !formats::read_vtf_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), vtf_layout ) )
			return false;

		int32_t mip = 0;

		while ( mip + 1 < vtf_layout.mips && formats::vtf_level_width ( vtf_layout, mip ) > cap )
			mip++;

		if ( !formats::decode_vtf_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), vtf_layout, mip, 0, image, problem ) )
			return false;

	} else {

		if ( !formats::read_vtex_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) )
			return false;

		int32_t mip = 0;

		while ( mip + 1 < layout.info.mips && ( formats::vtex_level_width ( layout, mip ) > cap || formats::vtex_level_height ( layout, mip ) > cap ) )
			mip++;

		if ( !formats::decode_vtex_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, mip, 0, image, problem ) )
			return false;

	}

	staple::list < uint8_t > bgra;

	formats::texture_display ( image, formats::channel_red | formats::channel_green | formats::channel_blue | formats::channel_alpha, 0.0f, bgra );

	if ( bgra.count ( ) < static_cast < size_t > ( image.width ) * static_cast < size_t > ( image.height ) * 4 )
		return false;

	if ( kind == gltf_map_metal_rough ) {

		for ( size_t i = 0; i + 3 < bgra.count ( ); i += 4 ) {

			uint8_t rough = bgra [ i + 2 ];
			uint8_t metal = bgra [ i + 1 ];

			bgra [ i + 0 ] = metal;
			bgra [ i + 1 ] = rough;
			bgra [ i + 2 ] = 0;
			bgra [ i + 3 ] = 255;

		}

	} else if ( kind == gltf_map_normal ) {

		for ( size_t i = 0; i + 3 < bgra.count ( ); i += 4 )
			bgra [ i + 3 ] = 255;

	}

	optics::encode_png ( bgra.data ( ), image.width, image.height, png );

	return !png.empty ( );

}

void browser::browser::assets_export_gltf ( ) {

	if ( !assets_has_model ) {

		assets_note.set ( L"Open a model first." );

		return;

	}

	if ( !assets_folder.length ) {

		assets_note.set ( L"Type the folder to export into first." );

		return;

	}

	formats::gltf_input input;
	staple::list < staple::text > material_paths;
	uint32_t lod_bit = 1u << staple::clamp ( assets_model_lod, 0, 31 );
	const wchar_t* path = assets_pick >= 0 ? assets_archive.entries [ static_cast < size_t > ( assets_pick ) ].path.get ( ) : L"model";
	const wchar_t* leaf = path;
	staple::writer stem;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	formats::model_mesh visible;

	if ( assets_is_map ) {

		const wchar_t* folder_leaf = assets_open_path.get ( );

		for ( const wchar_t* at = folder_leaf; *at; at++ )
			folder_leaf = *at == L'\\' || *at == L'/' ? at + 1 : folder_leaf;

		for ( const wchar_t* at = folder_leaf; *at && *at != L'.'; at++ )
			stem.add ( *at );

		stem.add ( L"_view" );
		assets_map_visible ( visible );

		if ( visible.parts.empty ( ) ) {

			assets_note.set ( L"Nothing of the map is in view to export." );

			return;

		}

	} else
		for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
			stem.add ( *at );

	const formats::model_mesh& source = assets_is_map ? visible : assets_model;

	input.model = &source;
	input.name.set ( stem.text ( ) );

	for ( int32_t p = 0; p < source.parts.count ( ); p++ ) {

		const formats::model_part& part = source.parts [ static_cast < size_t > ( p ) ];

		if ( !assets_is_map && ( !( part.lod_mask & lod_bit ) || !( part.group_mask & assets_model_groups ) ) )
			continue;

		if ( !part.index_count )
			continue;

		const wchar_t* material = assets_is_map ? part.material.get ( ) : assets_part_material ( part );
		int32_t found = -1;

		for ( int32_t m = 0; m < material_paths.count ( ) && found < 0; m++ )
			found = !staple::compare_folded ( material_paths [ static_cast < size_t > ( m ) ].get ( ), material ) ? m : -1;

		if ( found < 0 ) {

			material_paths.push ( staple::text ( material ) );
			found = material_paths.count ( ) - 1;

		}

		input.parts.push ( p );
		input.part_materials.push ( found );

	}

	auto add_image = [ & ] ( const wchar_t* texture, int32_t kind ) -> int32_t {

		formats::gltf_image image;

		if ( !assets_texture_png ( texture, kind, image.png ) )
			return -1;

		input.images.push ( static_cast < formats::gltf_image&& > ( image ) );

		return input.images.count ( ) - 1;

	};

	for ( const staple::text& material : material_paths ) {

		formats::gltf_material& made = input.materials.emplace ( );
		const wchar_t* name = material.get ( );
		const wchar_t* short_name = name;

		for ( const wchar_t* at = name; at && *at; at++ )
			short_name = *at == L'/' ? at + 1 : short_name;

		made.name.set ( short_name ? short_name : L"material" );

		if ( staple::ends_with_folded ( name, L".vmt" ) ) {

			formats::vmt_material vmt;
			staple::text color;
			staple::text normal;

			if ( !stage::load_vmt ( *this, name, vmt ) )
				continue;

			formats::vmt_texture ( vmt, L"$basetexture", color );

			if ( !formats::vmt_texture ( vmt, L"$bumpmap", normal ) )
				formats::vmt_texture ( vmt, L"$normalmap", normal );

			made.color = add_image ( color.get ( ), gltf_map_color );
			made.normal = add_image ( normal.get ( ), gltf_map_normal );
			made.metal = 0.0f;
			made.rough = 1.0f;

			continue;

		}

		staple::list < uint8_t > bytes;

		if ( !assets_read_any ( staple::writer ( ).add ( name ).add ( staple::ends_with_folded ( name, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) )
			continue;

		staple::text color;
		formats::material_info info;
		const wchar_t* normal = nullptr;
		const wchar_t* metal = nullptr;
		bool rough_only = false;

		formats::material_texture ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), color );

		if ( formats::read_material ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), info ) ) {

			for ( const formats::material_param& param : info.params ) {

				if ( staple::same_text ( param.name.get ( ), L"g_tNormal" ) )
					normal = param.value.get ( );
				else if ( staple::same_text ( param.name.get ( ), L"g_tMetalness" ) )
					metal = param.value.get ( );
				else if ( !metal && staple::same_text ( param.name.get ( ), L"g_tRoughness" ) ) {

					metal = param.value.get ( );
					rough_only = true;

				}

			}

		}

		made.color = add_image ( color.get ( ), gltf_map_color );
		made.normal = add_image ( normal, gltf_map_normal );
		made.metal_rough = add_image ( metal, gltf_map_metal_rough );
		made.metal = made.metal_rough >= 0 && !rough_only ? 1.0f : 0.0f;
		made.rough = 1.0f;

	}

	for ( const formats::anim_clip& clip : assets_anims.clips ) {

		if ( clip.delta || clip.frames <= 0 || assets_model.bones.empty ( ) )
			continue;

		formats::gltf_clip& made = input.clips.emplace ( );
		staple::list < formats::bone_pose > pose;

		made.name.set ( clip.name.get ( ) );
		made.fps = clip.fps;
		made.frames = clip.frames;

		for ( int32_t f = 0; f < clip.frames; f++ ) {

			formats::sample_clip ( assets_anims, clip, f, assets_model, pose );

			for ( const formats::bone_pose& item : pose )
				made.poses.push ( item );

		}

	}

	staple::list < uint8_t > glb;
	staple::writer target;

	target.add ( assets_folder.text ).add ( L"\\" ).add ( stem.text ( ) ).add ( L".glb" );

	bool written = formats::build_glb ( input, glb ) && files::write ( target.text ( ), reinterpret_cast < const char* > ( glb.data ( ) ), static_cast < int32_t > ( glb.count ( ) ) );

	assets_note.set ( written ? staple::writer ( ).add ( L"Saved " ).add ( target.text ( ) ).add ( assets_is_map ? L" (what is in view: " : L" (" ).number ( input.parts.count ( ) ).add ( L" parts, " ).number ( input.images.count ( ) ).add ( L" textures, " ).number ( input.clips.count ( ) ).add ( L" animations)" ).text ( ) : L"The glTF file could not be written. Check that the folder exists." );

}