#include "browser/common/markup/markup.h"
#include "formats/map_world/map_world.h"
#include "formats/kv3_edit/kv3_edit.h"
#include "formats/kv3_text/kv3_text.h"
#include "staple/strings/strings.h"

bool stage::read_markup ( const uint8_t* data, uint64_t size, staple::list < sticker_slot >& slots, staple::list < charm_anchor >& anchors, staple::text& problem ) {

	problem.set ( L"" );
	slots.clear ( );
	anchors.clear ( );

	formats::kv3_document document;

	if ( !formats::read_resource_data ( data, size, document ) )
		return false;

	const wchar_t* text = formats::kv3_string ( document, formats::kv3_child ( document, 0, L"m_modelInfo" ), L"m_keyValueText" );

	if ( !text || !*text )
		return false;

	staple::list < uint8_t > bytes;

	for ( const wchar_t* at = text; *at; at++ )
		bytes.push ( static_cast < uint8_t > ( *at < 128 ? *at : '?' ) );

	formats::kv3_tree tree;

	if ( !formats::kv3_read_text ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), tree, problem ) )
		return false;

	int32_t stickers = formats::tree_child ( tree, tree.root, L"StickerMarkup" );
	int32_t charms = formats::tree_child ( tree, tree.root, L"KeychainMarkup" );

	for ( int32_t k = 0; stickers >= 0 && k < tree.items [ static_cast < size_t > ( stickers ) ].children.count ( ); k++ ) {

		int32_t item = tree.items [ static_cast < size_t > ( stickers ) ].children [ static_cast < size_t > ( k ) ];
		int32_t offset = formats::tree_child ( tree, item, L"Offset" );
		sticker_slot& made = slots.emplace ( );

		made.mesh.set ( formats::tree_string ( tree, item, L"Mesh" ) );
		made.special.set ( formats::tree_string ( tree, item, L"SpecialIdentifier" ) );
		made.scale = static_cast < float > ( formats::tree_number ( tree, item, L"Scale", 1.0 ) );
		made.rotation = static_cast < float > ( formats::tree_number ( tree, item, L"Rotation", 0.0 ) );

		for ( int32_t i = 0; offset >= 0 && i < 2 && i < tree.items [ static_cast < size_t > ( offset ) ].children.count ( ); i++ )
			made.offset [ i ] = static_cast < float > ( formats::tree_number ( tree, tree.items [ static_cast < size_t > ( offset ) ].children [ static_cast < size_t > ( i ) ], nullptr, 0.0 ) );

	}

	for ( int32_t k = 0; charms >= 0 && k < tree.items [ static_cast < size_t > ( charms ) ].children.count ( ); k++ ) {

		int32_t item = tree.items [ static_cast < size_t > ( charms ) ].children [ static_cast < size_t > ( k ) ];
		int32_t corners = formats::tree_child ( tree, item, L"Corners" );
		charm_anchor& made = anchors.emplace ( );

		made.bone.set ( formats::tree_string ( tree, item, L"BoneName" ) );

		for ( int32_t i = 0; corners >= 0 && i < 12 && i < tree.items [ static_cast < size_t > ( corners ) ].children.count ( ); i++ )
			made.corners [ i ] = static_cast < float > ( formats::tree_number ( tree, tree.items [ static_cast < size_t > ( corners ) ].children [ static_cast < size_t > ( i ) ], nullptr, 0.0 ) );

	}

	return !slots.empty ( ) || !anchors.empty ( );

}