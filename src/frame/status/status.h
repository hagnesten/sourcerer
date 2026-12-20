#pragma once

#include "staple/types/types.h"
#include "staple/text/text.h"

namespace frame {

	constexpr double status_life = 6.0;

	constexpr double status_fade = 0.8;

	struct status_line {

		staple::text words;
		double at = 0.0;

		void set ( const wchar_t* value );

		const wchar_t* get ( ) const;

		bool empty ( ) const;

		float alpha ( double now ) const;

		double remaining ( double now ) const;

	};

}