#include "formats/bsp/bsp.h"
#include "formats/zip/zip.h"
#include "formats/vmt/vmt.h"
#include "formats/vvd/vvd.h"
#include "formats/keyvalues/keyvalues.h"
#include "staple/math/math.h"
#include "staple/strings/strings.h"
#include "staple/writer/writer.h"

bool formats::open_bsp ( const uint8_t* data, uint64_t size, bsp_file& out ) {

	if ( !data || size < bsp_header_bytes || read_u32 ( data ) != bsp_signature )
		return false;

	out.data = data;
	out.size = size;
	out.version = static_cast < int32_t > ( read_u32 ( data + 4 ) );

	if ( out.version < bsp_version_low || out.version > bsp_version_high )
		return false;

	int32_t standard = 0;
	int32_t shifted = 0;

	for ( int32_t i = 0; i < bsp_lump_count; i++ ) {

		const uint8_t* entry = data + 8 + i * 16;
		uint64_t a = read_u32 ( entry );
		uint64_t b = read_u32 ( entry + 4 );
		uint64_t c = read_u32 ( entry + 8 );

		standard += b && a >= bsp_header_bytes && a + b <= size ? 1 : ( b ? -1 : 0 );
		shifted += c && b >= bsp_header_bytes && b + c <= size ? 1 : ( c ? -1 : 0 );

	}

	bool swap = shifted > standard;

	for ( int32_t i = 0; i < bsp_lump_count; i++ ) {

		const uint8_t* entry = data + 8 + i * 16;

		out.offsets [ i ] = read_u32 ( entry + ( swap ? 4 : 0 ) );
		out.lengths [ i ] = read_u32 ( entry + ( swap ? 8 : 4 ) );

		if ( out.offsets [ i ] + out.lengths [ i ] > size ) {

			out.offsets [ i ] = 0;
			out.lengths [ i ] = 0;

		}

	}

	out.unpacked.resize ( bsp_lump_count );

	return true;

}

formats::data_view formats::bsp_lump ( bsp_file& file, int32_t index ) {

	if ( index < 0 || index >= bsp_lump_count )
		return data_view ( );

	if ( file.loaded [ index ] )
		return file.views [ index ];

	file.loaded [ index ] = true;

	const uint8_t* at = file.data + file.offsets [ index ];
	uint64_t length = file.lengths [ index ];

	if ( length >= 17 && at [ 0 ] == 'L' && at [ 1 ] == 'Z' && at [ 2 ] == 'M' && at [ 3 ] == 'A' ) {

		staple::list < uint8_t >& storage = file.unpacked [ static_cast < size_t > ( index ) ];

		if ( unpack_source_lzma ( at, length, storage ) ) {

			file.views [ index ].data = storage.data ( );
			file.views [ index ].size = static_cast < uint64_t > ( storage.count ( ) );

		}

		return file.views [ index ];

	}

	file.views [ index ].data = length ? at : nullptr;
	file.views [ index ].size = length;

	return file.views [ index ];

}

bool formats::bsp_vertex ( const data_view& vertices, int32_t index, float* out ) {

	if ( index < 0 || static_cast < uint64_t > ( index + 1 ) * 12 > vertices.size )
		return false;

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = math::bits_float ( read_u32 ( vertices.data + index * 12 + k * 4 ) );

	return true;

}

int32_t formats::bsp_face_vertex ( bsp_file& file, int32_t surfedge ) {

	data_view surfedges = bsp_lump ( file, bsp_lump_surfedges );
	data_view edges = bsp_lump ( file, bsp_lump_edges );

	if ( surfedge < 0 || static_cast < uint64_t > ( surfedge + 1 ) * 4 > surfedges.size )
		return -1;

	int32_t edge = static_cast < int32_t > ( read_u32 ( surfedges.data + surfedge * 4 ) );
	int32_t which = edge < 0 ? 1 : 0;

	edge = edge < 0 ? -edge : edge;

	if ( static_cast < uint64_t > ( edge + 1 ) * 4 > edges.size )
		return -1;

	return static_cast < int32_t > ( read_u16 ( edges.data + edge * 4 + which * 2 ) );

}

void formats::bsp_material ( bsp_file& file, int32_t texdata, staple::text& out ) {

	data_view table = bsp_lump ( file, bsp_lump_texdata );
	data_view offsets = bsp_lump ( file, bsp_lump_string_table );
	data_view strings = bsp_lump ( file, bsp_lump_strings );

	out.set ( L"" );

	if ( texdata < 0 || static_cast < uint64_t > ( texdata + 1 ) * bsp_texdata_bytes > table.size )
		return;

	uint32_t name = read_u32 ( table.data + texdata * bsp_texdata_bytes + 12 );

	if ( static_cast < uint64_t > ( name + 1 ) * 4 > offsets.size )
		return;

	uint64_t at = read_u32 ( offsets.data + name * 4 );
	uint64_t end = at;

	while ( end < strings.size && strings.data [ end ] )
		end++;

	if ( at >= strings.size )
		return;

	staple::text raw;

	widen_ascii ( reinterpret_cast < const char* > ( strings.data + at ), static_cast < int32_t > ( end - at ), raw );
	vmt_file_path ( raw.get ( ), L"materials/", L".vmt", out );

}

int32_t formats::bsp_mesh_for ( map_scene& scene, staple::list < bsp_face_key >& keys, bsp_file& file, int32_t texdata, int32_t model, bool displacement ) {

	for ( const bsp_face_key& key : keys ) {

		if ( key.texdata == texdata && key.model == model && key.displacement == displacement )
			return key.mesh;

	}

	bsp_face_key& made = keys.emplace ( );
	map_mesh& mesh = scene.meshes.emplace ( );

	made.texdata = texdata;
	made.model = model;
	made.displacement = displacement;
	made.mesh = scene.meshes.count ( ) - 1;
	mesh.model = model;
	mesh.displacement = displacement;
	bsp_material ( file, texdata, mesh.material );

	return made.mesh;

}

void formats::bsp_face_uv ( const uint8_t* texinfo, const float* position, float width, float height, float* uv ) {

	for ( int32_t axis = 0; axis < 2; axis++ ) {

		const uint8_t* vector = texinfo + axis * 16;
		float value = math::bits_float ( read_u32 ( vector + 12 ) );

		for ( int32_t k = 0; k < 3; k++ )
			value += position [ k ] * math::bits_float ( read_u32 ( vector + k * 4 ) );

		uv [ axis ] = value / ( axis == 0 ? width : height );

	}

}

bool formats::bsp_brush_face ( bsp_file& file, const uint8_t* face, map_mesh& mesh ) {

	data_view vertices = bsp_lump ( file, bsp_lump_vertices );
	data_view planes = bsp_lump ( file, bsp_lump_planes );
	data_view texinfos = bsp_lump ( file, bsp_lump_texinfo );
	data_view texdatas = bsp_lump ( file, bsp_lump_texdata );
	uint32_t plane = read_u16 ( face );
	int32_t first = static_cast < int32_t > ( read_u32 ( face + 4 ) );
	int32_t count = static_cast < int16_t > ( read_u16 ( face + 8 ) );
	int32_t texinfo = static_cast < int16_t > ( read_u16 ( face + 10 ) );

	if ( count < 3 || count > 512 || static_cast < uint64_t > ( plane + 1 ) * bsp_plane_bytes > planes.size || texinfo < 0 || static_cast < uint64_t > ( texinfo + 1 ) * bsp_texinfo_bytes > texinfos.size )
		return false;

	const uint8_t* info = texinfos.data + texinfo * bsp_texinfo_bytes;
	int32_t texdata = static_cast < int32_t > ( read_u32 ( info + 68 ) );
	float width = 1.0f;
	float height = 1.0f;

	if ( texdata >= 0 && static_cast < uint64_t > ( texdata + 1 ) * bsp_texdata_bytes <= texdatas.size ) {

		width = static_cast < float > ( static_cast < int32_t > ( read_u32 ( texdatas.data + texdata * bsp_texdata_bytes + 16 ) ) );
		height = static_cast < float > ( static_cast < int32_t > ( read_u32 ( texdatas.data + texdata * bsp_texdata_bytes + 20 ) ) );
		width = width > 0.0f ? width : 1.0f;
		height = height > 0.0f ? height : 1.0f;

	}

	float normal [ 3 ];
	float view_normal [ 3 ];

	for ( int32_t k = 0; k < 3; k++ )
		normal [ k ] = math::bits_float ( read_u32 ( planes.data + plane * bsp_plane_bytes + k * 4 ) ) * ( face [ 2 ] ? -1.0f : 1.0f );

	source_to_view ( normal, view_normal );

	uint32_t base = static_cast < uint32_t > ( mesh.vertices.count ( ) );

	for ( int32_t k = 0; k < count; k++ ) {

		float position [ 3 ];
		int32_t index = bsp_face_vertex ( file, first + k );

		if ( index < 0 || !bsp_vertex ( vertices, index, position ) ) {

			mesh.vertices.resize ( base );

			return false;

		}

		map_vertex& made = mesh.vertices.emplace ( );

		source_to_view ( position, made.position );
		made.normal [ 0 ] = view_normal [ 0 ];
		made.normal [ 1 ] = view_normal [ 1 ];
		made.normal [ 2 ] = view_normal [ 2 ];
		bsp_face_uv ( info, position, width, height, made.uv );

	}

	for ( int32_t k = 1; k + 1 < count; k++ ) {

		mesh.indices.push ( base );
		mesh.indices.push ( base + static_cast < uint32_t > ( k ) );
		mesh.indices.push ( base + static_cast < uint32_t > ( k + 1 ) );

	}

	return true;

}

bool formats::bsp_displacement ( bsp_file& file, const uint8_t* face, map_mesh& mesh ) {

	data_view vertices = bsp_lump ( file, bsp_lump_vertices );
	data_view planes = bsp_lump ( file, bsp_lump_planes );
	data_view texinfos = bsp_lump ( file, bsp_lump_texinfo );
	data_view texdatas = bsp_lump ( file, bsp_lump_texdata );
	data_view infos = bsp_lump ( file, bsp_lump_dispinfo );
	data_view verts = bsp_lump ( file, bsp_lump_dispverts );
	uint32_t plane = read_u16 ( face );
	int32_t first = static_cast < int32_t > ( read_u32 ( face + 4 ) );
	int32_t count = static_cast < int16_t > ( read_u16 ( face + 8 ) );
	int32_t texinfo = static_cast < int16_t > ( read_u16 ( face + 10 ) );
	int32_t disp = static_cast < int16_t > ( read_u16 ( face + 12 ) );

	if ( count != 4 || disp < 0 || static_cast < uint64_t > ( disp + 1 ) * bsp_dispinfo_bytes > infos.size || texinfo < 0 || static_cast < uint64_t > ( texinfo + 1 ) * bsp_texinfo_bytes > texinfos.size || static_cast < uint64_t > ( plane + 1 ) * bsp_plane_bytes > planes.size )
		return false;

	const uint8_t* info = infos.data + disp * bsp_dispinfo_bytes;
	const uint8_t* tex = texinfos.data + texinfo * bsp_texinfo_bytes;
	int32_t texdata = static_cast < int32_t > ( read_u32 ( tex + 68 ) );
	int32_t power = static_cast < int32_t > ( read_u32 ( info + 20 ) );
	int32_t vert_start = static_cast < int32_t > ( read_u32 ( info + 12 ) );
	float start [ 3 ];
	float corners [ 4 ] [ 3 ];
	float width = 1.0f;
	float height = 1.0f;

	if ( power < 2 || power > 4 )
		return false;

	int32_t side = ( 1 << power ) + 1;

	if ( vert_start < 0 || static_cast < uint64_t > ( vert_start + side * side ) * bsp_dispvert_bytes > verts.size )
		return false;

	if ( texdata >= 0 && static_cast < uint64_t > ( texdata + 1 ) * bsp_texdata_bytes <= texdatas.size ) {

		width = static_cast < float > ( static_cast < int32_t > ( read_u32 ( texdatas.data + texdata * bsp_texdata_bytes + 16 ) ) );
		height = static_cast < float > ( static_cast < int32_t > ( read_u32 ( texdatas.data + texdata * bsp_texdata_bytes + 20 ) ) );
		width = width > 0.0f ? width : 1.0f;
		height = height > 0.0f ? height : 1.0f;

	}

	for ( int32_t k = 0; k < 3; k++ )
		start [ k ] = math::bits_float ( read_u32 ( info + k * 4 ) );

	int32_t nearest = 0;
	float best = 1e30f;

	for ( int32_t c = 0; c < 4; c++ ) {

		int32_t index = bsp_face_vertex ( file, first + c );

		if ( index < 0 || !bsp_vertex ( vertices, index, corners [ c ] ) )
			return false;

		float dx = corners [ c ] [ 0 ] - start [ 0 ];
		float dy = corners [ c ] [ 1 ] - start [ 1 ];
		float dz = corners [ c ] [ 2 ] - start [ 2 ];
		float distance = dx * dx + dy * dy + dz * dz;

		if ( distance < best ) {

			best = distance;
			nearest = c;

		}

	}

	float p [ 4 ] [ 3 ];

	for ( int32_t c = 0; c < 4; c++ ) {

		for ( int32_t k = 0; k < 3; k++ )
			p [ c ] [ k ] = corners [ ( c + nearest ) % 4 ] [ k ];

	}

	uint32_t base = static_cast < uint32_t > ( mesh.vertices.count ( ) );
	float scale = 1.0f / static_cast < float > ( side - 1 );

	for ( int32_t i = 0; i < side; i++ ) {

		float t = static_cast < float > ( i ) * scale;
		float left [ 3 ];
		float right [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			left [ k ] = p [ 0 ] [ k ] + ( p [ 1 ] [ k ] - p [ 0 ] [ k ] ) * t;
			right [ k ] = p [ 3 ] [ k ] + ( p [ 2 ] [ k ] - p [ 3 ] [ k ] ) * t;

		}

		for ( int32_t j = 0; j < side; j++ ) {

			float s = static_cast < float > ( j ) * scale;
			const uint8_t* vert = verts.data + static_cast < uint64_t > ( vert_start + i * side + j ) * bsp_dispvert_bytes;
			float distance = math::bits_float ( read_u32 ( vert + 12 ) );
			float flat [ 3 ];
			float position [ 3 ];
			map_vertex& made = mesh.vertices.emplace ( );

			for ( int32_t k = 0; k < 3; k++ ) {

				flat [ k ] = left [ k ] + ( right [ k ] - left [ k ] ) * s;
				position [ k ] = flat [ k ] + math::bits_float ( read_u32 ( vert + k * 4 ) ) * distance;

			}

			source_to_view ( position, made.position );
			bsp_face_uv ( tex, flat, width, height, made.uv );
			made.alpha = math::bits_float ( read_u32 ( vert + 16 ) ) / 255.0f;

		}

	}

	float normal [ 3 ];
	float view_normal [ 3 ];

	for ( int32_t k = 0; k < 3; k++ )
		normal [ k ] = math::bits_float ( read_u32 ( planes.data + plane * bsp_plane_bytes + k * 4 ) ) * ( face [ 2 ] ? -1.0f : 1.0f );

	source_to_view ( normal, view_normal );

	uint32_t first_index = static_cast < uint32_t > ( mesh.indices.count ( ) );

	for ( int32_t i = 0; i + 1 < side; i++ ) {

		for ( int32_t j = 0; j + 1 < side; j++ ) {

			uint32_t a = base + static_cast < uint32_t > ( i * side + j );
			uint32_t b = a + 1;
			uint32_t c = a + static_cast < uint32_t > ( side );
			uint32_t d = c + 1;

			if ( ( i + j ) & 1 ) {

				uint32_t triangles [ 6 ] = { a, c, d, a, d, b };

				for ( uint32_t index : triangles )
					mesh.indices.push ( index );

			} else {

				uint32_t triangles [ 6 ] = { a, c, b, b, c, d };

				for ( uint32_t index : triangles )
					mesh.indices.push ( index );

			}

		}

	}

	float facing = 0.0f;

	for ( uint32_t t = first_index; t + 2 < static_cast < uint32_t > ( mesh.indices.count ( ) ); t += 3 ) {

		const float* a = mesh.vertices [ mesh.indices [ t ] ].position;
		const float* b = mesh.vertices [ mesh.indices [ t + 1 ] ].position;
		const float* c = mesh.vertices [ mesh.indices [ t + 2 ] ].position;
		float ab [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
		float ac [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
		float cross [ 3 ] = { ab [ 1 ] * ac [ 2 ] - ab [ 2 ] * ac [ 1 ], ab [ 2 ] * ac [ 0 ] - ab [ 0 ] * ac [ 2 ], ab [ 0 ] * ac [ 1 ] - ab [ 1 ] * ac [ 0 ] };

		facing += cross [ 0 ] * view_normal [ 0 ] + cross [ 1 ] * view_normal [ 1 ] + cross [ 2 ] * view_normal [ 2 ];

	}

	if ( facing > 0.0f ) {

		for ( uint32_t t = first_index; t + 2 < static_cast < uint32_t > ( mesh.indices.count ( ) ); t += 3 ) {

			uint32_t keep = mesh.indices [ t + 1 ];

			mesh.indices [ t + 1 ] = mesh.indices [ t + 2 ];
			mesh.indices [ t + 2 ] = keep;

		}

	}

	for ( uint32_t t = first_index; t + 2 < static_cast < uint32_t > ( mesh.indices.count ( ) ); t += 3 ) {

		map_vertex& a = mesh.vertices [ mesh.indices [ t ] ];
		map_vertex& b = mesh.vertices [ mesh.indices [ t + 1 ] ];
		map_vertex& c = mesh.vertices [ mesh.indices [ t + 2 ] ];
		float ab [ 3 ] = { b.position [ 0 ] - a.position [ 0 ], b.position [ 1 ] - a.position [ 1 ], b.position [ 2 ] - a.position [ 2 ] };
		float ac [ 3 ] = { c.position [ 0 ] - a.position [ 0 ], c.position [ 1 ] - a.position [ 1 ], c.position [ 2 ] - a.position [ 2 ] };
		float cross [ 3 ] = { ab [ 1 ] * ac [ 2 ] - ab [ 2 ] * ac [ 1 ], ab [ 2 ] * ac [ 0 ] - ab [ 0 ] * ac [ 2 ], ab [ 0 ] * ac [ 1 ] - ab [ 1 ] * ac [ 0 ] };

		for ( int32_t k = 0; k < 3; k++ ) {

			a.normal [ k ] -= cross [ k ];
			b.normal [ k ] -= cross [ k ];
			c.normal [ k ] -= cross [ k ];

		}

	}

	for ( uint32_t v = base; v < static_cast < uint32_t > ( mesh.vertices.count ( ) ); v++ ) {

		float* n = mesh.vertices [ v ].normal;
		float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			n [ k ] = length > 0.0f ? n [ k ] / length : view_normal [ k ];

	}

	return true;

}

void formats::bsp_faces ( bsp_file& file, map_scene& out ) {

	data_view faces = bsp_lump ( file, bsp_lump_faces );
	data_view texinfos = bsp_lump ( file, bsp_lump_texinfo );
	data_view models = bsp_lump ( file, bsp_lump_models );
	staple::list < bsp_face_key > keys;

	if ( !faces.size )
		faces = bsp_lump ( file, bsp_lump_faces_hdr );

	uint64_t face_count = faces.size / bsp_face_bytes;
	uint64_t model_count = models.size / bsp_model_bytes;

	for ( uint64_t m = 0; m < model_count; m++ ) {

		uint64_t first = read_u32 ( models.data + m * bsp_model_bytes + 40 );
		uint64_t count = read_u32 ( models.data + m * bsp_model_bytes + 44 );

		for ( uint64_t f = first; f < first + count && f < face_count; f++ ) {

			const uint8_t* face = faces.data + f * bsp_face_bytes;
			int32_t texinfo = static_cast < int16_t > ( read_u16 ( face + 10 ) );
			int32_t disp = static_cast < int16_t > ( read_u16 ( face + 12 ) );

			if ( texinfo < 0 || static_cast < uint64_t > ( texinfo + 1 ) * bsp_texinfo_bytes > texinfos.size ) {

				out.skipped_faces++;

				continue;

			}

			const uint8_t* info = texinfos.data + texinfo * bsp_texinfo_bytes;
			uint32_t flags = read_u32 ( info + 64 );
			int32_t texdata = static_cast < int32_t > ( read_u32 ( info + 68 ) );

			if ( flags & ( surface_sky | surface_sky_2d ) ) {

				out.sky_faces++;

				continue;

			}

			if ( flags & ( surface_nodraw | surface_hint | surface_skip | surface_trigger ) ) {

				out.skipped_faces++;

				continue;

			}

			int32_t mesh = bsp_mesh_for ( out, keys, file, texdata, static_cast < int32_t > ( m ), disp >= 0 );
			map_mesh& target = out.meshes [ static_cast < size_t > ( mesh ) ];

			target.surface_flags |= flags;

			if ( disp >= 0 ) {

				if ( bsp_displacement ( file, face, target ) )
					out.displacements++;
				else
					out.skipped_faces++;

			} else if ( bsp_brush_face ( file, face, target ) )
				out.brush_faces++;
			else
				out.skipped_faces++;

		}

	}

	for ( int32_t i = out.meshes.count ( ) - 1; i >= 0; i-- ) {

		if ( out.meshes [ static_cast < size_t > ( i ) ].indices.empty ( ) )
			out.meshes.remove_at ( static_cast < size_t > ( i ) );

	}

}

void formats::bsp_static_props ( bsp_file& file, map_scene& out ) {

	data_view game = bsp_lump ( file, bsp_lump_game );

	if ( game.size < 4 )
		return;

	uint32_t count = read_u32 ( game.data );

	for ( uint32_t g = 0; g < count && 4 + static_cast < uint64_t > ( g + 1 ) * bsp_game_lump_bytes <= game.size; g++ ) {

		const uint8_t* entry = game.data + 4 + g * bsp_game_lump_bytes;

		if ( read_u32 ( entry ) != bsp_game_props )
			continue;

		uint32_t flags = read_u16 ( entry + 4 );
		int32_t version = static_cast < int32_t > ( read_u16 ( entry + 6 ) );
		uint64_t offset = read_u32 ( entry + 8 );
		uint64_t length = read_u32 ( entry + 12 );
		staple::list < uint8_t > unpacked;
		const uint8_t* data = file.data + offset;

		if ( offset + length > file.size )
			return;

		if ( ( flags & 1 ) || ( length >= 17 && data [ 0 ] == 'L' && data [ 1 ] == 'Z' && data [ 2 ] == 'M' && data [ 3 ] == 'A' ) ) {

			if ( !unpack_source_lzma ( data, file.size - offset, unpacked ) )
				return;

			data = unpacked.data ( );
			length = static_cast < uint64_t > ( unpacked.count ( ) );

		}

		out.static_prop_version = version;

		uint64_t at = 0;

		if ( at + 4 > length )
			return;

		uint32_t names = read_u32 ( data );
		staple::list < staple::text > dictionary;

		at = 4;

		if ( at + static_cast < uint64_t > ( names ) * bsp_prop_name_bytes > length )
			return;

		for ( uint32_t n = 0; n < names; n++ ) {

			staple::text raw;
			const char* text = reinterpret_cast < const char* > ( data + at + n * bsp_prop_name_bytes );
			int32_t name_length = 0;

			while ( name_length < bsp_prop_name_bytes && text [ name_length ] )
				name_length++;

			widen_ascii ( text, name_length, raw );

			staple::writer clean;

			for ( const wchar_t* c = raw.get ( ); *c; c++ )
				clean.add ( *c == L'\\' ? L'/' : *c );

			dictionary.push ( staple::text ( clean.text ( ) ) );

		}

		at += static_cast < uint64_t > ( names ) * bsp_prop_name_bytes;

		if ( at + 4 > length )
			return;

		uint64_t leaves = read_u32 ( data + at );

		at += 4 + leaves * 2;

		if ( at + 4 > length )
			return;

		uint64_t props = read_u32 ( data + at );

		at += 4;

		if ( !props )
			return;

		uint64_t stride = ( length - at ) / props;
		const uint64_t sizes [ 8 ] = { 56, 60, 64, 68, 68, 72, 76, 80 };

		if ( version >= 4 && version <= 11 && ( length - at ) % props != 0 )
			stride = sizes [ version - 4 ];

		if ( stride < 56 || at + stride * props > length )
			return;

		for ( uint64_t p = 0; p < props; p++ ) {

			const uint8_t* item = data + at + p * stride;
			uint32_t type = read_u16 ( item + 24 );
			map_prop& made = out.props.emplace ( );

			for ( int32_t k = 0; k < 3; k++ ) {

				made.position [ k ] = math::bits_float ( read_u32 ( item + k * 4 ) );
				made.angles [ k ] = math::bits_float ( read_u32 ( item + 12 + k * 4 ) );

			}

			if ( type < static_cast < uint32_t > ( dictionary.count ( ) ) )
				made.model.set ( dictionary [ type ].get ( ) );

			made.flags = item [ 31 ];
			made.skin = static_cast < int32_t > ( read_u32 ( item + 32 ) );
			made.fade_min = math::bits_float ( read_u32 ( item + 36 ) );
			made.fade_max = math::bits_float ( read_u32 ( item + 40 ) );

			if ( version >= 11 && stride >= 80 ) {

				float scale = math::bits_float ( read_u32 ( item + 76 ) );

				made.scale = scale > 0.0f && scale < 1000.0f ? scale : 1.0f;

			}

			map_prop_matrix ( made );
			out.static_props++;

		}

		return;

	}

}

void formats::bsp_parse_vector ( const wchar_t* text, float* out ) {

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = 0.0f;

	if ( !text )
		return;

	const wchar_t* at = text;

	for ( int32_t k = 0; k < 3 && *at; k++ ) {

		while ( *at == L' ' )
			at++;

		wchar_t piece [ 64 ] = { };
		int32_t length = 0;

		while ( *at && *at != L' ' && length < 63 )
			piece [ length++ ] = *at++;

		double value = 0.0;

		if ( staple::parse_real ( piece, value ) )
			out [ k ] = static_cast < float > ( value );

	}

}

void formats::bsp_entities ( bsp_file& file, map_scene& out ) {

	data_view lump = bsp_lump ( file, bsp_lump_entities );
	uint64_t at = 0;
	staple::list < wchar_t > token;
	staple::list < wchar_t > value;
	bool quoted = false;
	map_entity* current = nullptr;

	while ( kv_token ( lump.data, lump.size, at, token, quoted, false ) ) {

		if ( !quoted && token [ 0 ] == L'{' ) {

			current = &out.entities.emplace ( );

			continue;

		}

		if ( !quoted && token [ 0 ] == L'}' ) {

			current = nullptr;

			continue;

		}

		if ( !token [ 0 ] && !quoted )
			break;

		if ( !kv_token ( lump.data, lump.size, at, value, quoted, false ) )
			break;

		if ( !current )
			continue;

		map_pair& pair = current->pairs.emplace ( );

		pair.key.set ( token.data ( ) );
		pair.value.set ( value.data ( ) );

	}

	for ( const map_entity& entity : out.entities ) {

		const wchar_t* type = map_entity_value ( entity, L"classname" );
		const wchar_t* model = map_entity_value ( entity, L"model" );

		if ( !type )
			continue;

		if ( !staple::compare_folded ( type, L"worldspawn" ) ) {

			const wchar_t* sky = map_entity_value ( entity, L"skyname" );

			out.sky.set ( sky ? sky : L"" );

			continue;

		}

		if ( staple::find_folded ( type, L"prop_" ) != 0 || !model || !staple::ends_with_folded ( model, L".mdl" ) )
			continue;

		map_prop& made = out.props.emplace ( );
		const wchar_t* skin = map_entity_value ( entity, L"skin" );
		const wchar_t* scale = map_entity_value ( entity, L"modelscale" );
		int64_t skin_value = 0;
		double scale_value = 1.0;
		staple::writer clean;

		for ( const wchar_t* c = model; *c; c++ )
			clean.add ( *c == L'\\' ? L'/' : *c );

		made.model.set ( clean.text ( ) );
		made.from_entity = true;
		bsp_parse_vector ( map_entity_value ( entity, L"origin" ), made.position );
		bsp_parse_vector ( map_entity_value ( entity, L"angles" ), made.angles );

		if ( skin && staple::parse_integer ( skin, skin_value ) )
			made.skin = static_cast < int32_t > ( skin_value );

		if ( scale && staple::parse_real ( scale, scale_value ) && scale_value > 0.0 )
			made.scale = static_cast < float > ( scale_value );

		map_prop_matrix ( made );

	}

}

bool formats::load_bsp ( const uint8_t* data, uint64_t size, map_scene& out, staple::text& problem ) {

	out = map_scene ( );

	bsp_file file;

	if ( !open_bsp ( data, size, file ) ) {

		problem.set ( L"This is not a Source BSP map (version 19 to 21)." );

		return false;

	}

	out.version = file.version;
	bsp_faces ( file, out );
	bsp_static_props ( file, out );
	bsp_entities ( file, out );
	map_scene_bounds ( out );

	if ( out.meshes.empty ( ) ) {

		problem.set ( L"The map has no drawable faces." );

		return false;

	}

	return true;

}

bool formats::open_bsp_archive ( const uint8_t* data, uint64_t size, const wchar_t* name, asset_archive& out ) {

	bsp_file file;

	if ( !open_bsp ( data, size, file ) )
		return false;

	out.format = archive_format::BSP;
	out.note.set ( staple::writer ( ).add ( L"version " ).number ( file.version ).text ( ) );

	asset_entry& self = out.entries.emplace ( );
	const wchar_t* leaf = name && *name ? name : L"map.bsp";

	self.path.set ( staple::ends_with_folded ( leaf, L".bsp" ) ? leaf : staple::writer ( ).add ( leaf ).add ( L".bsp" ).text ( ) );
	self.offset = 0;
	self.packed = size;
	self.size = size;
	self.method = pack_method::STORED;
	self.extra = zip_raw_entry;
	self.part = -1;
	self.kind = asset_kind::MESH;

	uint64_t pak_at = file.offsets [ bsp_lump_pakfile ];
	uint64_t pak_size = file.lengths [ bsp_lump_pakfile ];

	if ( pak_size )
		open_zip ( data + pak_at, pak_size, pak_at, out );

	out.format = archive_format::BSP;

	return true;

}