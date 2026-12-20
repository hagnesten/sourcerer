#include "browser/tools/bsp_preview/bsp_preview.h"
#include "formats/bsp/bsp.h"
#include "staple/writer/writer.h"

void browser::browser::assets_load_bsp_preview ( int32_t index ) {

	formats::map_scene scene;

	assets_model_twin.set ( L"" );
	assets_model_stand_in = false;
	assets_has_model = formats::load_bsp ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), scene, assets_problem );

	if ( assets_has_model && formats::map_scene_triangles ( scene ) * 3 > bsp_preview_index_limit ) {

		assets_has_model = false;
		assets_problem.set ( L"This map is too large to preview as one mesh." );

	}

	if ( assets_has_model ) {

		formats::map_scene_model ( scene, assets_model );
		assets_note.set ( staple::writer ( ).add ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ) ).add ( L": BSP " ).number ( scene.version ).add ( L", " ).number ( scene.brush_faces ).add ( L" faces, " ).number ( scene.displacements ).add ( L" displacements, " ).number ( scene.props.count ( ) ).add ( L" props" ).text ( ) );

	} else
		assets_model = formats::model_mesh ( );

	assets_studio = formats::studio_info ( );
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
	assets_parse_body_groups ( );

	if ( !assets_has_model )
		return;

	assets_vertices = assets_model.vertices.count ( );
	assets_faces = assets_model.indices.count ( ) / 3;
	assets_frame_model ( );
	assets_frame_pending = true;
	assets_pick_skin ( -1 );

}