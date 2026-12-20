#include "frame/theme/theme.h"

frame::palette frame::palette_from ( const uint32_t* hexes, const float* alphas ) {

	palette made;

	for ( int32_t i = 0; i < tone_count; i++ )
		made.tones [ i ] = optics::rgb ( hexes [ i ], alphas [ i ] );

	return made;

}

frame::palette frame::dark_palette ( ) {

	const uint32_t hexes [ tone_count ] = {
		0x141414, 0x1A1A1A, 0x222222, 0x0E0E0E, 0x2A2A2A, 0x3A3A3A, 0xE6E6E6, 0xA8A8A8, 0x6E6E6E,
		0xD8D8D8, 0xFFFFFF, 0x141414, 0x303030, 0x8A8A8A, 0xFFFFFF, 0xFFFFFF, 0x000000,
		0xD7B98A, 0xA9C79A, 0x6E6E6E, 0x9AAFC4, 0xE6E6E6, 0x171717, 0xE0625C, 0x6FC08F, 0xD9AE55,
		0x8DB4D8, 0x9CCFC4, 0xD6C58E
	};
	const float alphas [ tone_count ] = {
		1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
		1.0f, 0.10f, 1.0f, 1.0f, 1.0f, 0.06f, 0.10f, 0.55f,
		1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
		1.0f, 1.0f, 1.0f
	};

	return palette_from ( hexes, alphas );

}

frame::palette frame::light_palette ( ) {

	const uint32_t hexes [ tone_count ] = {
		0xF3F3F3, 0xFAFAFA, 0xFFFFFF, 0xE8E8E8, 0xDADADA, 0xC4C4C4, 0x1A1A1A, 0x555555, 0x8C8C8C,
		0x2A2A2A, 0x000000, 0xFFFFFF, 0xDDDDDD, 0x6A6A6A, 0x000000, 0x000000, 0x000000,
		0x9A6418, 0x3F7A3A, 0x8C8C8C, 0x3A6690, 0x1A1A1A, 0xEEEEEE, 0xC8423C, 0x2E8A57, 0xA87412,
		0x2D6AA3, 0x1F7A6C, 0x86691A
	};
	const float alphas [ tone_count ] = {
		1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
		1.0f, 0.08f, 1.0f, 1.0f, 1.0f, 0.05f, 0.09f, 0.22f,
		1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
		1.0f, 1.0f, 1.0f
	};

	return palette_from ( hexes, alphas );

}