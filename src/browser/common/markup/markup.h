#pragma once

#include "staple/list/list.h"
#include "staple/text/text.h"

namespace stage {

	struct sticker_slot {

		staple::text mesh;
		float offset [ 2 ] = { };
		float scale = 1.0f;
		float rotation = 0.0f;
		staple::text special;

	};

	struct charm_anchor {

		staple::text bone;
		float corners [ 12 ] = { };

	};

	bool read_markup ( const uint8_t* data, uint64_t size, staple::list < sticker_slot >& slots, staple::list < charm_anchor >& anchors, staple::text& problem );

}