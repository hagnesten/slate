#include "workbench/views/timeline_tools/timeline_tools.h"
#include "actions/registry/registry.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/widgets/button/button.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

workbench::timeline_tools_state workbench::timeline_tools_now;

const char* const workbench::timeline_tool_names [ static_cast < int32_t > ( timeline_tool::COUNT ) ] = { "select", "ripple", "roll", "slip", "slide" };

bool workbench::timeline_tool_from ( const char* name, timeline_tool& out ) {
	for ( int32_t i = 0; i < static_cast < int32_t > ( timeline_tool::COUNT ); i++ ) {
		if ( base::equal ( name, timeline_tool_names [ i ] ) ) {
			out = static_cast < timeline_tool > ( i );

			return true;
		}
	}

	return false;
}

void workbench::timeline_tools_bar ( draw::rect area ) {
	const char* titles [ static_cast < int32_t > ( timeline_tool::COUNT ) ] = { "Select", "Ripple", "Roll", "Slip", "Slide" };
	float wide = studio::px ( 64.0f );
	float x = area.x;

	for ( int32_t i = 0; i < static_cast < int32_t > ( timeline_tool::COUNT ); i++ ) {
		draw::rect spot { x, area.y, wide, area.h };
		bool chosen = timeline_tools_now.tool == static_cast < timeline_tool > ( i );

		if ( studio::button ( studio::stage_id ( i, studio::stage_id ( "timeline_tool" ) ), spot, titles [ i ], chosen ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) )
			timeline_tools_now.tool = static_cast < timeline_tool > ( i );

		x += wide + studio::px ( 4.0f );
	}
}

bool workbench::timeline_tools_call ( const char* name, const comp::layer& on, const char* side, double by, double at ) {
	base::json args;
	base::json result;
	base::writer error;
	base::writer key;

	key.add ( "id:" ).number ( static_cast < int64_t > ( on.id ) );
	base::json_put ( args, "layer", key.get ( ) );

	if ( side )
		base::json_put ( args, "side", side );

	if ( at >= 0.0 )
		base::json_put ( args, "time", at );
	else
		base::json_put ( args, "by", by );

	return actions::registry_call ( name, args, result, error );
}

bool workbench::timeline_tools_drag ( comp::composition& in, comp::layer& each, draw::rect bar, draw::rect lane, float pixels_per_second ) {
	studio::stage& stage = studio::stage_now;
	timeline_tools_state& state = timeline_tools_now;
	float edge = studio::px ( 6.0f );
	draw::rect left { bar.x - edge * 0.5f, bar.y, edge, bar.h };
	draw::rect right { bar.x + bar.w - edge * 0.5f, bar.y, edge, bar.h };
	double at = static_cast < double > ( ( stage.mouse.x - lane.x ) / pixels_per_second );

	if ( state.dragging == 0 && stage.mouse.pressed && studio::stage_over ( lane ) ) {
		int32_t part = studio::stage_over ( left ) ? 1 : studio::stage_over ( right ) ? 2 : studio::stage_over ( bar ) ? 0 : -1;

		if ( part >= 0 ) {
			state.dragging = each.id;
			state.part = part;
			state.grab = at;
			state.applied = 0.0;
			comp::project_now.selected = each.id;
		}
	}

	if ( studio::stage_over ( left ) || studio::stage_over ( right ) || state.dragging == each.id ) {
		bool on_left = state.dragging == each.id ? state.part == 1 : studio::stage_over ( left );
		bool on_right = state.dragging == each.id ? state.part == 2 : studio::stage_over ( right );

		if ( on_left )
			draw::fill ( *stage.target, draw::rect { bar.x, bar.y, studio::px ( 2.0f ), bar.h }, studio::ink ( studio::tone::ACCENT ) );

		if ( on_right )
			draw::fill ( *stage.target, draw::rect { bar.x + bar.w - studio::px ( 2.0f ), bar.y, studio::px ( 2.0f ), bar.h }, studio::ink ( studio::tone::ACCENT ) );
	}

	if ( state.dragging != each.id )
		return false;

	if ( !stage.mouse.down ) {
		state.dragging = 0;

		return false;
	}

	double frames = base::round ( static_cast < float > ( ( at - state.grab - state.applied ) * in.rate ) );
	double by = frames / in.rate;

	if ( frames == 0.0 )
		return false;

	const comp::layer* before = nullptr;

	for ( const comp::layer& other : in.layers )
		if ( other.id != each.id && base::absolute ( static_cast < float > ( other.out_point - each.in_point ) ) < static_cast < float > ( 0.5 / in.rate ) )
			before = &other;

	bool done = false;
	timeline_tool tool = state.tool;

	if ( state.part == 0 ) {
		done = tool == timeline_tool::SLIP ? timeline_tools_call ( "edit_slip", each, nullptr, by, -1.0 ) : tool == timeline_tool::SLIDE ? timeline_tools_call ( "edit_slide", each, nullptr, by, -1.0 ) : timeline_tools_call ( "layer_slide", each, nullptr, by, -1.0 );
	} else if ( tool == timeline_tool::RIPPLE ) {
		done = timeline_tools_call ( "edit_ripple", each, state.part == 1 ? "in" : "out", by, -1.0 );
	} else if ( tool == timeline_tool::ROLL && state.part == 2 ) {
		done = timeline_tools_call ( "edit_roll", each, nullptr, by, -1.0 );
	} else if ( tool == timeline_tool::ROLL && before ) {
		done = timeline_tools_call ( "edit_roll", *before, nullptr, by, -1.0 );
	} else {
		done = timeline_tools_call ( "layer_trim", each, state.part == 1 ? "in" : "out", 0.0, ( state.part == 1 ? each.in_point : each.out_point ) + by );
	}

	state.applied += by;

	if ( !done )
		state.grab += by;

	return done;
}