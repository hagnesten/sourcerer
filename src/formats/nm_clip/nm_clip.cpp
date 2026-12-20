#include "formats/nm_clip/nm_clip.h"
#include "formats/map_world/map_world.h"
#include "formats/kv3/kv3.h"
#include "staple/math/math.h"
#include "staple/utility/utility.h"

void formats::decode_nm_rotation ( uint16_t a, uint16_t b, uint16_t c, float* out ) {

	int32_t largest = ( ( a >> 14 ) & 2 ) | ( ( b >> 15 ) & 1 );
	float small [ 3 ] = { static_cast < float > ( a & 0x7FFF ), static_cast < float > ( b & 0x7FFF ), static_cast < float > ( c & 0x7FFF ) };
	float sum = 0.0f;

	for ( int32_t k = 0; k < 3; k++ ) {

		small [ k ] = small [ k ] / 32767.0f * nm_quaternion_range + nm_quaternion_low;
		sum += small [ k ] * small [ k ];

	}

	float big = sum < 1.0f ? math::sqrt ( 1.0f - sum ) : 0.0f;

	for ( int32_t k = 0, next = 0; k < 4; k++ )
		out [ k ] = k == largest ? big : small [ next++ ];

}

void formats::nm_read_pose ( const kv3_document& document, int32_t node, nm_pose& out ) {

	if ( formats::kv3_count ( document, node ) < 8 )
		return;

	for ( int32_t k = 0; k < 3; k++ )
		out.position [ k ] = static_cast < float > ( formats::kv3_real ( document, formats::kv3_element ( document, node, k ), nullptr, 0.0 ) );

	out.scale = static_cast < float > ( formats::kv3_real ( document, formats::kv3_element ( document, node, 3 ), nullptr, 1.0 ) );

	for ( int32_t k = 0; k < 4; k++ )
		out.rotation [ k ] = static_cast < float > ( formats::kv3_real ( document, formats::kv3_element ( document, node, 4 + k ), nullptr, k == 3 ? 1.0 : 0.0 ) );

}

void formats::nm_read_part ( const kv3_document& document, int32_t node, int32_t parent, int32_t depth, nm_clip& out ) {

	if ( node < 0 || depth > formats::nm_part_depth )
		return;

	int32_t index = out.parts.count ( );
	formats::nm_part& part = out.parts.emplace ( );
	const staple::list < uint8_t >* blob = formats::kv3_blob ( document, node, L"m_compressedPoseData" );
	int32_t offsets = formats::kv3_child ( document, node, L"m_compressedPoseOffsets" );
	int32_t settings = formats::kv3_child ( document, node, L"m_trackCompressionSettings" );
	const wchar_t* range_keys [ 4 ] = { L"m_translationRangeX", L"m_translationRangeY", L"m_translationRangeZ", L"m_scaleRange" };

	part.skeleton.set ( formats::kv3_string ( document, node, L"m_skeleton" ) );
	part.frames = static_cast < int32_t > ( formats::kv3_integer ( document, node, L"m_nNumFrames", 0 ) );
	part.duration = static_cast < float > ( formats::kv3_real ( document, node, L"m_flDuration", 0.0 ) );
	part.parent = parent;

	for ( int32_t k = 0; blob && k + 1 < blob->count ( ); k += 2 )
		part.data.push ( static_cast < uint16_t > ( ( *blob ) [ static_cast < size_t > ( k ) ] | ( ( *blob ) [ static_cast < size_t > ( k + 1 ) ] << 8 ) ) );

	for ( int32_t k = 0; k < formats::kv3_count ( document, offsets ); k++ )
		part.offsets.push ( static_cast < int32_t > ( formats::kv3_integer ( document, formats::kv3_element ( document, offsets, k ), nullptr, 0 ) ) );

	for ( int32_t k = 0; k < formats::kv3_count ( document, settings ); k++ ) {

		int32_t setting = formats::kv3_element ( document, settings, k );
		int32_t constant = formats::kv3_child ( document, setting, L"m_constantRotation" );
		formats::nm_track& track = part.tracks.emplace ( );

		for ( int32_t r = 0; r < 4; r++ ) {

			int32_t range = formats::kv3_child ( document, setting, range_keys [ r ] );

			track.start [ r ] = static_cast < float > ( formats::kv3_real ( document, range, L"m_flRangeStart", 0.0 ) );
			track.length [ r ] = static_cast < float > ( formats::kv3_real ( document, range, L"m_flRangeLength", 0.0 ) );

		}

		for ( int32_t r = 0; r < 4 && r < formats::kv3_count ( document, constant ); r++ )
			track.constant [ r ] = static_cast < float > ( formats::kv3_real ( document, formats::kv3_element ( document, constant, r ), nullptr, r == 3 ? 1.0 : 0.0 ) );

		track.rotation_static = formats::kv3_integer ( document, setting, L"m_bIsRotationStatic", 1 ) != 0;
		track.translation_static = formats::kv3_integer ( document, setting, L"m_bIsTranslationStatic", 1 ) != 0;
		track.scale_static = formats::kv3_integer ( document, setting, L"m_bIsScaleStatic", 1 ) != 0;
		track.offset = static_cast < int32_t > ( formats::kv3_integer ( document, setting, L"m_nTrackReadOffset", 0 ) );

	}

	int32_t motion = kv3_child ( document, kv3_child ( document, node, L"m_rootMotion" ), L"m_transforms" );
	for ( int32_t k = 0; k < kv3_count ( document, motion ); k++ )
		nm_read_pose ( document, kv3_element ( document, motion, k ), part.root.emplace ( ) );

	int32_t secondary = formats::kv3_child ( document, node, L"m_secondaryAnimations" );

	for ( int32_t k = 0; k < formats::kv3_count ( document, secondary ); k++ )
		nm_read_part ( document, formats::kv3_element ( document, secondary, k ), index, depth + 1, out );

}

bool formats::read_nm_clip ( const uint8_t* data, uint64_t size, nm_clip& out ) {

	kv3_document document;

	out = nm_clip ( );

	if ( !read_resource_data ( data, size, document ) || document.nodes.empty ( ) )
		return false;

	nm_read_part ( document, 0, -1, 0, out );

	return !out.parts.empty ( ) && out.parts [ 0 ].frames > 0;

}

bool formats::read_nm_skeleton ( const uint8_t* data, uint64_t size, nm_skeleton& out ) {

	kv3_document document;

	out = nm_skeleton ( );

	if ( !read_resource_data ( data, size, document ) || document.nodes.empty ( ) )
		return false;

	int32_t bones = kv3_child ( document, 0, L"m_boneIDs" );
	int32_t parents = kv3_child ( document, 0, L"m_parentIndices" );
	int32_t reference = kv3_child ( document, 0, L"m_parentSpaceReferencePose" );

	for ( int32_t k = 0; k < kv3_count ( document, bones ); k++ )
		out.bones.push ( staple::text ( kv3_string ( document, kv3_element ( document, bones, k ), nullptr ) ) );

	for ( int32_t k = 0; k < kv3_count ( document, parents ); k++ )
		out.parents.push ( static_cast < int32_t > ( kv3_integer ( document, kv3_element ( document, parents, k ), nullptr, -1 ) ) );

	for ( int32_t k = 0; k < kv3_count ( document, reference ); k++ )
		nm_read_pose ( document, kv3_element ( document, reference, k ), out.reference.emplace ( ) );

	return !out.bones.empty ( ) && out.bones.count ( ) == out.parents.count ( );

}

void formats::sample_nm_part ( const nm_part& part, int32_t frame, staple::list < nm_pose >& out ) {

	out.clear ( );

	int32_t clamped = staple::clamp ( frame, 0, staple::max ( part.frames - 1, 0 ) );
	int64_t base = clamped < part.offsets.count ( ) ? part.offsets [ static_cast < size_t > ( clamped ) ] : 0;

	for ( const nm_track& track : part.tracks ) {

		nm_pose& made = out.emplace ( );
		int64_t at = base + track.offset;

		if ( track.rotation_static ) {

			for ( int32_t k = 0; k < 4; k++ )
				made.rotation [ k ] = track.constant [ k ];

		} else if ( at >= 0 && at + 3 <= part.data.count ( ) ) {

			decode_nm_rotation ( part.data [ static_cast < size_t > ( at ) ], part.data [ static_cast < size_t > ( at + 1 ) ], part.data [ static_cast < size_t > ( at + 2 ) ], made.rotation );
			at += 3;

		}

		if ( track.translation_static ) {

			for ( int32_t k = 0; k < 3; k++ )
				made.position [ k ] = track.start [ k ];

		} else if ( at >= 0 && at + 3 <= part.data.count ( ) ) {

			for ( int32_t k = 0; k < 3; k++ )
				made.position [ k ] = track.start [ k ] + static_cast < float > ( part.data [ static_cast < size_t > ( at + k ) ] ) / 65535.0f * track.length [ k ];

			at += 3;

		}

		if ( track.scale_static )
			made.scale = track.start [ 3 ];
		else if ( at >= 0 && at < part.data.count ( ) )
			made.scale = track.start [ 3 ] + static_cast < float > ( part.data [ static_cast < size_t > ( at ) ] ) / 65535.0f * track.length [ 3 ];

	}

}

void formats::blend_nm_poses ( const staple::list < nm_pose >& from, const staple::list < nm_pose >& to, float amount, staple::list < nm_pose >& out ) {

	out.clear ( );

	for ( int32_t i = 0; i < from.count ( ) && i < to.count ( ); i++ ) {

		const nm_pose& a = from [ static_cast < size_t > ( i ) ];
		const nm_pose& b = to [ static_cast < size_t > ( i ) ];
		nm_pose& made = out.emplace ( );
		float dot = a.rotation [ 0 ] * b.rotation [ 0 ] + a.rotation [ 1 ] * b.rotation [ 1 ] + a.rotation [ 2 ] * b.rotation [ 2 ] + a.rotation [ 3 ] * b.rotation [ 3 ];
		float sign = dot < 0.0f ? -1.0f : 1.0f;
		float length = 0.0f;

		for ( int32_t k = 0; k < 3; k++ )
			made.position [ k ] = a.position [ k ] + ( b.position [ k ] - a.position [ k ] ) * amount;

		for ( int32_t k = 0; k < 4; k++ ) {

			made.rotation [ k ] = a.rotation [ k ] + ( b.rotation [ k ] * sign - a.rotation [ k ] ) * amount;
			length += made.rotation [ k ] * made.rotation [ k ];

		}

		length = length > 0.0f ? 1.0f / math::sqrt ( length ) : 1.0f;

		for ( int32_t k = 0; k < 4; k++ )
			made.rotation [ k ] *= length;

		made.scale = a.scale + ( b.scale - a.scale ) * amount;

	}

}