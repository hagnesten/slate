#include "proof/examples_proof/examples_proof.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/memory/memory.h"

bool proof::example_build ( script::language which, const char* path, base::writer& saved, draw::canvas& frame, base::writer& printed ) {
	script::run_report report;
	base::json whole;

	comp::project_reset ( );

	if ( !script::run_file ( path, 0, report ) ) {
		base::writer said;

		said.add ( report.output.size ( ) ? report.output.get ( ) : "" ).add ( report.error.size ( ) ? report.error.get ( ) : "run failed" ).add ( "\n" );
		host::print ( said.get ( ) );

		return false;
	}

	printed.add ( report.output.size ( ) ? report.output.get ( ) : "" );
	comp::project_write ( whole );

	for ( int32_t k = 0; k < whole.keys.count ( ); k++ )
		if ( whole.keys [ k ].is ( "history" ) || whole.keys [ k ].is ( "redo" ) )
			whole.items [ k ] = base::json ( );

	base::json_write ( whole, saved );

	comp::composition* made = comp::project_comp ( comp::project_now.active );

	if ( made )
		comp::compose_frame ( *made, 1.0, frame );

	return made != nullptr && which != script::language::COUNT;
}

bool proof::scripting_examples_match ( ) {
	const char* names [ 6 ] = { "titles", "grid", "number_layers", "bounce", "color_bars", "chart" };
	const char* endings [ 3 ] = { ".ssc", ".py", ".js" };
	const script::language languages [ 3 ] = { script::language::SSC, script::language::PYTHON, script::language::JAVASCRIPT };
	base::list < uint8_t > probe;
	bool ok = true;

	if ( !host::read_file ( "docs/scripting/examples/titles.ssc", probe ) )
		return true;

	for ( const char* name : names ) {
		base::writer saved [ 3 ];
		base::writer printed [ 3 ];
		draw::canvas frames [ 3 ];
		bool ran = true;

		for ( int32_t i = 0; i < 3; i++ ) {
			base::writer path;

			path.add ( "docs/scripting/examples/" ).add ( name ).add ( endings [ i ] );
			ran = example_build ( languages [ i ], path.get ( ), saved [ i ], frames [ i ], printed [ i ] ) && ran;
		}

		for ( int32_t i = 1; i < 3 && ran; i++ ) {
			bool same_project = base::equal ( saved [ 0 ].get ( ), saved [ i ].get ( ) );
			bool same_output = base::equal ( printed [ 0 ].size ( ) ? printed [ 0 ].get ( ) : "", printed [ i ].size ( ) ? printed [ i ].get ( ) : "" );
			bool same_frame = frames [ 0 ].width > 0 && frames [ 0 ].width == frames [ i ].width && frames [ 0 ].height == frames [ i ].height && frames [ 0 ].rgba.count ( ) == frames [ i ].rgba.count ( ) && base::same ( frames [ 0 ].rgba.data ( ), frames [ i ].rgba.data ( ), frames [ 0 ].rgba.count ( ) * static_cast < int32_t > ( sizeof ( float ) ) );

			if ( !same_project || !same_output || !same_frame ) {
				base::writer said;

				said.add ( name ).add ( endings [ i ] ).add ( " differs from " ).add ( name ).add ( ".ssc in its" ).add ( same_project ? "" : " project" ).add ( same_output ? "" : " output" ).add ( same_frame ? "" : " frame" ).add ( "\n" );

				if ( !same_project )
					said.add ( saved [ 0 ].get ( ) ).add ( "\n" ).add ( saved [ i ].get ( ) ).add ( "\n" );

				if ( !same_output )
					said.add ( printed [ 0 ].size ( ) ? printed [ 0 ].get ( ) : "" ).add ( "---\n" ).add ( printed [ i ].size ( ) ? printed [ i ].get ( ) : "" );

				host::print ( said.get ( ) );
			}

			ok = ok && same_project && same_output && same_frame;
		}

		ok = ok && ran;
	}

	comp::project_reset ( );

	return ok;
}