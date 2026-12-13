#include "proof/flow_proof/flow_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "draw/flow/flow.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "output/queue/queue.h"
#include "actions/script/script.h"
#include "host/files/files.h"
#include "base/math/math.h"

bool proof::pixel_motion_moves_between_frames ( ) {
	draw::canvas a;
	draw::canvas b;
	draw::flow_field field;
	base::writer path;
	base::writer script;
	base::writer out;
	draw::canvas frame;

	draw::canvas_size ( a, 96, 64 );
	draw::canvas_size ( b, 96, 64 );

	for ( int32_t y = 0; y < 64; y++ ) {
		for ( int32_t x = 0; x < 96; x++ ) {
			bool first = x >= 20 && x < 44 && y >= 20 && y < 44;
			bool second = x >= 28 && x < 52 && y >= 24 && y < 48;
			float* pa = a.rgba.data ( ) + ( y * 96 + x ) * 4;
			float* pb = b.rgba.data ( ) + ( y * 96 + x ) * 4;

			pa [ 0 ] = first ? 1.0f : 0.0f;
			pa [ 1 ] = first ? static_cast < float > ( ( ( x - 20 ) * 7 + ( y - 20 ) * 3 ) % 13 ) / 26.0f : 0.0f;
			pa [ 3 ] = 1.0f;
			pb [ 0 ] = second ? 1.0f : 0.0f;
			pb [ 1 ] = second ? static_cast < float > ( ( ( x - 28 ) * 7 + ( y - 24 ) * 3 ) % 13 ) / 26.0f : 0.0f;
			pb [ 3 ] = 1.0f;
		}
	}

	draw::flow_estimate ( a, b, field );

	float vx = 0.0f;
	float vy = 0.0f;

	draw::flow_sample ( field, 32.0f, 32.0f, vx, vy );

	bool measured = base::absolute ( vx - 8.0f ) < 1.5f && base::absolute ( vy - 4.0f ) < 1.5f;

	temp_path ( "slate_proof_flow.avi", path );
	comp::project_reset ( );
	output::queue_reset ( );
	script.add ( "comp_create name=Src width=96 height=48 rate=2 duration=1\ncomp_set background=#000000\nlayer_add_solid name=Dot color=#ff0000 width=24 height=24\nkey_add property=position time=0 value=24,24\nkey_add property=position time=0.5 value=56,24\nrender_add path=\"" ).add ( path.get ( ) ).add ( "\" quality=95\nrender_start\nfootage_import path=\"" ).add ( path.get ( ) ).add ( "\"\ncomp_create name=Slow width=96 height=48 rate=4 duration=2\nlayer_add_footage footage=slate_proof_flow.avi\nlayer_stretch stretch=200\nlayer_set pixel_motion=true" );

	bool built = actions::script_run ( script.get ( ), out ) == 0;
	comp::composition* slow = comp::project_find ( "Slow" );

	if ( !built || !slow )
		return false;

	comp::compose_frame ( *slow, 0.5, frame );

	uint32_t middle = ( draw::canvas_pixel ( frame, 40, 24 ) >> 16 ) & 255;
	uint32_t left = ( draw::canvas_pixel ( frame, 22, 24 ) >> 16 ) & 255;
	uint32_t right = ( draw::canvas_pixel ( frame, 62, 24 ) >> 16 ) & 255;
	bool moved = middle > 200 && left < 80 && right < 80;
	bool blended = actions::script_run ( "layer_set pixel_motion=false frame_blend=true", out ) == 0;

	comp::compose_frame ( *slow, 0.5, frame );

	uint32_t ghost = ( draw::canvas_pixel ( frame, 22, 24 ) >> 16 ) & 255;

	blended = blended && ghost > 100 && ghost < 240;

	base::json saved;
	comp::layer again;
	comp::layer* film = comp::composition_find ( *slow, "slate_proof_flow.avi" );

	actions::script_run ( "layer_set pixel_motion=true", out );

	if ( film )
		comp::layer_write ( *film, saved );

	bool kept = film && comp::layer_read ( saved, again ) && again.flowed;

	host::remove_file ( path.get ( ) );
	comp::project_reset ( );
	output::queue_reset ( );

	return measured && moved && blended && kept;
}