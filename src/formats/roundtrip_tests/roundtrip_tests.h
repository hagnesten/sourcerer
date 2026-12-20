#pragma once

#include "staple/types/types.h"
#include "staple/writer/writer.h"
#include "formats/model/model.h"
#include "formats/source1_tests/source1_tests.h"
#include "formats/vpk_writer/vpk_writer.h"

namespace formats {

	constexpr const wchar_t* roundtrip_cs2_archive = L"C:\\Program Files (x86)\\Steam\\steamapps\\common\\Counter-Strike Global Offensive\\game\\csgo\\pak01_dir.vpk";

	constexpr int32_t roundtrip_kv3_per_kind = 150;

	constexpr uint64_t roundtrip_part_limit = 150000;

	void roundtrip_self_test ( source1_tally& tally );

	bool roundtrip_temp_folder ( const wchar_t* leaf, staple::writer& out );

	bool roundtrip_same_files ( const staple::list < vpk_input >& files, const asset_archive& archive, staple::writer& where );

	bool roundtrip_hashes_valid ( const asset_archive& archive, const uint8_t* directory, uint64_t size );

	void roundtrip_sample_files ( staple::list < vpk_input >& out );

	void roundtrip_vpk_tests ( source1_tally& tally );

	void roundtrip_kv3_tests ( source1_tally& tally );

	void roundtrip_real_tests ( source1_tally& tally );

}