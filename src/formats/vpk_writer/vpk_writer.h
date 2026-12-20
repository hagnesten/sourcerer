#pragma once

#include "formats/model/model.h"
#include "formats/vpk/vpk.h"

namespace formats {

	constexpr uint64_t vpk_part_limit = 209715200;

	constexpr uint64_t vpk_md5_chunk = 1048576;

	constexpr uint32_t vpk_other_md5_size = 48;

	constexpr uint32_t vpk_entry_end = 0xFFFF;

	constexpr uint32_t vpk_v2_header = 28;

	constexpr uint32_t vpk_v1_header = 12;

	constexpr int32_t vpk_walk_depth = 32;

	constexpr int32_t vpk_walk_limit = 500000;

	struct vpk_input {

		staple::text path;
		staple::text source;
		staple::list < uint8_t > bytes;
		const asset_archive* archive = nullptr;
		int32_t entry = -1;

	};

	struct vpk_options {

		int32_t version = 2;
		bool split = false;
		uint64_t part_limit = vpk_part_limit;

	};

	struct vpk_placed {

		int32_t input = -1;
		staple::text extension;
		staple::text folder;
		staple::text name;
		uint32_t crc = 0;
		int32_t part = vpk_inline_archive;
		uint64_t offset = 0;
		uint64_t size = 0;

	};

	struct vpk_report {

		staple::text main_path;
		int32_t files = 0;
		int32_t parts = 0;
		uint64_t bytes = 0;
		staple::text problem;

	};

	void vpk_split_path ( const wchar_t* path, vpk_placed& out );

	bool vpk_placed_before ( const vpk_placed& a, const vpk_placed& b );

	bool vpk_plan_inputs ( const staple::list < vpk_input >& files, staple::list < vpk_placed >& placed );

	uint64_t vpk_input_size ( const vpk_input& input );

	bool vpk_load_input ( const vpk_input& input, staple::list < uint8_t >& out );

	void vpk_put_name ( staple::list < uint8_t >& out, const wchar_t* text );

	void vpk_build_tree ( const staple::list < vpk_placed >& placed, staple::list < uint8_t >& out );

	void vpk_chunk_records ( const uint8_t* data, uint64_t size, int32_t part, staple::list < uint8_t >& out );

	void vpk_put_header ( staple::list < uint8_t >& out, int32_t version, uint32_t tree_size, uint32_t data_size );

	void vpk_finish_v2 ( staple::list < uint8_t >& file, uint32_t tree_size, const staple::list < uint8_t >& archive_md5 );

	bool build_vpk_single ( const staple::list < vpk_input >& files, int32_t version, staple::list < uint8_t >& out );

	void vpk_part_path ( const wchar_t* base, int32_t part, staple::writer& out );

	bool write_bytes_file ( const wchar_t* path, const uint8_t* data, uint64_t size );

	bool write_vpk ( const staple::list < vpk_input >& files, const wchar_t* base, const vpk_options& options, vpk_report& out );

	void vpk_walk_folder ( const wchar_t* root, const wchar_t* relative, int32_t depth, staple::list < vpk_input >& out );

}