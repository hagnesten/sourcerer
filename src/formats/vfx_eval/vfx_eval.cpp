#include "formats/vfx_eval/vfx_eval.h"
#include "staple/math/math.h"

bool formats::vfx_evaluate ( const uint8_t* code, int32_t size, float time, float& out ) {

	float stack [ vfx_stack_room ] = { };
	int32_t depth = 0;
	int32_t at = 0;

	out = 0.0f;

	auto u16 = [ & ] ( int32_t from ) -> int32_t {

		return from + 1 < size ? static_cast < int32_t > ( code [ from ] ) | static_cast < int32_t > ( code [ from + 1 ] ) << 8 : -1;

	};

	auto pop = [ & ] ( ) -> float {

		return depth > 0 ? stack [ --depth ] : 0.0f;

	};

	auto push = [ & ] ( float value ) -> bool {

		if ( depth >= vfx_stack_room )
			return false;

		stack [ depth++ ] = value;

		return true;

	};

	for ( int32_t steps = 0; code && at < size && steps < vfx_step_limit; steps++ ) {

		uint8_t op = code [ at++ ];

		if ( op == vfx_end )
			break;

		if ( op == vfx_jump ) {

			at = u16 ( at );

			if ( at < 0 )
				return false;

			continue;

		}

		if ( op == vfx_branch ) {

			int32_t yes = u16 ( at );
			int32_t no = u16 ( at + 2 );

			if ( yes < 0 || no < 0 )
				return false;

			at = pop ( ) != 0.0f ? yes : no;

			continue;

		}

		if ( op == vfx_float ) {

			if ( at + 4 > size )
				return false;

			uint32_t bits = static_cast < uint32_t > ( code [ at ] ) | static_cast < uint32_t > ( code [ at + 1 ] ) << 8 | static_cast < uint32_t > ( code [ at + 2 ] ) << 16 | static_cast < uint32_t > ( code [ at + 3 ] ) << 24;

			at += 4;

			if ( !push ( math::bits_float ( bits ) ) )
				return false;

			continue;

		}

		if ( op == vfx_variable || op == vfx_exists ) {

			if ( at + 4 > size )
				return false;

			at += 4;

			if ( !push ( 0.0f ) )
				return false;

			continue;

		}

		if ( op == vfx_swizzle ) {

			at++;

			continue;

		}

		if ( op == vfx_not || op == vfx_negate ) {

			float a = pop ( );

			push ( op == vfx_not ? ( a == 0.0f ? 1.0f : 0.0f ) : -a );

			continue;

		}

		if ( op >= vfx_equal && op <= vfx_modulo ) {

			float b = pop ( );
			float a = pop ( );
			float r = 0.0f;

			if ( op == vfx_equal ) r = a == b ? 1.0f : 0.0f;
			else if ( op == vfx_unequal ) r = a != b ? 1.0f : 0.0f;
			else if ( op == vfx_greater ) r = a > b ? 1.0f : 0.0f;
			else if ( op == vfx_greater_equal ) r = a >= b ? 1.0f : 0.0f;
			else if ( op == vfx_less ) r = a < b ? 1.0f : 0.0f;
			else if ( op == vfx_less_equal ) r = a <= b ? 1.0f : 0.0f;
			else if ( op == vfx_add ) r = a + b;
			else if ( op == vfx_subtract ) r = a - b;
			else if ( op == vfx_multiply ) r = a * b;
			else if ( op == vfx_divide ) r = b != 0.0f ? a / b : 0.0f;
			else r = b != 0.0f ? a - math::floor ( a / b ) * b : 0.0f;

			push ( r );

			continue;

		}

		if ( op == vfx_function ) {

			if ( at + 2 > size )
				return false;

			int32_t id = code [ at ];
			float r = 0.0f;

			at += 2;

			if ( id == 27 )
				r = time;
			else if ( id == 7 || id == 8 || id == 23 ) {

				float c = pop ( );
				float b = pop ( );
				float a = pop ( );

				r = id == 7 ? ( a < b ? b : ( a > c ? c : a ) ) : ( id == 8 ? a + ( b - a ) * c : math::smoothstep ( a, b, c ) );

			} else if ( id == 21 || id == 22 || id == 28 || id == 29 ) {

				float b = pop ( );
				float a = pop ( );

				r = id == 21 ? math::pow ( a, b ) : ( id == 22 ? ( b >= a ? 1.0f : 0.0f ) : ( id == 28 ? ( a < b ? a : b ) : ( a > b ? a : b ) ) );

			} else {

				float a = pop ( );

				if ( id == 0 ) r = math::sin ( a );
				else if ( id == 1 ) r = math::cos ( a );
				else if ( id == 3 ) r = a - math::floor ( a );
				else if ( id == 4 ) r = math::floor ( a );
				else if ( id == 5 ) r = math::ceil ( a );
				else if ( id == 6 ) r = math::saturate ( a );
				else if ( id == 15 ) r = math::exp ( a );
				else if ( id == 17 ) r = math::sqrt ( a );
				else if ( id == 19 ) r = a > 0.0f ? 1.0f : ( a < 0.0f ? -1.0f : 0.0f );
				else if ( id == 20 ) r = math::abs ( a );
				else if ( id == 35 ) r = a * a;
				else
					return false;

			}

			if ( !push ( r ) )
				return false;

			continue;

		}

		return false;

	}

	out = depth > 0 ? stack [ depth - 1 ] : 0.0f;

	return depth > 0;

}