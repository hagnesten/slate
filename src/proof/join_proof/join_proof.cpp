#include "proof/join_proof/join_proof.h"
#include "actions/join_actions/join_actions.h"
#include "actions/script/script.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "base/math/math.h"

bool proof::joined_clips_blend_across_the_cut ( ) {
	base::writer out;
	draw::canvas frame;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Cut width=80 height=40 rate=10 duration=4\nlayer_add_solid name=Blue color=#0000ff\nlayer_set in=2 out=4\nlayer_add_solid name=Red color=#ff0000\nlayer_set in=0 out=2\ntransition_join from=Red to=Blue kind=dissolve seconds=1", out ) == 0;
	comp::composition* cut = comp::project_find ( "Cut" );
	comp::layer* red = cut ? comp::composition_find ( *cut, "Red" ) : nullptr;
	comp::layer* blue = cut ? comp::composition_find ( *cut, "Blue" ) : nullptr;

	if ( !built || !red || !blue )
		return false;

	bool spanned = base::absolute ( static_cast < float > ( red->out_point - 2.5 ) ) < 0.001f && base::absolute ( static_cast < float > ( red->picture_until - 1.5 ) ) < 0.001f && base::absolute ( static_cast < float > ( blue->in_point - 1.5 ) ) < 0.001f && blue->effects.count ( ) == 1;

	comp::compose_frame ( *cut, 1.0, frame );

	bool before = ( draw::canvas_pixel ( frame, 40, 20 ) & 0xFFFFFF ) == 0xFF0000u;

	comp::compose_frame ( *cut, 2.0, frame );

	uint32_t middle = draw::canvas_pixel ( frame, 40, 20 );
	int32_t r = static_cast < int32_t > ( ( middle >> 16 ) & 255 );
	int32_t b = static_cast < int32_t > ( middle & 255 );
	bool blended = r >= 180 && r <= 195 && b >= 180 && b <= 195 && ( ( middle >> 8 ) & 255 ) == 0;

	comp::compose_frame ( *cut, 3.0, frame );

	bool after = ( draw::canvas_pixel ( frame, 40, 20 ) & 0xFFFFFF ) == 0x0000FFu;
	bool pushed = actions::script_run ( "transition_join from=Red to=Blue kind=push_left", out ) == 0;

	comp::compose_frame ( *cut, 2.0, frame );
	pushed = pushed && ( draw::canvas_pixel ( frame, 10, 20 ) & 0xFFFFFF ) == 0xFF0000u && ( draw::canvas_pixel ( frame, 70, 20 ) & 0xFFFFFF ) == 0x0000FFu && blue->effects.count ( ) == 1;

	bool dipped = actions::script_run ( "transition_join from=Red to=Blue kind=dip_black", out ) == 0;

	comp::compose_frame ( *cut, 2.0, frame );
	dipped = dipped && ( draw::canvas_pixel ( frame, 40, 20 ) & 0xFFFFFF ) == 0;

	comp::layer sound = comp::layer_make ( comp::layer_kind::AUDIO, "Sound", 0.0f, 0.0f, 4.0 );
	float level [ 4 ] = { };

	actions::join_fade ( *cut, sound, 1.0, 2.0, false );
	comp::property_at ( *comp::layer_property ( sound, "volume" ), 2.0, level );

	bool faded = level [ 0 ] <= -47.0f;
	base::json saved;
	comp::layer again;

	comp::layer_write ( *red, saved );

	bool kept = comp::layer_read ( saved, again ) && base::absolute ( static_cast < float > ( again.picture_until - 1.5 ) ) < 0.001f;
	int32_t refused = actions::script_run ( "transition_join from=Red to=Blue kind=spin\ntransition_join from=Blue to=Blue\nlayer_add_solid name=Late color=#00ff00\nlayer_set in=3.5 out=4\ntransition_join from=Red to=Late", out );

	comp::project_reset ( );

	return spanned && before && blended && after && pushed && dipped && faded && kept && refused == 3;
}