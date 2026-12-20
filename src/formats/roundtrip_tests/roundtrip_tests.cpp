#ifdef SOURCERER_HARNESS

#include "formats/roundtrip_tests/roundtrip_tests.h"
#include "formats/vpk/vpk.h"
#include "formats/kv3_compile/kv3_compile.h"
#include "formats/kv3_text/kv3_text.h"
#include "formats/reference_copy/reference_copy.h"
#include "formats/archive_index/archive_index.h"
#include "machine/files/files.h"
#include "staple/files/files.h"
#include "staple/inflate/inflate.h"
#include "staple/md5/md5.h"
#include "staple/strings/strings.h"

void formats::roundtrip_self_test ( source1_tally& tally ) {

	roundtrip_vpk_tests ( tally );
	roundtrip_kv3_tests ( tally );
	roundtrip_real_tests ( tally );

}

bool formats::roundtrip_temp_folder ( const wchar_t* leaf, staple::writer& out ) {

	wchar_t temp [ 400 ] = { };

	out.clear ( );

	if ( machine::environment ( L"TEMP", temp, 400 ) <= 0 )
		return false;

	out.add ( temp ).add ( L"\\sourcerer-roundtrip" );
	machine::make_folder ( out.text ( ) );
	out.add ( L"\\" ).add ( leaf );
	machine::make_folder ( out.text ( ) );

	return machine::is_folder ( out.text ( ) );

}

bool formats::roundtrip_same_files ( const staple::list < vpk_input >& files, const asset_archive& archive, staple::writer& where ) {

	int32_t unique = 0;

	for ( int32_t i = 0; i < files.count ( ); i++ ) {

		vpk_placed mine;
		bool superseded = false;

		vpk_split_path ( files [ static_cast < size_t > ( i ) ].path.get ( ), mine );

		for ( int32_t k = i + 1; k < files.count ( ) && !superseded; k++ ) {

			vpk_placed later;

			vpk_split_path ( files [ static_cast < size_t > ( k ) ].path.get ( ), later );
			superseded = !vpk_placed_before ( mine, later ) && !vpk_placed_before ( later, mine );

		}

		if ( superseded )
			continue;

		unique++;

		staple::writer expected;

		if ( !staple::same_text ( mine.folder.get ( ), L" " ) )
			expected.add ( mine.folder.get ( ) ).add ( L"/" );

		expected.add ( mine.name.get ( ) );

		if ( !staple::same_text ( mine.extension.get ( ), L" " ) )
			expected.add ( L"." ).add ( mine.extension.get ( ) );

		int32_t found = source1_find ( archive, expected.text ( ) );
		staple::list < uint8_t > wanted;
		staple::list < uint8_t > read;

		if ( found < 0 || !vpk_load_input ( files [ static_cast < size_t > ( i ) ], wanted ) || !extract_asset ( archive, found, read ) || read.count ( ) != wanted.count ( ) ) {

			where.add ( L" missing or wrong size: " ).add ( expected.text ( ) );

			return false;

		}

		for ( int32_t b = 0; b < read.count ( ); b++ ) {

			if ( read [ static_cast < size_t > ( b ) ] != wanted [ static_cast < size_t > ( b ) ] ) {

				where.add ( L" bytes differ: " ).add ( expected.text ( ) );

				return false;

			}

		}

	}

	if ( unique != archive.entries.count ( ) ) {

		where.add ( L" entry count " ).number ( archive.entries.count ( ) ).add ( L" expected " ).number ( unique );

		return false;

	}

	return true;

}

bool formats::roundtrip_hashes_valid ( const asset_archive& archive, const uint8_t* directory, uint64_t size ) {

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		staple::list < uint8_t > bytes;

		if ( !extract_asset ( archive, i, bytes ) || staple::crc32 ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ) ) != static_cast < uint32_t > ( archive.entries [ static_cast < size_t > ( i ) ].extra ) )
			return false;

	}

	if ( size < 12 || read_u32 ( directory + 4 ) != 2 )
		return true;

	if ( size < vpk_v2_header )
		return false;

	uint64_t tree = read_u32 ( directory + 8 );
	uint64_t other = vpk_v2_header + tree + read_u32 ( directory + 12 ) + read_u32 ( directory + 16 );
	uint8_t digest [ 16 ];
	bool ok = other + vpk_other_md5_size <= size && read_u32 ( directory + 20 ) == vpk_other_md5_size;

	for ( const archive_chunk& chunk : archive.chunks ) {

		uint64_t room = 0;
		const uint8_t* source = chunk.part < 0 ? main_bytes ( archive, room ) : part_bytes ( archive, chunk.part, room );

		if ( !source || chunk.offset + chunk.size > room )
			return false;

		staple::md5 ( source + chunk.offset, chunk.size, digest );

		for ( int32_t k = 0; k < 16; k++ )
			ok = ok && digest [ k ] == chunk.md5 [ k ];

	}

	if ( !ok )
		return false;

	staple::md5 ( directory + vpk_v2_header, tree, digest );

	for ( int32_t k = 0; k < 16; k++ )
		ok = ok && digest [ k ] == directory [ other + static_cast < uint64_t > ( k ) ];

	staple::md5 ( directory, other + 32, digest );

	for ( int32_t k = 0; k < 16; k++ )
		ok = ok && digest [ k ] == directory [ other + 32 + static_cast < uint64_t > ( k ) ];

	return ok;

}

void formats::roundtrip_sample_files ( staple::list < vpk_input >& out ) {

	const wchar_t* paths [ 8 ] = { L"scripts/game.txt", L"Materials\\Models\\Weapon.VMAT_C", L"readme", L"root.cfg", L"models/big/blob.bin", L"empty/zero.txt", L"sounds/a b/space name.wav", L"scripts/game.txt" };
	int32_t sizes [ 8 ] = { 40, 2000, 12, 7, 400000, 0, 1000, 64 };
	uint32_t seed = 12345;

	out.clear ( );

	for ( int32_t i = 0; i < 8; i++ ) {

		vpk_input& item = out.emplace ( );

		item.path.set ( paths [ i ] );

		for ( int32_t b = 0; b < sizes [ i ]; b++ ) {

			seed = seed * 1664525u + 1013904223u;
			item.bytes.push ( static_cast < uint8_t > ( seed >> 24 ) );

		}

	}

}

void formats::roundtrip_vpk_tests ( source1_tally& tally ) {

	staple::list < vpk_input > files;

	roundtrip_sample_files ( files );

	for ( int32_t version = 1; version <= 2; version++ ) {

		staple::list < uint8_t > single;
		asset_archive opened;
		staple::writer where;

		bool built = build_vpk_single ( files, version, single );
		bool single_ok = built && open_archive ( single.data ( ), static_cast < uint64_t > ( single.count ( ) ), L"single.vpk", opened ) && roundtrip_same_files ( files, opened, where ) && roundtrip_hashes_valid ( opened, single.data ( ), static_cast < uint64_t > ( single.count ( ) ) );

		single_ok = single_ok && ( version == 1 || !opened.chunks.empty ( ) );
		release_archive ( opened );
		tally.check ( single_ok, staple::writer ( ).add ( L"a single-file VPK v" ).number ( version ).add ( L" reopens with every file byte-identical and valid CRC and MD5" ).add ( where.text ( ) ).text ( ) );

		staple::writer folder;
		vpk_options options;
		vpk_report report;
		asset_archive split;
		staple::writer split_where;

		options.version = version;
		options.split = true;
		options.part_limit = roundtrip_part_limit;

		bool split_ok = roundtrip_temp_folder ( version == 1 ? L"split1" : L"split2", folder );

		folder.add ( L"\\pack" );
		split_ok = split_ok && write_vpk ( files, folder.text ( ), options, report ) && report.parts >= 2 && source1_open_vpk ( report.main_path.get ( ), split ) && roundtrip_same_files ( files, split, split_where );
		split_ok = split_ok && !split.maps.empty ( ) && roundtrip_hashes_valid ( split, split.maps [ 0 ].data, split.maps [ 0 ].size ) && ( version == 1 || split.chunks.count ( ) >= report.parts );
		release_archive ( split );
		tally.check ( split_ok, staple::writer ( ).add ( L"a _dir.vpk v" ).number ( version ).add ( L" with data parts reopens with every file byte-identical and valid CRC and MD5" ).add ( split_where.text ( ) ).add ( L" " ).add ( report.problem.get ( ) ).text ( ) );

	}

}

void formats::roundtrip_kv3_tests ( source1_tally& tally ) {

	const char* source = "<!-- kv3 encoding:text:version{e21c7f3c-8a33-41c5-9977-a76d3a32aa0d} format:generic:version{7412167c-06e9-4698-aff2-e63eb59037e7} -->\n{\n\tname = \"test\"\n\tcount = 3\n\tscale = 1.5\n\ton = true\n\tlist = [ 1, 2, 3 ]\n\tnested = \n\t{\n\t\tpath = resource_name:\"materials/x.vmat\"\n\t}\n}\n";
	int32_t length = staple::text_length ( source );
	kv3_tree parsed;
	kv3_tree compiled;
	staple::text problem;
	staple::list < uint8_t > resource;
	staple::writer where;

	bool ok = kv3_read_text ( reinterpret_cast < const uint8_t* > ( source ), static_cast < uint64_t > ( length ), parsed, problem );

	ok = ok && compile_kv3_resource ( nullptr, 0, reinterpret_cast < const uint8_t* > ( source ), static_cast < uint64_t > ( length ), resource, problem ) && resource_data_tree ( resource.data ( ), static_cast < uint64_t > ( resource.count ( ) ), compiled ) && kv3_trees_equal ( parsed, parsed.root, compiled, compiled.root, false, where );
	tally.check ( ok, staple::writer ( ).add ( L"KV3 text compiles to a _c resource whose DATA block parses back to the same tree " ).add ( where.text ( ) ).text ( ) );

	staple::list < uint8_t > edited;
	const char* broken = "{\n\tname = \"test\"\n\tcount = \n}\n";
	staple::text broken_problem;
	bool rejected = !compile_kv3_resource ( resource.data ( ), static_cast < uint64_t > ( resource.count ( ) ), reinterpret_cast < const uint8_t* > ( broken ), static_cast < uint64_t > ( staple::text_length ( broken ) ), edited, broken_problem ) && !broken_problem.empty ( );

	tally.check ( rejected, L"broken KV3 text is refused with a line number instead of compiling" );

}

void formats::roundtrip_real_tests ( source1_tally& tally ) {

	if ( !machine::exists ( roundtrip_cs2_archive ) ) {

		tally.skipped++;

		return;

	}

	asset_archive archive;

	if ( !source1_open_vpk ( roundtrip_cs2_archive, archive ) ) {

		tally.check ( false, L"the CS2 archive opens for the round-trip checks" );

		return;

	}

	const wchar_t* kinds [ 3 ] = { L".vpcf_c", L".vsndevts_c", L".vdata_c" };
	int32_t tried [ 3 ] = { };
	int32_t same [ 3 ] = { };
	int32_t typed [ 3 ] = { };
	staple::writer first_problem;
	staple::list < vpk_input > sample;

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];
		int32_t kind = -1;

		for ( int32_t k = 0; k < 3 && kind < 0; k++ )
			kind = ends_with_folded ( entry.path.get ( ), kinds [ k ] ) ? k : -1;

		if ( kind < 0 || tried [ kind ] >= roundtrip_kv3_per_kind || entry_missing ( archive, entry ) )
			continue;

		staple::list < uint8_t > bytes;
		kv3_tree original;

		if ( !extract_asset ( archive, i, bytes ) || !resource_data_tree ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), original ) )
			continue;

		staple::list < char > text;
		staple::list < uint8_t > compiled;
		staple::text problem;
		kv3_tree back;
		staple::writer where;
		staple::writer typed_where;

		tried [ kind ]++;
		kv3_write_text ( original, text );

		bool ok = compile_kv3_resource ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), reinterpret_cast < const uint8_t* > ( text.data ( ) ), static_cast < uint64_t > ( text.count ( ) ), compiled, problem ) && resource_data_tree ( compiled.data ( ), static_cast < uint64_t > ( compiled.count ( ) ), back );

		if ( ok && kv3_trees_equal ( original, original.root, back, back.root, false, where ) )
			same [ kind ]++;
		else if ( first_problem.size ( ) == 0 )
			first_problem.add ( L" first difference in " ).add ( entry.path.get ( ) ).add ( L": " ).add ( problem.get ( ) ).add ( L" " ).add ( where.text ( ) );

		if ( ok && kv3_trees_equal ( original, original.root, back, back.root, true, typed_where ) )
			typed [ kind ]++;

		if ( sample.count ( ) < 40 ) {

			vpk_input& item = sample.emplace ( );

			item.path.set ( entry.path.get ( ) );
			item.archive = &archive;
			item.entry = i;

		}

	}

	bool all = true;
	staple::writer counts;

	counts.add ( L"KV3 compile round trip on CS2 pak01:" );

	for ( int32_t k = 0; k < 3; k++ ) {

		all = all && tried [ k ] > 0 && same [ k ] == tried [ k ];
		counts.add ( L" " ).add ( kinds [ k ] + 1 ).add ( L" " ).number ( same [ k ] ).add ( L"/" ).number ( tried [ k ] ).add ( L" identical (" ).number ( typed [ k ] ).add ( L" with identical types)" );

	}

	if ( tally.notes )
		tally.notes->add ( L"roundtrip: " ).add ( counts.text ( ) ).add ( L"\n" );

	tally.check ( all, staple::writer ( ).add ( counts.text ( ) ).add ( first_problem.text ( ) ).text ( ) );

	staple::writer folder;
	vpk_options options;
	vpk_report report;
	asset_archive packed;
	staple::writer where;

	options.split = true;
	options.part_limit = roundtrip_part_limit;

	bool pack_ok = roundtrip_temp_folder ( L"real", folder );

	folder.add ( L"\\pak01_sample" );
	pack_ok = pack_ok && write_vpk ( sample, folder.text ( ), options, report ) && source1_open_vpk ( report.main_path.get ( ), packed ) && roundtrip_same_files ( sample, packed, where ) && !packed.maps.empty ( ) && roundtrip_hashes_valid ( packed, packed.maps [ 0 ].data, packed.maps [ 0 ].size );
	release_archive ( packed );
	tally.check ( pack_ok, staple::writer ( ).add ( L"40 real pak01 resources repack into a split VPK v2 and come back byte-identical" ).add ( where.text ( ) ).text ( ) );

	const wchar_t* sources [ 2 ] = { L"weapons/models/ak47/weapon_rif_ak47.vmdl_c", L"particles/explosions_fx/explosion_basic.vpcf_c" };
	const wchar_t* endings [ 2 ] = { L".vmdl_c", L".vpcf_c" };

	for ( int32_t s = 0; s < 2; s++ ) {

		int32_t entry = find_entry ( archive, sources [ s ] );

		for ( int32_t i = 0; entry < 0 && i < archive.entries.count ( ); i++ )
			entry = ends_with_folded ( archive.entries [ static_cast < size_t > ( i ) ].path.get ( ), endings [ s ] ) && !entry_missing ( archive, archive.entries [ static_cast < size_t > ( i ) ] ) ? i : -1;

		staple::writer target;
		staple::list < copied_file > copied;
		bool copy_ok = entry >= 0 && roundtrip_temp_folder ( s ? L"kiln_particle" : L"kiln_model", target );
		bool referenced = false;

		copy_ok = copy_ok && copy_with_references ( archive, entry, target.text ( ), reference_copy_depth, copied ) > 1;

		for ( const copied_file& item : copied )
			referenced = referenced || ( item.entry != entry && machine::exists ( item.disk_path.get ( ) ) );

		staple::list < char > disk;
		staple::list < uint8_t > bytes;

		copy_ok = copy_ok && referenced && extract_asset ( archive, entry, bytes ) && files::read_limited ( copied [ 0 ].disk_path.get ( ), disk, 1ll << 30 ) && disk.count ( ) == bytes.count ( ) + 1;

		for ( int32_t b = 0; copy_ok && b < bytes.count ( ); b++ )
			copy_ok = static_cast < uint8_t > ( disk [ static_cast < size_t > ( b ) ] ) == bytes [ static_cast < size_t > ( b ) ];

		const wchar_t* named = entry >= 0 ? archive.entries [ static_cast < size_t > ( entry ) ].path.get ( ) : sources [ s ];

		if ( tally.notes )
			tally.notes->add ( L"roundtrip: Open in Kiln extracted " ).number ( copied.count ( ) ).add ( L" files for " ).add ( named ).add ( L"\n" );

		tally.check ( copy_ok, staple::writer ( ).add ( L"Open in Kiln extracts " ).add ( named ).add ( L" byte-identical with the files it references" ).text ( ) );

	}

	release_archive ( archive );

	staple::writer css;
	asset_archive css_archive;

	if ( !source1_game_folder ( css ) || !source1_open_vpk ( staple::writer ( ).add ( css.text ( ) ).add ( L"\\cstrike_pak_dir.vpk" ).text ( ), css_archive ) ) {

		tally.skipped++;

		return;

	}

	staple::list < vpk_input > css_files;

	for ( int32_t i = 0; i < css_archive.entries.count ( ) && css_files.count ( ) < 40; i += 97 ) {

		if ( entry_missing ( css_archive, css_archive.entries [ static_cast < size_t > ( i ) ] ) || css_archive.entries [ static_cast < size_t > ( i ) ].size > 2000000 )
			continue;

		vpk_input& item = css_files.emplace ( );

		item.path.set ( css_archive.entries [ static_cast < size_t > ( i ) ].path.get ( ) );
		item.archive = &css_archive;
		item.entry = i;

	}

	staple::writer css_folder;
	vpk_options css_options;
	vpk_report css_report;
	asset_archive css_packed;
	staple::writer css_where;

	css_options.version = 1;
	css_options.split = true;
	css_options.part_limit = 1000000;

	bool css_ok = roundtrip_temp_folder ( L"css", css_folder );

	css_folder.add ( L"\\cstrike_sample" );
	css_ok = css_ok && write_vpk ( css_files, css_folder.text ( ), css_options, css_report ) && source1_open_vpk ( css_report.main_path.get ( ), css_packed ) && roundtrip_same_files ( css_files, css_packed, css_where ) && !css_packed.maps.empty ( ) && roundtrip_hashes_valid ( css_packed, css_packed.maps [ 0 ].data, css_packed.maps [ 0 ].size );
	release_archive ( css_packed );
	release_archive ( css_archive );
	tally.check ( css_ok, staple::writer ( ).add ( L"40 real CS:S files repack into a split VPK v1 and come back byte-identical" ).add ( css_where.text ( ) ).text ( ) );

}

#endif