#include "proof/angle_proof/angle_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "proof/workbench_proof/workbench_proof.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/playback/playback.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "studio/frame/frame.h"
#include "studio/stage/stage.h"
#include "host/files/files.h"

bool proof::multicam_angles_cut_live ( ) {
	studio::frame_state kept = studio::frame_now;
	base::writer red;
	base::writer blue;
	base::writer script;
	base::writer out;
	draw::surface page;
	draw::canvas frame;

	temp_path ( "slate_proof_red.png", red );
	temp_path ( "slate_proof_blue.png", blue );
	comp::project_reset ( );
	studio::stage_forget ( );
	script.add ( "comp_create name=Red width=64 height=36 duration=1\ncomp_set background=#ff0000\nrender_frame path=\"" ).add ( red.get ( ) ).add ( "\" inline=false\ncomp_create name=Blue width=64 height=36 duration=1\ncomp_set background=#0000ff\nrender_frame path=\"" ).add ( blue.get ( ) ).add ( "\" inline=false\nfootage_import path=\"" ).add ( red.get ( ) ).add ( "\"\nfootage_import path=\"" ).add ( blue.get ( ) ).add ( "\"\nmulticam_create main=slate_proof_red.png name=Multi\nmulticam_angle footage=slate_proof_blue.png\nview_angles on=true" );

	bool built = actions::script_run ( script.get ( ), out ) == 0;
	comp::composition* multi = comp::project_find ( "Multi" );

	if ( !built || !multi || multi->angles.count ( ) != 2 )
		return false;

	studio::frame_now.active = studio::workspace::EDIT;
	comp::project_now.active = multi->id;
	multi->time = 2.0;
	draw::surface_size ( page, 1920, 1080 );
	pointer_frame ( page, 5.0f, 5.0f, false, false, false, 0.0 );

	uint64_t tiles = studio::stage_id ( static_cast < int64_t > ( multi->id ), studio::stage_id ( "angles" ) );
	draw::rect tile;

	if ( !studio::stage_find ( studio::stage_id ( static_cast < int64_t > ( 1 ), tiles ), tile ) )
		return false;

	pointer_click ( page, tile.x + tile.w * 0.5f, tile.y + tile.h * 0.5f, 0.1 );
	multi = comp::project_find ( "Multi" );
	multi->time = 3.0;

	bool clicked = workbench::viewer_live_angle ( *multi ) == comp::project_find_footage ( "slate_proof_blue.png" )->id;

	comp::compose_frame ( *multi, 3.0, frame );
	clicked = clicked && ( draw::canvas_pixel ( frame, 32, 18 ) & 0xFFFFFF ) == 0x0000FFu;

	workbench::playback_now.playing = true;
	multi->time = 5.0;
	studio::stage_feed ( static_cast < host::key > ( '1' ), '1' );
	pointer_frame ( page, 5.0f, 5.0f, false, false, false, 0.2 );
	workbench::playback_now.playing = false;
	multi = comp::project_find ( "Multi" );
	multi->time = 6.0;

	bool keyed = workbench::viewer_live_angle ( *multi ) == comp::project_find_footage ( "slate_proof_red.png" )->id;

	multi->time = 4.0;
	keyed = keyed && workbench::viewer_live_angle ( *multi ) == comp::project_find_footage ( "slate_proof_blue.png" )->id;

	base::json saved;
	comp::composition again;

	comp::composition_write ( *multi, saved );

	bool kept_angles = comp::composition_read ( saved, again ) && again.angles.count ( ) == 2 && again.angles [ 1 ].source == comp::project_find_footage ( "slate_proof_blue.png" )->id;
	int32_t refused = actions::script_run ( "multicam_angle comp=Red footage=slate_proof_blue.png\nmulticam_angle comp=Multi footage=nothing.png", out );

	actions::script_run ( "view_angles on=false", out );
	host::remove_file ( red.get ( ) );
	host::remove_file ( blue.get ( ) );
	studio::stage_forget ( );
	studio::frame_now = kept;
	comp::project_reset ( );

	return clicked && keyed && kept_angles && refused == 2;
}