#include "browser/views/events/events.h"
#include "browser/views/browser/browser.h"
#include "browser/views/sound/sound.h"
#include "frame/style/icons/icons.h"
#include "staple/math/math.h"
#include "staple/strings/strings.h"
#include "staple/utility/utility.h"

void browser::event_range_text ( staple::writer& out, float value, float low, float high, bool ranged, const wchar_t* unit ) {

	out.fixed ( static_cast < double > ( value ), 2 ).add ( unit );

	if ( !ranged || ( low == 0.0f && high == 0.0f ) )
		return;

	float from = value + staple::min ( low, high );
	float to = value + staple::max ( low, high );

	out.add ( L", random " ).fixed ( static_cast < double > ( from ), 2 ).add ( L" to " ).fixed ( static_cast < double > ( to ), 2 ).add ( unit );

}

void browser::browser::draw_events_view ( math::rect body ) {

	link::painter& c = paint ( );
	float row_h = metric::list_row;
	float chip_h = metric::field - 4.0f;

	assets_events_export_step ( );

	bool playing = assets_audio.device != 0;
	int64_t position = assets_sound_position ( );

	playing = assets_audio.device != 0;

	if ( playing )
		redraw ( 2 );

	if ( assets_event_filter.revision != assets_event_filter_revision )
		assets_events_refilter ( );

	bool wide = body.w >= events_wide_width;
	float list_w = wide ? math::floor ( staple::clamp ( body.w * events_list_share, events_list_min, events_list_max ) ) : body.w;
	float list_h = wide ? body.h : math::floor ( body.h * events_stack_share );
	math::rect left ( body.x, body.y, list_w, list_h );
	math::rect right = wide ? math::rect ( left.right ( ), body.y, body.w - list_w, body.h ) : math::rect ( body.x, left.bottom ( ), body.w, body.bottom ( ) - left.bottom ( ) );
	math::rect left_bar ( left.x, left.y, left.w, metric::field + 8.0f );
	math::rect list ( left.x, left_bar.bottom ( ), left.w, left.bottom ( ) - left_bar.bottom ( ) );
	staple::writer counted;

	if ( assets_event_filter.length )
		counted.number ( assets_event_rows.count ( ) ).add ( L" of " );

	counted.number ( assets_events.events.count ( ) ).add ( assets_events.events.count ( ) == 1 ? L" event" : L" events" );

	float count_w = c.measure ( counted.text ( ), optics::font::SMALL );
	float field_w = staple::max ( left.w - count_w - 40.0f, 120.0f );

	c.fill ( left_bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( left_bar.x, left_bar.bottom ( ) - 1.0f, left_bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( list, 0.0f, ink ( tone::BASE ) );
	text_field ( make_id ( "events_filter" ), assets_event_filter, math::rect ( left_bar.x + 10.0f, left_bar.y + 4.0f, field_w, metric::field ), L"Find an event or sound", icons::FILTER, optics::font::UI );

	if ( assets_event_filter.revision != assets_event_filter_revision )
		assets_events_refilter ( );

	c.text ( counted.text ( ), optics::font::SMALL, math::vec2 ( left_bar.right ( ) - 12.0f, left_bar.center ( ).y ), ink ( tone::INK_FAINT ), optics::align::RIGHT );

	int32_t total = assets_event_rows.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "events_rows", list, assets_event_scroll, total, first, shift, doubled );

	if ( picked >= 0 ) {

		int32_t chosen = assets_event_rows [ static_cast < size_t > ( picked ) ];

		if ( chosen != assets_event )
			assets_event_pick ( chosen );

		if ( doubled )
			assets_event_play ( );

	}

	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t index = assets_event_rows [ static_cast < size_t > ( first + k ) ];
		const formats::sound_event& item = assets_events.events [ static_cast < size_t > ( index ) ];
		float ry = list.y + static_cast < float > ( k ) * row_h - shift;
		float cy = ry + row_h * 0.5f;
		math::rect line ( list.x, ry, list.w, row_h );
		staple::writer size;

		if ( index == assets_event )
			c.fill ( line, 0.0f, ink ( tone::SELECT ) );
		else if ( line.contains ( mouse ) && list.contains ( mouse ) )
			c.fill ( line, 0.0f, ink ( tone::HOVER ) );

		if ( !item.files.empty ( ) )
			size.number ( item.files.count ( ) ).add ( item.files.count ( ) == 1 ? L" sound" : L" sounds" );

		if ( !item.children.empty ( ) )
			size.add ( item.files.empty ( ) ? L"" : L", " ).number ( item.children.count ( ) ).add ( item.children.count ( ) == 1 ? L" layer" : L" layers" );

		float size_w = c.text ( size.text ( ), optics::font::SMALL, math::vec2 ( list.right ( ) - 14.0f, cy ), ink ( tone::INK_FAINT ), optics::align::RIGHT );

		c.icon ( item.files.empty ( ) ? icons::LAYERS : icons::VOLUME, math::vec2 ( list.x + 20.0f, cy ), 12.0f, ink ( item.files.empty ( ) ? tone::FUNCTION : tone::NUMBER ) );
		c.text ( item.name.get ( ), optics::font::UI, math::vec2 ( list.x + 34.0f, cy ), ink ( tone::INK ), optics::align::LEFT, list.w - 60.0f - size_w );

	}

	if ( !total )
		c.text ( L"No event matches the filter.", optics::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 16.0f ), ink ( tone::INK_FAINT ) );

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "events_bar" ), list, assets_event_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

	if ( wide )
		c.fill ( math::rect ( left.right ( ) - 1.0f, left.y, 1.0f, left.h ), 0.0f, ink ( tone::LINE ) );
	else
		c.fill ( math::rect ( left.x, left.bottom ( ) - 1.0f, left.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	math::rect bar ( right.x, right.y, right.w, metric::field + 8.0f );
	math::rect foot ( right.x, right.bottom ( ) - row_h - 6.0f, right.w, row_h + 6.0f );
	float wave_h = math::floor ( staple::clamp ( ( foot.y - bar.bottom ( ) ) * events_wave_share, events_wave_min, events_wave_max ) );
	math::rect wave ( right.x, foot.y - wave_h, right.w, wave_h );
	math::rect detail ( right.x, bar.bottom ( ), right.w, wave.y - bar.bottom ( ) );
	float cy = bar.center ( ).y;
	bool exporting = assets_events_export_at >= 0;

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( detail, 0.0f, ink ( tone::BASE ) );
	c.fill ( wave, 0.0f, ink ( tone::SUNKEN ) );
	c.fill ( math::rect ( wave.x, wave.y, wave.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( foot, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( foot.x, foot.y, foot.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	float x = bar.x + 10.0f + assets_tool_button * 0.5f;

	if ( icon_button ( make_id ( "events_play" ), math::vec2 ( x, cy ), assets_tool_button, playing ? icons::PAUSE : icons::PLAY, 11.0f, playing ? L"Stop" : L"Play the event: a random sound, random pitch and volume, layers mixed" ) && assets_event >= 0 ) {

		if ( playing )
			assets_sound_stop ( );
		else
			assets_event_play ( );

		playing = assets_audio.device != 0;
		position = assets_sound_position ( );

	}

	const wchar_t* all_label = exporting ? L"Stop export" : L"Export all";
	const wchar_t* one_label = L"Export event";
	float all_w = chip_width ( all_label );
	float one_w = chip_width ( one_label );
	float chips_x = bar.right ( ) - 10.0f - all_w - 2.0f - one_w;

	if ( gauge_chip ( make_id ( "events_export_one" ), math::rect ( chips_x, bar.y + 6.0f, one_w, chip_h ), one_label, false, assets_event >= 0 && assets_folder.length > 0 ) ) {

		int32_t written = assets_event_export_one ( assets_event );

		assets_note.set ( written ? staple::writer ( ).add ( L"Exported " ).number ( written ).add ( written == 1 ? L" file for " : L" files for " ).add ( assets_event_shown.name.get ( ) ).text ( ) : L"Nothing was exported. Check that the folder exists." );

	}

	if ( gauge_chip ( make_id ( "events_export_all" ), math::rect ( chips_x + one_w + 2.0f, bar.y + 6.0f, all_w, chip_h ), all_label, false, exporting || assets_folder.length > 0 ) ) {

		if ( exporting ) {

			assets_events_export_at = -1;
			assets_note.set ( staple::writer ( ).add ( L"Export stopped after " ).number ( assets_events_export_files ).add ( L" files." ).text ( ) );

		} else
			assets_events_export_start ( );

	}

	float name_x = x + assets_tool_button * 0.5f + 8.0f;

	c.text ( assets_event >= 0 ? assets_event_shown.name.get ( ) : L"Pick an event", optics::font::UI, math::vec2 ( name_x, cy ), ink ( assets_event >= 0 ? tone::FUNCTION : tone::INK_FAINT ), optics::align::LEFT, chips_x - name_x - 12.0f );

	staple::list < event_row > kinds;
	staple::list < int32_t > refs;
	staple::list < staple::text > labels;
	staple::list < staple::text > values;
	const formats::sound_event& shown = assets_event_shown;

	auto add = [ & ] ( event_row kind, int32_t ref, const wchar_t* label, const wchar_t* value ) {

		kinds.push ( kind );
		refs.push ( ref );
		labels.push ( staple::text ( label ) );
		values.push ( staple::text ( value ) );

	};

	if ( assets_event >= 0 ) {

		staple::writer value;

		if ( shown.fields & formats::event_type )
			add ( event_row::PARAMETER, -1, L"Type", shown.type.get ( ) );

		if ( !shown.base.empty ( ) )
			add ( event_row::BASE, -1, L"Base", shown.base.get ( ) );

		if ( shown.fields & formats::event_mixgroup )
			add ( event_row::PARAMETER, -1, L"Mix group", shown.mixgroup.get ( ) );

		event_range_text ( value, shown.volume, shown.volume_low, shown.volume_high, true, L"" );
		add ( event_row::PARAMETER, -1, L"Volume", value.text ( ) );
		value.clear ( );
		event_range_text ( value, shown.pitch, shown.pitch_low, shown.pitch_high, true, L"" );
		add ( event_row::PARAMETER, -1, L"Pitch", value.text ( ) );

		if ( shown.fields & ( formats::event_delay | formats::event_delay_low | formats::event_delay_high ) ) {

			value.clear ( );
			event_range_text ( value, shown.delay, shown.delay_low, shown.delay_high, true, L" s" );
			add ( event_row::PARAMETER, -1, L"Delay", value.text ( ) );

		}

		if ( shown.fields & formats::event_duration ) {

			value.clear ( );
			value.fixed ( static_cast < double > ( shown.duration ), 2 ).add ( L" s" );
			add ( event_row::PARAMETER, -1, L"Length", value.text ( ) );

		}

		value.clear ( );
		value.number ( shown.files.count ( ) );
		add ( event_row::HEADER, -1, L"Sounds", value.text ( ) );

		for ( int32_t i = 0; i < shown.files.count ( ); i++ )
			add ( event_row::SOUND, i, L"", shown.files [ static_cast < size_t > ( i ) ].get ( ) );

		if ( shown.files.empty ( ) )
			add ( event_row::NOTE, -1, L"", L"This event plays no sound of its own." );

		if ( !shown.children.empty ( ) ) {

			value.clear ( );
			value.number ( shown.children.count ( ) );

			if ( !shown.child_events )
				value.add ( L", not played because child events are off" );

			add ( event_row::HEADER, -1, L"Layers", value.text ( ) );

			for ( int32_t i = 0; i < shown.children.count ( ); i++ )
				add ( event_row::LAYER, i, L"", shown.children [ static_cast < size_t > ( i ) ].get ( ) );

		}

		if ( !assets_event_voices.empty ( ) ) {

			add ( event_row::HEADER, -1, L"Last play", L"" );

			for ( int32_t i = 0; i < assets_event_voices.count ( ); i++ )
				add ( event_row::VOICE, i, L"", L"" );

		}

	}

	float label_w = c.measure ( L"Mix group", optics::font::SMALL ) + 28.0f;
	int32_t rows = kinds.count ( );
	int32_t detail_first = 0;
	float detail_shift = 0.0f;
	bool detail_doubled = false;
	int32_t detail_pick = gauge_list ( "events_detail", detail, assets_event_detail_scroll, rows, detail_first, detail_shift, detail_doubled );

	if ( detail_pick >= 0 ) {

		event_row kind = kinds [ static_cast < size_t > ( detail_pick ) ];
		staple::text target = values [ static_cast < size_t > ( detail_pick ) ];

		if ( kind == event_row::SOUND ) {

			assets_open_reference ( target.get ( ) );

			return;

		}

		if ( kind == event_row::LAYER || kind == event_row::BASE ) {

			assets_event_open_child ( target.get ( ) );

			return;

		}

	}

	c.push_clip ( detail );

	for ( int32_t k = 0; k < static_cast < int32_t > ( detail.h / row_h ) + 2 && detail_first + k < rows; k++ ) {

		int32_t row = detail_first + k;
		event_row kind = kinds [ static_cast < size_t > ( row ) ];
		float ry = detail.y + static_cast < float > ( k ) * row_h - detail_shift;
		float ty = ry + row_h * 0.5f;
		math::rect line ( detail.x, ry, detail.w, row_h );
		bool link_row = kind == event_row::SOUND || kind == event_row::LAYER || kind == event_row::BASE;
		const wchar_t* label = labels [ static_cast < size_t > ( row ) ].get ( );
		const wchar_t* value = values [ static_cast < size_t > ( row ) ].get ( );

		if ( link_row && line.contains ( mouse ) && detail.contains ( mouse ) )
			c.fill ( line, 0.0f, ink ( tone::HOVER ) );

		if ( kind == event_row::PARAMETER || kind == event_row::BASE ) {

			c.text ( label, optics::font::SMALL, math::vec2 ( detail.x + 12.0f, ty ), ink ( tone::INK_FAINT ) );
			c.text ( value, kind == event_row::BASE ? optics::font::MONO : optics::font::UI, math::vec2 ( detail.x + 12.0f + label_w, ty ), ink ( kind == event_row::BASE ? tone::FUNCTION : tone::INK ), optics::align::LEFT, detail.w - label_w - 24.0f );

		} else if ( kind == event_row::HEADER ) {

			float head_w = c.text ( label, optics::font::SMALL_STRONG, math::vec2 ( detail.x + 12.0f, ty ), ink ( tone::INK_SOFT ) );

			c.text ( value, optics::font::SMALL, math::vec2 ( detail.x + 12.0f + head_w + 8.0f, ty ), ink ( tone::INK_FAINT ), optics::align::LEFT, detail.w - head_w - 32.0f );

		} else if ( kind == event_row::NOTE ) {

			c.text ( value, optics::font::SMALL, math::vec2 ( detail.x + 12.0f, ty ), ink ( tone::INK_FAINT ), optics::align::LEFT, detail.w - 24.0f );

		} else if ( kind == event_row::SOUND || kind == event_row::LAYER ) {

			c.icon ( kind == event_row::SOUND ? icons::VOLUME : icons::LAYERS, math::vec2 ( detail.x + 20.0f, ty ), 11.0f, ink ( tone::INK_FAINT ) );
			c.text ( value, optics::font::MONO, math::vec2 ( detail.x + 34.0f, ty ), ink ( tone::FUNCTION ), optics::align::LEFT, detail.w - 46.0f );

		} else if ( kind == event_row::VOICE ) {

			const event_voice& voice = assets_event_voices [ static_cast < size_t > ( refs [ static_cast < size_t > ( row ) ] ) ];
			const wchar_t* leaf = voice.file.get ( );
			staple::writer about;

			for ( const wchar_t* at = voice.file.get ( ); *at; at++ )
				leaf = *at == L'/' ? at + 1 : leaf;

			if ( voice.sound < 0 )
				about.add ( L"could not be decoded" );
			else
				about.add ( L"volume " ).fixed ( static_cast < double > ( voice.gain ), 2 ).add ( L", pitch " ).fixed ( static_cast < double > ( voice.pitch ), 2 ).add ( L", starts at " ).fixed ( static_cast < double > ( voice.delay ), 2 ).add ( L" s" );

			float leaf_w = c.text ( leaf, optics::font::MONO, math::vec2 ( detail.x + 34.0f, ty ), ink ( voice.sound < 0 ? tone::WARNING : tone::INK ), optics::align::LEFT, detail.w * 0.5f - 34.0f );

			c.icon ( icons::PLAY, math::vec2 ( detail.x + 20.0f, ty ), 9.0f, ink ( tone::INK_FAINT ) );
			c.text ( about.text ( ), optics::font::SMALL, math::vec2 ( detail.x + 34.0f + leaf_w + 12.0f, ty ), ink ( tone::INK_FAINT ), optics::align::LEFT, detail.w - leaf_w - 58.0f );

		}

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "events_detail_bar" ), detail, assets_event_detail_scroll, static_cast < float > ( rows ) + 1.0f, detail.h / row_h );

	staple::writer info;
	int64_t frames = formats::sound_frames ( assets_pcm );
	double rate = static_cast < double > ( staple::max ( assets_pcm.rate, 1 ) );

	if ( !assets_has_pcm )
		info.add ( L"Nothing played yet" );
	else {

		int32_t mixed = 0;

		sound_time_text ( info, static_cast < double > ( position ) / rate );
		info.add ( L" / " );
		sound_time_text ( info, static_cast < double > ( frames ) / rate );

		for ( const event_voice& voice : assets_event_voices )
			mixed += voice.sound >= 0 ? 1 : 0;

		info.add ( L", " ).number ( mixed ).add ( mixed == 1 ? L" sound mixed" : L" sounds mixed" );

		if ( assets_event_peak > 1.0f )
			info.add ( L", lowered to fit from a peak of " ).fixed ( static_cast < double > ( assets_event_peak ), 2 );

	}

	c.text ( info.text ( ), optics::font::SMALL, math::vec2 ( foot.x + 12.0f, foot.center ( ).y ), ink ( tone::INK_FAINT ), optics::align::LEFT, foot.w - 24.0f );

	if ( assets_has_pcm ) {

		draw_sound_lanes ( wave, position, playing );

		return;

	}

	c.text ( assets_event >= 0 ? L"Press Play to hear the event the way the game plays it." : L"Pick an event in the list.", optics::font::SMALL, math::vec2 ( wave.x + 14.0f, wave.y + 18.0f ), ink ( tone::INK_FAINT ), optics::align::LEFT, wave.w - 28.0f );

}