#include "browser/core/core.h"
#include "browser/harness/assets_test/assets_test.h"
#include "browser/tools/search/search.h"
#include "browser/harness/archive_test/archive_test.h"
#include "machine/files/files.h"
#include "formats/tests/tests.h"
#include "machine/keys/keys.h"
#include "staple/files/files.h"
#include "browser/tools/showroom/showroom.h"
#include "browser/tools/stickers/stickers.h"
#include "formats/vmat/vmat.h"
#include "optics/png/png.h"
#include "browser/tools/pack/pack.h"
#include "formats/map_world/map_world.h"
#include "formats/kv3_compile/kv3_compile.h"
#include "formats/nm_clip/nm_clip.h"
#include "formats/vmdl/vmdl.h"
#include "staple/strings/strings.h"
#include "staple/writer/writer.h"
#include "staple/clock/clock.h"
#include "staple/utility/utility.h"

const link::about browser::plugin_about = { L"vpk", L"VPK Browser", L"Browse game archives (Source VPK, Unreal pak and IoStore, Unity bundles): models with materials and animations, textures, sounds, particles, Panorama and KeyValues3, with glTF and file export.", L"1.0", L"Sourcerer", icons::PACKAGE };

const link::command_info browser::plugin_commands [ plugin_command_count ] = {
	{ L"VPK Browser: browse game archives, models and textures", L"Ctrl+Alt+V", 'V', icons::PACKAGE, true },
	{ L"Open VPK or game archive\x2026", L"", 0, icons::FOLDER_OPEN, false }
};

const link::about& browser::browser::describe ( ) const {

	return plugin_about;

}

void browser::browser::attach ( link::host& owner_host ) {

	bind ( owner_host, "vpk" );
	assets_stage.kit = this;
	assets_stage.source = this;

}

void browser::browser::detach ( ) {

	assets_sound_stop ( );
	assets_index_stop ( );

	if ( assets_fullscreen )
		ask ( link::request::WINDOWED );

	assets_fullscreen = false;
	assets_alone = false;

}

int32_t browser::browser::command_count ( ) const {

	return plugin_command_count;

}

const link::command_info* browser::browser::command ( int32_t index ) const {

	return index >= 0 && index < plugin_command_count ? &plugin_commands [ index ] : nullptr;

}

void browser::browser::run ( int32_t index ) {

	sync ( );
	show_assets ( );

	if ( index == command_open )
		ask ( link::request::OPEN_FILE, L"Game archives\x0001*.vpk;*.pak;*.utoc;*.unity3d;*.bundle;*.assets\x0001" L"All files\x0001*.*" );

}

void browser::browser::draw ( math::rect area ) {

	sync ( );
	draw_assets_tool ( area );

}

bool browser::browser::alone ( ) const {

	return assets_alone && !binary_loaded ( );

}

bool browser::browser::fullscreen ( ) const {

	return assets_fullscreen;

}

void browser::browser::draw_fullscreen ( math::rect area ) {

	sync ( );

	if ( !assets_has_model && !assets_has_particles ) {

		assets_fullscreen = false;
		ask ( link::request::WINDOWED );

		return;

	}

	if ( assets_has_particles )
		draw_particle_view ( area );
	else
		draw_assets_model ( area );

}

bool browser::browser::wants_scene ( ) const {

	return scene_wanted;

}

void browser::browser::lost_device ( ) {

	assets_model_uploaded = -1;
	assets_textures_uploaded = -1;
	assets_skin_uploaded = -1;
	assets_overlay_uploaded = -1;
	assets_stage.uploaded = -1;
	assets_fx_stage.uploaded = -1;

}

bool browser::browser::key ( uint32_t code ) {

	if ( code == keys::ESCAPE && assets_fullscreen ) {

		assets_fullscreen = false;
		ask ( link::request::WINDOWED );

		return true;

	}

	if ( assets_edit_on && assets_edit_focus && !owner->editing ( ) && assets_edit_key ( code ) ) {

		redraw ( 2 );

		return true;

	}

	return false;

}

bool browser::browser::typed ( wchar_t value ) {

	if ( !assets_edit_on || !assets_edit_focus || owner->editing ( ) )
		return false;

	const link::input& held = owner->now ( );

	if ( value != L'\t' && ( value < 32 || value == 127 || ( held.control && !held.alt ) ) )
		return false;

	assets_edit_remember ( true );
	assets_edit_insert ( &value, 1 );
	redraw ( 2 );

	return true;

}

void browser::browser::path_chosen ( const wchar_t* path ) {

	if ( assets_pick_target == pick_export )
		set_field_text ( assets_folder, path );
	else if ( assets_pick_target == pick_pack )
		set_field_text ( assets_pack_path, path );
	else if ( assets_pick_target == pick_kiln )
		set_field_text ( assets_kiln_path, path );
	else if ( assets_pick_target == pick_mount )
		assets_mount ( path );

	assets_pick_target = pick_none;
	redraw ( 2 );

}

double browser::browser::wake ( double now ) const {

	if ( !owner || ( !owner->shown ( *this ) && !assets_alone ) )
		return -1.0;

	double note = assets_note.remaining ( now );

	if ( assets_indexing ( ) || ( assets_index_ready ( ) && !assets_index_seen ) )
		return note >= 0.0 && note < content_wake ? note : content_wake;

	return note;

}

bool browser::browser::claims ( const wchar_t* path ) const {

	return formats::is_archive_path ( path );

}

bool browser::browser::open ( const wchar_t* path ) {

	sync ( );
	assets_open_picked ( path );

	return true;

}

bool browser::browser::script ( const wchar_t* word, const wchar_t* rest ) {

	sync ( );

	link::words line = { rest };

	if ( staple::same_text ( word, L"assets" ) ) {

		wchar_t path [ 400 ];
		wchar_t pick [ 400 ];
		int64_t index = 0;

		line.next ( path, 400 );

		while ( line.cursor && ( *line.cursor == L' ' || *line.cursor == L'\t' ) )
			line.cursor++;

		staple::copy_text ( line.cursor ? line.cursor : L"", pick, 400 );

		for ( int32_t end = staple::text_length ( pick ); end > 0 && ( pick [ end - 1 ] == L' ' || pick [ end - 1 ] == L'\r' ); end-- )
			pick [ end - 1 ] = 0;

		const wchar_t* named = owner ? owner->argument ( L"--particle-archive" ) : nullptr;

		if ( staple::same_text ( path, L"@archive" ) && named )
			staple::copy_text ( named, path, 400 );

		if ( staple::parse_integer ( pick, index ) )
			assets_capture ( path, static_cast < int32_t > ( index ) );
		else
			assets_capture_entry ( path, pick );

	} else if ( staple::same_text ( word, L"skin" ) ) {

		wchar_t name [ 200 ];

		line.next ( name, 200 );
		assets_capture_skin ( name );

	} else if ( staple::same_text ( word, L"event" ) ) {

		wchar_t name [ 256 ];

		line.next ( name, 256 );
		assets_event_open_child ( name );

	} else if ( staple::same_text ( word, L"eventmix" ) )
		assets_event_mix ( );
	else if ( staple::same_text ( word, L"contents" ) ) {

		assets_contents = !assets_contents;
		assets_refilter ( );

	} else if ( staple::same_text ( word, L"waitindex" ) ) {

		while ( assets_indexing ( ) )
			staple::pause ( 50 );

		assets_index_poll ( );

	}
	else if ( staple::same_text ( word, L"panel" ) )
		assets_model_panel = !assets_model_panel;
	else if ( staple::same_text ( word, L"view" ) )
		assets_render_mode = static_cast < link::scene_view > ( staple::clamp ( static_cast < int32_t > ( line.whole ( ) ), 0, static_cast < int32_t > ( link::scene_view::COUNT ) - 1 ) );
	else if ( staple::same_text ( word, L"glb" ) ) {

		wchar_t folder [ 256 ];

		line.next ( folder, 256 );
		set_field_text ( assets_folder, folder );
		assets_export_gltf ( );

	} else if ( staple::same_text ( word, L"shadows" ) )
		assets_shadows = !assets_shadows;
	else if ( staple::same_text ( word, L"saveview" ) )
		assets_views.push ( assets_camera );
	else if ( staple::same_text ( word, L"camera" ) ) {

		assets_camera.yaw = static_cast < float > ( line.number ( ) );
		assets_camera.pitch = static_cast < float > ( line.number ( ) );
		float distance = static_cast < float > ( line.number ( ) );

		assets_camera.distance = distance > 0.0f ? distance : assets_camera.distance;

		for ( int32_t k = 0; k < 3; k++ )
			assets_camera.center [ k ] = static_cast < float > ( line.number ( ) );

	}
	else if ( staple::same_text ( word, L"turn" ) ) {

		assets_camera.yaw += static_cast < float > ( line.number ( ) );
		assets_camera.pitch += static_cast < float > ( line.number ( ) );

	} else if ( staple::same_text ( word, L"fly" ) ) {

		assets_fly = !assets_fly;
		assets_fly_clock = 0.0;

	} else if ( staple::same_text ( word, L"anim" ) ) {

		assets_anim = static_cast < int32_t > ( line.number ( ) );
		assets_anim_time = line.number ( );
		assets_anim_playing = false;
		assets_anim_frame = -2;

	} else if ( staple::same_text ( word, L"bones" ) ) {

		assets_show_bones = !assets_show_bones;
		assets_overlay_revision++;

	} else if ( staple::same_text ( word, L"inspect" ) )
		assets_inspect = static_cast < int32_t > ( line.whole ( ) );
	else if ( staple::same_text ( word, L"fullscreen" ) )
		assets_fullscreen = !assets_fullscreen;
	else if ( staple::same_text ( word, L"modules" ) )
		assets_particle_panel = !assets_particle_panel;
	else if ( staple::same_text ( word, L"vpk" ) )
		assets_command ( rest );
	else if ( staple::same_text ( word, L"markup" ) ) {

		wchar_t target [ 400 ];
		staple::writer report;
		staple::list < char > bytes;

		line.next ( target, 400 );
		assets_load_catalog ( );

		bool parsed = stage::read_markup ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_sticker_slots, assets_charm_anchors, assets_markup_problem );

		if ( assets_sticker_choice.count ( ) != assets_sticker_slots.count ( ) )
			assets_sticker_choice.fill ( static_cast < size_t > ( assets_sticker_slots.count ( ) ), -1 );

		const wchar_t* aimed = assets_sticker_target ( );
		auto flush = [ & ] ( ) {

			for ( int32_t i = 0; i < report.size ( ); i++ )
				bytes.push ( static_cast < char > ( report.text ( ) [ i ] < 128 ? report.text ( ) [ i ] : '?' ) );

			report.clear ( );

		};

		report.add ( L"parsed " ).number ( parsed ? 1 : 0 ).add ( L" problem " ).add ( assets_markup_problem.get ( ) ).add ( L" slots " ).number ( assets_sticker_slots.count ( ) ).add ( L" anchors " ).number ( assets_charm_anchors.count ( ) ).add ( L" stickers " ).number ( assets_catalog.stickers.count ( ) ).add ( L" charms " ).number ( assets_catalog.charms.count ( ) ).add ( L"\r\n" );
		flush ( );
		report.add ( L"target " ).add ( aimed ? aimed : L"none" ).add ( L" paint " ).add ( assets_paint_folder.get ( ) ).add ( L" pixels " ).number ( assets_skin_info.width ).add ( L"x" ).number ( assets_skin_info.height ).add ( L" used " ).number ( assets_stickers_used ( ) ? 1 : 0 ).add ( L" uv1 " ).number ( assets_model.uv_sets [ 0 ].count ( ) / 2 ).add ( L"\r\n" );
		flush ( );

		for ( int32_t g = 0; g < assets_model.mesh_groups.count ( ); g++ ) {

			report.add ( L"group " ).number ( g ).add ( L" " ).add ( assets_model.mesh_groups [ static_cast < size_t > ( g ) ].get ( ) ).add ( ( assets_model_groups >> g ) & 1ull ? L" on" : L" off" ).add ( L"\r\n" );
			flush ( );

		}

		for ( int32_t s = 0; s < assets_sticker_slots.count ( ); s++ ) {

			const stage::sticker_slot& slot = assets_sticker_slots [ static_cast < size_t > ( s ) ];

			report.add ( L"mark " ).number ( s ).add ( L" " ).add ( slot.mesh.get ( ) ).add ( L" " ).fixed ( slot.offset [ 0 ], 3 ).add ( L" " ).fixed ( slot.offset [ 1 ], 3 ).add ( L" scale " ).fixed ( slot.scale, 2 ).add ( L" rotation " ).fixed ( slot.rotation, 1 ).add ( L" " ).add ( slot.special.get ( ) ).add ( assets_sticker_shown ( s ) ? L" shown" : L" hidden" ).add ( L"\r\n" );
			flush ( );

		}

		for ( int32_t s = 0; s < assets_sticker_choice.count ( ); s++ ) {

			int32_t choice = assets_sticker_choice [ static_cast < size_t > ( s ) ];
			staple::writer path;
			staple::list < uint8_t > read;

			if ( choice < 0 || choice >= assets_catalog.stickers.count ( ) )
				continue;

			sticker_material_path ( assets_catalog.stickers [ static_cast < size_t > ( choice ) ].material.get ( ), path );
			bool found = assets_read_any ( path.text ( ), read );
			staple::writer color;
			bool textured = found && sticker_texture ( read.data ( ), static_cast < uint64_t > ( read.count ( ) ), color );
			staple::list < uint8_t > pixels;
			int32_t width = 0;
			int32_t height = 0;
			bool decoded = textured && assets_texture_bgra ( color.text ( ), sticker_texture_limit, pixels, width, height );

			report.add ( L"slot " ).number ( s ).add ( L" " ).add ( path.text ( ) ).add ( L" read " ).number ( found ? 1 : 0 ).add ( L" color " ).add ( color.text ( ) ).add ( L" decoded " ).number ( decoded ? 1 : 0 ).add ( L" " ).number ( width ).add ( L"x" ).number ( height ).add ( L"\r\n" );
			flush ( );

		}

		files::write ( target, bytes.data ( ), bytes.count ( ) );

	} else if ( staple::same_text ( word, L"datatext" ) ) {

		wchar_t entry [ 400 ];
		wchar_t target [ 400 ];
		staple::list < uint8_t > bytes;
		staple::list < char > text;

		line.next ( entry, 400 );
		line.next ( target, 400 );

		if ( assets_read_any ( entry, bytes ) && formats::resource_data_text ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), text ) )
			files::write ( target, text.data ( ), text.count ( ) );

	} else if ( staple::same_text ( word, L"holdreport" ) ) {

		wchar_t entry [ 400 ];
		wchar_t target [ 400 ];
		staple::list < uint8_t > bytes;
		formats::nm_clip clip;
		formats::nm_skeleton skeleton;
		staple::writer report;
		staple::list < char > text;

		line.next ( entry, 400 );
		line.next ( target, 400 );

		bool clipped = assets_read_any ( entry, bytes ) && formats::read_nm_clip ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), clip );

		report.add ( L"clip " ).number ( clipped ? 1 : 0 ).add ( L" parts " ).number ( clip.parts.count ( ) ).add ( L"\r\n" );

		for ( int32_t p = 0; clipped && p < clip.parts.count ( ); p++ ) {

			const formats::nm_part& part = clip.parts [ static_cast < size_t > ( p ) ];
			staple::writer path;
			staple::list < formats::nm_pose > pose;

			path.add ( part.skeleton.get ( ) );

			if ( !staple::ends_with_folded ( path.text ( ), L"_c" ) )
				path.add ( L"_c" );

			bytes.clear ( );

			bool skeletal = assets_read_any ( path.text ( ), bytes ) && formats::read_nm_skeleton ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), skeleton );

			formats::sample_nm_part ( part, 0, pose );
			report.add ( L"part " ).number ( p ).add ( L" parent " ).number ( part.parent ).add ( L" frames " ).number ( part.frames ).add ( L" tracks " ).number ( part.tracks.count ( ) ).add ( L" skeleton " ).add ( part.skeleton.get ( ) ).add ( L" bones " ).number ( skeletal ? skeleton.bones.count ( ) : -1 ).add ( L"\r\n" );

			staple::list < float > world;

			world.resize ( static_cast < size_t > ( pose.count ( ) ) * 16 );

			for ( int32_t b = 0; skeletal && b < pose.count ( ) && b < skeleton.bones.count ( ); b++ ) {

				float local [ 16 ];
				int32_t parent = skeleton.parents [ static_cast < size_t > ( b ) ];
				float* out = world.data ( ) + static_cast < size_t > ( b ) * 16;

				formats::quaternion_matrix ( pose [ static_cast < size_t > ( b ) ].rotation, pose [ static_cast < size_t > ( b ) ].position, local );

				if ( parent < 0 || parent >= b ) {

					for ( int32_t k = 0; k < 16; k++ )
						out [ k ] = local [ k ];

				} else {

					const float* above = world.data ( ) + static_cast < size_t > ( parent ) * 16;

					for ( int32_t r = 0; r < 4; r++ )
						for ( int32_t c = 0; c < 4; c++ ) {

							float sum = 0.0f;

							for ( int32_t k = 0; k < 4; k++ )
								sum += local [ r * 4 + k ] * above [ k * 4 + c ];

							out [ r * 4 + c ] = sum;

						}

				}

				const wchar_t* name = skeleton.bones [ static_cast < size_t > ( b ) ].get ( );

				if ( p > 0 || staple::contains_folded ( name, L"attach" ) || staple::same_text ( name, L"hand_R" ) || b == 0 )
					report.add ( L"  " ).add ( name ).add ( L" local " ).fixed ( pose [ static_cast < size_t > ( b ) ].position [ 0 ], 2 ).add ( L" " ).fixed ( pose [ static_cast < size_t > ( b ) ].position [ 1 ], 2 ).add ( L" " ).fixed ( pose [ static_cast < size_t > ( b ) ].position [ 2 ], 2 ).add ( L" model " ).fixed ( out [ 12 ], 2 ).add ( L" " ).fixed ( out [ 13 ], 2 ).add ( L" " ).fixed ( out [ 14 ], 2 ).add ( L"\r\n" );

				for ( int32_t i = 0; i < report.size ( ); i++ )
					text.push ( static_cast < char > ( report.text ( ) [ i ] < 128 ? report.text ( ) [ i ] : '?' ) );

				report.clear ( );

			}

			for ( int32_t i = 0; i < report.size ( ); i++ )
				text.push ( static_cast < char > ( report.text ( ) [ i ] < 128 ? report.text ( ) [ i ] : '?' ) );

			report.clear ( );

		}

		for ( int32_t i = 0; i < report.size ( ); i++ )
			text.push ( static_cast < char > ( report.text ( ) [ i ] < 128 ? report.text ( ) [ i ] : '?' ) );

		files::write ( target, text.data ( ), text.count ( ) );

	} else if ( staple::same_text ( word, L"wield" ) ) {

		wchar_t path [ 400 ];

		line.next ( path, 400 );
		assets_hold_active = true;
		assets_hold_set_weapon ( staple::same_text ( path, L"none" ) ? -1 : assets_find_entry ( path ) );

	} else if ( staple::same_text ( word, L"holdstate" ) ) {

		wchar_t target [ 400 ];
		staple::writer report;
		staple::list < char > text;
		int32_t mapped = 0;

		line.next ( target, 400 );

		for ( int32_t value : assets_hold_map )
			mapped += value >= 0 ? 1 : 0;

		assets_hold_collect ( );
		report.add ( L"ready " ).number ( assets_hold_ready ( ) ? 1 : 0 ).add ( L" active " ).number ( assets_hold_active ? 1 : 0 ).add ( L" clip " ).number ( assets_hold_clip_entry ).add ( L" move " ).number ( assets_hold_move ).add ( L" weapon " ).number ( assets_hold_weapon ).add ( L" bone " ).number ( assets_hold_bone ).add ( L" hand " ).number ( assets_hold_hand ).add ( L" mapped " ).number ( mapped ).add ( L" of " ).number ( assets_hold_map.count ( ) ).add ( L" parts " ).number ( assets_hold_clip.parts.count ( ) ).add ( L" weapons " ).number ( assets_hold_weapons.count ( ) ).add ( L" clips " ).number ( assets_hold_clips.count ( ) ).add ( L" pose " ).number ( assets_pose_world.count ( ) / 16 ).add ( L" bones " ).number ( assets_model.bones.count ( ) ).add ( L" verts " ).number ( assets_model.vertices.count ( ) ).add ( L" rootbone " ).number ( assets_hold_root ).add ( L" travel " ).number ( assets_hold_travel ? 1 : 0 ).add ( L" velocity " ).fixed ( assets_hold_velocity [ 0 ], 1 ).add ( L"," ).fixed ( assets_hold_velocity [ 1 ], 1 );

		if ( !assets_hold_clip.parts.empty ( ) && !assets_hold_clip.parts [ 0 ].root.empty ( ) ) {

			const formats::nm_part& body = assets_hold_clip.parts [ 0 ];

			report.add ( L" root frames " ).number ( body.root.count ( ) ).add ( L" first " ).fixed ( body.root [ 0 ].position [ 0 ], 2 ).add ( L"," ).fixed ( body.root [ 0 ].position [ 1 ], 2 ).add ( L" last " ).fixed ( body.root [ body.root.count ( ) - 1 ].position [ 0 ], 2 ).add ( L"," ).fixed ( body.root [ body.root.count ( ) - 1 ].position [ 1 ], 2 );

		}

		for ( int32_t i = 0; i < report.size ( ); i++ )
			text.push ( static_cast < char > ( report.text ( ) [ i ] ) );

		files::write ( target, text.data ( ), text.count ( ) );

	} else if ( staple::same_text ( word, L"holdfx" ) ) {

		wchar_t path [ 400 ];

		line.next ( path, 400 );
		assets_fx_set ( staple::same_text ( path, L"none" ) ? -1 : assets_find_entry ( path ) );

	} else if ( staple::same_text ( word, L"fxstate" ) ) {

		wchar_t target [ 400 ];
		staple::writer report;
		staple::list < char > text;

		line.next ( target, 400 );
		report.add ( L"entry " ).number ( assets_fx_entry ).add ( L" systems " ).number ( assets_fx_scene.entries.count ( ) ).add ( L" points " ).number ( assets_fx_points.count ( ) ).add ( L" live " ).number ( formats::live_particles ( assets_fx_scene ) ).add ( L" time " ).fixed ( assets_fx_scene.time, 2 );

		if ( assets_fx_entry >= 0 && assets_fx_entry < assets_archive.entries.count ( ) )
			report.add ( L" path " ).add ( assets_archive.entries [ static_cast < size_t > ( assets_fx_entry ) ].path.get ( ) );

		for ( int32_t i = 0; i < report.size ( ); i++ )
			text.push ( static_cast < char > ( report.text ( ) [ i ] < 128 ? report.text ( ) [ i ] : '?' ) );

		files::write ( target, text.data ( ), text.count ( ) );

	} else if ( staple::same_text ( word, L"illumstate" ) ) {

		wchar_t target [ 400 ];
		staple::writer report;
		staple::list < char > text;

		line.next ( target, 400 );

		for ( const model_texture& item : assets_model_textures ) {

			if ( !( item.flags & link::scene_flag_self_illum ) && item.illum_brightness_code.empty ( ) )
				continue;

			float early [ stage::model_illum_values ] = { };
			float late [ stage::model_illum_values ] = { };

			stage::illum_values ( item, 0.0f, early );
			stage::illum_values ( item, 0.65f, late );
			report.add ( item.material.get ( ) ).add ( L" flags " ).number ( item.flags ).add ( L" mask " ).number ( item.maps [ stage::model_illum_map ].width ).add ( L" brightness code " ).number ( item.illum_brightness_code.count ( ) ).add ( L" scale code " ).number ( item.illum_scale_code.count ( ) ).add ( L" animated " ).number ( stage::illum_animated ( item ) ? 1 : 0 ).add ( L" tint " ).fixed ( early [ 0 ], 2 ).add ( L" " ).fixed ( early [ 1 ], 2 ).add ( L" " ).fixed ( early [ 2 ], 2 ).add ( L" albedo " ).fixed ( early [ 3 ], 2 ).add ( L" brightness " ).fixed ( early [ 4 ], 2 ).add ( L" to " ).fixed ( late [ 4 ], 2 ).add ( L" scale " ).fixed ( early [ 5 ], 2 ).add ( L" to " ).fixed ( late [ 5 ], 2 ).add ( L"\r\n" );

		}

		for ( int32_t i = 0; i < report.size ( ); i++ )
			text.push ( static_cast < char > ( report.text ( ) [ i ] < 128 ? report.text ( ) [ i ] : '?' ) );

		files::write ( target, text.data ( ), text.count ( ) );

	} else if ( staple::same_text ( word, L"relaxed" ) ) {

		assets_hold_relaxed = !assets_hold_relaxed;
		assets_hold_load_upper ( );

	} else if ( staple::same_text ( word, L"travel" ) ) {

		assets_hold_travel = !assets_hold_travel;
		assets_hold_frame = -1;

	} else if ( staple::same_text ( word, L"stance" ) )
		assets_hold_pick_move ( static_cast < int32_t > ( line.number ( ) ) );
	else if ( staple::same_text ( word, L"mount" ) ) {

		while ( line.cursor && *line.cursor == L' ' )
			line.cursor++;

		assets_mount ( line.cursor ? line.cursor : L"" );

	} else if ( staple::same_text ( word, L"entry" ) ) {

		wchar_t path [ 400 ];

		line.next ( path, 400 );
		assets_select ( assets_find_entry ( path ) );

	} else if ( staple::same_text ( word, L"holdclip" ) ) {

		wchar_t path [ 400 ];

		line.next ( path, 400 );

		if ( assets_hold_load_clip ( assets_find_entry ( path ) ) )
			assets_hold_move = -1;

	} else if ( staple::same_text ( word, L"play" ) ) {

		assets_anim_playing = true;
		assets_anim_speed = 1.0f;

	} else if ( staple::same_text ( word, L"charmplace" ) ) {

		assets_charm_placing = true;

	} else if ( staple::same_text ( word, L"stickerwear" ) ) {

		int32_t wanted = static_cast < int32_t > ( line.number ( ) );
		float wear = static_cast < float > ( line.number ( ) );

		if ( assets_sticker_wear.count ( ) != assets_sticker_slots.count ( ) )
			assets_sticker_wear.fill ( static_cast < size_t > ( assets_sticker_slots.count ( ) ), 0.0f );

		for ( int32_t s = 0, shown = 0; s < assets_sticker_slots.count ( ); s++ ) {

			if ( !assets_sticker_shown ( s ) || shown++ != wanted )
				continue;

			assets_sticker_wear [ static_cast < size_t > ( s ) ] = staple::clamp ( wear, 0.0f, 1.0f );

		}

		assets_apply_stickers ( );

	} else if ( staple::same_text ( word, L"charm" ) ) {

		wchar_t name [ 200 ];

		line.next ( name, 200 );
		assets_load_catalog ( );
		assets_charm_choice = -1;

		for ( int32_t k = 0; k < assets_catalog.charms.count ( ) && assets_charm_choice < 0; k++ )
			if ( staple::same_text ( assets_catalog.charms [ static_cast < size_t > ( k ) ].name.get ( ), name ) )
				assets_charm_choice = k;

		assets_attach_charm ( );

	} else if ( staple::same_text ( word, L"markuptext" ) ) {

		wchar_t target [ 400 ];
		formats::kv3_document document;
		staple::list < char > bytes;

		line.next ( target, 400 );

		if ( formats::read_resource_data ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), document ) ) {

			const wchar_t* text = formats::kv3_string ( document, formats::kv3_child ( document, 0, L"m_modelInfo" ), L"m_keyValueText" );

			for ( const wchar_t* at = text; at && *at; at++ )
				bytes.push ( static_cast < char > ( *at < 128 ? *at : '?' ) );

			staple::writer bounds;

			bounds.add ( L"\nbounds " ).fixed ( assets_model.low [ 0 ], 3 ).add ( L" " ).fixed ( assets_model.low [ 1 ], 3 ).add ( L" " ).fixed ( assets_model.low [ 2 ], 3 ).add ( L" to " ).fixed ( assets_model.high [ 0 ], 3 ).add ( L" " ).fixed ( assets_model.high [ 1 ], 3 ).add ( L" " ).fixed ( assets_model.high [ 2 ], 3 ).add ( L" bones " ).number ( assets_model.bones.count ( ) ).add ( L" camera " ).fixed ( assets_camera.distance, 3 ).add ( L" center " ).fixed ( assets_camera.center [ 0 ], 3 ).add ( L" " ).fixed ( assets_camera.center [ 1 ], 3 ).add ( L" " ).fixed ( assets_camera.center [ 2 ], 3 ).add ( L" aspect " ).fixed ( assets_view_aspect, 3 ).add ( L" anim " ).number ( assets_anim ).add ( L" yaw " ).fixed ( assets_camera.yaw, 3 ).add ( L" pitch " ).fixed ( assets_camera.pitch, 3 ).add ( L" field " ).fixed ( assets_camera.field, 3 );

			for ( int32_t i = 0; i < bounds.size ( ); i++ )
				bytes.push ( static_cast < char > ( bounds.text ( ) [ i ] < 128 ? bounds.text ( ) [ i ] : '?' ) );

			for ( const formats::model_attachment& item : assets_model.attachments ) {

				staple::writer row;

				row.add ( L"\nattachment " ).add ( item.name.get ( ) ).add ( L" bone " ).add ( item.bone.get ( ) ).add ( L" at " ).fixed ( item.offset [ 0 ], 3 ).add ( L" " ).fixed ( item.offset [ 1 ], 3 ).add ( L" " ).fixed ( item.offset [ 2 ], 3 ).add ( L" turn " ).fixed ( item.rotation [ 0 ], 3 ).add ( L" " ).fixed ( item.rotation [ 1 ], 3 ).add ( L" " ).fixed ( item.rotation [ 2 ], 3 ).add ( L" " ).fixed ( item.rotation [ 3 ], 3 );

				for ( int32_t i = 0; i < row.size ( ); i++ )
					bytes.push ( static_cast < char > ( row.text ( ) [ i ] < 128 ? row.text ( ) [ i ] : '?' ) );

			}

		}

		files::write ( target, bytes.data ( ), bytes.count ( ) );

	} else if ( staple::same_text ( word, L"uvplot" ) ) {

		wchar_t target [ 400 ];
		int32_t set = static_cast < int32_t > ( line.number ( ) );
		float low_u = static_cast < float > ( line.number ( ) );
		float low_v = static_cast < float > ( line.number ( ) );
		float span = static_cast < float > ( line.number ( ) );
		int32_t side = 1024;
		staple::list < uint8_t > image;
		staple::list < uint8_t > png;

		line.next ( target, 400 );
		image.fill ( static_cast < size_t > ( side * side * 4 ), 40 );

		const staple::list < float >& values = assets_model.uv_sets [ staple::clamp ( set, 0, 2 ) ];

		for ( int32_t v = 0; v < assets_model.vertices.count ( ) && static_cast < size_t > ( v ) * 2 + 1 < static_cast < size_t > ( values.count ( ) ); v++ ) {

			float u = ( values [ static_cast < size_t > ( v ) * 2 ] - low_u ) / span;
			float w = ( values [ static_cast < size_t > ( v ) * 2 + 1 ] - low_v ) / span;
			int32_t x = static_cast < int32_t > ( u * static_cast < float > ( side ) );
			int32_t y = static_cast < int32_t > ( w * static_cast < float > ( side ) );

			if ( x < 0 || y < 0 || x >= side || y >= side )
				continue;

			uint8_t shade [ 4 ] = { 200, 200, 200, 255 };
			const formats::model_vertex& vertex = assets_model.vertices [ static_cast < size_t > ( v ) ];

			if ( assets_skin_info.format == 9 && !assets_skin_pixels.empty ( ) ) {

				int32_t tx = staple::clamp ( static_cast < int32_t > ( ( vertex.uv [ 0 ] - math::floor ( vertex.uv [ 0 ] ) ) * static_cast < float > ( assets_skin_info.width ) ), 0, assets_skin_info.width - 1 );
				int32_t ty = staple::clamp ( static_cast < int32_t > ( ( vertex.uv [ 1 ] - math::floor ( vertex.uv [ 1 ] ) ) * static_cast < float > ( assets_skin_info.height ) ), 0, assets_skin_info.height - 1 );

				for ( int32_t c = 0; c < 3; c++ )
					shade [ c ] = assets_skin_pixels [ ( static_cast < size_t > ( ty ) * static_cast < size_t > ( assets_skin_info.width ) + static_cast < size_t > ( tx ) ) * 4 + static_cast < size_t > ( c ) ];

			}

			for ( int32_t c = 0; c < 4; c++ )
				image [ ( static_cast < size_t > ( y ) * static_cast < size_t > ( side ) + static_cast < size_t > ( x ) ) * 4 + static_cast < size_t > ( c ) ] = shade [ c ];

		}

		for ( const stage::sticker_slot& slot : assets_sticker_slots ) {

			int32_t x = static_cast < int32_t > ( ( slot.offset [ 0 ] + sticker_space_origin - low_u ) / span * static_cast < float > ( side ) );
			int32_t y = static_cast < int32_t > ( ( slot.offset [ 1 ] + sticker_space_origin - low_v ) / span * static_cast < float > ( side ) );

			for ( int32_t d = -6; d <= 6; d++ ) {

				int32_t points [ 2 ] [ 2 ] = { { x + d, y }, { x, y + d } };

				for ( auto& point : points )
					if ( point [ 0 ] >= 0 && point [ 1 ] >= 0 && point [ 0 ] < side && point [ 1 ] < side ) {

						uint8_t* to = image.data ( ) + ( static_cast < size_t > ( point [ 1 ] ) * static_cast < size_t > ( side ) + static_cast < size_t > ( point [ 0 ] ) ) * 4;

						to [ 0 ] = 0;
						to [ 1 ] = 0;
						to [ 2 ] = 255;
						to [ 3 ] = 255;

					}

			}

		}

		optics::encode_png ( image.data ( ), side, side, png );
		files::write ( target, reinterpret_cast < const char* > ( png.data ( ) ), png.count ( ) );

	} else if ( staple::same_text ( word, L"stickerpng" ) ) {

		wchar_t name [ 200 ];
		wchar_t target [ 400 ];
		staple::writer path;
		staple::writer color;
		staple::list < uint8_t > bytes;
		staple::list < uint8_t > png;
		sticker_image image;
		staple::writer report;
		staple::list < char > text;
		int32_t histogram [ 4 ] = { };

		line.next ( name, 200 );
		line.next ( target, 400 );
		assets_load_catalog ( );

		for ( const formats::sticker_kit& kit : assets_catalog.stickers )
			if ( staple::same_text ( kit.name.get ( ), name ) )
				sticker_material_path ( kit.material.get ( ), path );

		if ( staple::find_folded ( name, L"/" ) >= 0 )
			color.add ( name );
		else if ( !path.size ( ) || !assets_read_any ( path.text ( ), bytes ) || !sticker_texture ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), color ) )
			color.clear ( );

		if ( color.size ( ) && assets_texture_bgra ( color.text ( ), sticker_texture_limit, image.pixels, image.width, image.height ) ) {

			for ( int32_t i = 3; i < image.pixels.count ( ); i += 4 )
				histogram [ image.pixels [ static_cast < size_t > ( i ) ] / 64 ]++;

			optics::encode_png ( image.pixels.data ( ), image.width, image.height, png );
			files::write ( target, reinterpret_cast < const char* > ( png.data ( ) ), png.count ( ) );

		}

		report.add ( L"alpha 0-63 " ).number ( histogram [ 0 ] ).add ( L" 64-127 " ).number ( histogram [ 1 ] ).add ( L" 128-191 " ).number ( histogram [ 2 ] ).add ( L" 192-255 " ).number ( histogram [ 3 ] );

		for ( int32_t i = 0; i < report.size ( ); i++ )
			text.push ( static_cast < char > ( report.text ( ) [ i ] ) );

		staple::writer report_path;

		report_path.add ( target ).add ( L".txt" );
		files::write ( report_path.text ( ), text.data ( ), text.count ( ) );

	} else if ( staple::same_text ( word, L"skinpng" ) ) {

		wchar_t target [ 400 ];
		staple::list < uint8_t > png;

		line.next ( target, 400 );

		if ( !assets_skin_pixels.empty ( ) && assets_skin_info.format == 9 ) {

			staple::list < uint8_t > opaque;

			opaque.resize_raw ( assets_skin_pixels.count ( ) );

			for ( int32_t i = 0; i < assets_skin_pixels.count ( ); i++ )
				opaque [ static_cast < size_t > ( i ) ] = ( i & 3 ) == 3 ? 255 : assets_skin_pixels [ static_cast < size_t > ( i ) ];

			optics::encode_png ( opaque.data ( ), assets_skin_info.width, assets_skin_info.height, png );
			files::write ( target, reinterpret_cast < const char* > ( png.data ( ) ), png.count ( ) );

		}

	} else if ( staple::same_text ( word, L"sticker" ) ) {

		wchar_t slot_text [ 16 ];
		wchar_t name [ 200 ];
		int64_t slot = 0;

		line.next ( slot_text, 16 );
		line.next ( name, 200 );
		assets_load_catalog ( );

		int64_t wanted = slot;

		if ( staple::parse_integer ( slot_text, wanted ) ) {

			slot = -1;

			for ( int32_t s = 0, shown = 0; s < assets_sticker_slots.count ( ) && slot < 0; s++ )
				if ( assets_sticker_shown ( s ) && shown++ == wanted )
					slot = s;

		}

		if ( slot >= 0 && slot < assets_sticker_choice.count ( ) ) {

			for ( int32_t k = 0; k < assets_catalog.stickers.count ( ); k++ ) {

				if ( staple::same_text ( assets_catalog.stickers [ static_cast < size_t > ( k ) ].name.get ( ), name ) ) {

					assets_sticker_choice [ static_cast < size_t > ( slot ) ] = k;

					break;

				}

			}

			assets_apply_stickers ( );

		}

	} else if ( staple::same_text ( word, L"kilnextract" ) ) {

		staple::writer main_file;
		int32_t count = 0;
		bool done = assets_kiln_extract ( main_file, count );

		assets_note.set ( done ? staple::writer ( ).add ( L"Extracted " ).number ( count ).add ( L" files to " ).add ( main_file.text ( ) ).text ( ) : L"The file could not be extracted for Kiln." );
		log ( done ? link::note::GOOD : link::note::WARN, assets_note.get ( ) );

	} else if ( staple::same_text ( word, L"chosen" ) ) {

		wchar_t target [ 32 ];

		line.next ( target, 32 );

		while ( line.cursor && *line.cursor == L' ' )
			line.cursor++;

		assets_pick_target = staple::same_text ( target, L"export" ) ? pick_export : ( staple::same_text ( target, L"pack" ) ? pick_pack : ( staple::same_text ( target, L"kiln" ) ? pick_kiln : pick_none ) );
		path_chosen ( line.cursor ? line.cursor : L"" );

	} else if ( staple::same_text ( word, L"mapreport" ) ) {

		wchar_t target [ 400 ];
		staple::writer report;
		staple::list < char > bytes;
		auto flush = [ & ] ( ) {

			for ( int32_t i = 0; i < report.size ( ); i++ )
				bytes.push ( static_cast < char > ( report.text ( ) [ i ] < 128 ? report.text ( ) [ i ] : '?' ) );

			report.clear ( );

		};

		line.next ( target, 400 );
		report.add ( L"map " ).add ( assets_map.name.get ( ) ).add ( L" objects " ).number ( assets_map.objects.count ( ) ).add ( L" loaded " ).number ( assets_map_loaded ).add ( L" missing " ).number ( assets_map_missing ).add ( L" entities " ).number ( assets_map.entities ).add ( L" sky " ).add ( assets_map.sky.get ( ) ).add ( L" parts " ).number ( assets_model.parts.count ( ) ).add ( L" triangles " ).number ( assets_model.indices.count ( ) / 3 ).add ( L" seconds " ).fixed ( assets_map_seconds, 2 ).add ( L" companion " ).add ( assets_companion_path.get ( ) ).add ( L"\r\n" );

		flush ( );

		for ( const model_texture& item : assets_model_textures ) {

			report.add ( item.pixels.empty ( ) ? L"NOCOLOR " : L"color " ).number ( item.width ).add ( L"x" ).number ( item.height ).add ( L" flags " ).number ( item.flags ).add ( L" " ).add ( item.material.get ( ) ).add ( L"\r\n" );
			flush ( );

		}

		for ( int32_t p = 0; p < assets_model.parts.count ( ) && p < assets_map_owner.count ( ); p++ ) {

			const formats::map_object& object = assets_map.objects [ static_cast < size_t > ( assets_map_owner [ static_cast < size_t > ( p ) ] ) ];

			report.add ( L"part " ).number ( p ).add ( L" kind " ).number ( static_cast < int32_t > ( object.kind ) ).add ( L" tris " ).number ( assets_model.parts [ static_cast < size_t > ( p ) ].index_count / 3 ).add ( L" " ).add ( assets_model.parts [ static_cast < size_t > ( p ) ].material.get ( ) ).add ( L" <- " ).add ( object.model.get ( ) ).add ( L"\r\n" );
			flush ( );

		}

		staple::list < uint8_t > drawn;

		drawn.fill ( static_cast < size_t > ( assets_map.objects.count ( ) ), 0 );

		for ( int32_t owner_index : assets_map_owner )
			drawn [ static_cast < size_t > ( owner_index ) ] = 1;

		for ( int32_t o = 0; o < assets_map.objects.count ( ); o++ ) {

			if ( drawn [ static_cast < size_t > ( o ) ] )
				continue;

			staple::writer path;
			staple::list < uint8_t > probe;

			formats::resource_path ( assets_map.objects [ static_cast < size_t > ( o ) ].model.get ( ), path );
			report.add ( L"undrawn kind " ).number ( static_cast < int32_t > ( assets_map.objects [ static_cast < size_t > ( o ) ].kind ) ).add ( assets_read_any ( path.text ( ), probe ) ? L" found " : L" absent " ).add ( assets_map.objects [ static_cast < size_t > ( o ) ].label.get ( ) ).add ( L" " ).add ( path.text ( ) ).add ( L"\r\n" );
			flush ( );

		}

		files::write ( target, bytes.data ( ), bytes.count ( ) );

	}
	else
		return false;

	return true;

}

int32_t browser::browser::self_test ( wchar_t* report, int32_t room ) {

#ifdef SOURCERER_HARNESS

	int32_t failed = formats::assets_self_test ( report, room );
	const wchar_t* named = owner ? owner->argument ( L"--test-archive" ) : nullptr;
	const wchar_t* path = named ? named : harness::cs2_archive;
	staple::writer notes;
	int32_t passed = 0;
	int32_t length = staple::text_length ( report );

	if ( machine::exists ( path ) ) {

		int32_t more = harness::archive_self_test ( path, notes, passed );

		notes.add ( L"archive: " ).number ( passed ).add ( L" passed, " ).number ( more ).add ( L" failed" );
		failed += more;

	} else
		notes.add ( L"archive: skipped, the CS2 archive is not on this machine" );

	for ( int32_t i = 0; i < notes.size ( ) && length + 2 < room; i++ ) {

		if ( !i )
			report [ length++ ] = L'\n';

		report [ length++ ] = notes.text ( ) [ i ];

	}

	report [ length ] = 0;

	return failed;

#else

	if ( room > 0 )
		report [ 0 ] = 0;

	return 0;

#endif

}

bool browser::browser::harness ( ) {

#ifdef SOURCERER_HARNESS

	return owner && ( harness::content_mode ( *owner ) || harness::assets_mode ( *owner ) );

#else

	return false;

#endif

}

void* browser::browser::service ( const wchar_t* name ) {

	return staple::same_text ( name, services::archive_name ) ? static_cast < services::archive_access* > ( this ) : nullptr;

}

const formats::asset_archive* browser::browser::archive ( ) const {

	return &assets_archive;

}

int32_t browser::browser::find ( const wchar_t* path ) {

	return assets_find_entry ( path );

}

bool browser::browser::extract ( int32_t entry, staple::list < uint8_t >& out ) {

	return entry >= 0 && entry < assets_archive.entries.count ( ) && formats::extract_asset ( assets_archive, entry, out );

}

int32_t browser::browser::picked ( ) const {

	return assets_pick;

}

bool browser::browser::read_map ( const wchar_t* texture, model_map& out ) {

	return assets_read_map ( texture, out );

}

bool browser::browser::read_bytes ( const wchar_t* path, staple::list < uint8_t >& out ) {

	services::model_editing* models = owner ? static_cast < services::model_editing* > ( owner->service ( services::model_editor_name ) ) : nullptr;

	if ( models && models->edited_model ( path, out ) )
		return true;

	return assets_read_any ( path, out );

}

void browser::browser::render_scene ( ) {

	if ( !scene_wanted )
		return;

	scene_wanted = false;
	sync ( );

	stage::scene_frame frame;

	for ( int32_t i = 0; i < 16; i++ )
		frame.matrix [ i ] = scene_matrix [ i ];

	for ( int32_t i = 0; i < 3; i++ ) {

		frame.eye [ i ] = scene_eye [ i ];
		frame.light [ i ] = scene_light [ i ];

	}

	frame.width = scene_width;
	frame.height = scene_height;

	if ( assets_has_particles ) {

		if ( assets_fx_drawn ) {

			assets_stage.uploaded = -1;
			assets_fx_stage.uploaded = -1;
			assets_fx_drawn = false;

		}

		assets_stage.render ( assets_particles, assets_player, assets_camera, frame, ink ( tone::SUNKEN ) );

		return;

	}

	if ( !assets_has_model )
		return;

	if ( gpu->scene_claim ( this ) ) {

		assets_model_uploaded = -1;
		assets_textures_uploaded = -1;
		assets_skin_uploaded = -1;
		assets_overlay_uploaded = -1;
		assets_fx_stage.uploaded = -1;

	}

	gpu->scene_show_mesh ( true );

	bool fresh_model = assets_model_uploaded != assets_model_revision;

	if ( fresh_model ) {

		staple::list < float > packed;

		packed.reserve ( static_cast < size_t > ( assets_model.vertices.count ( ) ) * 8 );

		for ( const formats::model_vertex& vertex : assets_model.vertices ) {

			for ( int32_t i = 0; i < 3; i++ )
				packed.push ( vertex.position [ i ] );

			for ( int32_t i = 0; i < 3; i++ )
				packed.push ( vertex.normal [ i ] );

			packed.push ( vertex.uv [ 0 ] );
			packed.push ( vertex.uv [ 1 ] );

		}

		gpu->scene_mesh ( packed.data ( ), assets_model.vertices.count ( ), assets_model.indices.data ( ), assets_model.indices.count ( ) );
		assets_model_uploaded = assets_model_revision;
		assets_anim_frame = assets_anim >= 0 ? -2 : assets_anim_frame;
		assets_hold_frame = -1;

	}

	assets_step_animation ( );

	staple::list < int32_t > parts;

	assets_model_parts ( parts );

	if ( assets_textures_uploaded != assets_textures_revision ) {

		bool whole = fresh_model || assets_textures_uploaded < 0 || assets_slots_sent > assets_model_textures.count ( );
		int32_t first = whole ? 0 : assets_slots_sent;
		int32_t last = whole ? link::scene_material_slots - 1 : staple::min ( assets_model_textures.count ( ), link::scene_material_slots - 1 );

		for ( int32_t slot = first; slot < last; slot++ ) {

			int32_t base_slot = slot * link::scene_map_count;
			const model_texture* item = slot < assets_model_textures.count ( ) ? &assets_model_textures [ static_cast < size_t > ( slot ) ] : nullptr;

			if ( item && !item->pixels.empty ( ) )
				gpu->scene_texture ( base_slot, item->pixels.data ( ), item->width, item->height, item->format );
			else
				gpu->scene_texture ( base_slot, nullptr, 0, 0, 0 );

			stage::send_maps ( *gpu, slot, item );
			gpu->scene_material_flags ( slot, item ? item->flags : 0 );

		}

		assets_slots_sent = assets_model_textures.count ( );
		assets_textures_uploaded = assets_textures_revision;

	}

	if ( assets_skin_uploaded != assets_skin_revision ) {

		int32_t skin_slot = ( link::scene_material_slots - 1 ) * link::scene_map_count;

		if ( !assets_skin_pixels.empty ( ) )
			gpu->scene_texture ( skin_slot, assets_skin_pixels.data ( ), assets_skin_info.width, assets_skin_info.height, assets_skin_info.format );
		else
			gpu->scene_texture ( skin_slot, nullptr, 0, 0, 0 );

		const model_texture* source = nullptr;

		for ( const model_texture& item : assets_model_textures )
			if ( !source && !assets_paint_folder.empty ( ) && staple::contains_folded ( item.material.get ( ), assets_paint_folder.get ( ) ) )
				source = &item;

		stage::send_maps ( *gpu, link::scene_material_slots - 1, source );
		assets_skin_source = source ? static_cast < int32_t > ( source - assets_model_textures.data ( ) ) : -1;
		gpu->scene_material_flags ( link::scene_material_slots - 1, ( source ? source->flags : 0 ) | ( assets_sticker_fx ? link::scene_flag_sticker_effects : 0 ) );
		gpu->scene_holo ( assets_holo_palette );
		assets_skin_uploaded = assets_skin_revision;

	}

	if ( assets_overlay_uploaded != assets_overlay_revision ) {

		staple::list < float > lines;

		assets_build_overlay ( lines );
		gpu->scene_lines ( lines.data ( ), lines.count ( ) / 8 );
		assets_overlay_uploaded = assets_overlay_revision;

	}

	float illum_time = static_cast < float > ( clock - static_cast < double > ( static_cast < int64_t > ( clock / stage::illum_wrap_seconds ) ) * stage::illum_wrap_seconds );
	int32_t illum_last = staple::min ( assets_model_textures.count ( ), link::scene_material_slots - 1 );
	bool glowing = false;

	for ( int32_t slot = 0; slot < illum_last; slot++ )
		glowing = stage::send_illum ( *gpu, slot, &assets_model_textures [ static_cast < size_t > ( slot ) ], illum_time ) || glowing;

	const model_texture* skin_source = assets_skin_source >= 0 && assets_skin_source < assets_model_textures.count ( ) ? &assets_model_textures [ static_cast < size_t > ( assets_skin_source ) ] : nullptr;

	glowing = stage::send_illum ( *gpu, link::scene_material_slots - 1, skin_source, illum_time ) || glowing;

	staple::list < float > fx_vertices;
	staple::list < int32_t > fx_batches;

	if ( assets_fx_build ( fx_vertices, fx_batches ) ) {

		if ( !assets_fx_drawn ) {

			assets_fx_stage.uploaded = -1;
			assets_stage.uploaded = -1;
			assets_fx_drawn = true;

		}

		assets_fx_stage.upload_textures ( );
		glowing = true;

	}

	gpu->particle_upload ( fx_vertices.data ( ), fx_vertices.count ( ) / formats::particle_vertex_floats, fx_batches.data ( ), fx_batches.count ( ) / formats::particle_batch_ints );

	if ( glowing )
		redraw ( 2 );

	gpu->scene_parts ( parts.data ( ), parts.count ( ) / 3 );

	optics::color background = assets_is_map && assets_map_has_sky ? assets_map_sky : ink ( tone::SUNKEN );
	float floor_center [ 3 ] = { ( assets_model.low [ 0 ] + assets_model.high [ 0 ] ) * 0.5f, assets_model.low [ 1 ] - 0.01f, ( assets_model.low [ 2 ] + assets_model.high [ 2 ] ) * 0.5f };
	float reach = staple::max ( assets_model.high [ 0 ] - assets_model.low [ 0 ], assets_model.high [ 2 ] - assets_model.low [ 2 ] );
	bool staged = assets_stage_on && !assets_is_map;

	if ( assets_shot_wanted ) {

		assets_shot_wanted = false;
		assets_save_shot ( staged, floor_center, reach * showroom_floor_reach, background );

	}

	gpu->scene_stage ( staged, floor_center, reach * showroom_floor_reach, background, false );
	gpu->scene_render ( scene_matrix, scene_light, scene_eye, scene_width, scene_height, background );

}

link::tool* browser::create ( uint32_t version ) {

	return version == link::api_version ? new browser ( ) : nullptr;

}