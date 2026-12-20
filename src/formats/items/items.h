#pragma once

#include "formats/keyvalues/keyvalues.h"

namespace formats {

	struct paint_kit {

		int32_t index = 0;
		staple::text name;
		staple::text display;
		staple::text rarity;
		int32_t style = 0;
		float wear_min = 0.0f;
		float wear_max = 1.0f;

	};

	struct sticker_kit {

		staple::text name;
		staple::text display;
		staple::text material;

	};

	struct charm_kit {

		staple::text name;
		staple::text display;
		staple::text model;

	};

	struct item_catalog {

		staple::list < paint_kit > kits;
		staple::list < sticker_kit > stickers;
		staple::list < charm_kit > charms;
		staple::list < staple::text > pair_weapons;
		staple::list < int32_t > pair_kits;
		staple::list < staple::text > model_paths;
		staple::list < staple::text > model_classes;
		staple::list < staple::text > token_keys;
		staple::list < staple::text > token_values;
		staple::list < int32_t > token_order;
		bool ready = false;

	};

	extern const wchar_t* const paint_style_names [ 10 ];

	extern const uint32_t rarity_colors [ 8 ];

	bool load_catalog ( const uint8_t* items, uint64_t items_size, const uint8_t* english, uint64_t english_size, item_catalog& out );

	const wchar_t* catalog_token ( const item_catalog& catalog, const wchar_t* token );

	int32_t catalog_kit ( const item_catalog& catalog, const wchar_t* name );

	const wchar_t* catalog_weapon_for_model ( const item_catalog& catalog, const wchar_t* model );

	void catalog_kits_for_weapon ( const item_catalog& catalog, const wchar_t* weapon, staple::list < int32_t >& out );

	int32_t rarity_rank ( const wchar_t* rarity );

}