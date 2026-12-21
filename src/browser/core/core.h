#pragma once

#include "frame/toolkit/kit.h"
#include "browser/common/stage/stage.h"
#include "browser/common/model_scene/model_scene.h"
#include "browser/common/markup/markup.h"
#include "browser/common/layout/layout.h"
#include "browser/common/services/services.h"
#include "frame/status/status.h"
#include "decoders/images/images.h"
#include "formats/model/model.h"
#include "formats/decode/decode.h"
#include "formats/vmdl/vmdl.h"
#include "formats/map_world/map_world.h"
#include "formats/source2/source2.h"
#include "formats/resource/resource.h"
#include "formats/texture/texture.h"
#include "formats/vtf/vtf.h"
#include "formats/vmt/vmt.h"
#include "formats/mdl/mdl.h"
#include "formats/items/items.h"
#include "formats/anim/anim.h"
#include "formats/nm_clip/nm_clip.h"
#include "formats/vmat/vmat.h"
#include "formats/audio/vsnd/vsnd.h"
#include "formats/audio/events/events.h"
#include "formats/audio/mix/mix.h"
#include "formats/search/search.h"
#include "machine/threads/threads.h"
#include "formats/panorama/panorama.h"
#include "formats/particle_sim/particle_sim.h"
#include "machine/audio/audio.h"
#include "optics/camera/camera.h"

namespace browser {

	using link::tone;
	using link::field;
	using link::scroller;
	using link::widget;
	using stage::model_map;
	using stage::model_texture;
	using stage::particle_player;

	namespace metric = frame::metric;

	struct sticker_image;

	class browser : public link::kit, public link::tool, public services::archive_access {

	public:

		struct archive_tab {
	
			formats::asset_archive archive;
			staple::text path;
			staple::list < int32_t > order;
			staple::list < staple::text > open_folders;
			staple::list < uint8_t > status;
			int32_t pick = -1;
			link::scroller scroll;
	
		};

		struct asset_row {
	
			int32_t entry = -1;
			int32_t depth = 0;
			staple::text label;
			staple::text folder;
			bool open = false;
			int32_t line = -1;

		};

		struct content_job;

		struct content_worker {

			content_job* job = nullptr;
			staple::list < int32_t > seen;

		};

		struct content_job {

			const formats::asset_archive* archive = nullptr;
			formats::content_index* index = nullptr;
			const wchar_t* within = nullptr;
			machine::lock lock;
			staple::list < formats::content_part > parts;
			staple::list < content_worker > workers;
			void* master = nullptr;
			volatile int32_t cancel = 0;
			volatile int32_t done = 0;
			volatile int32_t next = 0;
			volatile int32_t ready = 0;
			int32_t total = 0;
			double started = 0.0;
			double seconds = 0.0;

		};

		struct event_voice {

			staple::text event;
			staple::text file;
			int32_t sound = -1;
			float gain = 1.0f;
			float pitch = 1.0f;
			float delay = 0.0f;

		};

		struct edited_file {

			staple::text archive;
			staple::text path;
			staple::list < uint8_t > bytes;

		};

		struct edit_step {

			staple::list < wchar_t > text;
			int32_t caret = 0;
			int32_t anchor = 0;

		};

		const link::about& describe ( ) const override;

		void attach ( link::host& owner_host ) override;

		void detach ( ) override;

		int32_t command_count ( ) const override;

		const link::command_info* command ( int32_t index ) const override;

		void run ( int32_t index ) override;

		void draw ( math::rect area ) override;

		bool alone ( ) const override;

		bool fullscreen ( ) const override;

		void draw_fullscreen ( math::rect area ) override;

		bool wants_scene ( ) const override;

		void lost_device ( ) override;

		bool key ( uint32_t code ) override;

		bool typed ( wchar_t value ) override;

		void path_chosen ( const wchar_t* path ) override;

		double wake ( double now ) const override;

		bool claims ( const wchar_t* path ) const override;

		bool open ( const wchar_t* path ) override;

		bool script ( const wchar_t* word, const wchar_t* rest ) override;

		int32_t self_test ( wchar_t* report, int32_t room ) override;

		bool harness ( ) override;

		void* service ( const wchar_t* name ) override;

		const formats::asset_archive* archive ( ) const override;

		int32_t find ( const wchar_t* path ) override;

		bool extract ( int32_t entry, staple::list < uint8_t >& out ) override;

		int32_t picked ( ) const override;

		bool read_map ( const wchar_t* texture, model_map& out ) override;

		bool read_bytes ( const wchar_t* path, staple::list < uint8_t >& out ) override;

		void assets_capture ( const wchar_t* path, int32_t index );

		void assets_capture_entry ( const wchar_t* path, const wchar_t* entry );

		void assets_capture_skin ( const wchar_t* name );

		void assets_open_picked ( const wchar_t* path );

		void assets_export_gltf ( );

		void draw_assets ( math::rect area );

		void assets_open ( const wchar_t* path );

		void assets_refilter ( );

		void assets_toggle_folder ( const wchar_t* folder );

		void assets_select ( int32_t index );

		void assets_export ( bool everything );

		void assets_command ( const wchar_t* rest );

		void draw_assets_preview ( math::rect area );

		void draw_assets_model ( math::rect body );

		void draw_assets_tool ( math::rect area );

		void draw_texture_view ( math::rect body );

		void draw_material_view ( math::rect body );

		void assets_load_material_view ( );

		void assets_material_preview ( const formats::vmt_material& vmt );

		void assets_load_texture_view ( );

		void assets_picture_texture ( const decoders::picture& picture );

		void assets_decode_texture ( );

		void assets_texture_display ( );

		void assets_export_texture ( );

		int32_t assets_tex_mips ( ) const;

		int32_t assets_tex_level_width ( int32_t mip ) const;

		int32_t assets_tex_level_height ( int32_t mip ) const;

		int32_t assets_tex_surfaces ( ) const;

		void assets_tex_surface_label ( staple::writer& out ) const;

		void assets_tex_describe ( staple::writer& out ) const;

		void assets_load_sound_view ( );

		void assets_sound_wave ( );

		void assets_sound_play ( int64_t from );

		void assets_sound_stop ( );

		int64_t assets_sound_position ( );

		void assets_export_sound ( );

		void draw_sound_view ( math::rect body );

		void draw_sound_lanes ( math::rect view, int64_t& position, bool& playing );

		bool assets_load_events_view ( );

		void assets_events_refilter ( );

		void assets_event_pick ( int32_t event );

		bool assets_event_find ( const wchar_t* name, formats::sound_event& out );

		void assets_event_foreign_load ( );

		void assets_event_resolve ( const formats::sound_event& source, formats::sound_event& out );

		bool assets_event_decode ( const wchar_t* file, formats::sound_pcm& out, formats::vsnd_info& info, staple::list < uint8_t >& raw );

		void assets_event_gather ( const formats::sound_event& event, float delay, int32_t depth, staple::list < formats::sound_pcm >& sounds );

		bool assets_event_mix ( );

		void assets_event_play ( );

		void assets_event_open_child ( const wchar_t* name );

		int32_t assets_event_export_one ( int32_t event );

		void assets_events_export_start ( );

		void assets_events_export_step ( );

		void draw_events_view ( math::rect body );

		void assets_index_start ( );

		void assets_index_stop ( );

		bool assets_index_ready ( ) const;

		bool assets_indexing ( ) const;

		int32_t assets_index_percent ( ) const;

		void assets_index_poll ( );

		void assets_show_match ( );

		int32_t assets_uses_count ( ) const;

		int32_t assets_users_count ( int32_t entry ) const;

		bool assets_load_source_view ( int32_t index );

		bool assets_load_particles ( int32_t index );

		void draw_particle_view ( math::rect body );

		void draw_particle_panel ( math::rect area );

		void assets_export_source ( );

		void draw_source_view ( math::rect body );

		void draw_pack_bar ( math::rect bar );

		void assets_pack_folder ( );

		bool assets_kiln_file ( staple::writer& out ) const;

		void assets_kiln_setup ( );

		void assets_kiln_save ( );

		bool assets_kiln_target ( ) const;

		bool assets_kiln_extract ( staple::writer& main_file, int32_t& count );

		void assets_open_in_kiln ( );

		bool assets_can_edit ( ) const;

		void assets_edit_begin ( );

		void assets_edit_close ( bool keep );

		void assets_edit_relines ( );

		void assets_edit_remember ( bool typing );

		void assets_edit_restore ( bool redo );

		void assets_edit_insert ( const wchar_t* text, int32_t count );

		void assets_edit_erase ( int32_t from, int32_t to );

		int32_t assets_edit_line_of ( int32_t at ) const;

		int32_t assets_edit_line_end ( int32_t line ) const;

		int32_t assets_edit_column_of ( int32_t at ) const;

		int32_t assets_edit_at_column ( int32_t line, int32_t column ) const;

		void assets_edit_move ( int32_t to, bool extend );

		bool assets_edit_key ( uint32_t code );

		void assets_edit_copy ( bool cut );

		void assets_edit_paste ( );

		bool assets_edit_commit ( staple::list < uint8_t >& out );

		void assets_edit_save ( );

		void assets_repack ( );

		void assets_drop_written ( const wchar_t* base );

		void draw_source_editor ( math::rect body );

		void draw_assets_inspector ( math::rect body, bool viewer );

		void draw_inspect_blocks ( math::rect body );

		void draw_inspect_data ( math::rect body );

		void draw_inspect_references ( math::rect body );

		void draw_inspect_hex ( math::rect body );

		void assets_load_resource ( );

		void assets_pick_block ( int32_t block );

		void assets_kv3_collect ( int32_t node, int32_t depth, int32_t slot );

		void assets_kv3_refresh ( );

		void assets_reveal ( int32_t index );

		void assets_open_reference ( const wchar_t* name );

		void show_assets ( );

		void assets_resort ( );

		void assets_stash_tab ( );

		void assets_open_nested ( int32_t index );

		void assets_adopt ( formats::asset_archive& made, const wchar_t* path, bool remember );

		void assets_restore_tab ( int32_t index );

		void assets_switch_tab ( int32_t index );

		void assets_close_tab ( int32_t index );

		void draw_assets_tabs ( math::rect area );

		bool assets_filter_match ( const wchar_t* path ) const;

		void assets_verify_start ( );

		void assets_verify_step ( );

		void assets_sort_by ( formats::sort_key key );

		void assets_sort_head ( math::rect area, const wchar_t* label, formats::sort_key key, bool right_aligned );

		void render_scene ( ) override;

		void assets_load_model ( int32_t index );

		bool assets_read_any ( const wchar_t* path, staple::list < uint8_t >& out );

		bool assets_open_file ( const wchar_t* path, formats::asset_archive& made );

		bool assets_mount ( const wchar_t* path );

		void assets_open_companion ( );

		bool assets_load_map ( int32_t index );

		void assets_map_build ( );

		int32_t assets_map_pick ( math::rect view, math::vec2 at );

		void assets_map_open_picked ( );

		void draw_map_bar ( math::rect bar, float x, float right );
		void assets_load_studio_model ( int32_t index );

		void assets_load_bsp_preview ( int32_t index );

		void assets_resolve_studio ( formats::model_mesh& mesh, const formats::studio_info& info );

		bool assets_load_texture ( const wchar_t* material );

		void assets_pick_skin ( int32_t skin );

		int32_t assets_find_entry ( const wchar_t* path );

		void assets_frame_model ( );

		bool assets_read_material ( const wchar_t* material, model_texture& out );

		bool assets_read_map ( const wchar_t* texture, model_map& out );

		bool assets_read_vtf_map ( const wchar_t* texture, model_map& out );

		bool assets_texture_png ( const wchar_t* texture, int32_t kind, staple::list < uint8_t >& png );

		int32_t assets_material_slot ( const wchar_t* material );

		const wchar_t* assets_part_material ( const formats::model_part& part ) const;

		void assets_model_parts ( staple::list < int32_t >& triples );

		void assets_parse_body_groups ( );

		void assets_load_catalog ( );

		void assets_step_animation ( );

		void assets_collect_skins ( int32_t index );

		void assets_build_overlay ( staple::list < float >& lines );

		void draw_model_panel ( math::rect area );


		stage::particle_stage assets_stage;
		layout::dock assets_dock;
		int32_t assets_preview_pane = -1;

		void assets_layout_setup ( );

		void assets_layout_save ( );

		bool assets_layout_file ( staple::writer& out ) const;
		frame::status_line assets_note;
		bool assets_alone = false;
	
	
	
	
		staple::list < model_texture > assets_model_textures;
		int32_t assets_textures_revision = 0;
		int32_t assets_textures_uploaded = -1;
		int32_t assets_skin_source = -1;
		int32_t assets_model_lod = 0;
		uint64_t assets_model_groups = ~0ull;
		int32_t assets_material_group = 0;
		staple::text assets_paint_folder;
		staple::text assets_model_twin;
		bool assets_model_stand_in = false;
		formats::map_world assets_map;
		bool assets_is_map = false;
		staple::list < int32_t > assets_map_owner;
		formats::asset_archive assets_companion;
		staple::text assets_companion_path;
		int32_t assets_map_picked = -1;
		int32_t assets_map_missing = 0;
		int32_t assets_map_loaded = 0;
		double assets_map_seconds = 0.0;
		int32_t assets_slots_sent = 0;
		optics::color assets_map_sky;
		bool assets_map_has_sky = false;
		bool assets_map_focused = false;
		float assets_map_focus [ 6 ] = { };

		void assets_map_read_sky ( );

		bool assets_exists_any ( const wchar_t* path );

		bool assets_load_bsp_map ( int32_t index );

		bool assets_studio_mesh ( const wchar_t* path, formats::model_mesh& out );

		void assets_map_adopt ( formats::model_mesh& combined );

		void assets_map_visible ( formats::model_mesh& out );

		void assets_save_shot ( bool staged, const float* floor_center, float floor_half, optics::color background );

		void draw_showroom_panel ( float left, float right, float& y );

		bool assets_texture_bgra ( const wchar_t* texture, int32_t cap, staple::list < uint8_t >& bgra, int32_t& width, int32_t& height );

		bool assets_compose_skin ( const wchar_t* paint );

		void draw_finish_panel ( float left, float right, float& y );

		int32_t assets_finish_style = 0;
		int32_t assets_finish_seed = 0;
		float assets_finish_wear = 0.0f;
		bool assets_finish_dirty = false;
		double assets_finish_clock = 0.0;
		float assets_finish_low = 0.0f;
		float assets_finish_high = 1.0f;
		link::field assets_seed_field;
		uint32_t assets_seed_revision = 0;
		const wchar_t* assets_sticker_target ( );

		bool assets_sticker_shown ( int32_t slot );

		bool assets_stickers_used ( );

		void assets_bake_sticker ( const stage::sticker_slot& slot, const sticker_image& image, float wear, const sticker_image* mask, int32_t effect );

		bool assets_sticker_fx = false;
		float assets_holo_palette [ 32 ] = { };

		staple::list < float > assets_sticker_wear;
		bool assets_sticker_dirty = false;
		double assets_sticker_clock = 0.0;

		void assets_apply_stickers ( );

		void draw_stickers_panel ( float left, float right, float& y );

		void assets_find_stickers ( );

		staple::list < stage::sticker_slot > assets_sticker_slots;
		staple::list < stage::charm_anchor > assets_charm_anchors;
		staple::list < int32_t > assets_sticker_choice;
		staple::list < int32_t > assets_sticker_matches;
		int32_t assets_sticker_slot = 0;
		link::field assets_sticker_field;
		uint32_t assets_sticker_field_revision = 0xFFFFFFFFu;

		bool assets_charm_point ( float* point, int32_t& bone );

		void assets_attach_charm ( );

		void draw_charms_panel ( float left, float right, float& y );

		void assets_find_charms ( );

		bool assets_hold_ready ( );

		void assets_hold_collect ( );

		bool assets_hold_load_clip ( int32_t entry );

		void assets_hold_pick_move ( int32_t move );

		int32_t assets_hold_find ( int32_t move );

		void assets_hold_load_upper ( );

		void assets_hold_set_weapon ( int32_t entry );

		void assets_hold_attach_weapon ( );

		void assets_hold_step ( double elapsed );

		void assets_hold_stop ( );

		bool assets_fx_set ( int32_t entry );

		int32_t assets_fx_pack_effect ( int32_t weapon );

		void assets_fx_collect_points ( );

		bool assets_fx_build ( staple::list < float >& vertices, staple::list < int32_t >& batches );

		void assets_find_fx ( );

		void draw_hold_panel ( float left, float right, float& y );

		void draw_hold_fx ( float left, float right, float& y );

		void assets_find_hold ( );

		bool assets_hold_active = false;
		bool assets_hold_playing = true;
		bool assets_hold_travel = false;
		bool assets_hold_relaxed = false;
		formats::nm_clip assets_hold_upper;
		staple::list < bool > assets_hold_upper_mask;
		float assets_hold_velocity [ 2 ] = { };
		int32_t assets_hold_root = -1;
		double assets_hold_time = 0.0;
		int32_t assets_hold_frame = -1;
		float assets_hold_amount = -1.0f;
		int32_t assets_hold_clip_entry = -1;
		int32_t assets_hold_move = -1;
		int32_t assets_hold_weapon = -1;
		int32_t assets_hold_bone = -1;
		float assets_hold_bind [ 16 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
		int32_t assets_hold_hand = -1;
		int32_t assets_hold_vertex_start = -1;
		int32_t assets_hold_index_start = -1;
		int32_t assets_hold_part_start = -1;
		formats::nm_clip assets_hold_clip;
		formats::nm_skeleton assets_hold_skeleton;
		formats::nm_skeleton assets_hold_weapon_skeleton;
		staple::list < int32_t > assets_hold_map;
		staple::list < int32_t > assets_hold_weapons;
		staple::list < int32_t > assets_hold_clips;
		staple::list < int32_t > assets_hold_weapon_matches;
		staple::list < int32_t > assets_hold_clip_matches;
		link::field assets_hold_weapon_field;
		link::field assets_hold_clip_field;
		uint32_t assets_hold_weapon_revision = 0xFFFFFFFFu;
		uint32_t assets_hold_clip_revision = 0xFFFFFFFFu;
		bool assets_hold_collected = false;
		int32_t assets_fx_entry = -1;
		formats::particle_scene assets_fx_scene;
		stage::particle_stage assets_fx_stage;
		double assets_fx_clock = 0.0;
		float assets_fx_carry = 0.0f;
		uint32_t assets_fx_random = 0x2545F491u;
		staple::list < int32_t > assets_fx_points;
		int32_t assets_fx_points_model = -1;
		int32_t assets_fx_points_textures = -1;
		staple::list < int32_t > assets_fx_effects;
		staple::list < int32_t > assets_fx_matches;
		link::field assets_fx_field;
		uint32_t assets_fx_revision = 0xFFFFFFFFu;
		int32_t assets_fx_listed = -1;
		bool assets_fx_drawn = false;

		void assets_charm_swing ( staple::list < float >& packed, double elapsed );

		bool assets_charm_place ( math::rect view, math::vec2 at );

		formats::model_attachment assets_charm_spot;
		bool assets_charm_custom = false;
		bool assets_charm_placing = false;
		int32_t assets_charm_bone = -1;
		formats::model_attachment assets_charm_used;
		staple::list < float > assets_charm_shape;
		staple::list < float > assets_skinned_packed;
		float assets_charm_angle [ 2 ] = { };
		float assets_charm_spin [ 2 ] = { };
		float assets_charm_last [ 3 ] = { };
		float assets_charm_velocity [ 3 ] = { };
		bool assets_charm_moving = false;
		int32_t assets_charm_packed_revision = -1;
		float assets_anim_amount = 0.0f;
		float assets_charm_yaw_seen = 0.0f;
		bool assets_charm_tracked = false;
		int32_t assets_charm_choice = -1;
		int32_t assets_charm_vertex_start = -1;
		int32_t assets_charm_index_start = -1;
		int32_t assets_charm_part_start = -1;
		staple::list < int32_t > assets_charm_matches;
		link::field assets_charm_field;
		uint32_t assets_charm_field_revision = 0xFFFFFFFFu;
		staple::text assets_weapon_folder;
		staple::text assets_markup_problem;
		bool assets_stage_on = false;
		bool assets_shot_clear = true;
		bool assets_shot_wanted = false;
		int32_t assets_shot_size = 0;
		math::vec2 assets_view_press;
		bool assets_view_moved = false;
		formats::material_info assets_material;
		bool assets_is_material = false;
		staple::list < int32_t > assets_material_rows;
		link::scroller assets_material_scroll;
		formats::item_catalog assets_catalog;
		bool assets_catalog_tried = false;
		staple::list < staple::text > assets_skin_names;
		staple::list < staple::text > assets_skin_rarity;
		formats::anim_set assets_anims;
		int32_t assets_anim = -1;
		double assets_anim_time = 0.0;
		double assets_anim_clock = 0.0;
		bool assets_anim_playing = true;
		float assets_anim_speed = 1.0f;
		int32_t assets_anim_frame = -1;
		staple::list < float > assets_pose_world;
		bool assets_model_panel = false;
		bool assets_show_bones = false;
		staple::list < staple::text > assets_body_names;
		staple::list < int32_t > assets_group_body;
		staple::list < staple::text > assets_group_choice;
		int32_t assets_overlay_revision = 0;
		int32_t assets_overlay_uploaded = -1;
		link::scroller assets_panel_scroll;
		staple::list < archive_tab > assets_tabs;
		int32_t assets_tab = -1;
		staple::text assets_open_path;
		formats::asset_archive assets_archive;
		staple::list < asset_row > assets_rows;
		staple::list < int32_t > assets_order;
		staple::text assets_toggle_request;
		staple::text assets_problem;
		staple::list < staple::text > assets_open_folders;
		staple::list < int32_t > assets_shown;
		link::field assets_path;
		link::field assets_filter;
		link::field assets_folder;
		int32_t assets_kind = -1;
		int32_t assets_pick = -1;
		int32_t assets_previewed = -2;
		uint32_t assets_filter_revision = 0;
		staple::list < uint8_t > assets_bytes;
		decoders::picture assets_image;
		formats::sound_info assets_sound;
		bool assets_has_sound = false;
		staple::list < formats::line_segment > assets_lines;
		int32_t assets_vertices = 0;
		int32_t assets_faces = 0;
		float assets_yaw = 0.6f;
		float assets_pitch = 0.45f;
		float assets_zoom = 1.0f;
		math::vec2 assets_grab;
		formats::model_mesh assets_model;
		formats::studio_info assets_studio;
		bool assets_has_model = false;
		int32_t assets_model_revision = 0;
		int32_t assets_model_uploaded = -1;
		staple::list < uint8_t > assets_skin_pixels;
		formats::vtex_info assets_skin_info;
		int32_t assets_skin_revision = 0;
		int32_t assets_skin_uploaded = -1;
		staple::list < int32_t > assets_skins;
		int32_t assets_skin = -1;
		int32_t assets_default_texture = -1;
		link::field assets_skin_field;
		uint32_t assets_skin_field_revision = 0;
		optics::orbit_camera assets_camera;
		optics::orbit_camera assets_framed_camera;
		bool assets_preview_follows = true;
		link::scene_view assets_render_mode = link::scene_view::LIT;
		bool assets_fly = false;
		bool assets_shadows = true;
		staple::list < optics::orbit_camera > assets_views;
		float assets_fly_speed = 1.0f;
		double assets_fly_clock = 0.0;
		bool assets_fullscreen = false;
		float assets_view_aspect = 1.6f;
		formats::sort_options assets_sort;
		formats::vtex_layout assets_vtex;
		bool assets_is_texture = false;
		bool assets_tex_vtex = false;
		bool assets_tex_vtf = false;
		formats::vtf_layout assets_vtf;
		int32_t assets_tex_mip = 0;
		int32_t assets_tex_surface = 0;
		uint32_t assets_tex_channels = 7;
		float assets_tex_exposure = 0.0f;
		formats::texture_image assets_tex_image;
		staple::list < uint8_t > assets_tex_bgra;
		staple::text assets_tex_problem;
		bool assets_is_vsnd = false;
		bool assets_has_pcm = false;
		formats::vsnd_info assets_vsnd;
		formats::sound_pcm assets_pcm;
		staple::list < int16_t > assets_wave;
		machine::audio_out assets_audio;
		int64_t assets_play_at = 0;
		bool assets_play_loop = false;
		bool assets_seek_resume = false;
		bool assets_is_events = false;
		formats::sound_event_set assets_events;
		link::field assets_event_filter;
		uint32_t assets_event_filter_revision = 0;
		staple::list < int32_t > assets_event_rows;
		int32_t assets_event = -1;
		formats::sound_event assets_event_shown;
		link::scroller assets_event_scroll;
		link::scroller assets_event_detail_scroll;
		staple::list < event_voice > assets_event_voices;
		staple::list < formats::sound_event > assets_event_foreign;
		staple::list < int32_t > assets_event_foreign_files;
		bool assets_event_foreign_loaded = false;
		staple::random assets_event_random;
		float assets_event_peak = 0.0f;
		int32_t assets_events_export_at = -1;
		int32_t assets_events_export_files = 0;
		staple::text assets_event_wanted;
		formats::content_index assets_index;
		content_job assets_index_job;
		bool assets_index_seen = false;
		bool assets_contents = false;
		staple::list < int32_t > assets_content_hits;
		int32_t assets_source_goto = -1;
		int32_t assets_source_mark = -1;
		int32_t assets_kv3_mark = -1;
		bool assets_has_particles = false;
		formats::particle_scene assets_particles;
	
		stage::particle_player assets_player;
		bool assets_particle_panel = true;
		link::scroller assets_particle_scroll;
		bool assets_has_source = false;
		formats::source_kind assets_source_kind = formats::source_kind::NONE;
		staple::list < wchar_t > assets_source;
		staple::list < int32_t > assets_source_lines;
		link::scroller assets_source_scroll;
		bool assets_source_wrap = true;
		int32_t assets_source_columns = 0;
		staple::list < int32_t > assets_source_rows;
		link::field assets_pack_path;
		link::field assets_kiln_path;
		uint32_t assets_kiln_revision = 0;
		bool assets_kiln_loaded = false;
		int32_t assets_pack_version = 2;
		int32_t assets_pick_target = 0;
		bool assets_edit_on = false;
		bool assets_edit_kv3 = false;
		bool assets_edit_focus = false;
		bool assets_edit_dirty = false;
		bool assets_edit_reveal = false;
		bool assets_edit_typing = false;
		bool assets_edit_crlf = false;
		bool assets_edit_bom = false;
		int32_t assets_edit_entry = -1;
		int32_t assets_edit_caret = 0;
		int32_t assets_edit_anchor = 0;
		int32_t assets_edit_goal = -1;
		int32_t assets_edit_column = 0;
		int32_t assets_edit_page = 20;
		staple::list < wchar_t > assets_edit_text;
		staple::list < int32_t > assets_edit_lines;
		staple::list < uint8_t > assets_edit_original;
		staple::list < wchar_t > assets_edit_clip;
		staple::list < edit_step > assets_edit_undo;
		staple::list < edit_step > assets_edit_redo;
		staple::text assets_edit_path;
		staple::text assets_edit_problem;
		staple::list < edited_file > assets_edits;
		link::scroller assets_edit_scroll;
		int32_t assets_tex_revision = 0;
		int32_t assets_tex_uploaded = -1;
		uint32_t assets_tex_stamp = 0xFFFFFFFFu;
		float assets_tex_zoom = 0.0f;
		math::vec2 assets_tex_center = math::vec2 ( 0.5f, 0.5f );
		math::vec2 assets_tex_grab;
		staple::list < uint8_t > assets_status;
		int32_t assets_verify_at = -1;
		int32_t assets_verify_chunk = -1;
		int32_t assets_verify_counts [ 6 ] = { };
		formats::resource_info assets_resource;
		bool assets_is_resource = false;
		int32_t assets_inspect = 0;
		int32_t assets_block = -1;
		formats::kv3_document assets_kv3;
		bool assets_kv3_ready = false;
		bool assets_kv3_text = false;
		staple::list < int32_t > assets_kv3_rows;
		staple::list < int32_t > assets_kv3_depths;
		staple::list < int32_t > assets_kv3_slots;
		staple::list < uint8_t > assets_kv3_closed;
		staple::list < wchar_t > assets_kv3_flat;
		staple::list < int32_t > assets_kv3_lines;
		link::scroller assets_inspect_scroll;
		bool assets_frame_pending = false;
		bool scene_wanted = false;
		float scene_matrix [ 16 ] = { };
		float scene_eye [ 3 ] = { };
		float scene_light [ 3 ] = { };
		int32_t scene_width = 0;
		int32_t scene_height = 0;
		link::scroller assets_scroll;
		link::scroller assets_text_scroll;


	};

	constexpr int32_t command_show = 0;

	constexpr int32_t command_open = 1;

	constexpr int32_t plugin_command_count = 2;

	extern const link::about plugin_about;

	extern const link::command_info plugin_commands [ plugin_command_count ];

	link::tool* create ( uint32_t version );

}