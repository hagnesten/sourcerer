#pragma once

#include "staple/types/types.h"
#include "staple/list/list.h"
#include "formats/model/model.h"
#include "formats/kv3/kv3.h"

namespace formats {

	constexpr int32_t content_line_limit = 200;

	constexpr int32_t content_file_lines = 60000;

	constexpr int32_t content_kv3_depth = 24;

	constexpr int32_t content_path_limit = 300;

	constexpr uint64_t content_text_limit = 32ull * 1024 * 1024;

	constexpr int32_t content_language_count = 28;

	constexpr const wchar_t* content_languages [ content_language_count ] = { L"_brazilian.txt", L"_bulgarian.txt", L"_czech.txt", L"_danish.txt", L"_dutch.txt", L"_finnish.txt", L"_french.txt", L"_german.txt", L"_greek.txt", L"_hungarian.txt", L"_indonesian.txt", L"_italian.txt", L"_japanese.txt", L"_koreana.txt", L"_latam.txt", L"_norwegian.txt", L"_polish.txt", L"_portuguese.txt", L"_romanian.txt", L"_russian.txt", L"_schinese.txt", L"_spanish.txt", L"_swedish.txt", L"_tchinese.txt", L"_thai.txt", L"_turkish.txt", L"_ukrainian.txt", L"_vietnamese.txt" };

	struct content_index {

		staple::list < char > pool;
		staple::list < uint32_t > starts;
		staple::list < int32_t > slots;
		staple::list < int32_t > path_slots;
		staple::list < int32_t > text_from;
		staple::list < int32_t > text_ids;
		staple::list < int32_t > uses_from;
		staple::list < int32_t > uses;
		staple::list < int32_t > users_from;
		staple::list < int32_t > users;
		int32_t texts = 0;
		int32_t resources = 0;
		int32_t unresolved = 0;

	};

	struct content_part {

		int32_t first = 0;
		int32_t last = 0;
		staple::list < int32_t > text_from;
		staple::list < int32_t > text_ids;
		staple::list < int32_t > uses_from;
		staple::list < int32_t > uses;
		staple::list < int32_t > seen;
		int32_t texts = 0;
		int32_t resources = 0;
		int32_t unresolved = 0;

	};

	struct content_lines {

		staple::list < char > bytes;
		staple::list < int32_t > starts;

	};

	uint32_t content_hash ( const char* text, int32_t length );

	uint32_t content_path_hash ( const wchar_t* path );

	void content_map_paths ( const asset_archive& archive, content_index& index );

	int32_t content_find_path ( const asset_archive& archive, const content_index& index, const wchar_t* path );

	int32_t content_find_reference ( const asset_archive& archive, const content_index& index, const wchar_t* name );

	int32_t content_intern ( content_index& index, const char* text, int32_t length );

	const char* content_string ( const content_index& index, int32_t id );

	void content_add_line ( content_lines& lines, const wchar_t* text, int32_t length );

	void content_text_lines ( const wchar_t* text, int32_t length, content_lines& lines );

	void content_kv3_lines ( const kv3_document& document, int32_t node, const wchar_t* context, int32_t depth, content_lines& lines );

	void content_kv3_paths ( const asset_archive& archive, const content_index& index, const kv3_document& document, int32_t entry, staple::list < int32_t >& refs );

	bool content_other_language ( const wchar_t* path );

	bool content_wants_text ( const asset_entry& entry );

	void content_scan ( const asset_archive& archive, const content_index& index, int32_t entry, staple::list < uint8_t >& scratch, content_lines& lines, staple::list < int32_t >& refs, bool& resource );

	void content_finish ( content_index& index, staple::list < content_part >& parts, int32_t entries );

	bool content_contains ( const char* text, const char* query, int32_t length );

	void content_search ( const content_index& index, const wchar_t* query, staple::list < int32_t >& hits );

	int32_t content_count ( const staple::list < int32_t >& from, int32_t entry );

	uint64_t content_memory ( const content_index& index );

}