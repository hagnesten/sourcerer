#pragma once

#include "formats/model/model.h"

namespace formats {

	struct sample_file {

		const char* path = nullptr;
		staple::list < uint8_t > bytes;
		bool compress = false;

	};

	void put_u16 ( staple::list < uint8_t >& out, uint32_t value );

	void put_u32 ( staple::list < uint8_t >& out, uint32_t value );

	void put_u64 ( staple::list < uint8_t >& out, uint64_t value );

	void put_u32_be ( staple::list < uint8_t >& out, uint32_t value );

	void put_u64_be ( staple::list < uint8_t >& out, uint64_t value );

	void put_text ( staple::list < uint8_t >& out, const char* text, bool terminate );

	void put_bytes ( staple::list < uint8_t >& out, const staple::list < uint8_t >& bytes );

	void zlib_stored ( const staple::list < uint8_t >& in, staple::list < uint8_t >& out );

	void lz4_literals ( const staple::list < uint8_t >& in, staple::list < uint8_t >& out );

	void build_vpk ( const staple::list < sample_file >& files, staple::list < uint8_t >& out );

	void build_pak ( const staple::list < sample_file >& files, staple::list < uint8_t >& out );

	void build_unity_bundle ( const staple::list < uint8_t >& text, const staple::list < uint8_t >& texture, staple::list < uint8_t >& out );

	void build_iostore ( const staple::list < sample_file >& files, staple::list < uint8_t >& table, staple::list < uint8_t >& store );

	void sample_wav ( int32_t frames, staple::list < uint8_t >& out );

	void sample_tga ( int32_t width, int32_t height, staple::list < uint8_t >& out );

	void sample_dds ( staple::list < uint8_t >& out );

	void sample_vtex ( int32_t format, staple::list < uint8_t >& out );

	void sample_obj ( staple::list < uint8_t >& out );

}