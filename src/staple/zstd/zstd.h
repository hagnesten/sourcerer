#pragma once

#include "staple/types/types.h"
#include "staple/list/list.h"

namespace staple {

	constexpr int32_t zstd_table_log_limit = 9;

	constexpr int32_t zstd_literal_limit = 131072;

	struct fse_entry {

		uint8_t symbol = 0;
		uint8_t bits = 0;
		uint16_t base = 0;

	};

	struct fse_table {

		int32_t log = 0;
		fse_entry entries [ 512 ];

	};

	struct huffman_table {

		int32_t max_bits = 0;
		uint8_t symbol [ 2048 ];
		uint8_t bits [ 2048 ];

	};

	struct bit_reader_back {

		const uint8_t* data = nullptr;
		int64_t position = 0;
		uint64_t container = 0;
		int32_t available = 0;
		bool overflow = false;

	};

	struct zstd_state {

		fse_table literal_lengths;
		fse_table offsets;
		fse_table match_lengths;
		huffman_table literals;
		bool have_literals = false;
		bool have_lengths = false;
		bool have_offsets = false;
		bool have_matches = false;
		uint64_t repeat [ 3 ] = { 1, 4, 8 };

	};

	extern const int16_t zstd_ll_default [ 36 ];

	extern const int16_t zstd_ml_default [ 53 ];

	extern const int16_t zstd_of_default [ 29 ];

	extern const uint32_t zstd_ll_base [ 36 ];

	extern const uint8_t zstd_ll_bits [ 36 ];

	extern const uint32_t zstd_ml_base [ 53 ];

	extern const uint8_t zstd_ml_bits [ 53 ];

	constexpr uint32_t zstd_frame_magic = 0xFD2FB528u;

	constexpr uint32_t zstd_skippable_magic = 0x184D2A50u;

	bool zstd_decompress ( const uint8_t* data, uint64_t size, list < uint8_t >& out, uint64_t limit );

	bool zstd_frame ( const uint8_t* data, uint64_t size, uint64_t& at, list < uint8_t >& out, uint64_t limit );

	bool fse_build ( const int16_t* counts, int32_t symbols, int32_t log, fse_table& out );

	bool fse_read_counts ( const uint8_t* data, uint64_t size, int32_t max_symbol, int16_t* counts, int32_t& symbols, int32_t& log, uint64_t& used );

	void back_start ( bit_reader_back& reader, const uint8_t* data, uint64_t size );

	uint64_t back_read ( bit_reader_back& reader, int32_t count );

	bool zstd_literals ( zstd_state& state, const uint8_t* data, uint64_t size, uint64_t& used, list < uint8_t >& literals );

	bool zstd_sequences ( zstd_state& state, const uint8_t* data, uint64_t size, const list < uint8_t >& literals, list < uint8_t >& out, uint64_t window_start, uint64_t limit );

	bool huffman_from_weights ( const uint8_t* weights, int32_t count, huffman_table& out );

}