#include "proof/grade_proof/grade_proof.h"
#include "proof/workbench_proof/workbench_proof.h"
#include "actions/curve_actions/curve_actions.h"
#include "actions/script/script.h"
#include "fx/point_curves/point_curves.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "workbench/views/curves/curves.h"
#include "studio/frame/frame.h"
#include "studio/stage/stage.h"
#include "base/math/math.h"

void proof::pointer_move ( draw::surface& page, float x, float y, float to_x, float to_y, double time ) {
	pointer_frame ( page, x, y, true, true, false, time );
	pointer_frame ( page, ( x + to_x ) * 0.5f, ( y + to_y ) * 0.5f, true, false, false, time + 0.01 );
	pointer_frame ( page, to_x, to_y, true, false, false, time + 0.02 );
	pointer_frame ( page, to_x, to_y, false, false, true, time + 0.03 );
	pointer_frame ( page, to_x, to_y, false, false, false, time + 0.04 );
}

bool proof::point_curves_grade_by_hand ( ) {
	const float darker [ fx::curve_points * 2 ] = { 50.0f, 25.0f, -1.0f, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f };
	const float lifted [ fx::curve_points * 2 ] = { 0.0f, 20.0f, -1.0f, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f };
	float table [ fx::curve_steps + 1 ];
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	draw::canvas frame;
	base::writer out;

	fx::curve_table ( darker, table );

	bool smooth = base::absolute ( table [ fx::curve_steps / 2 ] - 0.25f ) < 0.001f && table [ 0 ] == 0.0f && table [ fx::curve_steps ] == 1.0f;

	for ( int32_t i = 1; i <= fx::curve_steps; i++ )
		smooth = smooth && table [ i ] >= table [ i - 1 ];

	fx::curve_table ( lifted, table );
	smooth = smooth && base::absolute ( table [ 0 ] - 0.2f ) < 0.001f;

	comp::project_reset ( );
	studio::stage_forget ( );
	workbench::curves_now = workbench::curves_state { };

	bool built = actions::script_run ( "comp_create name=Grade width=64 height=64 duration=1\nlayer_add_solid name=Plain color=#808080\nlayer_add_solid name=Gray color=#808080\ncurves_set points=\"50,25\"", out ) == 0;
	comp::composition* grade = comp::project_find ( "Grade" );

	if ( !built || !grade )
		return false;

	comp::compose_frame ( *grade, 0.0, frame );

	uint32_t dark = draw::canvas_pixel ( frame, 32, 32 );
	int32_t level = static_cast < int32_t > ( ( dark >> 16 ) & 255 );
	bool darkened = level >= 60 && level <= 68;
	bool red = actions::script_run ( "curves_set channel=red points=\"0,100\"", out ) == 0;

	comp::compose_frame ( *grade, 0.0, frame );
	red = red && ( ( draw::canvas_pixel ( frame, 32, 32 ) >> 16 ) & 255 ) == 255 && ( ( draw::canvas_pixel ( frame, 32, 32 ) >> 8 ) & 255 ) < 70;

	bool reset = actions::script_run ( "curves_reset channel=red", out ) == 0;

	comp::compose_frame ( *grade, 0.0, frame );
	reset = reset && ( ( draw::canvas_pixel ( frame, 32, 32 ) >> 16 ) & 255 ) < 70;

	comp::layer* gray = comp::composition_find ( *grade, "Gray" );
	draw::rect graph;

	studio::frame_now.active = studio::workspace::COLOR;
	comp::project_now.selected = gray ? gray->id : 0;
	draw::surface_size ( page, 1920, 1080 );
	pointer_frame ( page, 5.0f, 5.0f, false, false, false, 0.0 );

	uint64_t id = studio::stage_id ( static_cast < int64_t > ( gray ? gray->id : 0 ), studio::stage_id ( "curves" ) );

	if ( !gray || !studio::stage_find ( studio::stage_id ( "curve_graph", id ), graph ) )
		return false;

	pointer_move ( page, graph.x + graph.w * 0.25f, graph.y + graph.h * 0.75f, graph.x + graph.w * 0.25f, graph.y + graph.h * 0.4f, 0.2 );
	gray = comp::composition_find ( *grade, "Gray" );

	float pairs [ fx::curve_points * 2 ];
	comp::effect* curve = gray ? actions::curve_effect ( *gray, false ) : nullptr;

	if ( !curve )
		return false;

	actions::curve_read ( *curve, 0, grade->time, pairs );

	bool added = pairs [ 0 ] == 50.0f && pairs [ 1 ] == 25.0f && base::absolute ( pairs [ 2 ] - 25.0f ) < 0.6f && base::absolute ( pairs [ 3 ] - 60.0f ) < 0.6f;

	pointer_move ( page, graph.x + graph.w * 0.5f, graph.y + graph.h * 0.75f, graph.x + graph.w * 0.5f, graph.y + graph.h + 80.0f, 0.4 );
	gray = comp::composition_find ( *grade, "Gray" );
	curve = gray ? actions::curve_effect ( *gray, false ) : nullptr;

	if ( !curve )
		return false;

	actions::curve_read ( *curve, 0, grade->time, pairs );

	bool removed = pairs [ 0 ] < 0.0f && pairs [ 2 ] >= 0.0f;
	int32_t refused = actions::script_run ( "curves_set channel=purple points=\"10,10\"\ncurves_set points=\"120,5\"\ncurves_set points=\"1,1 2,2 3,3 4,4 5,5\"\ncurves_reset layer=Plain", out );

	studio::stage_forget ( );
	studio::frame_now = kept;
	workbench::curves_now = workbench::curves_state { };
	comp::project_reset ( );

	return smooth && darkened && red && reset && added && removed && refused == 4;
}