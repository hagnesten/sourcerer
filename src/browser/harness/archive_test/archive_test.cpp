#ifdef SOURCERER_HARNESS

#include "browser/harness/archive_test/archive_test.h"
#include "browser/common/harness/harness.h"
#include "browser/tools/search/search.h"
#include "machine/files/files.h"
#include "staple/clock/clock.h"
#include "staple/strings/strings.h"
#include "staple/utf8/utf8.h"
#include "staple/utility/utility.h"

bool harness::open_test_archive ( const wchar_t* path, formats::asset_archive& archive ) {

	machine::mapping map;

	if ( !machine::exists ( path ) || !machine::map_file ( path, false, map ) || !map.data )
		return false;

	archive.maps.push ( map );

	if ( !formats::open_archive_view ( map.data, map.size, L"test", archive ) )
		return false;

	map_archive_parts ( path, archive );

	return true;

}

int32_t harness::find_test_entry ( const formats::asset_archive& archive, const wchar_t* path ) {

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ )
		if ( !staple::compare_folded ( archive.entries [ static_cast < size_t > ( i ) ].path.get ( ), path ) )
			return i;

	return -1;

}

double harness::build_test_index ( const formats::asset_archive& archive, formats::content_index& index, const wchar_t* within ) {

	browser::browser::content_job job;

	job.archive = &archive;
	job.index = &index;
	job.within = within;
	job.total = archive.entries.count ( );
	job.started = staple::seconds ( );
	browser::content_master_run ( &job );

	return staple::seconds ( ) - job.started;

}

int32_t harness::archive_self_test ( const wchar_t* path, staple::writer& notes, int32_t& passed ) {

	int32_t failed = 0;
	formats::asset_archive archive;

	auto verify = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok ) {

			passed++;

			return;

		}

		failed++;
		notes.add ( L"archive fail " ).add ( what ).add ( L"\n" );

	};

	verify ( open_test_archive ( path, archive ) && archive.entries.count ( ) > 100000, L"the CS2 pak01 archive opens with its parts" );

	if ( failed )
		return failed;

	auto decode = [ & ] ( const wchar_t* file, formats::sound_pcm& out ) -> bool {

		staple::writer entry;
		staple::list < uint8_t > raw;
		formats::vsnd_info info;

		formats::sound_file_entry ( file, entry );

		int32_t index = find_test_entry ( archive, entry.text ( ) );

		return index >= 0 && formats::extract_asset ( archive, index, raw ) && formats::read_vsnd ( raw.data ( ), static_cast < uint64_t > ( raw.count ( ) ), info ) && formats::decode_vsnd ( raw.data ( ), static_cast < uint64_t > ( raw.count ( ) ), info, out );

	};

	staple::list < uint8_t > bytes;
	formats::sound_event_set weapons;
	int32_t weapons_file = find_test_entry ( archive, L"soundevents/game_sounds_weapons.vsndevts_c" );
	bool weapons_read = weapons_file >= 0 && formats::extract_asset ( archive, weapons_file, bytes ) && formats::read_sound_events ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), weapons );

	verify ( weapons_read && weapons.events.count ( ) > 700, L"game_sounds_weapons.vsndevts_c parses into more than 700 events" );

	if ( !weapons_read )
		return failed;

	int32_t ak47 = formats::find_sound_event ( weapons, L"Weapon_AK47.Single" );
	const formats::sound_event* single = ak47 >= 0 ? &weapons.events [ static_cast < size_t > ( ak47 ) ] : nullptr;
	bool ak47_files = single && single->files.count ( ) == 3;

	for ( int32_t i = 0; ak47_files && i < single->files.count ( ); i++ )
		ak47_files = staple::starts_with ( single->files [ static_cast < size_t > ( i ) ].get ( ), 22, L"sounds/weapons/ak47/ak" ) && staple::ends_with_folded ( single->files [ static_cast < size_t > ( i ) ].get ( ), L".vsnd" );

	verify ( single && staple::same_text ( single->type.get ( ), L"csgo_mega" ) && ak47_files, L"Weapon_AK47.Single is a csgo_mega event with three ak47 vsnd files" );
	verify ( single && single->child_events && single->children.count ( ) == 1 && staple::same_text ( single->children [ 0 ].get ( ), L"Weapon_AK47.SingleDistant" ), L"Weapon_AK47.Single layers Weapon_AK47.SingleDistant as a child event" );

	int32_t ricochet = formats::find_sound_event ( weapons, L"FX_RicochetSound.Ricochet" );

	verify ( ricochet >= 0 && weapons.events [ static_cast < size_t > ( ricochet ) ].files.count ( ) == 6 && weapons.events [ static_cast < size_t > ( ricochet ) ].volume == 1.5f, L"FX_RicochetSound.Ricochet has six sounds at volume 1.5" );

	const formats::sound_event* ranged = nullptr;

	for ( const formats::sound_event& item : weapons.events )
		if ( !ranged && item.pitch_low < 0.0f && item.pitch_high > 0.0f && item.files.count ( ) > 1 )
			ranged = &item;

	bool ranges_ok = ranged != nullptr;
	staple::random random;
	staple::list < uint8_t > picked_files;

	random.seed ( 7 );

	if ( ranged )
		picked_files.fill ( static_cast < size_t > ( ranged->files.count ( ) ), 0 );

	for ( int32_t i = 0; ranges_ok && i < 400; i++ ) {

		formats::sound_event_pick pick;

		formats::pick_sound_event ( *ranged, random, pick );
		ranges_ok = pick.file >= 0 && pick.file < ranged->files.count ( ) && pick.pitch >= ranged->pitch + ranged->pitch_low - 0.0001f && pick.pitch <= ranged->pitch + ranged->pitch_high + 0.0001f;

		if ( ranges_ok )
			picked_files [ static_cast < size_t > ( pick.file ) ] = 1;

	}

	int32_t distinct = 0;

	for ( uint8_t seen : picked_files )
		distinct += seen;

	verify ( ranges_ok && distinct == picked_files.count ( ), staple::writer ( ).add ( L"random picks stay inside the pitch range and reach every sound of " ).add ( ranged ? ranged->name.get ( ) : L"a ranged event" ).text ( ) );

	formats::sound_event_set night;
	int32_t night_file = find_test_entry ( archive, L"soundevents/ambience/game_sounds_ancient_night.vsndevts_c" );
	bool night_read = night_file >= 0 && formats::extract_asset ( archive, night_file, bytes ) && formats::read_sound_events ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), night );
	int32_t rain = night_read ? formats::find_sound_event ( night, L"ancient_night.CTSpawn.Rain" ) : -1;
	int32_t base = night_read ? formats::find_sound_event ( night, L"Base.RainExterior" ) : -1;
	formats::sound_event inherited;

	if ( rain >= 0 && base >= 0 ) {

		inherited = night.events [ static_cast < size_t > ( rain ) ];
		formats::inherit_sound_event ( night.events [ static_cast < size_t > ( base ) ], inherited );

	}

	verify ( rain >= 0 && base >= 0 && night.events [ static_cast < size_t > ( rain ) ].type.empty ( ) && staple::same_text ( inherited.type.get ( ), L"csgo_mega" ) && !inherited.files.empty ( ) && inherited.volume == night.events [ static_cast < size_t > ( rain ) ].volume, L"ancient_night.CTSpawn.Rain takes its type from Base.RainExterior and keeps its own sounds and volume" );

	int32_t distant = formats::find_sound_event ( weapons, L"Weapon_AK47.SingleDistant" );
	formats::sound_pcm near_sound;
	formats::sound_pcm far_sound;
	bool decoded = single && distant >= 0 && decode ( single->files [ 0 ].get ( ), near_sound ) && decode ( weapons.events [ static_cast < size_t > ( distant ) ].files [ 0 ].get ( ), far_sound );
	staple::list < formats::sound_layer > layers;
	formats::sound_pcm mixed;
	float peak = 0.0f;

	layers.emplace ( ).sound = &near_sound;

	formats::sound_layer& second = layers.emplace ( );

	second.sound = &far_sound;
	second.pitch = 1.1f;
	second.gain = 0.5f;
	second.delay = 0.1f;

	bool mixed_ok = decoded && formats::mix_sound_layers ( layers, formats::mix_rate, mixed, peak );
	int64_t expected = staple::max ( formats::layer_frames ( layers [ 0 ], formats::mix_rate ), formats::layer_frames ( layers [ 1 ], formats::mix_rate ) );

	verify ( mixed_ok && mixed.channels == 2 && mixed.rate == formats::mix_rate && formats::sound_frames ( mixed ) == expected && peak > 0.05f, L"the AK-47 shot and its distant layer decode and mix into one stereo buffer of the right length" );

	staple::writer export_name;

	formats::sound_export_name ( L"Weapon_AK47.Single", 1, 3, export_name );
	verify ( staple::same_text ( export_name.text ( ), L"Weapon_AK47.Single_01" ), L"exported sounds are named after their event" );

	formats::content_index index;

	build_test_index ( archive, index, L"weapons/models/ak47/" );

	int32_t model = find_test_entry ( archive, L"weapons/models/ak47/weapon_rif_ak47.vmdl_c" );
	int32_t material = find_test_entry ( archive, L"weapons/models/ak47/materials/weapon_rif_ak47.vmat_c" );
	int32_t texture = -1;
	bool model_uses = false;
	bool material_used = false;
	bool texture_used = false;

	for ( int32_t k = model >= 0 ? index.uses_from [ static_cast < size_t > ( model ) ] : 0; model >= 0 && k < index.uses_from [ static_cast < size_t > ( model ) + 1 ]; k++ )
		model_uses = model_uses || index.uses [ static_cast < size_t > ( k ) ] == material;

	for ( int32_t k = material >= 0 ? index.uses_from [ static_cast < size_t > ( material ) ] : 0; material >= 0 && k < index.uses_from [ static_cast < size_t > ( material ) + 1 ]; k++ ) {

		int32_t used = index.uses [ static_cast < size_t > ( k ) ];

		if ( texture < 0 && formats::ends_with_folded ( archive.entries [ static_cast < size_t > ( used ) ].path.get ( ), L".vtex_c" ) )
			texture = used;

	}

	for ( int32_t k = material >= 0 ? index.users_from [ static_cast < size_t > ( material ) ] : 0; material >= 0 && k < index.users_from [ static_cast < size_t > ( material ) + 1 ]; k++ )
		material_used = material_used || index.users [ static_cast < size_t > ( k ) ] == model;

	for ( int32_t k = texture >= 0 ? index.users_from [ static_cast < size_t > ( texture ) ] : 0; texture >= 0 && k < index.users_from [ static_cast < size_t > ( texture ) + 1 ]; k++ )
		texture_used = texture_used || index.users [ static_cast < size_t > ( k ) ] == material;

	verify ( model >= 0 && material >= 0 && model_uses && material_used, L"weapon_rif_ak47.vmdl uses weapon_rif_ak47.vmat and the material lists the model under used by" );
	verify ( texture >= 0 && texture_used, L"weapon_rif_ak47.vmat uses a vtex and that texture lists the material under used by" );

	staple::list < int32_t > hits;

	formats::content_search ( index, L"ak47_default_color", hits );
	verify ( material >= 0 && hits [ static_cast < size_t > ( material ) ] >= 0 && staple::contains_folded ( staple::writer ( ).add ( formats::content_string ( index, hits [ static_cast < size_t > ( material ) ] ) ).text ( ), L"ak47_default_color" ), L"searching inside files finds the AK-47 material by its color texture with a matching line" );

	formats::content_index sounds;

	build_test_index ( archive, sounds, L"soundevents/game_sounds_weapons" );
	formats::content_search ( sounds, L"Weapon_AK47.SingleDistant", hits );
	verify ( hits [ static_cast < size_t > ( weapons_file ) ] >= 0, L"searching inside files finds an event name in game_sounds_weapons.vsndevts_c" );

	int32_t shot = find_test_entry ( archive, L"sounds/weapons/ak47/ak47_01.vsnd_c" );
	bool shot_used = false;

	for ( int32_t k = shot >= 0 ? sounds.users_from [ static_cast < size_t > ( shot ) ] : 0; shot >= 0 && k < sounds.users_from [ static_cast < size_t > ( shot ) + 1 ]; k++ )
		shot_used = shot_used || sounds.users [ static_cast < size_t > ( k ) ] == weapons_file;

	verify ( shot_used, L"ak47_01.vsnd lists game_sounds_weapons.vsndevts_c under used by through its event paths" );

	formats::release_archive ( archive );

	return failed;

}

bool harness::content_mode ( link::host& owner ) {

	bind ( owner );

	const wchar_t* path = argument ( L"--content-index" );
	const wchar_t* out = argument ( L"--content-out" );

	if ( !path || !out )
		return false;

	staple::list < char > report;
	formats::asset_archive archive;
	formats::content_index index;

	if ( !open_test_archive ( path, archive ) ) {

		append ( report, staple::writer ( ).add ( L"FAIL open" ) );
		write_text ( out, report );

		return true;

	}

	double seconds = build_test_index ( archive, index, nullptr );
	int32_t linked = 0;

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ )
		linked += formats::content_count ( index.users_from, i ) > 0 ? 1 : 0;

	append ( report, staple::writer ( ).add ( L"entries " ).number ( archive.entries.count ( ) ).add ( L", seconds " ).fixed ( seconds, 2 ).add ( L", threads " ).number ( staple::clamp ( machine::processors ( ) - 1, 1, browser::content_threads ) ) );
	append ( report, staple::writer ( ).add ( L"text files " ).number ( index.texts ).add ( L", resources " ).number ( index.resources ).add ( L", references " ).number ( index.uses.count ( ) ).add ( L", unresolved " ).number ( index.unresolved ).add ( L", files used by something " ).number ( linked ) );
	append ( report, staple::writer ( ).add ( L"strings " ).number ( index.starts.count ( ) ).add ( L", pool " ).bytes ( index.pool.size ( ) ).add ( L", string ids " ).number ( index.text_ids.count ( ) ).add ( L", memory " ).bytes ( formats::content_memory ( index ) ) );

	staple::list < int32_t > owners;
	staple::list < staple::text > extensions;
	staple::list < int64_t > sizes;
	staple::list < int32_t > counts;

	owners.fill ( index.starts.size ( ), -1 );

	for ( int32_t entry = 0; entry < archive.entries.count ( ); entry++ )
		for ( int32_t k = index.text_from [ static_cast < size_t > ( entry ) ]; k < index.text_from [ static_cast < size_t > ( entry ) + 1 ]; k++ )
			if ( owners [ static_cast < size_t > ( index.text_ids [ static_cast < size_t > ( k ) ] ) ] < 0 )
				owners [ static_cast < size_t > ( index.text_ids [ static_cast < size_t > ( k ) ] ) ] = entry;

	for ( int32_t id = 0; id < owners.count ( ); id++ ) {

		int32_t owner_entry = owners [ static_cast < size_t > ( id ) ];
		const wchar_t* owner_path = owner_entry >= 0 ? archive.entries [ static_cast < size_t > ( owner_entry ) ].path.get ( ) : L"none";
		const wchar_t* dot = owner_path;
		int32_t slot = -1;

		for ( const wchar_t* at = owner_path; *at; at++ )
			dot = *at == L'.' ? at : dot;

		for ( int32_t e = 0; e < extensions.count ( ) && slot < 0; e++ )
			slot = staple::same_text ( extensions [ static_cast < size_t > ( e ) ].get ( ), dot ) ? e : -1;

		if ( slot < 0 ) {

			slot = extensions.count ( );
			extensions.push ( staple::text ( dot ) );
			sizes.push ( 0 );
			counts.push ( 0 );

		}

		sizes [ static_cast < size_t > ( slot ) ] += staple::text_length ( formats::content_string ( index, id ) ) + 1;
		counts [ static_cast < size_t > ( slot ) ]++;

	}

	for ( int32_t e = 0; e < extensions.count ( ); e++ )
		append ( report, staple::writer ( ).add ( L"pool " ).add ( extensions [ static_cast < size_t > ( e ) ].get ( ) ).add ( L" " ).number ( counts [ static_cast < size_t > ( e ) ] ).add ( L" strings " ).bytes ( static_cast < uint64_t > ( sizes [ static_cast < size_t > ( e ) ] ) ) );

	const wchar_t* queries [ 5 ] = { L"ak47_default_color", L"Weapon_AK47.Single", L"g_tColor", L"sounds/weapons/awp", L"CounterTerroristWin" };

	for ( const wchar_t* query : queries ) {

		staple::list < int32_t > hits;
		double started = staple::seconds ( );
		int32_t found = 0;
		int32_t first = -1;

		formats::content_search ( index, query, hits );

		for ( int32_t i = 0; i < hits.count ( ); i++ ) {

			if ( hits [ static_cast < size_t > ( i ) ] < 0 )
				continue;

			found++;
			first = first < 0 ? i : first;

		}

		staple::writer line;

		line.add ( L"search " ).add ( query ).add ( L": " ).number ( found ).add ( L" files in " ).fixed ( ( staple::seconds ( ) - started ) * 1000.0, 1 ).add ( L" ms" );

		if ( first >= 0 )
			line.add ( L", first " ).add ( archive.entries [ static_cast < size_t > ( first ) ].path.get ( ) ).add ( L" : " ).add ( formats::content_string ( index, hits [ static_cast < size_t > ( first ) ] ) );

		append ( report, line );

	}

	const wchar_t* probes [ 3 ] = { L"weapons/models/ak47/materials/ak47_default_color_psd_5b66a23b.vtex_c", L"weapons/models/ak47/materials/weapon_rif_ak47.vmat_c", L"materials/default/default_color_tga_72dcfbfd.vtex_c" };

	for ( const wchar_t* probe : probes ) {

		int32_t entry = formats::content_find_path ( archive, index, probe );

		append ( report, staple::writer ( ).add ( probe ).add ( L": uses " ).number ( formats::content_count ( index.uses_from, entry ) ).add ( L", used by " ).number ( formats::content_count ( index.users_from, entry ) ) );

	}

	write_text ( out, report );
	formats::release_archive ( archive );

	return true;

}

#endif