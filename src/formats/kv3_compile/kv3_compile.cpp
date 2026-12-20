#include "formats/kv3_compile/kv3_compile.h"
#include "formats/kv3_text/kv3_text.h"
#include "formats/kv3_writer/kv3_writer.h"
#include "formats/resource_writer/resource_writer.h"

int32_t formats::resource_data_block ( const uint8_t* data, uint64_t size, const resource_info& info ) {

	for ( int32_t i = 0; i < info.blocks.count ( ); i++ ) {

		const resource_block& block = info.blocks [ static_cast < size_t > ( i ) ];

		if ( block.name [ 0 ] == 'D' && block.name [ 1 ] == 'A' && block.name [ 2 ] == 'T' && block.name [ 3 ] == 'A' && block_is_kv3 ( data, size, block ) )
			return i;

	}

	return -1;

}

bool formats::resource_data_tree ( const uint8_t* data, uint64_t size, kv3_tree& out ) {

	resource_info info;
	kv3_document document;

	out = kv3_tree ( );

	if ( !data || !read_resource ( data, size, info ) )
		return false;

	int32_t block = resource_data_block ( data, size, info );

	if ( block < 0 )
		return false;

	const resource_block& chosen = info.blocks [ static_cast < size_t > ( block ) ];

	return parse_kv3 ( data + chosen.offset, chosen.size, document ) && tree_from_document ( document, out ) && out.root >= 0;

}

bool formats::resource_data_text ( const uint8_t* data, uint64_t size, staple::list < char >& out ) {

	kv3_tree tree;

	out.clear ( );

	if ( !resource_data_tree ( data, size, tree ) )
		return false;

	kv3_write_text ( tree, out );

	return true;

}

void formats::kv3_adopt_types ( const kv3_tree& original, int32_t left, kv3_tree& edited, int32_t right, int32_t depth ) {

	if ( left < 0 || right < 0 || depth > kv3_adopt_depth )
		return;

	const kv3_item& from = original.items [ static_cast < size_t > ( left ) ];
	kv3_item& to = edited.items [ static_cast < size_t > ( right ) ];

	if ( from.kind != to.kind )
		return;

	to.type = from.type;
	to.element = from.element;

	if ( from.kind == kv3_kind::OBJECT ) {

		staple::list < int32_t > children = to.children;

		for ( int32_t child : children ) {

			if ( !edited.items [ static_cast < size_t > ( child ) ].alive )
				continue;

			kv3_adopt_types ( original, tree_child ( original, left, edited.items [ static_cast < size_t > ( child ) ].key.get ( ) ), edited, child, depth + 1 );

		}

		return;

	}

	if ( from.kind != kv3_kind::ARRAY )
		return;

	staple::list < int32_t > before;
	staple::list < int32_t > after;

	for ( int32_t child : from.children )
		if ( original.items [ static_cast < size_t > ( child ) ].alive )
			before.push ( child );

	for ( int32_t child : to.children )
		if ( edited.items [ static_cast < size_t > ( child ) ].alive )
			after.push ( child );

	for ( int32_t i = 0; i < before.count ( ) && i < after.count ( ); i++ )
		kv3_adopt_types ( original, before [ static_cast < size_t > ( i ) ], edited, after [ static_cast < size_t > ( i ) ], depth + 1 );

}

bool formats::compile_kv3_resource ( const uint8_t* original, uint64_t original_size, const uint8_t* text, uint64_t text_size, staple::list < uint8_t >& out, staple::text& problem ) {

	kv3_tree tree;
	kv3_tree before;
	staple::list < uint8_t > kv3;

	out.clear ( );

	if ( text_size >= 3 && text [ 0 ] == 0xEF && text [ 1 ] == 0xBB && text [ 2 ] == 0xBF ) {

		text += 3;
		text_size -= 3;

	}

	if ( !kv3_read_text ( text, text_size, tree, problem ) )
		return false;

	if ( original && resource_data_tree ( original, original_size, before ) )
		kv3_adopt_types ( before, before.root, tree, tree.root, 0 );

	if ( !kv3_write_binary ( tree, true, kv3 ) ) {

		problem.set ( L"The KeyValues3 data could not be encoded" );

		return false;

	}

	build_particle_resource ( original, original_size, kv3, out );

	return true;

}