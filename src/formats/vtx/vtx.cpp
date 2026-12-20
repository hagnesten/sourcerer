#include "formats/vtx/vtx.h"
#include "formats/model/model.h"

uint64_t formats::vtx_mesh_at ( const vtx_file& file, int32_t body, int32_t model, int32_t lod, int32_t mesh, int32_t& lods, int32_t& meshes ) {

	lods = 0;
	meshes = 0;

	const uint8_t* data = file.data;
	uint64_t size = file.size;

	if ( body < 0 || body >= file.body_parts )
		return 0;

	uint64_t body_at = read_u32 ( data + 32 ) + static_cast < uint64_t > ( body ) * 8;

	if ( body_at + 8 > size )
		return 0;

	int32_t models = static_cast < int32_t > ( read_u32 ( data + body_at ) );
	uint64_t model_at = body_at + read_u32 ( data + body_at + 4 ) + static_cast < uint64_t > ( model ) * 8;

	if ( model < 0 || model >= models || model_at + 8 > size )
		return 0;

	lods = static_cast < int32_t > ( read_u32 ( data + model_at ) );

	uint64_t lod_at = model_at + read_u32 ( data + model_at + 4 ) + static_cast < uint64_t > ( lod ) * 12;

	if ( lod < 0 || lod >= lods || lod_at + 12 > size )
		return 0;

	meshes = static_cast < int32_t > ( read_u32 ( data + lod_at ) );

	uint64_t mesh_at = lod_at + read_u32 ( data + lod_at + 4 ) + static_cast < uint64_t > ( mesh ) * vtx_mesh_bytes;

	if ( mesh < 0 || mesh >= meshes || mesh_at + vtx_mesh_bytes > size )
		return 0;

	return mesh_at;

}

bool formats::vtx_groups_fit ( const vtx_file& file, uint64_t mesh ) {

	const uint8_t* data = file.data;
	uint64_t size = file.size;
	uint32_t groups = read_u32 ( data + mesh );
	uint64_t groups_at = mesh + read_u32 ( data + mesh + 4 );

	if ( groups > 64 || groups_at + groups * file.group_bytes > size )
		return false;

	for ( uint32_t g = 0; g < groups; g++ ) {

		uint64_t group = groups_at + g * file.group_bytes;
		uint64_t vertices = read_u32 ( data + group );
		uint64_t vertices_at = group + read_u32 ( data + group + 4 );
		uint64_t indices = read_u32 ( data + group + 8 );
		uint64_t indices_at = group + read_u32 ( data + group + 12 );
		uint64_t strips = read_u32 ( data + group + 16 );
		uint64_t strips_at = group + read_u32 ( data + group + 20 );

		if ( vertices_at + vertices * vtx_vertex_bytes > size || indices_at + indices * 2 > size || strips_at + strips * file.strip_bytes > size || strips > 65536 )
			return false;

		for ( uint64_t i = 0; i < indices; i++ ) {

			if ( read_u16 ( data + indices_at + i * 2 ) >= vertices )
				return false;

		}

		for ( uint64_t s = 0; s < strips; s++ ) {

			uint64_t strip = strips_at + s * file.strip_bytes;
			uint64_t count = read_u32 ( data + strip );
			uint64_t first = read_u32 ( data + strip + 4 );

			if ( first + count > indices )
				return false;

		}

	}

	return true;

}

bool formats::open_vtx ( const uint8_t* data, uint64_t size, int32_t studio_version, vtx_file& out ) {

	out = vtx_file ( );

	if ( !data || size < vtx_header_bytes || static_cast < int32_t > ( read_u32 ( data ) ) != vtx_version )
		return false;

	out.data = data;
	out.size = size;
	out.lods = static_cast < int32_t > ( read_u32 ( data + 20 ) );
	out.body_parts = static_cast < int32_t > ( read_u32 ( data + 28 ) );

	if ( out.body_parts < 0 || out.body_parts > 1024 || read_u32 ( data + 32 ) + static_cast < uint64_t > ( out.body_parts ) * 8 > size )
		return false;

	bool topology = studio_version >= 49;

	for ( int32_t attempt = 0; attempt < 2; attempt++ ) {

		bool wide = attempt == 0 ? topology : !topology;
		bool fits = true;
		bool any = false;

		out.group_bytes = wide ? vtx_group_bytes_topology : vtx_group_bytes;
		out.strip_bytes = wide ? vtx_strip_bytes_topology : vtx_strip_bytes;

		for ( int32_t body = 0; body < out.body_parts && fits; body++ ) {

			for ( int32_t model = 0; fits; model++ ) {

				int32_t lods = 0;
				int32_t meshes = 0;
				uint64_t first = vtx_mesh_at ( out, body, model, 0, 0, lods, meshes );

				if ( !lods )
					break;

				for ( int32_t mesh = 0; first && mesh < meshes && fits; mesh++ ) {

					uint64_t at = vtx_mesh_at ( out, body, model, 0, mesh, lods, meshes );

					fits = at && vtx_groups_fit ( out, at );
					any = true;

				}

			}

		}

		if ( fits || !any )
			return true;

	}

	return false;

}

bool formats::vtx_mesh_triangles ( const vtx_file& file, uint64_t mesh, staple::list < uint32_t >& out ) {

	out.clear ( );

	if ( !mesh || !vtx_groups_fit ( file, mesh ) )
		return false;

	const uint8_t* data = file.data;
	uint32_t groups = read_u32 ( data + mesh );
	uint64_t groups_at = mesh + read_u32 ( data + mesh + 4 );

	for ( uint32_t g = 0; g < groups; g++ ) {

		uint64_t group = groups_at + g * file.group_bytes;
		uint64_t vertices_at = group + read_u32 ( data + group + 4 );
		uint64_t indices_at = group + read_u32 ( data + group + 12 );
		uint64_t strips = read_u32 ( data + group + 16 );
		uint64_t strips_at = group + read_u32 ( data + group + 20 );

		for ( uint64_t s = 0; s < strips; s++ ) {

			uint64_t strip = strips_at + s * file.strip_bytes;
			uint64_t count = read_u32 ( data + strip );
			uint64_t first = read_u32 ( data + strip + 4 );
			uint32_t flags = data [ strip + 18 ];
			uint32_t corner [ 3 ];

			if ( flags & vtx_strip_strip ) {

				for ( uint64_t i = 0; i + 2 < count; i++ ) {

					for ( int32_t k = 0; k < 3; k++ )
						corner [ k ] = read_u16 ( data + vertices_at + static_cast < uint64_t > ( read_u16 ( data + indices_at + ( first + i + k ) * 2 ) ) * vtx_vertex_bytes + 4 );

					if ( corner [ 0 ] == corner [ 1 ] || corner [ 1 ] == corner [ 2 ] || corner [ 0 ] == corner [ 2 ] )
						continue;

					out.push ( corner [ 0 ] );
					out.push ( corner [ ( i & 1 ) ? 2 : 1 ] );
					out.push ( corner [ ( i & 1 ) ? 1 : 2 ] );

				}

				continue;

			}

			for ( uint64_t i = 0; i + 2 < count; i += 3 ) {

				for ( int32_t k = 0; k < 3; k++ )
					out.push ( read_u16 ( data + vertices_at + static_cast < uint64_t > ( read_u16 ( data + indices_at + ( first + i + k ) * 2 ) ) * vtx_vertex_bytes + 4 ) );

			}

		}

	}

	return true;

}