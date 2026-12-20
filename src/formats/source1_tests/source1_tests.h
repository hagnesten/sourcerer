#pragma once

#include "staple/types/types.h"
#include "staple/writer/writer.h"
#include "formats/model/model.h"

namespace formats {

	struct source1_tally {

		int32_t passed = 0;
		int32_t failed = 0;
		int32_t skipped = 0;
		staple::writer* notes = nullptr;

		void check ( bool ok, const wchar_t* what );

	};

	void source1_self_test ( source1_tally& tally );

	void source1_synthetic_tests ( source1_tally& tally );

	void source1_real_tests ( source1_tally& tally );

	bool source1_game_folder ( staple::writer& out );

	bool source1_open_vpk ( const wchar_t* path, asset_archive& out );

	int32_t source1_find ( const asset_archive& archive, const wchar_t* path );

	bool source1_read ( const asset_archive& archive, const wchar_t* path, staple::list < uint8_t >& out );

	bool source1_map_file ( const wchar_t* path, asset_archive& holder, const uint8_t*& data, uint64_t& size );

}