#include "formats/mdl/mdl.h"
#include "formats/model/model.h"
#include "formats/vmt/vmt.h"
#include "staple/math/math.h"
#include "staple/strings/strings.h"
#include "staple/writer/writer.h"

bool formats::mdl_string ( const uint8_t* data, uint64_t size, uint64_t at, staple::text& out ) {

	out.set ( L"" );

	if ( at >= size )
		return false;

	uint64_t end = at;

	while ( end < size && data [ end ] && end - at < 512 )
		end++;

	widen_ascii ( reinterpret_cast < const char* > ( data + at ), static_cast < int32_t > ( end - at ), out );

	return true;

}

bool formats::read_mdl_info ( const uint8_t* data, uint64_t size, studio_info& out ) {

	out = studio_info ( );

	if ( !data || size < mdl_header_bytes || read_u32 ( data ) != mdl_signature )
		return false;

	out.version = static_cast < int32_t > ( read_u32 ( data + 4 ) );

	if ( out.version < mdl_version_low || out.version > mdl_version_high )
		return false;

	char name [ 65 ] = { };

	for ( int32_t i = 0; i < 64; i++ )
		name [ i ] = static_cast < char > ( data [ 12 + i ] );

	widen_ascii ( name, 64, out.name );

	uint32_t textures = read_u32 ( data + 204 );
	uint64_t textures_at = read_u32 ( data + 208 );
	uint32_t paths = read_u32 ( data + 212 );
	uint64_t paths_at = read_u32 ( data + 216 );

	out.skin_refs = static_cast < int32_t > ( read_u32 ( data + 220 ) );
	out.skin_families = static_cast < int32_t > ( read_u32 ( data + 224 ) );

	uint64_t skins_at = read_u32 ( data + 228 );

	if ( textures > 1024 || paths > 256 || out.skin_refs < 0 || out.skin_families < 0 || out.skin_refs > 1024 || out.skin_families > 256 )
		return false;

	for ( uint32_t t = 0; t < textures && textures_at + ( t + 1 ) * mdl_texture_bytes <= size; t++ ) {

		uint64_t at = textures_at + t * mdl_texture_bytes;

		mdl_string ( data, size, at + read_u32 ( data + at ), out.textures.emplace ( ) );

	}

	for ( uint32_t p = 0; p < paths && paths_at + ( p + 1 ) * 4 <= size; p++ )
		mdl_string ( data, size, read_u32 ( data + paths_at + p * 4 ), out.search_paths.emplace ( ) );

	if ( skins_at + static_cast < uint64_t > ( out.skin_refs ) * out.skin_families * 2 > size ) {

		out.skin_families = 0;
		out.skin_refs = 0;

	}

	for ( int32_t i = 0; i < out.skin_refs * out.skin_families; i++ )
		out.skins.push ( static_cast < int32_t > ( static_cast < int16_t > ( read_u16 ( data + skins_at + i * 2 ) ) ) );

	return true;

}

void formats::read_mdl_bones ( const uint8_t* data, uint64_t size, model_mesh& out ) {

	uint32_t bones = read_u32 ( data + 156 );
	uint64_t bones_at = read_u32 ( data + 160 );

	for ( uint32_t b = 0; b < bones && b < static_cast < uint32_t > ( model_bone_limit ) && bones_at + ( b + 1 ) * mdl_bone_bytes <= size; b++ ) {

		uint64_t at = bones_at + b * mdl_bone_bytes;
		model_bone& bone = out.bones.emplace ( );
		float position [ 3 ];
		float quaternion [ 4 ];

		mdl_string ( data, size, at + read_u32 ( data + at ), bone.name );
		bone.parent = static_cast < int32_t > ( read_u32 ( data + at + 4 ) );

		for ( int32_t k = 0; k < 3; k++ )
			position [ k ] = math::bits_float ( read_u32 ( data + at + 32 + k * 4 ) );

		for ( int32_t k = 0; k < 4; k++ )
			quaternion [ k ] = math::bits_float ( read_u32 ( data + at + 44 + k * 4 ) );

		source_to_view ( position, bone.position );
		source_to_view ( quaternion, bone.rotation );
		bone.rotation [ 3 ] = quaternion [ 3 ];

	}

	build_bone_matrices ( out );

}

void formats::studio_material_candidates ( const studio_info& info, int32_t texture, staple::list < staple::text >& out ) {

	out.clear ( );

	if ( texture < 0 || texture >= info.textures.count ( ) )
		return;

	const wchar_t* name = info.textures [ static_cast < size_t > ( texture ) ].get ( );

	for ( const staple::text& folder : info.search_paths ) {

		staple::writer joined;

		joined.add ( folder.get ( ) );

		if ( joined.size ( ) && joined.text ( ) [ joined.size ( ) - 1 ] != L'/' && joined.text ( ) [ joined.size ( ) - 1 ] != L'\\' )
			joined.add ( L"/" );

		joined.add ( name );
		vmt_file_path ( joined.text ( ), L"materials/", L".vmt", out.emplace ( ) );

	}

	vmt_file_path ( name, L"materials/", L".vmt", out.emplace ( ) );

}

void formats::studio_set_materials ( model_mesh& mesh, const studio_info& info, const staple::list < staple::text >& resolved ) {

	mesh.material_groups.clear ( );

	for ( int32_t f = 0; f < info.skin_families; f++ ) {

		material_group& group = mesh.material_groups.emplace ( );

		group.name.set ( staple::writer ( ).add ( L"Skin " ).number ( f ).text ( ) );

		for ( int32_t k = 0; k < info.skin_refs; k++ ) {

			int32_t texture = info.skins [ static_cast < size_t > ( f * info.skin_refs + k ) ];

			group.materials.push ( staple::text ( texture >= 0 && texture < resolved.count ( ) ? resolved [ static_cast < size_t > ( texture ) ].get ( ) : L"" ) );

		}

	}

	for ( int32_t p = 0; p < mesh.parts.count ( ) && p < info.part_refs.count ( ); p++ ) {

		int32_t ref = info.part_refs [ static_cast < size_t > ( p ) ];
		int32_t texture = ref >= 0 && ref < info.skin_refs && info.skin_families > 0 ? info.skins [ static_cast < size_t > ( ref ) ] : ref;

		mesh.parts [ static_cast < size_t > ( p ) ].material.set ( texture >= 0 && texture < resolved.count ( ) ? resolved [ static_cast < size_t > ( texture ) ].get ( ) : L"" );

	}

}

void formats::studio_sibling_paths ( const wchar_t* mdl_path, staple::text& vvd, staple::list < staple::text >& vtx ) {

	staple::writer stem;
	int32_t length = staple::text_length ( mdl_path );

	vtx.clear ( );

	for ( int32_t i = 0; i < length - ( staple::ends_with_folded ( mdl_path, L".mdl" ) ? 4 : 0 ); i++ )
		stem.add ( mdl_path [ i ] );

	vvd.set ( staple::writer ( ).add ( stem.text ( ) ).add ( L".vvd" ).text ( ) );

	const wchar_t* endings [ 4 ] = { L".dx90.vtx", L".dx80.vtx", L".sw.vtx", L".vtx" };

	for ( const wchar_t* ending : endings )
		vtx.push ( staple::text ( staple::writer ( ).add ( stem.text ( ) ).add ( ending ).text ( ) ) );

}

bool formats::load_studio_model ( const uint8_t* mdl, uint64_t mdl_size, const uint8_t* vvd, uint64_t vvd_size, const uint8_t* vtx, uint64_t vtx_size, model_mesh& out, studio_info& info, staple::text& problem ) {

	out = model_mesh ( );

	if ( !read_mdl_info ( mdl, mdl_size, info ) ) {

		problem.set ( L"This is not a Source studio model (version 44 to 49)." );

		return false;

	}

	int32_t vertex_lods = 0;
	vtx_file mesh_file;

	if ( !read_vvd ( vvd, vvd_size, out.vertices, vertex_lods ) ) {

		problem.set ( L"The model's .vvd vertex file is missing or unreadable." );

		return false;

	}

	if ( !open_vtx ( vtx, vtx_size, info.version, mesh_file ) ) {

		problem.set ( L"The model's .vtx mesh file is missing or unreadable." );

		return false;

	}

	read_mdl_bones ( mdl, mdl_size, out );
	out.name.set ( info.name.get ( ) );

	for ( const model_vertex& vertex : out.vertices ) {

		if ( vertex.weights [ 1 ] > 0.0f || vertex.bones [ 0 ] ) {

			out.skinned = out.bones.count ( ) > 1;

			break;

		}

	}

	uint32_t body_parts = read_u32 ( mdl + 232 );
	uint64_t body_parts_at = read_u32 ( mdl + 236 );
	uint32_t vertex_count = static_cast < uint32_t > ( out.vertices.count ( ) );
	int32_t group = 0;
	int32_t lod_count = 1;
	staple::list < uint32_t > triangles;

	out.default_groups = 0;
	info.body_parts = static_cast < int32_t > ( body_parts );

	for ( uint32_t b = 0; b < body_parts && b < 256 && body_parts_at + ( b + 1 ) * mdl_body_part_bytes <= mdl_size; b++ ) {

		uint64_t body = body_parts_at + b * mdl_body_part_bytes;
		staple::text body_name;
		uint32_t models = read_u32 ( mdl + body + 4 );
		uint64_t models_at = body + read_u32 ( mdl + body + 12 );

		mdl_string ( mdl, mdl_size, body + read_u32 ( mdl + body ), body_name );

		for ( uint32_t m = 0; m < models && m < 256 && models_at + ( m + 1 ) * mdl_model_bytes <= mdl_size; m++ ) {

			uint64_t model = models_at + m * mdl_model_bytes;
			uint32_t meshes = read_u32 ( mdl + model + 72 );
			uint64_t meshes_at = model + read_u32 ( mdl + model + 76 );
			uint32_t model_first = read_u32 ( mdl + model + 84 ) / static_cast < uint32_t > ( vvd_vertex_bytes );
			char model_name [ 65 ] = { };
			staple::writer label;
			uint64_t group_bit = group < mdl_group_limit ? 1ull << group : 0;

			for ( int32_t i = 0; i < 64; i++ )
				model_name [ i ] = static_cast < char > ( mdl [ model + i ] );

			if ( models > 1 ) {

				staple::text choice;

				widen_ascii ( model_name, 64, choice );
				label.add ( body_name.get ( ) ).add ( L"_@" ).number ( m ).add ( L"#&" ).add ( choice.empty ( ) ? L"blank" : choice.get ( ) );

			} else
				label.add ( body_name.get ( ) );

			out.mesh_names.emplace ( );
			widen_ascii ( model_name, 64, out.mesh_names [ static_cast < size_t > ( out.mesh_names.count ( ) - 1 ) ] );

			if ( group < mdl_group_limit ) {

				out.mesh_groups.push ( staple::text ( label.text ( ) ) );

				if ( m == 0 )
					out.default_groups |= group_bit;

			}

			group++;
			info.models++;

			for ( uint32_t k = 0; k < meshes && k < 1024 && meshes_at + ( k + 1 ) * mdl_mesh_bytes <= mdl_size; k++ ) {

				uint64_t mesh = meshes_at + k * mdl_mesh_bytes;
				int32_t material = static_cast < int32_t > ( read_u32 ( mdl + mesh ) );
				uint32_t mesh_first = model_first + read_u32 ( mdl + mesh + 12 );

				info.meshes++;

				for ( int32_t lod = 0; lod < vtx_lod_limit; lod++ ) {

					int32_t lods = 0;
					int32_t vtx_meshes = 0;
					uint64_t at = vtx_mesh_at ( mesh_file, static_cast < int32_t > ( b ), static_cast < int32_t > ( m ), lod, static_cast < int32_t > ( k ), lods, vtx_meshes );

					if ( lod >= lods )
						break;

					lod_count = lods > lod_count ? ( lods < vtx_lod_limit ? lods : vtx_lod_limit ) : lod_count;

					if ( !at || !vtx_mesh_triangles ( mesh_file, at, triangles ) || triangles.empty ( ) )
						continue;

					model_part& part = out.parts.emplace ( );

					part.first_index = static_cast < uint32_t > ( out.indices.count ( ) );
					part.mesh = static_cast < int32_t > ( k );
					part.lod_mask = 1u << lod;
					part.group_mask = group_bit;

					for ( uint32_t index : triangles )
						out.indices.push ( mesh_first + index < vertex_count ? mesh_first + index : 0 );

					part.index_count = static_cast < uint32_t > ( out.indices.count ( ) ) - part.first_index;
					info.part_refs.push ( material );

				}

			}

		}

	}

	if ( out.parts.empty ( ) || out.indices.empty ( ) ) {

		problem.set ( L"The model's meshes did not decode." );

		return false;

	}

	staple::list < staple::text > resolved;
	staple::list < staple::text > candidates;

	for ( int32_t t = 0; t < info.textures.count ( ); t++ ) {

		studio_material_candidates ( info, t, candidates );
		resolved.push ( candidates.empty ( ) ? staple::text ( L"" ) : candidates [ 0 ] );

	}

	studio_set_materials ( out, info, resolved );
	out.lod_count = lod_count;
	model_bounds ( out, 1, out.default_groups );

	return true;

}