#pragma once

#include "staple/types/types.h"
#include "staple/list/list.h"
#include "staple/text/text.h"
#include "staple/writer/writer.h"
#include "staple/random/random.h"
#include "formats/kv3/kv3.h"

namespace formats {

	constexpr int32_t sound_event_depth = 6;

	constexpr uint32_t event_volume = 1u << 0;

	constexpr uint32_t event_pitch = 1u << 1;

	constexpr uint32_t event_volume_low = 1u << 2;

	constexpr uint32_t event_volume_high = 1u << 3;

	constexpr uint32_t event_pitch_low = 1u << 4;

	constexpr uint32_t event_pitch_high = 1u << 5;

	constexpr uint32_t event_delay = 1u << 6;

	constexpr uint32_t event_delay_low = 1u << 7;

	constexpr uint32_t event_delay_high = 1u << 8;

	constexpr uint32_t event_children_on = 1u << 9;

	constexpr uint32_t event_duration = 1u << 10;

	constexpr uint32_t event_type = 1u << 11;

	constexpr uint32_t event_mixgroup = 1u << 12;

	constexpr uint32_t event_files = 1u << 13;

	constexpr uint32_t event_children = 1u << 14;

	struct sound_event {

		staple::text name;
		staple::text type;
		staple::text base;
		staple::text mixgroup;
		float volume = 1.0f;
		float pitch = 1.0f;
		float volume_low = 0.0f;
		float volume_high = 0.0f;
		float pitch_low = 0.0f;
		float pitch_high = 0.0f;
		float delay = 0.0f;
		float delay_low = 0.0f;
		float delay_high = 0.0f;
		float duration = 0.0f;
		bool child_events = false;
		uint32_t fields = 0;
		int32_t node = -1;
		staple::list < staple::text > files;
		staple::list < staple::text > children;

	};

	struct sound_event_set {

		kv3_document document;
		staple::list < sound_event > events;

	};

	struct sound_event_pick {

		int32_t file = -1;
		float gain = 1.0f;
		float pitch = 1.0f;
		float delay = 0.0f;

	};

	bool read_sound_events ( const uint8_t* data, uint64_t size, sound_event_set& out );

	bool sound_events_from_document ( sound_event_set& set );

	void sound_event_strings ( const kv3_document& document, int32_t node, staple::list < staple::text >& out );

	bool sound_event_number ( const kv3_document& document, int32_t node, const wchar_t* key, float& out );

	int32_t find_sound_event ( const sound_event_set& set, const wchar_t* name );

	void inherit_sound_event ( const sound_event& base, sound_event& event );

	bool sound_event_matches ( const sound_event& event, const wchar_t* filter );

	void pick_sound_event ( const sound_event& event, staple::random& random, sound_event_pick& out );

	void sound_file_entry ( const wchar_t* file, staple::writer& out );

	void sound_export_name ( const wchar_t* event, int32_t index, int32_t count, staple::writer& out );

}