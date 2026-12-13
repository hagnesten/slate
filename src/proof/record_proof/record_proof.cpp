#include "proof/record_proof/record_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "actions/record_actions/record_actions.h"
#include "actions/script/script.h"
#include "comp/project/project.h"
#include "host/screen/screen.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool proof::screen_records_into_footage ( ) {
	host::screen_shot fake;
	media::picture small;

	fake.width = 4;
	fake.height = 2;
	fake.rgba.resize ( 32 );

	for ( int32_t i = 0; i < 8; i++ ) {
		fake.rgba [ i * 4 ] = static_cast < uint8_t > ( i * 20 );
		fake.rgba [ i * 4 + 1 ] = 100;
		fake.rgba [ i * 4 + 2 ] = static_cast < uint8_t > ( 200 - i * 10 );
		fake.rgba [ i * 4 + 3 ] = 255;
	}

	actions::record_shrink ( fake, 2, 1, small );

	bool shrunk = small.width == 2 && small.height == 1 && small.rgba [ 0 ] == 50 && small.rgba [ 4 ] == 90 && small.rgba [ 2 ] == 175 && small.rgba [ 7 ] == 255;
	base::writer refused;
	bool refuses = actions::script_run ( "screen_record path=out.mov\nscreen_record path=out.avi seconds=0\nscreen_record path=out.avi rate=500", refused ) == 3;
	host::screen_shot shot;

	if ( !host::screen_grab ( shot ) )
		return shrunk && refuses;

	base::writer path;
	base::writer script;
	base::writer out;

	temp_path ( "slate_proof_screen.avi", path );
	comp::project_reset ( );
	script.add ( "screen_record seconds=0.5 rate=6 scale=10 path=\"" ).add ( path.get ( ) ).add ( "\"" );

	bool recorded = actions::script_run ( script.get ( ), out ) == 0 && base::find ( out.get ( ), "\"frames\":3" ) >= 0;
	bool imported = !comp::project_now.media.empty ( ) && comp::project_now.media [ 0 ].film.frames.count ( ) == 3 && comp::project_now.media [ 0 ].film.width == ( shot.width / 10 & ~1 );

	host::remove_file ( path.get ( ) );
	comp::project_reset ( );

	return shrunk && refuses && recorded && imported;
}