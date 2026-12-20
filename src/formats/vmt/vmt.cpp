#include "formats/vmt/vmt.h"
#include "staple/strings/strings.h"
#include "staple/writer/writer.h"

const wchar_t* const formats::vmt_texture_keys [ vmt_texture_key_count ] = { L"$basetexture", L"$basetexture2", L"$bumpmap", L"$bumpmap2", L"$normalmap", L"$envmapmask", L"$selfillummask", L"$detail", L"$blendmodulatetexture", L"$phongexponenttexture", L"$lightwarptexture", L"$envmap", L"$iris", L"$corneatexture", L"$ambientoccltexture", L"$texture2", L"$dudvmap", L"$refracttexture", L"$reflecttexture", L"$hdrbasetexture", L"$hdrcompressedtexture", L"$tintmasktexture" };

void formats::vmt_set ( vmt_material& material, const wchar_t* key, const wchar_t* value ) {

	for ( vmt_param& param : material.params ) {

		if ( !staple::compare_folded ( param.key.get ( ), key ) ) {

			param.value.set ( value );

			return;

		}

	}

	vmt_param& made = material.params.emplace ( );

	made.key.set ( key );
	made.value.set ( value );

}

void formats::vmt_collect ( const kv_tree& tree, int32_t block, vmt_material& out ) {

	for ( int32_t child = tree.nodes [ static_cast < size_t > ( block ) ].first; child >= 0; child = tree.nodes [ static_cast < size_t > ( child ) ].next ) {

		const kv_node& node = tree.nodes [ static_cast < size_t > ( child ) ];

		if ( !node.block )
			vmt_set ( out, node.key.get ( ), node.value.get ( ) );

	}

}

bool formats::parse_vmt ( const uint8_t* data, uint64_t size, vmt_material& out ) {

	out = vmt_material ( );

	kv_tree tree;

	if ( !parse_keyvalues ( data, size, tree, false ) )
		return false;

	int32_t shader = tree.nodes [ 0 ].first;

	while ( shader >= 0 && !tree.nodes [ static_cast < size_t > ( shader ) ].block )
		shader = tree.nodes [ static_cast < size_t > ( shader ) ].next;

	if ( shader < 0 )
		return false;

	out.shader.set ( tree.nodes [ static_cast < size_t > ( shader ) ].key.get ( ) );
	out.patch = !staple::compare_folded ( out.shader.get ( ), L"patch" );

	if ( !out.patch ) {

		vmt_collect ( tree, shader, out );

		return true;

	}

	out.include.set ( kv_value ( tree, shader, L"include" ) );

	const wchar_t* sections [ 2 ] = { L"insert", L"replace" };

	for ( const wchar_t* section : sections ) {

		int32_t found = kv_find ( tree, shader, section );

		if ( found >= 0 && tree.nodes [ static_cast < size_t > ( found ) ].block )
			vmt_collect ( tree, found, out );

	}

	return true;

}

void formats::vmt_apply_patch ( vmt_material& base, const vmt_material& patch ) {

	for ( const vmt_param& param : patch.params )
		vmt_set ( base, param.key.get ( ), param.value.get ( ) );

}

const wchar_t* formats::vmt_value ( const vmt_material& material, const wchar_t* key ) {

	for ( const vmt_param& param : material.params ) {

		if ( !staple::compare_folded ( param.key.get ( ), key ) )
			return param.value.get ( );

	}

	return nullptr;

}

bool formats::vmt_flag ( const vmt_material& material, const wchar_t* key ) {

	const wchar_t* value = vmt_value ( material, key );
	double number = 0.0;

	return value && staple::parse_real ( value, number ) && number != 0.0;

}

bool formats::vmt_is_texture_key ( const wchar_t* key ) {

	for ( const wchar_t* item : vmt_texture_keys ) {

		if ( !staple::compare_folded ( key, item ) )
			return true;

	}

	return false;

}

void formats::vmt_file_path ( const wchar_t* value, const wchar_t* folder, const wchar_t* extension, staple::text& out ) {

	staple::writer made;
	staple::writer clean;

	for ( const wchar_t* at = value; at && *at; at++ ) {

		wchar_t c = *at == L'\\' ? L'/' : *at;

		if ( c == L'/' && ( !clean.size ( ) || clean.text ( ) [ clean.size ( ) - 1 ] == L'/' ) )
			continue;

		clean.add ( c );

	}

	const wchar_t* body = clean.text ( );
	int32_t folder_length = staple::text_length ( folder );

	if ( folder_length && staple::find_folded ( body, folder ) == 0 )
		body += folder_length;

	made.add ( folder ).add ( body );

	if ( !staple::ends_with_folded ( body, extension ) )
		made.add ( extension );

	out.set ( made.text ( ) );

}

bool formats::vmt_texture ( const vmt_material& material, const wchar_t* key, staple::text& out ) {

	const wchar_t* value = vmt_value ( material, key );

	out.set ( L"" );

	if ( !value || !*value || !staple::compare_folded ( value, L"env_cubemap" ) )
		return false;

	vmt_file_path ( value, L"materials/", L".vtf", out );

	return true;

}

int32_t formats::vmt_value_kind ( const wchar_t* key, const wchar_t* value ) {

	int64_t whole = 0;
	double real = 0.0;

	if ( vmt_is_texture_key ( key ) && staple::compare_folded ( value, L"env_cubemap" ) )
		return material_param_texture;

	if ( value [ 0 ] == L'[' || value [ 0 ] == L'{' )
		return material_param_vector;

	if ( staple::parse_integer ( value, whole ) && !staple::contains_folded ( value, L"." ) )
		return material_param_int;

	if ( staple::parse_real ( value, real ) )
		return material_param_float;

	return material_param_attribute;

}

void formats::vmt_material_info ( const vmt_material& material, const wchar_t* name, material_info& out ) {

	out = material_info ( );
	out.name.set ( name );
	out.shader.set ( material.shader.get ( ) );

	for ( const vmt_param& param : material.params ) {

		material_param& made = out.params.emplace ( );

		made.kind = vmt_value_kind ( param.key.get ( ), param.value.get ( ) );
		made.name.set ( param.key.get ( ) );

		if ( made.kind == material_param_texture )
			vmt_file_path ( param.value.get ( ), L"materials/", L".vtf", made.value );
		else
			made.value.set ( param.value.get ( ) );

	}

}