#pragma once

#include "browser/core/core.h"

namespace harness {

	constexpr const wchar_t* cs2_archive = L"C:\\Program Files (x86)\\Steam\\steamapps\\common\\Counter-Strike Global Offensive\\game\\csgo\\pak01_dir.vpk";

	bool open_test_archive ( const wchar_t* path, formats::asset_archive& archive );

	int32_t find_test_entry ( const formats::asset_archive& archive, const wchar_t* path );

	double build_test_index ( const formats::asset_archive& archive, formats::content_index& index, const wchar_t* within );

	int32_t archive_self_test ( const wchar_t* path, staple::writer& notes, int32_t& passed );

	bool content_mode ( link::host& owner );

}