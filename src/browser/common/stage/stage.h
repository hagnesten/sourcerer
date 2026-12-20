#pragma once

#include "frame/toolkit/kit.h"
#include "formats/particle_sim/particle_sim.h"
#include "formats/texture/texture.h"
#include "formats/vmdl/vmdl.h"
#include "optics/camera/camera.h"
#include "staple/text/text.h"

namespace stage {

	constexpr int32_t particle_entry_limit = 48;

	constexpr float particle_speed_rate = 1.5f;

	constexpr int32_t particle_puff_slot = link::particle_texture_slots - 1;

	constexpr int32_t particle_puff_size = 128;

	constexpr int32_t particle_decode_limit = 1024;

	constexpr int32_t particle_model_limit = 16;

	constexpr int32_t particle_model_vertex_limit = 400000;

	constexpr int32_t mesh_vertex_floats = 8;

	constexpr float particle_puff_brightness = 1.25f;

	constexpr int32_t particle_ghost_limit = 4;

	constexpr int32_t overlay_floats = 8;

	struct model_map {

		staple::list < uint8_t > pixels;
		int32_t width = 0;
		int32_t height = 0;
		int32_t format = 0;
		bool hemi = false;

	};

	struct particle_player {

		bool playing = true;
		bool loop = true;
		float speed = 1.0f;
		double clock = 0.0;
		float carry = 0.0f;

	};

	struct scene_frame {

		float matrix [ 16 ] = { };
		float eye [ 3 ] = { };
		float light [ 3 ] = { };
		int32_t width = 0;
		int32_t height = 0;

	};

	class texture_source {

	public:

		virtual ~texture_source ( ) = default;

		virtual bool read_map ( const wchar_t* texture, model_map& out ) = 0;

		virtual bool read_bytes ( const wchar_t* path, staple::list < uint8_t >& out ) = 0;

	};

	void frame_particles ( const float* bounds, optics::orbit_camera& camera );

	class particle_stage {

	public:

		int32_t texture ( const wchar_t* name, formats::texture_sheet& sheet, bool alpha_from_rgb = false );

		void forget ( );

		void restart ( formats::particle_scene& scene, particle_player& player );

		void step ( formats::particle_scene& scene, particle_player& player );

		void slots ( formats::particle_scene& scene );

		int32_t model ( const wchar_t* path );

		bool model_ready ( const wchar_t* path ) const;

		int32_t model_mesh ( const formats::particle_scene& scene, staple::list < float >& packed, staple::list < uint32_t >& indices, staple::list < int32_t >& parts ) const;

		void render ( formats::particle_scene& scene, particle_player& player, const optics::orbit_camera& camera, const scene_frame& frame, optics::color background );

		void upload_textures ( );

		void build_quads ( formats::particle_scene& scene, particle_player& player, const optics::orbit_camera& camera, staple::list < float >& vertices, staple::list < int32_t >& batches );

		link::kit* kit = nullptr;
		texture_source* source = nullptr;
		staple::list < staple::text > textures;
		staple::list < model_map > maps;
		staple::list < formats::texture_sheet > sheets;
		int32_t revision = 0;
		int32_t uploaded = -1;
		staple::list < staple::text > model_names;
		staple::list < formats::model_mesh > models;
		staple::list < model_map > model_maps;
		int32_t model_revision = 0;
		int32_t model_uploaded = -1;
		staple::text stand_in;
		int32_t stand_in_control = 0;
		staple::list < staple::list < formats::particle_instance > > ghosts;
		float ghost_fade = 0.35f;
		staple::list < float > overlay;
		double step_seconds = 0.0;
		int32_t steps_taken = 0;
		int32_t quads = 0;

	};

}