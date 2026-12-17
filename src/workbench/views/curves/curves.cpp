#include "workbench/views/curves/curves.h"
#include "actions/curve_actions/curve_actions.h"
#include "actions/registry/registry.h"
#include "fx/point_curves/point_curves.h"
#include "comp/project/project.h"
#include "draw/strokes/strokes.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "base/math/math.h"

workbench::curves_state workbench::curves_now;

void workbench::curves_plot ( draw::rect graph, const float* pairs, draw::color tint, float width ) {
	draw::surface& target = *studio::stage_now.target;
	float table [ fx::curve_steps + 1 ];
	float last_x = graph.x;
	float last_y = graph.y + graph.h;

	fx::curve_table ( pairs, table );

	for ( int32_t step = 0; step <= 64; step++ ) {
		float t = static_cast < float > ( step ) / 64.0f;
		float x = graph.x + t * graph.w;
		float y = graph.y + graph.h - fx::curve_lookup ( table, t ) * graph.h;

		if ( step > 0 )
			draw::line ( target, last_x, last_y, x, y, width, tint );

		last_x = x;
		last_y = y;
	}
}

void workbench::curves_view ( draw::rect area ) {
	draw::surface& target = *studio::stage_now.target;
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	comp::layer* chosen = open ? comp::composition_layer ( *open, comp::project_now.selected ) : nullptr;
	bool visual = chosen && chosen->kind != comp::layer_kind::AUDIO && chosen->kind != comp::layer_kind::CAMERA && chosen->kind != comp::layer_kind::LIGHT && chosen->kind != comp::layer_kind::EMPTY;
	draw::rect body = studio::pane ( area, "Curves", visual ? chosen->name.get ( ) : nullptr, draw::icon::COLOR );
	const char* const titles [ 4 ] = { "Master", "Red", "Green", "Blue" };
	const draw::color tints [ 4 ] = { studio::ink ( studio::tone::ACCENT ), draw::color { 0.90f, 0.33f, 0.30f, 1.0f }, draw::color { 0.36f, 0.78f, 0.42f, 1.0f }, draw::color { 0.36f, 0.56f, 0.95f, 1.0f } };
	float tall = studio::px ( 28.0f );
	float gap = studio::px ( 4.0f );

	if ( !visual ) {
		studio::pane_hint ( body, "Curves", open ? "Select a layer to grade" : "Opens with a composition" );

		return;
	}

	uint64_t id = studio::stage_id ( static_cast < int64_t > ( chosen->id ), studio::stage_id ( "curves" ) );
	draw::rect row = studio::cut_top ( body, tall + studio::px ( 12.0f ) );
	draw::rect tabs { row.x + studio::px ( 12.0f ), row.y + studio::px ( 8.0f ), row.w - studio::px ( 24.0f ), tall - studio::px ( 4.0f ) };
	float wide = base::floor ( ( tabs.w - gap * 3.0f ) / 4.0f );

	for ( int32_t i = 0; i < 4; i++ ) {
		draw::rect box { tabs.x + ( wide + gap ) * static_cast < float > ( i ), tabs.y, wide, tabs.h };

		studio::stage_mark ( studio::stage_id ( i, studio::stage_id ( "channel", id ) ), box );

		if ( studio::button ( studio::stage_id ( i, studio::stage_id ( "channel", id ) ), box, titles [ i ], i == curves_now.channel ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) )
			curves_now.channel = i;
	}

	draw::rect foot = studio::cut_bottom ( body, tall + studio::px ( 12.0f ) );
	float side = base::floor ( base::least ( body.w - studio::px ( 24.0f ), body.h - studio::px ( 16.0f ) ) );

	if ( side < studio::px ( 80.0f ) )
		return;

	draw::rect graph { base::floor ( body.x + ( body.w - side ) * 0.5f ), body.y + studio::px ( 8.0f ), side, side };
	comp::effect* curve = actions::curve_effect ( *chosen, false );
	float pairs [ 4 ] [ fx::curve_points * 2 ];
	int32_t channel = curves_now.channel;

	for ( int32_t c = 0; c < 4; c++ ) {
		for ( int32_t k = 0; k < fx::curve_points; k++ ) {
			pairs [ c ] [ k * 2 ] = -1.0f;
			pairs [ c ] [ k * 2 + 1 ] = 0.0f;
		}

		if ( curve )
			actions::curve_read ( *curve, c, open->time, pairs [ c ] );
	}

	studio::stage_mark ( studio::stage_id ( "curve_graph", id ), graph );
	draw::fill ( target, graph, studio::ink ( studio::tone::SUNKEN ) );

	for ( int32_t q = 1; q < 4; q++ ) {
		float at = base::round ( static_cast < float > ( q ) * side / 4.0f );

		draw::fill ( target, draw::rect { graph.x + at, graph.y, 1.0f, graph.h }, studio::ink ( studio::tone::LINE ) );
		draw::fill ( target, draw::rect { graph.x, graph.y + at, graph.w, 1.0f }, studio::ink ( studio::tone::LINE ) );
	}

	draw::outline_round ( target, graph, 0.0f, 1.0f, studio::ink ( studio::tone::LINE ) );
	draw::line ( target, graph.x, graph.y + graph.h, graph.x + graph.w, graph.y, 1.0f, studio::ink ( studio::tone::INK_FAINT, 0.5f ) );

	for ( int32_t c = 0; c < 4; c++ ) {
		draw::color tint = tints [ c ];

		tint.a = c == channel ? 1.0f : 0.35f;

		if ( c == channel || pairs [ c ] [ 0 ] >= 0.0f || pairs [ c ] [ 2 ] >= 0.0f || pairs [ c ] [ 4 ] >= 0.0f || pairs [ c ] [ 6 ] >= 0.0f )
			curves_plot ( graph, pairs [ c ], tint, c == channel ? 2.0f : 1.0f );
	}

	float* points = pairs [ channel ];
	float mouse_x = ( studio::stage_now.mouse.x - graph.x ) / graph.w * 100.0f;
	float mouse_y = ( graph.y + graph.h - studio::stage_now.mouse.y ) / graph.h * 100.0f;
	uint64_t drag_id = studio::stage_id ( "curve_drag", id );
	bool dragging = studio::stage_drag ( drag_id, graph );

	if ( dragging && !curves_now.busy ) {
		float reach = studio::px ( 10.0f ) / graph.w * 100.0f;
		int32_t picked = -1;
		float nearest = reach * reach;

		curves_now.busy = true;

		for ( int32_t k = 0; k < fx::curve_points; k++ ) {
			float dx = points [ k * 2 ] - mouse_x;
			float dy = points [ k * 2 + 1 ] - mouse_y;

			if ( points [ k * 2 ] >= 0.0f && dx * dx + dy * dy <= nearest ) {
				nearest = dx * dx + dy * dy;
				picked = k;
			}
		}

		for ( int32_t k = 0; k < fx::curve_points && picked < 0; k++ )
			if ( points [ k * 2 ] < 0.0f )
				picked = k;

		if ( picked >= 0 ) {
			comp::history_mark ( "Edit curve" );
			curve = actions::curve_effect ( *chosen, true );
			curves_now.dragging = picked;
		}
	}

	if ( dragging && curves_now.dragging >= 0 && curve ) {
		points [ curves_now.dragging * 2 ] = base::round ( base::clamp ( mouse_x, 0.0f, 100.0f ) * 10.0f ) / 10.0f;
		points [ curves_now.dragging * 2 + 1 ] = base::round ( base::clamp ( mouse_y, 0.0f, 100.0f ) * 10.0f ) / 10.0f;
		actions::curve_write ( *curve, channel, open->time, points );
		comp::project_stamp++;
	}

	if ( !dragging && curves_now.busy ) {
		float margin = studio::px ( 16.0f );
		bool outside = studio::stage_now.mouse.x < graph.x - margin || studio::stage_now.mouse.x > graph.x + graph.w + margin || studio::stage_now.mouse.y < graph.y - margin || studio::stage_now.mouse.y > graph.y + graph.h + margin;

		if ( outside && curves_now.dragging >= 0 && curve ) {
			points [ curves_now.dragging * 2 ] = -1.0f;
			points [ curves_now.dragging * 2 + 1 ] = 0.0f;
			actions::curve_write ( *curve, channel, open->time, points );
			comp::project_stamp++;
		}

		curves_now.busy = false;
		curves_now.dragging = -1;
	}

	for ( int32_t k = 0; k < fx::curve_points; k++ ) {
		if ( points [ k * 2 ] < 0.0f )
			continue;

		float half = studio::px ( 4.0f );
		float x = base::round ( graph.x + points [ k * 2 ] / 100.0f * graph.w );
		float y = base::round ( graph.y + graph.h - points [ k * 2 + 1 ] / 100.0f * graph.h );
		draw::rect dot { x - half, y - half, half * 2.0f, half * 2.0f };

		studio::stage_mark ( studio::stage_id ( k, studio::stage_id ( "curve_point", id ) ), dot );
		draw::fill ( target, dot, studio::ink ( studio::tone::SUNKEN ) );
		draw::fill ( target, draw::inset ( dot, 1.0f ), k == curves_now.dragging ? studio::ink ( studio::tone::INK ) : tints [ channel ] );
	}

	draw::rect reset = draw::inset ( foot, studio::px ( 8.0f ) );
	draw::rect button = studio::cut_right ( reset, studio::button_width ( "Reset", draw::icon::NONE ) );

	reset.x += studio::px ( 4.0f );
	reset.w -= studio::px ( 4.0f );

	studio::label ( reset, "Click to add, drag out to remove", draw::type_role::SMALL, studio::ink ( studio::tone::INK_FAINT ) );

	if ( curve && studio::button ( studio::stage_id ( "curve_reset", id ), button, "Reset", studio::button_kind::PLAIN ) ) {
		base::json args;
		base::json result;
		base::writer error;
		base::writer key;

		key.add ( "id:" ).number ( static_cast < int64_t > ( chosen->id ) );
		base::json_put ( args, "layer", key.get ( ) );
		base::json_put ( args, "channel", actions::curve_channels [ channel ] );
		actions::registry_call ( "curves_reset", args, result, error );
	}
}