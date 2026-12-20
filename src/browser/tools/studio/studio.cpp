#include "browser/tools/studio/studio.h"
#include "formats/mdl/mdl.h"
#include "staple/strings/strings.h"

void browser::browser::assets_resolve_studio ( formats::model_mesh& mesh, const formats::studio_info& info ) {

	staple::list < staple::text > resolved;
	staple::list < staple::text > candidates;

	for ( int32_t t = 0; t < info.textures.count ( ) && t < studio_resolve_limit; t++ ) {

		formats::studio_material_candidates ( info, t, candidates );

		int32_t chosen = 0;

		for ( int32_t k = 0; k < candidates.count ( ); k++ ) {

			if ( assets_find_entry ( candidates [ static_cast < size_t > ( k ) ].get ( ) ) >= 0 ) {

				chosen = k;

				break;

			}

		}

		resolved.push ( candidates.empty ( ) ? staple::text ( L"" ) : candidates [ static_cast < size_t > ( chosen ) ] );

	}

	formats::studio_set_materials ( mesh, info, resolved );

}

void browser::browser::assets_load_studio_model ( int32_t index ) {

	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( );
	staple::text vvd_path;
	staple::list < staple::text > vtx_paths;
	staple::list < uint8_t > vvd;
	staple::list < uint8_t > vtx;

	formats::studio_sibling_paths ( path, vvd_path, vtx_paths );
	read_bytes ( vvd_path.get ( ), vvd );

	for ( const staple::text& candidate : vtx_paths ) {

		if ( read_bytes ( candidate.get ( ), vtx ) && !vtx.empty ( ) )
			break;

		vtx.clear ( );

	}

	assets_model_twin.set ( L"" );
	assets_model_stand_in = false;
	assets_has_model = formats::load_studio_model ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), vvd.data ( ), static_cast < uint64_t > ( vvd.count ( ) ), vtx.data ( ), static_cast < uint64_t > ( vtx.count ( ) ), assets_model, assets_studio, assets_problem );
	assets_model_revision++;
	assets_skins.clear ( );
	assets_skin_names.clear ( );
	assets_skin_rarity.clear ( );
	assets_skin = -1;
	assets_model_textures.clear ( );
	assets_textures_revision++;
	assets_model_lod = 0;
	assets_model_groups = assets_model.default_groups;
	assets_material_group = 0;
	assets_paint_folder.set ( L"" );
	assets_overlay_revision++;
	assets_anims = formats::anim_set ( );
	assets_anim = -1;
	assets_anim_time = 0.0;
	assets_anim_frame = -1;
	assets_pose_world.clear ( );

	if ( !assets_has_model ) {

		assets_parse_body_groups ( );

		return;

	}

	assets_resolve_studio ( assets_model, assets_studio );
	assets_parse_body_groups ( );
	assets_vertices = assets_model.vertices.count ( );
	assets_faces = assets_model.indices.count ( ) / 3;
	assets_frame_model ( );
	assets_frame_pending = true;
	assets_pick_skin ( -1 );

}