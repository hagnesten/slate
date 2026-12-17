#include "proof/workbench_proof/workbench_proof.h"
#include "workbench/timecode/timecode.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/views/inspector/inspector.h"
#include "workbench/views/bin/bin.h"
#include "workbench/views/timeline/timeline.h"
#include "workbench/views/timeline_columns/timeline_columns.h"
#include "workbench/views/marker_view/marker_view.h"
#include "workbench/views/effect_controls/effect_controls.h"
#include "workbench/views/tracker/tracker.h"
#include "workbench/views/shelf/shelf.h"
#include "workbench/views/paint_view/paint_view.h"
#include "workbench/views/viewer_tools/viewer_tools.h"
#include "proof/studio_proof/studio_proof.h"
#include "workbench/views/viewer_masks/viewer_masks.h"
#include "comp/stroke/stroke.h"
#include "proof/matte_proof/matte_proof.h"
#include "comp/effect/effect.h"
#include "comp/property/property.h"
#include "host/files/files.h"
#include "proof/grade_proof/grade_proof.h"
#include "studio/widgets/scroller/scroller.h"
#include "draw/blend/blend.h"
#include "comp/compose/compose.h"
#include "studio/capture/capture.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "studio/command/command.h"
#include "studio/motion/motion.h"
#include "studio/frame/frame.h"
#include "studio/stage/stage.h"
#include "studio/layout/layout.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "base/strings/strings.h"
#include "base/memory/memory.h"
#include "base/math/math.h"

void proof::pointer_drag ( draw::surface& page, float x, float y, float to_x, double time ) {
	pointer_frame ( page, x, y, true, true, false, time );
	pointer_frame ( page, ( x + to_x ) * 0.5f, y, true, false, false, time + 0.01 );
	pointer_frame ( page, to_x, y, true, false, false, time + 0.02 );
	pointer_frame ( page, to_x, y, false, false, true, time + 0.03 );
	pointer_frame ( page, to_x, y, false, false, false, time + 0.04 );
}

bool proof::timeline_tools_drag_clips ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1920, 1080 );

	bool built = actions::script_run ( "comp_create name=Cut width=64 height=64 rate=10 duration=10\nlayer_add_solid name=C\nlayer_set in=6 out=9\nlayer_add_solid name=B\nlayer_set in=3 out=6\nlayer_add_solid name=A\nlayer_set in=0 out=3\ntimeline_tool tool=ripple", out ) == 0;
	comp::composition* cut = comp::project_find ( "Cut" );

	if ( !built || !cut )
		return false;

	pointer_frame ( page, 10.0f, 10.0f, false, false, false, 0.0 );

	draw::rect row;
	comp::layer* a = comp::composition_find ( *cut, "A" );

	if ( !a || !studio::stage_find ( studio::stage_id ( static_cast < int64_t > ( a->id ), studio::stage_id ( "spot_layer" ) ), row ) )
		return false;

	float lane_x = row.x + workbench::timeline_left_width ( );
	float pps = ( row.w - workbench::timeline_left_width ( ) - studio::px ( 24.0f ) ) / 10.0f;
	float middle = row.y + row.h * 0.5f;

	pointer_drag ( page, base::round ( lane_x + 3.0f * pps ), middle, base::round ( lane_x + 3.0f * pps ) - pps, 0.1 );
	a = comp::composition_find ( *cut, "A" );

	comp::layer* b = comp::composition_find ( *cut, "B" );
	comp::layer* c = comp::composition_find ( *cut, "C" );
	bool rippled = a && b && c && base::absolute ( static_cast < float > ( a->out_point - 2.0 ) ) < 0.06f && base::absolute ( static_cast < float > ( b->in_point - 2.0 ) ) < 0.06f && base::absolute ( static_cast < float > ( c->out_point - 8.0 ) ) < 0.06f;

	actions::script_run ( "timeline_tool tool=roll", out );
	b = comp::composition_find ( *cut, "B" );

	draw::rect lane_b;

	if ( !b || !studio::stage_find ( studio::stage_id ( static_cast < int64_t > ( b->id ), studio::stage_id ( "spot_layer" ) ), lane_b ) )
		return false;

	float edge = base::round ( lane_x + static_cast < float > ( b->out_point ) * pps );

	pointer_drag ( page, edge, lane_b.y + lane_b.h * 0.5f, edge + pps * 0.5f, 0.3 );
	b = comp::composition_find ( *cut, "B" );
	c = comp::composition_find ( *cut, "C" );

	bool rolled = b && c && base::absolute ( static_cast < float > ( b->out_point - 5.5 ) ) < 0.06f && base::absolute ( static_cast < float > ( c->in_point - 5.5 ) ) < 0.06f && base::absolute ( static_cast < float > ( c->out_point - 8.0 ) ) < 0.06f;

	actions::script_run ( "timeline_tool tool=select", out );
	c = comp::composition_find ( *cut, "C" );

	draw::rect lane_c;

	if ( !c || !studio::stage_find ( studio::stage_id ( static_cast < int64_t > ( c->id ), studio::stage_id ( "spot_layer" ) ), lane_c ) )
		return false;

	float inside = base::round ( lane_x + static_cast < float > ( c->in_point + 1.0 ) * pps );

	pointer_drag ( page, inside, lane_c.y + lane_c.h * 0.5f, inside + pps, 0.5 );
	c = comp::composition_find ( *cut, "C" );

	bool moved = c && base::absolute ( static_cast < float > ( c->in_point - 6.5 ) ) < 0.06f && base::absolute ( static_cast < float > ( c->out_point - 9.0 ) ) < 0.06f;

	pointer_click ( page, row.x + studio::px ( workbench::timeline_names_width ) - studio::px ( 16.0f ), lane_c.y + lane_c.h * 0.5f, 0.7 );
	c = comp::composition_find ( *cut, "C" );

	bool guided = c && c->guide;
	int32_t refused = actions::script_run ( "timeline_tool tool=razor", out );

	actions::script_run ( "timeline_tool tool=select", out );
	studio::stage_forget ( );
	studio::frame_now = kept;
	comp::project_reset ( );

	return rippled && rolled && moved && guided && refused == 1;
}

draw::rect proof::timeline_row_of ( uint64_t layer ) {
	for ( const workbench::timeline_spot& spot : workbench::timeline_now.rows )
		if ( spot.layer == layer )
			return spot.area;

	return draw::rect { };
}

bool proof::timeline_twirls_and_switches_by_hand ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;
	float tall = studio::px ( 28.0f );
	float name_w = studio::px ( workbench::timeline_names_width );
	float columns_w = studio::px ( workbench::timeline_columns_width );
	float cell = studio::px ( workbench::timeline_switch_width );
	studio::motion_level level = studio::motion_shared.level;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::motion_shared.level = studio::motion_level::OFF;
	workbench::timeline_now = workbench::timeline_state { };
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1920, 1080 );

	if ( actions::script_run ( "comp_create name=Twirl width=64 height=64 rate=10 duration=10\nlayer_add_solid name=B\neffect_add layer=B effect=gaussian_blur\nlayer_add_solid name=A\nkey_add layer=A property=rotation time=0 value=0\nkey_add layer=A property=rotation time=1 value=90", out ) != 0 )
		return false;

	comp::composition* twirl = comp::project_find ( "Twirl" );
	comp::layer* a = twirl ? comp::composition_find ( *twirl, "A" ) : nullptr;
	comp::layer* b = twirl ? comp::composition_find ( *twirl, "B" ) : nullptr;

	if ( !a || !b )
		return false;

	uint64_t a_id = a->id;
	uint64_t b_id = b->id;

	comp::project_now.selected = 0;
	out.clear ( );
	actions::script_run ( "timeline_reveal show=keyed", out );

	bool keyed = workbench::timeline_now.lines.count ( ) == 3 && workbench::timeline_now.lines [ 1 ].kind == workbench::timeline_line_kind::PROPERTY;

	out.clear ( );
	actions::script_run ( "timeline_reveal show=none", out );

	bool closed = workbench::timeline_now.lines.count ( ) == 2;

	out.clear ( );
	actions::script_run ( "timeline_reveal show=effects", out );

	bool effects = workbench::timeline_now.lines.count ( ) == 4 && workbench::timeline_now.lines [ 2 ].group == workbench::timeline_group_effect;

	out.clear ( );
	actions::script_run ( "timeline_reveal show=all", out );
	pointer_frame ( page, 10.0f, 10.0f, false, false, false, 0.0 );

	draw::rect row_a = timeline_row_of ( a_id );
	draw::rect row_b = timeline_row_of ( b_id );

	if ( row_a.w <= 0.0f || row_b.w <= 0.0f )
		return false;

	int32_t opacity_line = -1;

	for ( int32_t i = 0; i < workbench::timeline_now.lines.count ( ); i++ ) {
		const workbench::timeline_line& line = workbench::timeline_now.lines [ i ];

		if ( line.kind == workbench::timeline_line_kind::PROPERTY && line.layer == 0 && twirl->layers [ 0 ].properties [ line.property ].name.is ( "opacity" ) )
			opacity_line = i;
	}

	bool found = opacity_line > 0;
	float opacity_y = row_a.y + tall * static_cast < float > ( opacity_line ) + tall * 0.5f;

	pointer_click ( page, row_a.x + studio::px ( 22.0f + workbench::timeline_indent * 2.0f ) + studio::px ( 10.0f ), opacity_y, 0.1 );
	a = comp::composition_find ( *twirl, "A" );

	const comp::property* opacity = a ? comp::layer_property ( *a, "opacity" ) : nullptr;
	bool watched = opacity && opacity->keys.count ( ) == 1;

	pointer_click ( page, row_a.x + studio::px ( 44.0f ) + studio::px ( 11.0f ), row_a.y + tall * 0.5f, 0.2 );
	a = comp::composition_find ( *twirl, "A" );

	bool soloed = a && a->solo;

	pointer_frame ( page, 10.0f, 10.0f, false, false, false, 0.3 );
	row_b = timeline_row_of ( b_id );
	pointer_click ( page, row_b.x + name_w + cell * 3.0f + cell * 0.5f, row_b.y + tall * 0.5f, 0.4 );
	b = comp::composition_find ( *twirl, "B" );

	bool switched = b && b->effects_off;

	out.clear ( );
	actions::script_run ( "view_columns show=modes", out );
	pointer_frame ( page, 10.0f, 10.0f, false, false, false, 0.5 );
	row_b = timeline_row_of ( b_id );
	pointer_click ( page, row_b.x + name_w + studio::px ( 40.0f ), row_b.y + tall * 0.5f, 0.6 );
	b = comp::composition_find ( *twirl, "B" );

	bool moded = b && b->blend == 1;

	out.clear ( );
	actions::script_run ( "view_columns show=switches\ntimeline_reveal show=none", out );
	pointer_frame ( page, 10.0f, 10.0f, false, false, false, 0.7 );
	row_a = timeline_row_of ( a_id );
	row_b = timeline_row_of ( b_id );
	pointer_move ( page, row_a.x + name_w + columns_w + studio::px ( 11.0f ), row_a.y + tall * 0.5f, row_b.x + name_w * 0.5f, row_b.y + tall * 0.5f, 0.8 );
	pointer_frame ( page, 10.0f, 10.0f, false, false, false, 0.9 );
	a = comp::composition_find ( *twirl, "A" );

	bool whipped = a && a->parent == b_id;

	row_b = timeline_row_of ( b_id );
	pointer_click ( page, row_b.x + studio::px ( 22.0f * 4.0f + 14.0f + 22.0f + 8.0f ), row_b.y + tall * 0.5f, 1.0 );
	pointer_frame ( page, 10.0f, 10.0f, false, false, false, 1.1 );

	bool twirled = workbench::timeline_now.lines.count ( ) > 2;

	out.clear ( );
	actions::script_run ( "timeline_reveal show=none\nlayer_set layer=B shy=true\ncomp_set hide_shy=true", out );
	pointer_frame ( page, 10.0f, 10.0f, false, false, false, 1.2 );

	bool shy = workbench::timeline_now.lines.count ( ) == 1 && timeline_row_of ( b_id ).w <= 0.0f;

	workbench::timeline_now = workbench::timeline_state { };
	studio::stage_forget ( );
	studio::motion_shared.level = level;
	studio::frame_now = kept;
	comp::project_reset ( );

	return keyed && closed && effects && found && watched && soloed && switched && moded && whipped && twirled && shy;
}

bool proof::speed_graph_handles_shape_keys ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::frame_now.active = studio::workspace::MOTION;
	draw::surface_size ( page, 1920, 1080 );

	bool built = actions::script_run ( "comp_create name=Ease width=64 height=64 rate=10 duration=4\nlayer_add_solid name=Fade\nkey_add property=opacity time=0 value=0\nkey_add property=opacity time=2 value=100\nkey_shape property=opacity time=0 side=out influence=60 speed=0\ngraph_mode mode=speed", out ) == 0;
	comp::composition* ease = comp::project_find ( "Ease" );
	comp::layer* fade = ease ? comp::composition_find ( *ease, "Fade" ) : nullptr;

	if ( !built || !fade )
		return false;

	int32_t index = -1;

	for ( int32_t i = 0; i < fade->properties.count ( ); i++ )
		if ( fade->properties [ i ].name.is ( "opacity" ) )
			index = i;

	float early [ 4 ] = { };

	comp::property_at ( fade->properties [ index ], 0.5, early );

	bool eased = fade->properties [ index ].keys [ 0 ].mode_out == comp::key_mode::BEZIER && fade->properties [ index ].keys [ 0 ].influence_out == 60.0f && early [ 0 ] < 20.0f;
	draw::rect grip;

	pointer_frame ( page, 10.0f, 10.0f, false, false, false, 0.0 );

	if ( !studio::stage_find ( studio::stage_id ( 2, studio::stage_id ( index, studio::stage_id ( "graph_handle" ) ) ), grip ) )
		return false;

	float x = grip.x + grip.w * 0.5f;
	float y = grip.y + grip.h * 0.5f;

	pointer_frame ( page, x, y, true, true, false, 0.1 );
	pointer_frame ( page, x - 40.0f, y - 40.0f, true, false, false, 0.11 );
	pointer_frame ( page, x - 40.0f, y - 40.0f, false, false, true, 0.12 );
	fade = comp::composition_find ( *ease, "Fade" );

	const comp::keyframe& end = fade->properties [ index ].keys [ 1 ];
	bool dragged = end.mode_in == comp::key_mode::BEZIER && end.influence_in > 33.4f && end.speed_in > 0.0f;
	int32_t refused = actions::script_run ( "graph_mode mode=sideways\nkey_shape property=opacity time=1 influence=50", out );

	actions::script_run ( "graph_mode mode=value\nview_graph on=false", out );
	studio::stage_forget ( );
	studio::frame_now = kept;
	comp::project_reset ( );

	return eased && dragged && refused == 2;
}

bool proof::template_controls_change_the_design ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::frame_now.active = studio::workspace::MOTION;
	workbench::inspector_now = workbench::inspector_state { };
	draw::surface_size ( page, 1920, 1080 );

	bool built = actions::script_run ( "template_apply name=lower_third comp=Name title=\"Ada Lovelace\" subtitle=Engineer color=#e6c34a", out ) == 0;
	comp::composition* name = comp::project_find ( "Name" );

	if ( !built || !name )
		return false;

	bool listed = name->controls.count ( ) == 4 && name->controls [ 0 ].label.is ( "Title" ) && name->controls [ 1 ].label.is ( "Subtitle" ) && name->controls [ 2 ].label.is ( "Accent" ) && name->controls [ 3 ].label.is ( "Background" );
	bool changed = actions::script_run ( "comp_control_set label=Title value=\"Grace Hopper\"\ncomp_control_set label=Accent value=#ff0000\ncomp_control_set label=Background value=#203040\ncomp_expose layer=Bar property=opacity label=\"Bar fade\"\ncomp_control_set label=\"Bar fade\" value=40", out ) == 0;
	comp::layer* title = comp::composition_find ( *name, "Title" );
	comp::layer* bar = comp::composition_find ( *name, "Bar" );
	float fade [ 4 ] = { };

	float tint [ 4 ] = { };

	if ( !title || !bar || !comp::layer_property ( *bar, "opacity" ) || !comp::layer_property ( *bar, "fill" ) )
		return false;

	comp::property_at ( *comp::layer_property ( *bar, "opacity" ), name->time, fade );
	comp::property_at ( *comp::layer_property ( *bar, "fill" ), name->time, tint );

	bool applied = title->words.is ( "Grace Hopper" ) && tint [ 0 ] > 0.99f && tint [ 1 ] < 0.01f && name->background [ 2 ] > 0.24f && name->background [ 2 ] < 0.26f && base::absolute ( fade [ 0 ] - 40.0f ) < 0.01f;
	base::json saved;
	comp::composition again;

	comp::composition_write ( *name, saved );

	bool kept_on_disk = comp::composition_read ( saved, again ) && again.controls.count ( ) == 5 && again.controls [ 4 ].label.is ( "Bar fade" ) && again.controls [ 4 ].layer == bar->id;
	int32_t refused = actions::script_run ( "comp_control_set label=Nothing value=1\ncomp_expose property=wobble\ncomp_expose property=background label=Title\ncomp_control_set label=Background value=12", out );

	comp::project_now.selected = 0;
	pointer_frame ( page, 5.0f, 5.0f, false, false, false, 0.0 );

	uint64_t id = studio::stage_id ( static_cast < int64_t > ( name->id ), studio::stage_id ( "inspector_controls" ) );
	draw::rect spot;
	bool shown = proof::pick_spot ( studio::stage_id ( static_cast < int64_t > ( 0 ), id ), spot ) && proof::pick_spot ( studio::stage_id ( static_cast < int64_t > ( 4 ), id ), spot );

	actions::script_run ( "comp_unexpose label=\"Bar fade\"", out );

	bool removed = name->controls.count ( ) == 4;

	studio::stage_forget ( );
	studio::frame_now = kept;
	comp::project_reset ( );

	return listed && changed && applied && kept_on_disk && refused == 4 && shown && removed;
}

void proof::type_text ( draw::surface& page, const char* text, double time ) {
	for ( int32_t i = 0; text [ i ]; i++ )
		studio::stage_feed ( host::key::NONE, static_cast < uint32_t > ( static_cast < uint8_t > ( text [ i ] ) ) );

	pointer_frame ( page, 5.0f, 5.0f, false, false, false, time );
}

bool proof::inspector_edits_expressions ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;
	draw::rect row;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::frame_now.active = studio::workspace::MOTION;
	workbench::inspector_now = workbench::inspector_state { };
	draw::surface_size ( page, 1920, 1080 );

	bool built = actions::script_run ( "comp_create name=Ex width=64 height=64 rate=10 duration=2\nlayer_add_solid name=S", out ) == 0;
	comp::composition* ex = comp::project_find ( "Ex" );

	pointer_frame ( page, 5.0f, 5.0f, false, false, false, 0.0 );

	if ( !built || !ex || !studio::stage_find ( studio::stage_id ( "opacity", studio::stage_id ( "spot_property" ) ), row ) )
		return false;

	pointer_click ( page, row.x + studio::px ( 70.0f ), row.y + row.h * 0.5f, 0.1 );
	pointer_frame ( page, 5.0f, 5.0f, false, false, false, 0.2 );

	bool opened = workbench::inspector_now.editing != 0;

	type_text ( page, "25*2", 0.3 );
	studio::stage_feed ( host::key::ENTER, 0 );
	pointer_frame ( page, 5.0f, 5.0f, false, false, false, 0.4 );

	comp::layer* s = comp::composition_find ( *ex, "S" );
	bool applied = s && comp::layer_property ( *s, "opacity" )->expression.is ( "25*2" ) && workbench::inspector_now.editing == 0;

	pointer_click ( page, row.x + studio::px ( 70.0f ), row.y + row.h * 0.5f, 0.5 );
	pointer_frame ( page, 5.0f, 5.0f, false, false, false, 0.6 );
	studio::stage_feed ( host::key::END, 0 );
	type_text ( page, " +", 0.7 );
	studio::stage_feed ( host::key::ENTER, 0 );
	pointer_frame ( page, 5.0f, 5.0f, false, false, false, 0.8 );
	s = comp::composition_find ( *ex, "S" );

	bool refused = s && comp::layer_property ( *s, "opacity" )->expression.is ( "25*2" ) && !workbench::inspector_now.note.empty ( ) && workbench::inspector_now.editing != 0;

	studio::stage_feed ( host::key::ESCAPE, 0 );
	pointer_frame ( page, 5.0f, 5.0f, false, false, false, 0.9 );

	bool closed = workbench::inspector_now.editing == 0;

	studio::stage_forget ( );
	studio::frame_now = kept;
	workbench::inspector_now = workbench::inspector_state { };
	comp::project_reset ( );

	return opened && applied && refused && closed;
}

bool proof::pick_spot ( uint64_t id, draw::rect& out ) {
	return studio::stage_find ( id, out );
}

bool proof::inspector_pickers_set_blend_and_matte ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;
	studio::motion_level level = studio::motion_shared.level;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::motion_shared.level = studio::motion_level::OFF;
	studio::frame_now.active = studio::workspace::EDIT;
	workbench::inspector_now = workbench::inspector_state { };
	draw::surface_size ( page, 1920, 1080 );

	bool built = actions::script_run ( "comp_create name=Pick width=64 height=64 rate=10 duration=2\nlayer_add_solid name=Cutter\nlayer_add_solid name=Top", out ) == 0;
	comp::composition* pick = comp::project_find ( "Pick" );
	comp::layer* top = pick ? comp::composition_find ( *pick, "Top" ) : nullptr;

	if ( !built || !top )
		return false;

	uint64_t id = studio::stage_id ( static_cast < int64_t > ( top->id ), studio::stage_id ( "inspector_layer" ) );
	uint64_t blend = studio::stage_id ( "blend", id );
	uint64_t matte = studio::stage_id ( "matte", id );
	int32_t multiply = -1;
	draw::rect spot;

	for ( int32_t i = 0; i < draw::blend_count; i++ )
		if ( base::equal ( draw::blend_names [ i ], "multiply" ) )
			multiply = i;

	pointer_frame ( page, 5.0f, 5.0f, false, false, false, 0.0 );

	if ( multiply < 0 || !pick_spot ( blend, spot ) )
		return false;

	pointer_click ( page, spot.x + spot.w * 0.5f, spot.y + spot.h * 0.5f, 0.1 );
	pointer_frame ( page, 5.0f, 5.0f, false, false, false, 0.2 );

	if ( !pick_spot ( studio::stage_id ( multiply, blend ), spot ) )
		return false;

	pointer_click ( page, spot.x + spot.w * 0.5f, spot.y + spot.h * 0.5f, 0.3 );
	top = comp::composition_find ( *pick, "Top" );

	bool blended = top && base::equal ( draw::blend_names [ top->blend ], "multiply" ) && workbench::inspector_now.picking == 0;

	pointer_frame ( page, 5.0f, 5.0f, false, false, false, 0.4 );

	if ( !pick_spot ( matte, spot ) )
		return false;

	pointer_click ( page, spot.x + spot.w * 0.5f, spot.y + spot.h * 0.5f, 0.5 );
	pointer_frame ( page, 5.0f, 5.0f, false, false, false, 0.6 );

	if ( !pick_spot ( studio::stage_id ( 1, matte ), spot ) )
		return false;

	pointer_click ( page, spot.x + spot.w * 0.5f, spot.y + spot.h * 0.5f, 0.7 );
	top = comp::composition_find ( *pick, "Top" );

	const comp::layer* cutter = comp::composition_find ( *pick, "Cutter" );
	bool matted = top && cutter && top->matte == cutter->id;

	pointer_frame ( page, 5.0f, 5.0f, false, false, false, 0.8 );

	uint64_t mode = studio::stage_id ( "matte_mode", id );

	if ( !pick_spot ( mode, spot ) )
		return false;

	pointer_click ( page, spot.x + spot.w * 0.5f, spot.y + spot.h * 0.5f, 0.9 );
	pointer_frame ( page, 5.0f, 5.0f, false, false, false, 1.0 );

	if ( !pick_spot ( studio::stage_id ( 2, mode ), spot ) )
		return false;

	pointer_click ( page, spot.x + spot.w * 0.5f, spot.y + spot.h * 0.5f, 1.1 );
	top = comp::composition_find ( *pick, "Top" );

	bool luma = top && top->matte_mode.is ( "luma" );

	studio::stage_forget ( );
	studio::motion_shared.level = level;
	studio::frame_now = kept;
	workbench::inspector_now.picking = 0;
	comp::project_reset ( );

	return blended && matted && luma;
}

bool proof::masks_morph_feather_and_flip ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;
	draw::canvas morph;
	draw::canvas soft;

	studio::motion_state motion = studio::motion_shared;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::motion_shared.level = studio::motion_level::OFF;
	studio::frame_now.active = studio::workspace::EDIT;
	workbench::inspector_now = workbench::inspector_state { };
	draw::surface_size ( page, 1920, 1080 );

	bool built = actions::script_run ( "comp_create name=Shapes width=200 height=100 rate=10 duration=2\nlayer_add_solid name=Soft color=#ffffff width=200 height=100\nmask_add points=\"50,20 150,20 150,80 50,80\"\nmask_feather_points feathers=\"0;20;20;0\"\nlayer_add_solid name=Morph color=#ffffff width=200 height=100\nmask_add points=\"50,20 150,20 150,80 50,80\"\nmask_path_key time=0 points=\"50,20 150,20 150,80 50,80\"\nmask_path_key time=1 points=\"50,20 190,20 190,80 50,80\"", out ) == 0;
	comp::composition* shapes = comp::project_find ( "Shapes" );
	comp::layer* moving = shapes ? comp::composition_find ( *shapes, "Morph" ) : nullptr;
	comp::layer* blurred = shapes ? comp::composition_find ( *shapes, "Soft" ) : nullptr;

	if ( !built || !moving || !blurred )
		return false;

	comp::layer_picture ( *shapes, *moving, 0.5, morph, 0 );
	comp::layer_picture ( *shapes, *blurred, 0.0, soft, 0 );

	bool morphed = morph.rgba [ ( 50 * 200 + 165 ) * 4 + 3 ] > 0.95f && morph.rgba [ ( 50 * 200 + 175 ) * 4 + 3 ] < 0.05f;
	float edge = soft.rgba [ ( 50 * 200 + 150 ) * 4 + 3 ];
	bool feathered = edge > 0.3f && edge < 0.7f && soft.rgba [ ( 50 * 200 + 140 ) * 4 + 3 ] > edge && soft.rgba [ ( 50 * 200 + 52 ) * 4 + 3 ] > 0.95f && soft.rgba [ ( 50 * 200 + 47 ) * 4 + 3 ] < 0.05f;
	base::json saved;
	comp::layer again;

	comp::layer_write ( *moving, saved );

	bool kept_keys = comp::layer_read ( saved, again ) && again.masks [ 0 ].shapes.count ( ) == 2 && again.masks [ 0 ].shapes [ 1 ].time == 1.0;
	int32_t refused = actions::script_run ( "mask_path_key points=\"1,1 2,2\"\nmask_feather_points layer=Soft feathers=\"1;2\"", out );

	actions::script_run ( "layer_select layer=Morph", out );
	shapes = comp::project_find ( "Shapes" );
	moving = shapes ? comp::composition_find ( *shapes, "Morph" ) : nullptr;

	if ( !moving ) {
		studio::motion_shared = motion;

		return false;
	}

	uint64_t id = studio::stage_id ( static_cast < int64_t > ( moving->id ), studio::stage_id ( "inspector_layer" ) );
	uint64_t flip = studio::stage_id ( static_cast < int64_t > ( 0 ), studio::stage_id ( "mask_invert", id ) );
	draw::rect spot;

	for ( int32_t settle = 0; settle < 4; settle++ )
		pointer_frame ( page, 5.0f, 5.0f, false, false, false, 0.5 * settle );

	if ( !pick_spot ( flip, spot ) ) {
		studio::motion_shared = motion;

		return false;
	}

	pointer_click ( page, spot.x + spot.w * 0.5f, spot.y + spot.h * 0.5f, 2.1 );

	for ( int32_t settle = 0; settle < 3; settle++ )
		pointer_frame ( page, 5.0f, 5.0f, false, false, false, 2.2 + 0.5 * settle );

	if ( !pick_spot ( studio::stage_id ( 1, flip ), spot ) ) {
		studio::motion_shared = motion;

		return false;
	}

	pointer_click ( page, spot.x + spot.w * 0.5f, spot.y + spot.h * 0.5f, 3.8 );
	shapes = comp::project_find ( "Shapes" );
	moving = shapes ? comp::composition_find ( *shapes, "Morph" ) : nullptr;

	bool flipped = moving && moving->masks [ 0 ].inverted;

	studio::stage_forget ( );
	studio::frame_now = kept;
	studio::motion_shared = motion;
	workbench::inspector_now.picking = 0;
	comp::project_reset ( );

	return morphed && feathered && kept_keys && refused == 2 && flipped;
}

bool proof::bin_search_filters_names ( ) {
	base::writer out;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=Alpha width=64 height=64\ncomp_create name=Beta width=64 height=64\ncomp_create name=Gamma width=64 height=64\nview_bin_search text=ET", out );
	bool narrowed = failed == 0 && workbench::bin_matches ( ) == 1 && workbench::bin_shows ( "Beta" ) && workbench::bin_shows ( "beta" ) && !workbench::bin_shows ( "Alpha" ) && !workbench::bin_shows ( "Gamma" );

	failed += actions::script_run ( "view_bin_search", out );

	bool cleared = workbench::bin_matches ( ) == 3;

	comp::project_reset ( );

	return failed == 0 && narrowed && cleared;
}

bool proof::timecode_counts_frames ( ) {
	base::writer first;
	base::writer second;
	base::writer third;

	workbench::timecode_write ( first, 0, 24 );
	workbench::timecode_write ( second, 24 * 3725 + 7, 24 );
	workbench::timecode_write ( third, -31, 30 );

	if ( !base::equal ( first.get ( ), "00:00:00:00" ) || !base::equal ( second.get ( ), "01:02:05:07" ) || !base::equal ( third.get ( ), "-00:00:01:01" ) )
		return false;

	return workbench::ruler_step ( 96.0f, 96.0f ) == 1.0f && workbench::ruler_step ( 10.0f, 96.0f ) == 10.0f && workbench::ruler_step ( 0.5f, 96.0f ) == 300.0f;
}

bool proof::layout_cuts_stay_on_pixels ( ) {
	draw::rect area { 0.0f, 0.0f, 1101.0f, 701.0f };
	draw::rect top = studio::cut_top ( area, 40.0f );
	draw::rect bottom = studio::cut_bottom ( area, 24.0f );
	draw::rect left = studio::cut_left ( area, 304.0f );
	draw::rect right = studio::cut_right ( area, 320.0f );
	draw::rect middle = studio::center_in ( area, 101.0f, 33.0f );
	draw::rect over = studio::cut_top ( area, 5000.0f );

	if ( top.h != 40.0f || bottom.y != 677.0f || left.w != 304.0f || right.x != 781.0f )
		return false;

	if ( middle.x != static_cast < float > ( static_cast < int32_t > ( middle.x ) ) || middle.y != static_cast < float > ( static_cast < int32_t > ( middle.y ) ) )
		return false;

	return over.h == 637.0f && area.h == 0.0f && area.w == 477.0f;
}

bool proof::frame_draws_the_same_twice ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface first;
	draw::surface second;
	bool same = true;

	for ( int32_t pass = 0; pass < 2 && same; pass++ ) {
		studio::theme_set ( pass == 0 );
		studio::stage_forget ( );
		studio::capture_draw ( first, 1100, 700, 0.0 );
		studio::stage_forget ( );
		studio::capture_draw ( second, 1100, 700, 5.0 );
		same = base::same ( first.pixels.data ( ), second.pixels.data ( ), 1100 * 700 * 4 );
	}

	studio::theme_set ( true );
	studio::stage_forget ( );
	studio::frame_now = kept;

	return same;
}

bool proof::workspace_switch_lands_on_rest ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	draw::surface moved;
	draw::surface rest;
	draw::surface middle;
	bool good = true;

	studio::motion_shared.level = studio::motion_level::FULL;

	for ( int32_t to = 1; to < studio::workspace_count && good; to++ ) {
		studio::stage_forget ( );
		studio::frame_now.active = static_cast < studio::workspace > ( to - 1 );
		studio::capture_draw ( moved, 1440, 900, 0.0 );
		studio::frame_now.active = static_cast < studio::workspace > ( to );

		for ( int32_t frame = 1; frame <= 45; frame++ ) {
			studio::capture_draw ( moved, 1440, 900, frame / 120.0 );

			if ( frame == 8 )
				middle.pixels = moved.pixels;
		}

		bool settled = !studio::motion_busy ( );

		studio::stage_forget ( );
		studio::capture_draw ( rest, 1440, 900, 0.0 );
		good = settled && base::same ( moved.pixels.data ( ), rest.pixels.data ( ), 1440 * 900 * 4 ) && !base::same ( middle.pixels.data ( ), rest.pixels.data ( ), 1440 * 900 * 4 );
	}

	studio::stage_forget ( );
	studio::motion_shared = motion;
	studio::frame_now = kept;

	return good;
}

bool proof::clicks_change_the_workspace ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	studio::pointer mouse;

	studio::stage_forget ( );
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1920, 1080 );
	mouse.inside = true;
	mouse.x = 32.0f;
	mouse.y = 412.0f;
	mouse.down = true;
	mouse.pressed = true;
	studio::stage_begin ( page, mouse, 0.0 );
	studio::frame_draw ( );
	studio::stage_end ( );

	bool waited = studio::frame_now.active == studio::workspace::EDIT;

	mouse.down = false;
	mouse.pressed = false;
	mouse.released = true;
	studio::stage_begin ( page, mouse, 0.01 );
	studio::frame_draw ( );
	studio::stage_end ( );

	bool switched = studio::frame_now.active == studio::workspace::DELIVER;

	mouse.x = 1896.0f;
	mouse.y = 20.0f;
	mouse.released = false;
	mouse.down = true;
	mouse.pressed = true;
	studio::stage_begin ( page, mouse, 0.02 );
	studio::frame_draw ( );
	studio::stage_end ( );
	mouse.down = false;
	mouse.pressed = false;
	mouse.released = true;
	studio::stage_begin ( page, mouse, 0.03 );
	studio::frame_draw ( );
	studio::stage_end ( );

	bool closing = studio::frame_now.asked == studio::frame_ask::CLOSE;

	studio::stage_forget ( );
	studio::frame_now = kept;

	return waited && switched && closing;
}

void proof::pointer_frame ( draw::surface& page, float x, float y, bool down, bool pressed, bool released, double time ) {
	studio::pointer mouse;

	mouse.inside = true;
	mouse.x = x;
	mouse.y = y;
	mouse.down = down;
	mouse.pressed = pressed;
	mouse.released = released;
	studio::stage_begin ( page, mouse, time );
	studio::frame_draw ( );
	studio::stage_end ( );
}

void proof::pointer_click ( draw::surface& page, float x, float y, double time ) {
	pointer_frame ( page, x, y, true, true, false, time );
	pointer_frame ( page, x, y, false, false, true, time + 0.01 );
}

bool proof::views_edit_the_project ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;
	float where [ 4 ] = { };

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1440, 900 );

	if ( actions::script_run ( "comp_create name=Intro width=1920 height=1080 rate=30 duration=5\nlayer_add_solid name=Stripe\nlayer_add_solid name=Card\nlayer_add_solid name=Dot\nproperty_set layer=Dot property=position value=900,400\ncomp_create name=Outro\ncomp_open comp=Intro", out ) != 0 )
		return false;

	comp::composition* intro = comp::project_find ( "Intro" );
	int32_t steps = comp::history_now.past.count ( );

	pointer_frame ( page, 700.0f, 800.0f, false, false, false, 0.0 );
	pointer_click ( page, 260.0f, 626.0f, 0.1 );

	bool selected = intro->layers [ 1 ].name.is ( "Card" ) && comp::project_now.selected == intro->layers [ 1 ].id;

	pointer_click ( page, 80.0f, 598.0f, 0.2 );

	bool hidden = !intro->layers [ 0 ].shown && comp::history_now.past.count ( ) == steps + 1;

	actions::script_run ( "edit_undo", out );
	intro = comp::project_find ( "Intro" );

	bool shown_again = intro->layers [ 0 ].shown;

	draw::rect first_row = timeline_row_of ( intro->layers [ 0 ].id );
	float left = workbench::timeline_left_width ( );
	float scrub_x = base::round ( first_row.x + left + 3.0f * ( first_row.w - left - studio::px ( 24.0f ) ) / 5.0f );

	pointer_frame ( page, scrub_x, 570.0f, true, true, false, 0.3 );
	pointer_frame ( page, scrub_x, 570.0f, true, false, false, 0.31 );
	pointer_frame ( page, scrub_x, 570.0f, false, false, true, 0.32 );

	bool scrubbed = intro->time > 2.9 && intro->time < 3.1;

	pointer_click ( page, 260.0f, 598.0f, 0.4 );
	steps = comp::history_now.past.count ( );
	pointer_frame ( page, 1327.0f, 182.0f, true, true, false, 0.5 );
	pointer_frame ( page, 1347.0f, 182.0f, true, false, false, 0.51 );
	pointer_frame ( page, 1357.0f, 182.0f, true, false, false, 0.52 );
	pointer_frame ( page, 1357.0f, 182.0f, false, false, true, 0.53 );
	intro = comp::project_find ( "Intro" );
	comp::property_at ( *comp::layer_property ( intro->layers [ 0 ], "position" ), intro->time, where );

	bool dragged = where [ 0 ] == 930.0f && where [ 1 ] == 400.0f && comp::history_now.past.count ( ) == steps + 1;

	pointer_click ( page, 200.0f, 158.0f, 0.6 );

	bool opened = comp::project_comp ( comp::project_now.active )->name.is ( "Outro" );

	pointer_click ( page, 200.0f, 502.0f, 0.7 );

	bool created = comp::project_now.comps.count ( ) == 3;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::frame_now = kept;

	return selected && hidden && shown_again && scrubbed && dragged && opened && created;
}

bool proof::state_changes_land_on_rest ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	draw::surface moved;
	draw::surface rest;
	draw::surface middle;
	base::writer out;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::theme_set ( true );
	studio::motion_shared.level = studio::motion_level::FULL;
	studio::frame_now.active = studio::workspace::EDIT;

	if ( actions::script_run ( "comp_create name=One\nlayer_add_solid name=A color=#e6c34a\nlayer_add_solid name=B color=#e5484d width=300 height=300\ncomp_create name=Two\ncomp_open comp=One\nlayer_select layer=A", out ) != 0 )
		return false;

	comp::composition* one = comp::project_find ( "One" );

	for ( int32_t i = 0; i < 3; i++ )
		studio::capture_draw ( moved, 1440, 900, static_cast < double > ( i ) );

	comp::project_now.selected = one->layers [ 0 ].id;
	one->layers [ 1 ].shown = false;
	comp::project_stamp++;
	comp::project_now.active = comp::project_find ( "Two" )->id;
	comp::project_now.active = one->id;
	studio::theme_fade ( false );
	studio::command_say ( "Changed", false );

	for ( int32_t frame = 1; frame <= 60; frame++ ) {
		studio::capture_draw ( moved, 1440, 900, 2.0 + frame / 120.0 );

		if ( frame == 6 )
			middle.pixels = moved.pixels;
	}

	bool settled = !studio::motion_busy ( ) && !studio::theme_now.fading && !studio::theme_now.dark;

	studio::stage_forget ( );
	studio::theme_set ( false );

	for ( int32_t i = 0; i < 3; i++ )
		studio::capture_draw ( rest, 1440, 900, static_cast < double > ( i ) );

	bool same = base::same ( moved.pixels.data ( ), rest.pixels.data ( ), 1440 * 900 * 4 );
	bool differed = !base::same ( middle.pixels.data ( ), rest.pixels.data ( ), 1440 * 900 * 4 );

	studio::theme_set ( true );
	studio::command_now = studio::command_state { };
	comp::project_reset ( );
	studio::stage_forget ( );
	studio::motion_shared = motion;
	studio::frame_now = kept;

	return settled && same && differed;
}

bool proof::viewer_fits_inside_its_room ( ) {
	draw::rect wide = workbench::viewer_fit ( draw::rect { 10.0f, 20.0f, 1000.0f, 300.0f }, 1920.0f, 1080.0f, 16.0f );
	draw::rect tall = workbench::viewer_fit ( draw::rect { 0.0f, 0.0f, 300.0f, 1000.0f }, 1920.0f, 1080.0f, 16.0f );
	draw::rect none = workbench::viewer_fit ( draw::rect { 0.0f, 0.0f, 20.0f, 20.0f }, 1920.0f, 1080.0f, 16.0f );

	if ( wide.h != 268.0f || wide.w != 476.0f || wide.y != 36.0f )
		return false;

	return tall.w == 268.0f && tall.h == 150.0f && none.w == 0.0f;
}

void proof::pointer_wheel ( draw::surface& page, float x, float y, float wheel, float across, bool ctrl, bool shift, double time ) {
	studio::pointer mouse;

	mouse.inside = true;
	mouse.x = x;
	mouse.y = y;
	mouse.wheel = wheel;
	mouse.wheel_across = across;
	mouse.wheel_ctrl = ctrl;
	mouse.wheel_shift = shift;
	studio::stage_begin ( page, mouse, time );
	studio::frame_draw ( );
	studio::stage_end ( );
}

bool proof::lists_scroll_with_wheel_and_bar ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	draw::surface page;
	base::writer script;
	base::writer out;

	comp::project_reset ( );
	studio::stage_forget ( );
	workbench::timeline_now = workbench::timeline_state { };
	workbench::bin_now.scroll = 0.0f;
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1440, 900 );

	for ( int32_t i = 0; i < 30; i++ )
		script.add ( "comp_create name=Spare" ).number ( i ).add ( " width=64 height=64\n" );

	script.add ( "comp_create name=Long width=64 height=64 rate=10 duration=60\n" );

	for ( int32_t i = 0; i < 40; i++ )
		script.add ( "layer_add_solid name=Strip" ).number ( i ).add ( "\n" );

	if ( actions::script_run ( script.get ( ), out ) != 0 )
		return false;

	comp::composition* open = comp::project_find ( "Long" );
	uint64_t chosen = comp::project_now.selected;
	draw::rect row;
	double time = 0.0;

	pointer_frame ( page, 700.0f, 800.0f, false, false, false, time );
	pointer_frame ( page, 700.0f, 800.0f, false, false, false, time += 1.0 );

	if ( !open || !studio::stage_find ( studio::stage_id ( static_cast < int64_t > ( open->layers [ 0 ].id ), studio::stage_id ( "spot_layer" ) ), row ) )
		return false;

	float lane_x = row.x + row.w - studio::px ( 120.0f );
	float lane_y = row.y + row.h * 0.5f;

	pointer_wheel ( page, lane_x, lane_y, -3.0f, 0.0f, false, false, time += 1.0 );
	pointer_frame ( page, lane_x, lane_y, false, false, false, time += 1.0 );
	pointer_frame ( page, lane_x, lane_y, false, false, false, time += 1.0 );
	pointer_frame ( page, lane_x, lane_y, false, false, false, time += 1.0 );

	draw::rect gone;
	bool scrolled = workbench::timeline_now.down == base::round ( studio::px ( studio::scroll_step ) * 3.0f ) && !studio::stage_find ( studio::stage_id ( static_cast < int64_t > ( open->layers [ 0 ].id ), studio::stage_id ( "spot_layer" ) ), gone );

	pointer_wheel ( page, lane_x, lane_y, 2.0f, 0.0f, true, false, time += 1.0 );
	pointer_frame ( page, lane_x, lane_y, false, false, false, time += 1.0 );

	bool zoomed = base::absolute ( workbench::timeline_now.zoom - 1.5625f ) < 0.001f && workbench::timeline_now.across > 0.0f && workbench::timeline_now.down > 0.0f;
	float across = workbench::timeline_now.across;

	pointer_wheel ( page, lane_x, lane_y, -1.0f, 0.0f, false, true, time += 1.0 );
	pointer_frame ( page, lane_x, lane_y, false, false, false, time += 1.0 );
	pointer_frame ( page, lane_x, lane_y, false, false, false, time += 1.0 );

	bool shifted = workbench::timeline_now.across > across;
	float down = workbench::timeline_now.down;
	float bar_x = row.x + row.w + studio::px ( 4.0f );

	pointer_frame ( page, bar_x, row.y + studio::px ( 40.0f ), true, true, false, time += 1.0 );
	pointer_frame ( page, bar_x, row.y + studio::px ( 120.0f ), true, false, false, time += 0.01 );
	pointer_frame ( page, bar_x, row.y + studio::px ( 120.0f ), false, false, true, time += 0.01 );
	pointer_frame ( page, bar_x, row.y + studio::px ( 120.0f ), false, false, false, time += 1.0 );

	bool dragged = workbench::timeline_now.down > down && comp::project_now.selected == chosen;
	comp::composition* spare = comp::project_find ( "Spare0" );
	draw::rect line;

	if ( !spare || !studio::stage_find ( studio::stage_id ( static_cast < int64_t > ( spare->id ), studio::stage_id ( "bin_row" ) ), line ) )
		return false;

	pointer_wheel ( page, line.x + line.w * 0.5f, line.y + line.h * 0.5f, -2.0f, 0.0f, false, false, time += 1.0 );
	pointer_frame ( page, line.x + line.w * 0.5f, line.y + line.h * 0.5f, false, false, false, time += 1.0 );
	pointer_frame ( page, line.x + line.w * 0.5f, line.y + line.h * 0.5f, false, false, false, time += 1.0 );
	pointer_frame ( page, line.x + line.w * 0.5f, line.y + line.h * 0.5f, false, false, false, time += 1.0 );

	bool binned = workbench::bin_now.scroll > 0.0f && !studio::stage_find ( studio::stage_id ( static_cast < int64_t > ( spare->id ), studio::stage_id ( "bin_row" ) ), gone );
	bool told = actions::script_run ( "view_timeline zoom=4 start=10 row=5", out ) == 0;

	pointer_frame ( page, 700.0f, 800.0f, false, false, false, time += 1.0 );
	pointer_frame ( page, 700.0f, 800.0f, false, false, false, time += 1.0 );
	told = told && workbench::timeline_now.zoom == 4.0f && workbench::timeline_now.down == studio::px ( 28.0f ) * 5.0f && workbench::timeline_now.across > 0.0f && workbench::timeline_now.start < 0.0;

	actions::script_run ( "view_timeline fit=true row=0", out );
	pointer_frame ( page, 700.0f, 800.0f, false, false, false, time += 1.0 );
	told = told && workbench::timeline_now.zoom == 1.0f && workbench::timeline_now.across == 0.0f && workbench::timeline_now.down == 0.0f;

	comp::project_reset ( );
	studio::stage_forget ( );
	workbench::timeline_now = workbench::timeline_state { };
	workbench::bin_now.scroll = 0.0f;
	studio::motion_shared = motion;
	studio::frame_now = kept;

	return scrolled && zoomed && shifted && dragged && binned && told;
}

bool proof::panel_click ( draw::surface& page, uint64_t id, double time ) {
	draw::rect spot;

	pointer_frame ( page, 5.0f, 5.0f, false, false, false, time );

	if ( !pick_spot ( id, spot ) )
		return false;

	pointer_click ( page, spot.x + spot.w * 0.5f, spot.y + spot.h * 0.5f, time + 0.05 );

	return true;
}

bool proof::marker_and_align_panels_work_by_hand ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	draw::surface page;
	base::writer out;
	double time = 0.0;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::motion_shared.level = studio::motion_level::OFF;
	studio::frame_now.active = studio::workspace::EDIT;
	workbench::marker_view_now = workbench::marker_view_state { };
	draw::surface_size ( page, 1920, 1080 );

	bool built = actions::script_run ( "comp_create name=Marks width=320 height=180 rate=10 duration=4\nlayer_add_solid name=Back\nlayer_add_solid name=Chip width=40 height=20\nlayer_select layer=Chip\ncomp_time time=1.5\npanel_place slot=right panel=markers\nview_workspace name=edit", out ) == 0;
	comp::composition* marks = comp::project_find ( "Marks" );

	if ( !built || !marks )
		return false;

	bool typed = panel_click ( page, studio::stage_id ( "marker_note" ), time += 1.0 );

	if ( !typed ) {
		draw::rect seen;
		base::writer said;

		pointer_frame ( page, 5.0f, 5.0f, false, false, false, time += 1.0 );
		said.add ( "markers panel: note " ).add ( pick_spot ( studio::stage_id ( "marker_note" ), seen ) ? "found" : "missing" ).add ( ", add " ).add ( pick_spot ( studio::stage_id ( "marker_add_button" ), seen ) ? "found" : "missing" ).add ( ", right view " ).number ( static_cast < int32_t > ( studio::workspace_layouts [ static_cast < int32_t > ( studio::frame_now.active ) ].right ) ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	type_text ( page, "Drop", time += 1.0 );

	bool added = typed && panel_click ( page, studio::stage_id ( "marker_add_button" ), time += 1.0 ) && marks->markers.count ( ) == 1 && marks->markers [ 0 ].time == 1.5 && marks->markers [ 0 ].words.is ( "Drop" );

	actions::script_run ( "marker_add time=3 text=End\ncomp_time time=0", out );

	uint64_t second = studio::stage_id ( static_cast < int64_t > ( 1 ), studio::stage_id ( "marker_rows" ) );
	bool jumped = panel_click ( page, second, time += 1.0 ) && marks->time == 3.0 && base::equal ( studio::field_get ( workbench::marker_view_now.note ), "End" );
	bool removed = panel_click ( page, studio::stage_id ( "remove", studio::stage_id ( static_cast < int64_t > ( 0 ), studio::stage_id ( "marker_rows" ) ) ), time += 1.0 ) && marks->markers.count ( ) == 1 && marks->markers [ 0 ].words.is ( "End" );

	actions::script_run ( "panel_place slot=right panel=align\nview_workspace name=edit", out );

	comp::layer* chip = comp::composition_find ( *marks, "Chip" );
	bool aligned = chip && panel_click ( page, studio::stage_id ( static_cast < int64_t > ( 2 ), studio::stage_id ( "align_across" ) ), time += 1.0 );

	chip = comp::composition_find ( *marks, "Chip" );
	aligned = aligned && chip && base::absolute ( comp::layer_property ( *chip, "position" )->value [ 0 ] - 300.0f ) < 0.01f;
	aligned = aligned && panel_click ( page, studio::stage_id ( static_cast < int64_t > ( 2 ), studio::stage_id ( "align_down" ) ), time += 1.0 );
	chip = comp::composition_find ( *marks, "Chip" );
	aligned = aligned && chip && base::absolute ( comp::layer_property ( *chip, "position" )->value [ 1 ] - 170.0f ) < 0.01f;

	bool undone = actions::script_run ( "edit_undo", out ) == 0;

	chip = comp::composition_find ( *marks, "Chip" );
	undone = undone && chip && base::absolute ( comp::layer_property ( *chip, "position" )->value [ 1 ] - 170.0f ) > 1.0f;

	if ( !added || !jumped || !removed || !aligned || !undone ) {
		base::writer said;

		said.add ( "panels by hand: added " ).add ( added ? "ok" : "no" ).add ( ", jumped " ).add ( jumped ? "ok" : "no" ).add ( ", removed " ).add ( removed ? "ok" : "no" ).add ( ", aligned " ).add ( aligned ? "ok" : "no" ).add ( ", undone " ).add ( undone ? "ok" : "no" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	comp::project_reset ( );
	studio::stage_forget ( );
	workbench::marker_view_now = workbench::marker_view_state { };
	studio::motion_shared = motion;
	studio::frame_now = kept;

	return added && jumped && removed && aligned && undone;
}

bool proof::effect_controls_work_by_hand ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	draw::surface page;
	base::writer out;
	double time = 0.0;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::motion_shared.level = studio::motion_level::OFF;
	studio::frame_now.active = studio::workspace::EDIT;
	workbench::effect_controls_now = workbench::effect_controls_state { };
	draw::surface_size ( page, 1920, 1080 );

	bool built = actions::script_run ( "comp_create name=Fx width=160 height=90 rate=10 duration=2\nlayer_add_solid name=Plate color=#808080\neffect_add effect=gaussian_blur radius=12\neffect_add effect=invert amount=40\nlayer_select layer=Plate\npanel_place slot=right panel=effect_controls\npanel_size right=440\nview_workspace name=edit", out ) == 0;
	comp::composition* fx_comp = comp::project_find ( "Fx" );

	if ( !built || !fx_comp )
		return false;

	uint64_t first = studio::stage_id ( static_cast < int64_t > ( 0 ), studio::stage_id ( "effect_controls_header" ) );
	uint64_t second = studio::stage_id ( static_cast < int64_t > ( 1 ), studio::stage_id ( "effect_controls_header" ) );
	comp::layer* plate = comp::composition_find ( *fx_comp, "Plate" );
	bool moved = plate && panel_click ( page, studio::stage_id ( "Down", first ), time += 1.0 ) && plate->effects.count ( ) == 2 && plate->effects [ 0 ].kind.is ( "invert" ) && plate->effects [ 1 ].kind.is ( "gaussian_blur" );
	bool folded = moved && panel_click ( page, first, time += 1.0 ) && workbench::effect_controls_is_folded ( workbench::effect_controls_key ( *plate, 0 ) );

	folded = folded && panel_click ( page, first, time += 1.0 ) && !workbench::effect_controls_is_folded ( workbench::effect_controls_key ( *plate, 0 ) );

	bool reset = folded && panel_click ( page, studio::stage_id ( "Reset", first ), time += 1.0 ) && base::absolute ( comp::effect_property ( plate->effects [ 0 ], "amount" )->value [ 0 ] - 100.0f ) < 0.001f;
	bool hidden = reset && panel_click ( page, studio::stage_id ( "eye", second ), time += 1.0 ) && !plate->effects [ 1 ].on;
	bool removed = hidden && panel_click ( page, studio::stage_id ( "Remove", first ), time += 1.0 ) && plate->effects.count ( ) == 1 && plate->effects [ 0 ].kind.is ( "gaussian_blur" );
	bool undone = removed && actions::script_run ( "edit_undo", out ) == 0;

	fx_comp = comp::project_find ( "Fx" );
	plate = fx_comp ? comp::composition_find ( *fx_comp, "Plate" ) : nullptr;
	undone = undone && plate && plate->effects.count ( ) == 2;
	bool refused = actions::script_run ( "effect_reset layer=Plate effect=nothing", out ) != 0;

	if ( !moved || !folded || !reset || !hidden || !removed || !undone || !refused ) {
		base::writer said;

		said.add ( "effect controls by hand: moved " ).add ( moved ? "ok" : "no" ).add ( ", folded " ).add ( folded ? "ok" : "no" ).add ( ", reset " ).add ( reset ? "ok" : "no" ).add ( ", hidden " ).add ( hidden ? "ok" : "no" ).add ( ", removed " ).add ( removed ? "ok" : "no" ).add ( ", undone " ).add ( undone ? "ok" : "no" ).add ( ", refused " ).add ( refused ? "ok" : "no" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	comp::project_reset ( );
	studio::stage_forget ( );
	workbench::effect_controls_now = workbench::effect_controls_state { };
	studio::motion_shared = motion;
	studio::frame_now = kept;

	return moved && folded && reset && hidden && removed && undone && refused;
}

bool proof::panel_drop ( draw::surface& page, uint64_t from, float to_x, float to_y, double time ) {
	draw::rect spot;

	pointer_frame ( page, 5.0f, 5.0f, false, false, false, time );

	if ( !pick_spot ( from, spot ) )
		return false;

	float x = spot.x + spot.w * 0.5f;
	float y = spot.y + spot.h * 0.5f;

	pointer_frame ( page, x, y, true, true, false, time + 0.01 );
	pointer_frame ( page, ( x + to_x ) * 0.5f, ( y + to_y ) * 0.5f, true, false, false, time + 0.02 );
	pointer_frame ( page, to_x, to_y, true, false, false, time + 0.03 );
	pointer_frame ( page, to_x, to_y, false, false, true, time + 0.04 );
	pointer_frame ( page, to_x, to_y, false, false, false, time + 0.05 );

	return true;
}

bool proof::effect_presets_work_by_hand ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	draw::surface page;
	base::writer out;
	base::writer slp;
	base::writer project_path;
	double time = 0.0;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::motion_shared.level = studio::motion_level::OFF;
	studio::frame_now.active = studio::workspace::EDIT;
	workbench::shelf_now = workbench::shelf_state { };
	draw::surface_size ( page, 1920, 1080 );
	temp_path ( "slate_proof_soft.slp", slp );
	temp_path ( "slate_proof_presets.slate", project_path );

	bool built = actions::script_run ( "comp_create name=Look width=160 height=90 rate=10 duration=2\nlayer_add_solid name=Back color=#202020\nlayer_add_solid name=Card width=60 height=40 color=#e6c34a\nlayer_select layer=Card\npanel_place slot=right panel=effects\nview_workspace name=edit", out ) == 0;
	comp::composition* look = comp::project_find ( "Look" );

	if ( !built || !look )
		return false;

	uint64_t shelf = studio::stage_id ( "effects_shelf" );
	bool searched = panel_click ( page, studio::stage_id ( "effects_search" ), time += 1.0 );

	type_text ( page, "gaussian", time += 1.0 );
	pointer_frame ( page, 5.0f, 5.0f, false, false, false, time += 1.0 );

	draw::rect first;
	draw::rect second;

	bool field_clicked = searched;

	pointer_frame ( page, 5.0f, 5.0f, false, false, false, time += 1.0 );
	searched = searched && pick_spot ( studio::stage_id ( static_cast < int64_t > ( 0 ), shelf ), first ) && !pick_spot ( studio::stage_id ( static_cast < int64_t > ( 40 ), shelf ), second );

	if ( !searched ) {
		base::writer said;

		said.add ( "presets search: field " ).add ( field_clicked ? "clicked" : "missing" ).add ( ", typed '" ).add ( studio::field_get ( workbench::shelf_now.effects_search ) ).add ( "', right view " ).number ( static_cast < int32_t > ( studio::workspace_layouts [ static_cast < int32_t > ( studio::frame_now.active ) ].right ) ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	bool clicked = searched && panel_click ( page, studio::stage_id ( static_cast < int64_t > ( 0 ), shelf ), time += 1.0 );
	comp::layer* card = comp::composition_find ( *look, "Card" );

	clicked = clicked && card && card->effects.count ( ) == 1 && card->effects [ 0 ].kind.is ( "gaussian_blur" );

	bool saved = clicked && actions::script_run ( "comp_time time=0.5\nkey_add layer=Card effect=gaussian_blur property=radius time=0.5 value=0\nkey_add layer=Card effect=gaussian_blur property=radius time=1.5 value=20\npreset_save layer=Card name=Soft about=\"Blur in\"", out ) == 0 && comp::project_now.presets.count ( ) == 1;

	studio::field_set ( workbench::shelf_now.effects_search, "soft" );

	draw::rect back_row;

	pointer_frame ( page, 5.0f, 5.0f, false, false, false, time += 1.0 );

	comp::layer* back = comp::composition_find ( *look, "Back" );
	bool dropped = saved && back && pick_spot ( studio::stage_id ( static_cast < int64_t > ( back->id ), studio::stage_id ( "spot_layer" ) ), back_row ) && actions::script_run ( "comp_time time=1", out ) == 0 && panel_drop ( page, studio::stage_id ( static_cast < int64_t > ( 0 ), shelf ), back_row.x + back_row.w * 0.5f, back_row.y + back_row.h * 0.5f, time += 1.0 );

	back = comp::composition_find ( *look, "Back" );

	const comp::property* radius = back && back->effects.count ( ) == 1 ? comp::effect_property ( back->effects [ 0 ], "radius" ) : nullptr;

	dropped = dropped && radius && radius->keys.count ( ) == 2 && base::absolute ( static_cast < float > ( radius->keys [ 0 ].time ) - 1.0f ) < 0.001f && base::absolute ( static_cast < float > ( radius->keys [ 1 ].time ) - 2.0f ) < 0.001f;

	bool viewed = false;
	draw::rect canvas;

	if ( dropped && pick_spot ( studio::stage_id ( "viewer_canvas" ), canvas ) ) {
		viewed = panel_drop ( page, studio::stage_id ( static_cast < int64_t > ( 0 ), shelf ), canvas.x + canvas.w * 0.5f, canvas.y + canvas.h * 0.5f, time += 1.0 );
		card = comp::composition_find ( *look, "Card" );
		viewed = viewed && card && card->effects.count ( ) == 2;
	}

	base::writer script;

	script.add ( "preset_export name=Soft path=\"" ).add ( slp.get ( ) ).add ( "\"\npreset_remove name=Soft\npreset_import path=\"" ).add ( slp.get ( ) ).add ( "\" name=Again\nproject_save path=\"" ).add ( project_path.get ( ) ).add ( "\"\nproject_open path=\"" ).add ( project_path.get ( ) ).add ( "\"" );

	bool round = actions::script_run ( script.get ( ), out ) == 0 && comp::project_now.presets.count ( ) == 1 && comp::project_now.presets [ 0 ].name.is ( "Again" ) && comp::project_now.presets [ 0 ].about.is ( "Blur in" ) && comp::project_now.presets [ 0 ].effects.count ( ) == 1;
	bool refused = actions::script_run ( "preset_apply name=Nothing", out ) != 0 && actions::script_run ( "preset_save name=Bare layer=Back\npreset_save layer=Card", out ) != 0 && actions::script_run ( "preset_export name=Again path=wrong.txt", out ) != 0;

	if ( !searched || !clicked || !saved || !dropped || !viewed || !round || !refused ) {
		base::writer said;

		said.add ( "presets by hand: searched " ).add ( searched ? "ok" : "no" ).add ( ", clicked " ).add ( clicked ? "ok" : "no" ).add ( ", saved " ).add ( saved ? "ok" : "no" ).add ( ", dropped " ).add ( dropped ? "ok" : "no" ).add ( ", viewed " ).add ( viewed ? "ok" : "no" ).add ( ", round trip " ).add ( round ? "ok" : "no" ).add ( ", refused " ).add ( refused ? "ok" : "no" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	host::remove_file ( slp.get ( ) );
	host::remove_file ( project_path.get ( ) );
	comp::project_reset ( );
	studio::stage_forget ( );
	workbench::shelf_now = workbench::shelf_state { };
	studio::motion_shared = motion;
	studio::frame_now = kept;

	return searched && clicked && saved && dropped && viewed && round && refused;
}

void proof::outline_reach ( const comp::composition& in, const char* name, float* box ) {
	draw::outline shape;
	const comp::layer* found = nullptr;

	box [ 0 ] = 1.0e30f;
	box [ 1 ] = 1.0e30f;
	box [ 2 ] = -1.0e30f;
	box [ 3 ] = -1.0e30f;

	for ( const comp::layer& each : in.layers )
		if ( each.name.is ( name ) )
			found = &each;

	if ( !found || !comp::layer_outline ( in, *found, in.time, shape ) )
		return;

	for ( int32_t i = 0; i < shape.xs.count ( ); i++ ) {
		box [ 0 ] = base::least ( box [ 0 ], shape.xs [ i ] );
		box [ 1 ] = base::least ( box [ 1 ], shape.ys [ i ] );
		box [ 2 ] = base::most ( box [ 2 ], shape.xs [ i ] );
		box [ 3 ] = base::most ( box [ 3 ], shape.ys [ i ] );
	}
}

bool proof::paragraphs_justify_indent_and_space ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	draw::surface page;
	base::writer out;
	float plain [ 4 ] = { };
	float even [ 4 ] = { };
	float pushed [ 4 ] = { };
	float tall [ 4 ] = { };
	float roomy [ 4 ] = { };
	double time = 0.0;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::motion_shared.level = studio::motion_level::OFF;
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1920, 1080 );

	bool built = actions::script_run ( "comp_create name=Copy width=800 height=600 rate=10 duration=1\nlayer_add_text name=Body text=\"The quick brown fox jumps over the lazy dog and keeps running far away\" size=30 align=left\ntext_box layer=Body width=300 height=0", out ) == 0;
	comp::composition* copy = comp::project_find ( "Copy" );

	if ( !built || !copy )
		return false;

	outline_reach ( *copy, "Body", plain );

	bool justified = actions::script_run ( "text_paragraph layer=Body align=justify_left", out ) == 0;

	outline_reach ( *copy, "Body", even );
	justified = justified && plain [ 2 ] < 290.0f && even [ 2 ] > 296.0f && even [ 2 ] < 301.0f;

	bool indented = actions::script_run ( "text_paragraph layer=Body indent_left=40 indent_first=20", out ) == 0;

	outline_reach ( *copy, "Body", pushed );
	indented = indented && pushed [ 0 ] > even [ 0 ] + 38.0f && pushed [ 2 ] < 301.0f;

	bool spaced = actions::script_run ( "text_paragraph layer=Body indent_left=0 indent_first=0 align=left\nlayer_set layer=Body text=\"One\\nTwo\"", out ) == 0;

	outline_reach ( *copy, "Body", tall );
	spaced = spaced && actions::script_run ( "text_paragraph layer=Body space_before=25", out ) == 0;
	outline_reach ( *copy, "Body", roomy );
	spaced = spaced && base::absolute ( ( roomy [ 3 ] - roomy [ 1 ] ) - ( tall [ 3 ] - tall [ 1 ] ) - 25.0f ) < 0.5f;

	bool refused = actions::script_run ( "text_paragraph layer=Body align=sideways", out ) != 0 && actions::script_run ( "text_paragraph layer=Body indent_left=99999", out ) != 0;

	actions::script_run ( "layer_select layer=Body\npanel_place slot=right panel=character\nview_workspace name=edit", out );

	comp::layer* body = comp::composition_find ( *copy, "Body" );
	uint64_t id = body ? studio::stage_id ( static_cast < int64_t > ( body->id ), studio::stage_id ( "character" ) ) : 0;
	bool clicked = body && panel_click ( page, studio::stage_id ( "justify_all", id ), time += 1.0 );

	body = comp::composition_find ( *copy, "Body" );
	clicked = clicked && body && body->align.is ( "justify_all" );
	clicked = clicked && panel_click ( page, studio::stage_id ( "plus", studio::stage_id ( "indent_left", id ) ), time += 1.0 );
	body = comp::composition_find ( *copy, "Body" );
	clicked = clicked && body && body->paragraph [ 0 ] == 10.0f;

	bool undone = clicked && actions::script_run ( "edit_undo", out ) == 0;

	body = comp::composition_find ( *copy, "Body" );
	undone = undone && body && body->paragraph [ 0 ] == 0.0f && body->align.is ( "justify_all" );

	base::writer saved_path;
	base::writer script;

	temp_path ( "slate_proof_paragraph.slate", saved_path );
	script.add ( "text_paragraph layer=Body space_after=12 indent_right=7\nproject_save path=\"" ).add ( saved_path.get ( ) ).add ( "\"\nproject_open path=\"" ).add ( saved_path.get ( ) ).add ( "\"" );

	bool kept_after = actions::script_run ( script.get ( ), out ) == 0;

	copy = comp::project_find ( "Copy" );
	body = copy ? comp::composition_find ( *copy, "Body" ) : nullptr;
	kept_after = kept_after && body && body->paragraph [ 1 ] == 7.0f && body->paragraph [ 3 ] == 25.0f && body->paragraph [ 4 ] == 12.0f && body->align.is ( "justify_all" );
	host::remove_file ( saved_path.get ( ) );

	if ( !justified || !indented || !spaced || !refused || !clicked || !undone || !kept_after ) {
		base::writer said;

		said.add ( "paragraphs: justified " ).add ( justified ? "ok" : "no" ).add ( " (" ).fixed ( plain [ 2 ], 1 ).letter ( ' ' ).fixed ( even [ 2 ], 1 ).add ( "), indented " ).add ( indented ? "ok" : "no" ).add ( ", spaced " ).add ( spaced ? "ok" : "no" ).add ( ", refused " ).add ( refused ? "ok" : "no" ).add ( ", clicked " ).add ( clicked ? "ok" : "no" ).add ( ", undone " ).add ( undone ? "ok" : "no" ).add ( ", saved " ).add ( kept_after ? "ok" : "no" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::motion_shared = motion;
	studio::frame_now = kept;

	return justified && indented && spaced && refused && clicked && undone && kept_after;
}

bool proof::paint_drag ( draw::surface& page, float from_x, float from_y, float to_x, float to_y, double time ) {
	draw::rect canvas;

	pointer_frame ( page, 5.0f, 5.0f, false, false, false, time );

	if ( !pick_spot ( studio::stage_id ( "paint_brush" ), canvas ) )
		return false;

	float x0 = canvas.x + canvas.w * from_x;
	float y0 = canvas.y + canvas.h * from_y;
	float x1 = canvas.x + canvas.w * to_x;
	float y1 = canvas.y + canvas.h * to_y;

	pointer_frame ( page, x0, y0, true, true, false, time + 0.01 );

	for ( int32_t i = 1; i <= 8; i++ ) {
		float t = static_cast < float > ( i ) / 8.0f;

		pointer_frame ( page, x0 + ( x1 - x0 ) * t, y0 + ( y1 - y0 ) * t, true, false, false, time + 0.01 + 0.01 * static_cast < double > ( i ) );
	}

	pointer_frame ( page, x1, y1, false, false, true, time + 0.2 );
	pointer_frame ( page, x1, y1, false, false, false, time + 0.21 );

	return true;
}

bool proof::paint_panel_paints_by_hand ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	draw::surface page;
	draw::canvas frame;
	base::writer out;
	double time = 0.0;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::motion_shared.level = studio::motion_level::OFF;
	studio::frame_now.active = studio::workspace::EDIT;
	workbench::paint_now = workbench::paint_state { };
	workbench::viewer_now.tool = 0;
	draw::surface_size ( page, 1920, 1080 );

	bool built = actions::script_run ( "comp_create name=Wall width=160 height=90 rate=10 duration=1\nlayer_add_solid name=Back color=#000000\nlayer_select layer=Back\npanel_place slot=right panel=paint\nview_workspace name=edit", out ) == 0;
	comp::composition* wall = comp::project_find ( "Wall" );

	if ( !built || !wall )
		return false;

	uint64_t id = studio::stage_id ( "paint" );
	bool armed = panel_click ( page, studio::stage_id ( "toggle", id ), time += 1.0 ) && workbench::viewer_now.tool == static_cast < int32_t > ( workbench::viewer_tool::PAINT );

	armed = armed && panel_click ( page, studio::stage_id ( static_cast < int64_t > ( 2 ), studio::stage_id ( "swatch", id ) ), time += 1.0 ) && base::equal ( workbench::paint_color ( ), "#e5484d" );
	armed = armed && panel_click ( page, studio::stage_id ( "plus", studio::stage_id ( "size", id ) ), time += 1.0 ) && workbench::paint_now.size == 25.0f;

	bool painted = armed && paint_drag ( page, 0.2f, 0.5f, 0.8f, 0.5f, time += 1.0 );

	wall = comp::project_find ( "Wall" );

	comp::layer* back = wall ? comp::composition_find ( *wall, "Back" ) : nullptr;

	if ( armed && !( back && back->strokes.count ( ) == 1 ) ) {
		base::writer said;
		draw::rect seen;

		said.add ( "paint drag: brush spot " ).add ( pick_spot ( studio::stage_id ( "paint_brush" ), seen ) ? "found" : "missing" ).add ( ", strokes " ).number ( back ? back->strokes.count ( ) : -1 ).add ( ", painting " ).add ( workbench::paint_now.painting ? "yes" : "no" ).add ( ", tool " ).number ( workbench::viewer_now.tool ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	painted = painted && back && back->strokes.count ( ) == 1 && back->strokes [ 0 ].tool == comp::stroke_tool::BRUSH && back->strokes [ 0 ].points.count ( ) >= 8 && back->strokes [ 0 ].size == 25.0f;

	if ( painted ) {
		comp::layer_guides_now = false;
		comp::compose_frame ( *wall, 0.0, frame );
		comp::layer_guides_now = true;
		painted = frame.width == 160 && frame.rgba [ ( 45 * 160 + 80 ) * 4 ] > 0.5f && frame.rgba [ ( 45 * 160 + 80 ) * 4 + 2 ] < 0.2f && frame.rgba [ ( 10 * 160 + 80 ) * 4 ] < 0.05f;

		if ( !painted ) {
			base::writer said;

			said.add ( "paint pixels: middle " ).fixed ( frame.rgba [ ( 45 * 160 + 80 ) * 4 ], 3 ).letter ( ' ' ).fixed ( frame.rgba [ ( 45 * 160 + 80 ) * 4 + 2 ], 3 ).add ( " top " ).fixed ( frame.rgba [ ( 10 * 160 + 80 ) * 4 ], 3 ).add ( " first point " ).fixed ( back->strokes [ 0 ].points [ 0 ], 1 ).letter ( ',' ).fixed ( back->strokes [ 0 ].points [ 1 ], 1 ).add ( "\n" );
			host::print ( said.get ( ) );
		}
	}

	bool cloned = painted && panel_click ( page, studio::stage_id ( static_cast < int64_t > ( 1 ), studio::stage_id ( "tool", id ) ), time += 1.0 ) && paint_drag ( page, 0.3f, 0.2f, 0.6f, 0.3f, time += 1.0 );

	wall = comp::project_find ( "Wall" );
	back = wall ? comp::composition_find ( *wall, "Back" ) : nullptr;
	cloned = cloned && back && back->strokes.count ( ) == 2 && back->strokes [ 1 ].tool == comp::stroke_tool::CLONE && back->strokes [ 1 ].clone_offset [ 0 ] == -40.0f;

	bool removed = cloned && panel_click ( page, studio::stage_id ( "remove", studio::stage_id ( static_cast < int64_t > ( 0 ), studio::stage_id ( "stroke", id ) ) ), time += 1.0 );

	wall = comp::project_find ( "Wall" );
	back = wall ? comp::composition_find ( *wall, "Back" ) : nullptr;
	removed = removed && back && back->strokes.count ( ) == 1 && back->strokes [ 0 ].tool == comp::stroke_tool::CLONE;

	bool undone = removed && actions::script_run ( "edit_undo", out ) == 0;

	wall = comp::project_find ( "Wall" );
	back = wall ? comp::composition_find ( *wall, "Back" ) : nullptr;
	undone = undone && back && back->strokes.count ( ) == 2;

	bool settings = actions::script_run ( "paint_settings tool=eraser duration=write_on write_on=2 color=#00ff00 size=40", out ) == 0 && workbench::paint_now.tool == 2 && workbench::paint_now.duration == 2 && workbench::paint_now.size == 40.0f;
	bool refused = actions::script_run ( "paint_settings tool=spray", out ) != 0 && actions::script_run ( "paint_settings color=red", out ) != 0 && actions::script_run ( "paint_settings size=0", out ) != 0 && actions::script_run ( "viewer_tool tool=brushes", out ) != 0;

	if ( !armed || !painted || !cloned || !removed || !undone || !settings || !refused ) {
		base::writer said;

		said.add ( "paint by hand: armed " ).add ( armed ? "ok" : "no" ).add ( ", painted " ).add ( painted ? "ok" : "no" ).add ( ", cloned " ).add ( cloned ? "ok" : "no" ).add ( ", removed " ).add ( removed ? "ok" : "no" ).add ( ", undone " ).add ( undone ? "ok" : "no" ).add ( ", settings " ).add ( settings ? "ok" : "no" ).add ( ", refused " ).add ( refused ? "ok" : "no" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	comp::project_reset ( );
	studio::stage_forget ( );
	workbench::paint_now = workbench::paint_state { };
	workbench::viewer_now.tool = 0;
	studio::motion_shared = motion;
	studio::frame_now = kept;

	return armed && painted && cloned && removed && undone && settings && refused;
}

bool proof::canvas_drag ( draw::surface& page, float from_x, float from_y, float to_x, float to_y, double time ) {
	draw::rect canvas;

	pointer_frame ( page, 5.0f, 5.0f, false, false, false, time );

	if ( !pick_spot ( studio::stage_id ( "viewer_canvas" ), canvas ) )
		return false;

	float x0 = canvas.x + canvas.w * from_x;
	float y0 = canvas.y + canvas.h * from_y;
	float x1 = canvas.x + canvas.w * to_x;
	float y1 = canvas.y + canvas.h * to_y;

	pointer_frame ( page, x0, y0, true, true, false, time + 0.01 );

	for ( int32_t i = 1; i <= 6; i++ ) {
		float t = static_cast < float > ( i ) / 6.0f;

		pointer_frame ( page, x0 + ( x1 - x0 ) * t, y0 + ( y1 - y0 ) * t, true, false, false, time + 0.01 + 0.01 * static_cast < double > ( i ) );
	}

	pointer_frame ( page, x1, y1, false, false, true, time + 0.2 );
	pointer_frame ( page, x1, y1, false, false, false, time + 0.21 );

	return true;
}

bool proof::tools_bar_works_by_hand ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	workbench::viewer_state kept_viewer = workbench::viewer_now;
	draw::surface page;
	base::writer out;
	double time = 0.0;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::motion_shared.level = studio::motion_level::OFF;
	studio::frame_now.active = studio::workspace::EDIT;
	workbench::viewer_now.tool = 0;
	workbench::viewer_tools_now = workbench::viewer_tools_state { };
	draw::surface_size ( page, 1920, 1080 );

	bool built = actions::script_run ( "comp_create name=Tools width=160 height=90 rate=10 duration=1\nlayer_add_solid name=Back color=#000000\nlayer_add_solid name=Card width=40 height=20 color=#ffffff\nlayer_select layer=Card\nview_workspace name=edit", out ) == 0;
	comp::composition* tools = comp::project_find ( "Tools" );

	if ( !built || !tools )
		return false;

	uint64_t bar = studio::stage_id ( "viewer_tools" );
	int32_t steps = comp::history_now.past.count ( );
	bool shaped = panel_click ( page, studio::stage_id ( "rectangle", bar ), time += 1.0 ) && canvas_drag ( page, 0.1f, 0.1f, 0.3f, 0.4f, time += 1.0 );

	tools = comp::project_find ( "Tools" );

	comp::layer* box = tools ? comp::composition_find ( *tools, "Rectangle 1" ) : nullptr;

	shaped = shaped && box && box->kind == comp::layer_kind::SHAPE && base::absolute ( comp::layer_property ( *box, "size" )->value [ 0 ] - 32.0f ) <= 2.0f && base::absolute ( comp::layer_property ( *box, "position" )->value [ 0 ] - 32.0f ) <= 2.0f && comp::history_now.past.count ( ) == steps + 1;

	bool typed = panel_click ( page, studio::stage_id ( "type", bar ), time += 1.0 );
	draw::rect canvas;

	pointer_frame ( page, 5.0f, 5.0f, false, false, false, time += 1.0 );

	if ( typed && pick_spot ( studio::stage_id ( "viewer_canvas" ), canvas ) )
		pointer_click ( page, canvas.x + canvas.w * 0.5f, canvas.y + canvas.h * 0.8f, time += 1.0 );

	tools = comp::project_find ( "Tools" );

	comp::layer* words = tools ? comp::composition_find ( *tools, "Text 1" ) : nullptr;

	typed = typed && words && base::absolute ( comp::layer_property ( *words, "position" )->value [ 1 ] - 72.0f ) <= 2.0f && comp::project_now.selected == words->id;

	actions::script_run ( "layer_select layer=Card", out );

	bool turned = panel_click ( page, studio::stage_id ( "rotate", bar ), time += 1.0 ) && canvas_drag ( page, 0.8f, 0.5f, 0.5f, 0.1f, time += 1.0 );

	tools = comp::project_find ( "Tools" );

	comp::layer* card = tools ? comp::composition_find ( *tools, "Card" ) : nullptr;

	if ( card && base::absolute ( comp::layer_property ( *card, "rotation" )->value [ 0 ] ) <= 30.0f ) {
		base::writer said;

		said.add ( "rotate tool: rotation " ).fixed ( comp::layer_property ( *card, "rotation" )->value [ 0 ], 2 ).add ( " position " ).fixed ( comp::layer_property ( *card, "position" )->value [ 0 ], 2 ).add ( " tool " ).number ( workbench::viewer_now.tool ).add ( " selected " ).number ( static_cast < int64_t > ( comp::project_now.selected ) ).add ( " card " ).number ( static_cast < int64_t > ( card->id ) ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	turned = turned && card && base::absolute ( comp::layer_property ( *card, "rotation" )->value [ 0 ] ) > 30.0f && base::absolute ( comp::layer_property ( *card, "position" )->value [ 0 ] - 80.0f ) < 0.01f;

	bool anchored = panel_click ( page, studio::stage_id ( "anchor", bar ), time += 1.0 ) && canvas_drag ( page, 0.5f, 0.5f, 0.6f, 0.5f, time += 1.0 );

	tools = comp::project_find ( "Tools" );
	card = tools ? comp::composition_find ( *tools, "Card" ) : nullptr;
	anchored = anchored && card && base::absolute ( comp::layer_property ( *card, "position" )->value [ 0 ] - 80.0f ) > 5.0f;

	bool pinned = panel_click ( page, studio::stage_id ( "puppet", bar ), time += 1.0 );

	pointer_frame ( page, 5.0f, 5.0f, false, false, false, time += 1.0 );

	if ( pinned && pick_spot ( studio::stage_id ( "viewer_canvas" ), canvas ) )
		pointer_click ( page, canvas.x + canvas.w * 0.5f, canvas.y + canvas.h * 0.5f, time += 1.0 );

	tools = comp::project_find ( "Tools" );
	card = tools ? comp::composition_find ( *tools, "Card" ) : nullptr;
	pinned = pinned && card && card->pins.count ( ) == 1;

	float before_scale = workbench::viewer_now.scale;
	bool zoomed = panel_click ( page, studio::stage_id ( "zoom", bar ), time += 1.0 );

	pointer_frame ( page, 5.0f, 5.0f, false, false, false, time += 1.0 );

	if ( zoomed && pick_spot ( studio::stage_id ( "viewer_canvas" ), canvas ) )
		pointer_click ( page, canvas.x + canvas.w * 0.5f, canvas.y + canvas.h * 0.5f, time += 1.0 );

	pointer_frame ( page, 5.0f, 5.0f, false, false, false, time += 1.0 );
	zoomed = zoomed && workbench::viewer_now.scale > before_scale * 1.1f;

	float before_x = workbench::viewer_now.center_x;
	bool panned = panel_click ( page, studio::stage_id ( "hand", bar ), time += 1.0 ) && canvas_drag ( page, 0.5f, 0.5f, 0.3f, 0.5f, time += 1.0 ) && workbench::viewer_now.center_x > before_x + 1.0f;

	key_frame ( page, static_cast < host::key > ( 'W' ), 'w', false, false, time += 1.0 );

	bool keyed = workbench::viewer_now.tool == static_cast < int32_t > ( workbench::viewer_tool::ROTATE );

	key_frame ( page, static_cast < host::key > ( 'V' ), 'v', false, false, time += 1.0 );
	keyed = keyed && workbench::viewer_now.tool == static_cast < int32_t > ( workbench::viewer_tool::SELECT );

	bool refused = actions::script_run ( "viewer_tool tool=lasso", out ) != 0;

	if ( !shaped || !typed || !turned || !anchored || !pinned || !zoomed || !panned || !keyed || !refused ) {
		base::writer said;

		said.add ( "tools by hand: shaped " ).add ( shaped ? "ok" : "no" ).add ( ", typed " ).add ( typed ? "ok" : "no" ).add ( ", turned " ).add ( turned ? "ok" : "no" ).add ( ", anchored " ).add ( anchored ? "ok" : "no" ).add ( ", pinned " ).add ( pinned ? "ok" : "no" ).add ( ", zoomed " ).add ( zoomed ? "ok" : "no" ).add ( ", panned " ).add ( panned ? "ok" : "no" ).add ( ", keyed " ).add ( keyed ? "ok" : "no" ).add ( ", refused " ).add ( refused ? "ok" : "no" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	comp::project_reset ( );
	studio::stage_forget ( );
	workbench::viewer_now = kept_viewer;
	workbench::viewer_now.tool = 0;
	workbench::viewer_tools_now = workbench::viewer_tools_state { };
	studio::motion_shared = motion;
	studio::frame_now = kept;

	return shaped && typed && turned && anchored && pinned && zoomed && panned && keyed && refused;
}

bool proof::tracker_panel_tracks_by_hand ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	draw::surface page;
	base::writer out;
	double time = 0.0;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::motion_shared.level = studio::motion_level::OFF;
	studio::frame_now.active = studio::workspace::EDIT;
	workbench::tracker_now = workbench::tracker_state { };
	draw::surface_size ( page, 1920, 1080 );

	bool built = actions::script_run ( "comp_create name=Follow width=160 height=90 rate=10 duration=1\nlayer_add_solid name=Back color=#000000\nlayer_add_shape name=Dot shape=ellipse width=10 height=10 color=#ffffff\nkey_add layer=Dot property=position time=0 value=40,45\nkey_add layer=Dot property=position time=1 value=120,45\nlayer_add_solid name=Tag width=20 height=10 color=#ff0000\nproperty_set layer=Tag property=opacity value=0\ncomp_time time=0\npanel_place slot=right panel=tracker\nview_workspace name=edit", out ) == 0;
	comp::composition* follow = comp::project_find ( "Follow" );

	if ( !built || !follow )
		return false;

	uint64_t id = studio::stage_id ( "tracker" );
	bool picking = panel_click ( page, studio::stage_id ( "pick", id ), time += 1.0 ) && workbench::tracker_now.picking;
	draw::rect canvas;

	pointer_frame ( page, 5.0f, 5.0f, false, false, false, time += 1.0 );

	bool found = picking && pick_spot ( studio::stage_id ( "tracker_pick" ), canvas );

	if ( found )
		pointer_click ( page, canvas.x + canvas.w * 40.0f / 160.0f + 1.0f, canvas.y + canvas.h * 45.0f / 90.0f + 1.0f, time += 1.0 );

	bool picked = found && workbench::tracker_now.point_set && !workbench::tracker_now.picking && base::absolute ( workbench::tracker_now.x - 40.0f ) <= 2.0f && base::absolute ( workbench::tracker_now.y - 45.0f ) <= 2.0f;

	actions::script_run ( "tracker_set x=40 y=45 size=12 search=16", out );

	bool forward = picked && panel_click ( page, studio::stage_id ( static_cast < int64_t > ( 1 ), studio::stage_id ( "run", id ) ), time += 1.0 );
	follow = comp::project_find ( "Follow" );

	const comp::layer* track = follow && !follow->layers.empty ( ) ? &follow->layers [ 0 ] : nullptr;
	const comp::property* path = track ? comp::layer_property ( *track, "position" ) : nullptr;

	int32_t forward_keys = path ? path->keys.count ( ) : -1;
	float forward_last = path && !path->keys.empty ( ) ? path->keys.back ( ).value [ 0 ] : -1.0f;

	forward = forward && track && workbench::tracker_is_track ( *track ) && forward_keys == 10 && base::absolute ( forward_last - 112.0f ) < 3.0f && workbench::tracker_now.track == track->id;

	bool aimed = forward && panel_click ( page, studio::stage_id ( "next", id ), time += 1.0 );

	follow = comp::project_find ( "Follow" );

	const comp::layer* tag = follow ? comp::composition_find ( *follow, "Tag" ) : nullptr;

	aimed = aimed && tag && workbench::tracker_now.target == tag->id;

	bool attached = aimed && panel_click ( page, studio::stage_id ( static_cast < int64_t > ( 0 ), studio::stage_id ( "apply", id ) ), time += 1.0 );

	follow = comp::project_find ( "Follow" );
	tag = follow ? comp::composition_find ( *follow, "Tag" ) : nullptr;
	attached = attached && tag && tag->parent == workbench::tracker_now.track;

	bool backward = attached && actions::script_run ( "comp_time time=0.9\ntracker_set x=112 y=45", out ) == 0 && panel_click ( page, studio::stage_id ( static_cast < int64_t > ( 0 ), studio::stage_id ( "run", id ) ), time += 1.0 );

	follow = comp::project_find ( "Follow" );

	const comp::layer* back_track = follow && !follow->layers.empty ( ) ? &follow->layers [ 0 ] : nullptr;
	const comp::property* back_path = back_track ? comp::layer_property ( *back_track, "position" ) : nullptr;

	backward = backward && back_track && back_track->name.is ( "Track 2" ) && back_path && back_path->keys.count ( ) == 10 && base::absolute ( back_path->keys [ 0 ].value [ 0 ] - 40.0f ) < 3.0f && back_path->keys [ 0 ].time == 0.0;

	bool refused = actions::script_run ( "track_point x=40 y=45 direction=sideways", out ) != 0 && actions::script_run ( "comp_time time=0\ntrack_point x=40 y=45 direction=backward", out ) != 0 && actions::script_run ( "tracker_set x=400 y=10", out ) != 0 && actions::script_run ( "tracker_set track=Back", out ) != 0 && actions::script_run ( "tracker_set target=\"Track 1\"", out ) != 0;

	bool chose = refused && actions::script_run ( "tracker_set track=\"Track 1\" target=Dot", out ) == 0;

	follow = comp::project_find ( "Follow" );
	chose = chose && follow && workbench::tracker_now.target == comp::composition_find ( *follow, "Dot" )->id && workbench::tracker_now.track == comp::composition_find ( *follow, "Track 1" )->id;
	refused = refused && chose;

	if ( !picked || !forward || !aimed || !attached || !backward || !refused ) {
		base::writer said;

		said.add ( "tracker by hand: picked " ).add ( picked ? "ok" : "no" ).add ( ", forward " ).add ( forward ? "ok" : "no" ).add ( ", aimed " ).add ( aimed ? "ok" : "no" ).add ( ", attached " ).add ( attached ? "ok" : "no" ).add ( ", backward " ).add ( backward ? "ok" : "no" ).add ( ", refused " ).add ( refused ? "ok" : "no" ).add ( "\n" );

		said.add ( "forward keys " ).number ( forward_keys ).add ( " last " ).fixed ( forward_last, 2 ).add ( "\n" ).add ( out.get ( ) );
		host::print ( said.get ( ) );
	}

	comp::project_reset ( );
	studio::stage_forget ( );
	workbench::tracker_now = workbench::tracker_state { };
	studio::motion_shared = motion;
	studio::frame_now = kept;

	return picked && forward && aimed && attached && backward && refused;
}