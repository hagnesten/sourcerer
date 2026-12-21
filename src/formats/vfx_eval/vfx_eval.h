#pragma once

#include "staple/types/types.h"

namespace formats {

	constexpr int32_t vfx_stack_room = 32;

	constexpr int32_t vfx_step_limit = 4096;

	constexpr uint8_t vfx_end = 0x00;

	constexpr uint8_t vfx_jump = 0x02;

	constexpr uint8_t vfx_branch = 0x04;

	constexpr uint8_t vfx_function = 0x06;

	constexpr uint8_t vfx_float = 0x07;

	constexpr uint8_t vfx_not = 0x0C;

	constexpr uint8_t vfx_equal = 0x0D;

	constexpr uint8_t vfx_unequal = 0x0E;

	constexpr uint8_t vfx_greater = 0x0F;

	constexpr uint8_t vfx_greater_equal = 0x10;

	constexpr uint8_t vfx_less = 0x11;

	constexpr uint8_t vfx_less_equal = 0x12;

	constexpr uint8_t vfx_add = 0x13;

	constexpr uint8_t vfx_subtract = 0x14;

	constexpr uint8_t vfx_multiply = 0x15;

	constexpr uint8_t vfx_divide = 0x16;

	constexpr uint8_t vfx_modulo = 0x17;

	constexpr uint8_t vfx_negate = 0x18;

	constexpr uint8_t vfx_variable = 0x19;

	constexpr uint8_t vfx_swizzle = 0x1E;

	constexpr uint8_t vfx_exists = 0x1F;

	bool vfx_evaluate ( const uint8_t* code, int32_t size, float time, float& out );

}