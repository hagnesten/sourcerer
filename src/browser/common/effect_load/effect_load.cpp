#include "browser/common/effect_load/effect_load.h"
#include "staple/strings/strings.h"
#include "staple/writer/writer.h"

bool stage::load_effect ( const uint8_t* data, uint64_t size, const wchar_t* path, texture_source& source, formats::particle_scene& out ) {

	out = formats::particle_scene ( );

	formats::particle_entry& root = out.entries.emplace ( );

	root.path.set ( path ? path : L"" );

	if ( !formats::load_particle_system ( data, size, root.system ) ) {

		out.entries.clear ( );

		return false;

	}

	for ( int32_t at = 0; at < out.entries.count ( ) && out.entries.count ( ) < particle_entry_limit; at++ ) {

		staple::list < staple::text > wanted;

		for ( const formats::particle_child& child : out.entries [ static_cast < size_t > ( at ) ].system.children )
			wanted.push ( child.path );

		for ( const staple::text& child_path : wanted ) {

			bool known = false;
			staple::writer compiled;

			compiled.add ( child_path.get ( ) ).add ( staple::ends_with_folded ( child_path.get ( ), L"_c" ) ? L"" : L"_c" );

			for ( const formats::particle_entry& entry : out.entries )
				known = known || !staple::compare_folded ( entry.path.get ( ), compiled.text ( ) ) || !staple::compare_folded ( entry.path.get ( ), child_path.get ( ) );

			if ( known || out.entries.count ( ) >= particle_entry_limit )
				continue;

			staple::list < uint8_t > bytes;
			formats::particle_entry loaded;

			if ( !source.read_bytes ( compiled.text ( ), bytes ) || !formats::load_particle_system ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), loaded.system ) )
				continue;

			loaded.path.set ( child_path.get ( ) );
			out.entries.push ( static_cast < formats::particle_entry&& > ( loaded ) );

		}

	}

	out.entries [ 0 ].path.set ( L"" );

	return true;

}

bool stage::load_effect_path ( const wchar_t* path, texture_source& source, formats::particle_scene& out ) {

	staple::list < uint8_t > bytes;

	if ( !path || !*path || !source.read_bytes ( staple::writer ( ).add ( path ).add ( staple::ends_with_folded ( path, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) )
		return false;

	return load_effect ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), path, source, out );

}