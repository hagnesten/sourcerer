#pragma once

#include "formats/map_scene/map_scene.h"
#include "formats/model/model.h"

namespace formats {

	constexpr uint32_t bsp_signature = 0x50534256;

	constexpr int32_t bsp_version_low = 19;

	constexpr int32_t bsp_version_high = 21;

	constexpr int32_t bsp_lump_count = 64;

	constexpr uint64_t bsp_header_bytes = 1036;

	constexpr int32_t bsp_lump_entities = 0;

	constexpr int32_t bsp_lump_planes = 1;

	constexpr int32_t bsp_lump_texdata = 2;

	constexpr int32_t bsp_lump_vertices = 3;

	constexpr int32_t bsp_lump_texinfo = 6;

	constexpr int32_t bsp_lump_faces = 7;

	constexpr int32_t bsp_lump_edges = 12;

	constexpr int32_t bsp_lump_surfedges = 13;

	constexpr int32_t bsp_lump_models = 14;

	constexpr int32_t bsp_lump_dispinfo = 26;

	constexpr int32_t bsp_lump_dispverts = 33;

	constexpr int32_t bsp_lump_game = 35;

	constexpr int32_t bsp_lump_pakfile = 40;

	constexpr int32_t bsp_lump_strings = 43;

	constexpr int32_t bsp_lump_string_table = 44;

	constexpr int32_t bsp_lump_faces_hdr = 58;

	constexpr uint64_t bsp_plane_bytes = 20;

	constexpr uint64_t bsp_texdata_bytes = 32;

	constexpr uint64_t bsp_texinfo_bytes = 72;

	constexpr uint64_t bsp_face_bytes = 56;

	constexpr uint64_t bsp_model_bytes = 48;

	constexpr uint64_t bsp_dispinfo_bytes = 176;

	constexpr uint64_t bsp_dispvert_bytes = 20;

	constexpr uint64_t bsp_game_lump_bytes = 16;

	constexpr uint32_t bsp_game_props = 0x73707270;

	constexpr uint32_t surface_sky_2d = 0x2;

	constexpr uint32_t surface_sky = 0x4;

	constexpr uint32_t surface_trigger = 0x40;

	constexpr uint32_t surface_nodraw = 0x80;

	constexpr uint32_t surface_hint = 0x100;

	constexpr uint32_t surface_skip = 0x200;

	constexpr int32_t bsp_prop_name_bytes = 128;

	struct bsp_file {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		int32_t version = 0;
		uint64_t offsets [ bsp_lump_count ] = { };
		uint64_t lengths [ bsp_lump_count ] = { };
		staple::list < staple::list < uint8_t > > unpacked;
		data_view views [ bsp_lump_count ];
		bool loaded [ bsp_lump_count ] = { };

	};

	struct bsp_face_key {

		int32_t texdata = -1;
		int32_t model = 0;
		bool displacement = false;
		int32_t mesh = -1;

	};

	bool open_bsp ( const uint8_t* data, uint64_t size, bsp_file& out );

	data_view bsp_lump ( bsp_file& file, int32_t index );

	bool bsp_vertex ( const data_view& vertices, int32_t index, float* out );

	int32_t bsp_face_vertex ( bsp_file& file, int32_t surfedge );

	void bsp_material ( bsp_file& file, int32_t texdata, staple::text& out );

	int32_t bsp_mesh_for ( map_scene& scene, staple::list < bsp_face_key >& keys, bsp_file& file, int32_t texdata, int32_t model, bool displacement );

	void bsp_face_uv ( const uint8_t* texinfo, const float* position, float width, float height, float* uv );

	bool bsp_brush_face ( bsp_file& file, const uint8_t* face, map_mesh& mesh );

	bool bsp_displacement ( bsp_file& file, const uint8_t* face, map_mesh& mesh );

	void bsp_faces ( bsp_file& file, map_scene& out );

	void bsp_static_props ( bsp_file& file, map_scene& out );

	void bsp_entities ( bsp_file& file, map_scene& out );

	void bsp_parse_vector ( const wchar_t* text, float* out );

	bool load_bsp ( const uint8_t* data, uint64_t size, map_scene& out, staple::text& problem );

	bool open_bsp_archive ( const uint8_t* data, uint64_t size, const wchar_t* name, asset_archive& out );

}