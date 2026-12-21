#pragma once

#include "browser/common/stage/stage.h"
#include "formats/vmdl/vmdl.h"
#include "formats/vmat/vmat.h"
#include "formats/vmt/vmt.h"
#include "optics/camera/camera.h"

namespace stage {

	constexpr float model_frame_margin = 1.25f;

	constexpr int32_t model_slot_limit = 31;

	constexpr int32_t model_texture_limit = 2048;

	constexpr int32_t model_map_count = 4;

	constexpr int32_t model_illum_map = 3;

	constexpr int32_t model_illum_values = 8;

	constexpr double illum_wrap_seconds = 3600.0;

	constexpr int32_t illum_sample_edge = 256;

	struct model_texture {

		staple::text material;
		staple::list < uint8_t > pixels;
		int32_t width = 0;
		int32_t height = 0;
		int32_t format = 0;
		model_map maps [ model_map_count ];
		int32_t flags = 0;
		float illum [ model_illum_values ] = { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f };
		staple::list < uint8_t > illum_brightness_code;
		staple::list < uint8_t > illum_scale_code;
		staple::list < uint8_t > illum_sample;
		int32_t illum_sample_width = 0;
		int32_t illum_sample_height = 0;

	};

	bool read_material ( texture_source& source, const wchar_t* material, model_texture& out );

	void read_self_illum ( texture_source& source, const formats::material_info& info, model_texture& out );

	bool illum_animated ( const model_texture& texture );

	void illum_values ( const model_texture& texture, float time, float* out );

	bool send_illum ( link::host& gpu, int32_t slot, const model_texture* texture, float time );

	void read_illum_sample ( texture_source& source, const wchar_t* texture, model_texture& out );

	float illum_mask_at ( const model_texture& texture, float u, float v );

	void send_maps ( link::host& gpu, int32_t slot, const model_texture* texture );

	bool material_switch ( const formats::material_info& info, const wchar_t* name );

	bool material_cutout ( const formats::material_info& info );

	bool material_additive ( const formats::material_info& info );
	bool load_vmt ( texture_source& source, const wchar_t* path, formats::vmt_material& out );

	bool read_vmt_material ( texture_source& source, const wchar_t* material, model_texture& out );

	void frame_model ( const formats::model_mesh& mesh, float aspect, optics::orbit_camera& camera );

	void prepare_frame ( const optics::orbit_camera& camera, math::rect view, float dpi, scene_frame& out );

	bool project_point ( const scene_frame& frame, math::rect view, const float* point, math::vec2& out );

	void transform_point ( const float* matrix, const float* point, float* out );

	class model_scene {

	public:

		int32_t material_slot ( const wchar_t* material );

		void parts ( const formats::model_mesh& mesh, uint32_t lod_bit, uint64_t groups, staple::list < int32_t >& triples );

		void render ( link::host& gpu, const void* owner, const formats::model_mesh& mesh, int32_t mesh_revision, uint32_t lod_bit, uint64_t groups, const scene_frame& frame, optics::color background, const staple::list < float >& lines, int32_t lines_revision, particle_stage* effects = nullptr, const staple::list < float >* quads = nullptr, const staple::list < int32_t >* batches = nullptr );

		void forget ( );

		texture_source* source = nullptr;
		staple::list < model_texture > textures;
		int32_t textures_revision = 0;
		int32_t textures_uploaded = -1;
		int32_t mesh_uploaded = -1;
		int32_t mesh_uploads = 0;
		int32_t lines_uploaded = -1;

	};

}