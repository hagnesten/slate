#include "workbench/views/graph/graph.h"
#include "anim/expressions/run/run.h"
#include "comp/project/project.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/button/button.h"
#include "studio/audit/audit.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

workbench::graph_state workbench::graph_now;

const uint32_t workbench::graph_tints [ graph_curves ] = { 0xE6C34A, 0x5BA8D9, 0x6FBF8B, 0xD98A5B, 0xB08AD9, 0xD9D2C0 };

void workbench::graph_range ( const comp::composition& in, const comp::layer& on, const comp::property& which, float& low, float& high ) {
	int32_t parts = base::least ( which.size, 2 );

	low = 1.0e30f;
	high = -1.0e30f;

	for ( int32_t i = 0; i <= 64; i++ ) {
		float value [ 4 ] = { };

		anim::property_value ( in, on, which, in.duration * static_cast < double > ( i ) / 64.0, value );

		for ( int32_t c = 0; c < parts; c++ ) {
			low = base::least ( low, value [ c ] );
			high = base::most ( high, value [ c ] );
		}
	}

	if ( high - low < 0.001f ) {
		low -= 1.0f;
		high += 1.0f;
	}
}

float workbench::graph_y ( draw::rect plot, float value, float low, float high ) {
	return plot.y + plot.h - ( value - low ) / ( high - low ) * plot.h;
}

float workbench::graph_speed ( const comp::composition& in, const comp::layer& on, const comp::property& which, double time ) {
	double step = 0.25 / in.rate;
	float before [ 4 ] = { };
	float after [ 4 ] = { };
	float sum = 0.0f;

	anim::property_value ( in, on, which, time - step, before );
	anim::property_value ( in, on, which, time + step, after );

	for ( int32_t c = 0; c < which.size; c++ )
		sum += ( after [ c ] - before [ c ] ) * ( after [ c ] - before [ c ] );

	return base::root ( sum ) / static_cast < float > ( step * 2.0 );
}

float workbench::graph_even ( const comp::property& which, int32_t from ) {
	if ( from < 0 || from + 1 >= which.keys.count ( ) )
		return 0.0f;

	float span = static_cast < float > ( which.keys [ from + 1 ].time - which.keys [ from ].time );

	return span > 0.0f ? comp::key_distance ( which.keys [ from ], which.keys [ from + 1 ], which.size ) / span : 0.0f;
}

void workbench::graph_handles ( comp::composition& in, comp::layer& on, comp::property& which, int32_t index, draw::rect plot, float high, float pixels_per_second, draw::color tint ) {
	draw::surface& target = *studio::stage_now.target;

	for ( int32_t k = 0; k < which.keys.count ( ); k++ ) {
		for ( int32_t side = 0; side < 2; side++ ) {
			int32_t other = side == 0 ? k - 1 : k + 1;

			if ( other < 0 || other >= which.keys.count ( ) || which.keys [ side == 0 ? other : k ].mode_out == comp::key_mode::HOLD )
				continue;

			comp::keyframe& key = which.keys [ k ];
			bool shaped = side == 0 ? key.mode_in == comp::key_mode::BEZIER : key.mode_out == comp::key_mode::BEZIER;
			float even = graph_even ( which, side == 0 ? other : k );
			float reach = shaped ? base::clamp ( side == 0 ? key.influence_in : key.influence_out, 0.1f, 100.0f ) / 100.0f : 1.0f / 3.0f;
			float speed = shaped ? ( side == 0 ? key.speed_in : key.speed_out ) : even;
			float span = static_cast < float > ( base::absolute ( static_cast < float > ( which.keys [ other ].time - key.time ) ) );
			float x0 = base::round ( plot.x + static_cast < float > ( key.time ) * pixels_per_second );
			float y0 = base::round ( graph_y ( plot, speed, 0.0f, high ) );
			float x1 = base::round ( x0 + ( side == 0 ? -1.0f : 1.0f ) * reach * span * pixels_per_second );
			float half = studio::px ( 3.0f );
			draw::rect grip { x1 - half, y0 - half, half * 2.0f, half * 2.0f };
			uint64_t grip_id = studio::stage_id ( k * 2 + side, studio::stage_id ( index, studio::stage_id ( "graph_handle" ) ) );
			bool dragging = studio::stage_drag ( grip_id, grip );

			studio::stage_mark ( grip_id, grip );
			draw::fill ( target, draw::rect { base::least ( x0, x1 ), y0, base::absolute ( x1 - x0 ), 1.0f }, tint );
			draw::fill ( target, grip, dragging || studio::stage_over ( grip ) ? studio::ink ( studio::tone::INK ) : tint );

			if ( !dragging ) {
				if ( graph_now.drag == grip_id )
					graph_now.drag = 0;

				continue;
			}

			if ( graph_now.drag != grip_id ) {
				base::writer label;

				graph_now.drag = grip_id;
				comp::history_mark ( label.add ( "Shape " ).add ( which.name.get ( ) ).add ( " keyframe" ).get ( ) );
			}

			float pulled = base::absolute ( ( studio::stage_now.mouse.x - x0 ) / pixels_per_second ) / base::most ( span, 0.0001f ) * 100.0f;
			float lifted = base::most ( ( plot.y + plot.h - studio::stage_now.mouse.y ) / plot.h * high, 0.0f );

			if ( side == 0 ) {
				key.mode_in = comp::key_mode::BEZIER;
				key.influence_in = base::clamp ( pulled, 0.1f, 100.0f );
				key.speed_in = lifted;
			} else {
				key.mode_out = comp::key_mode::BEZIER;
				key.influence_out = base::clamp ( pulled, 0.1f, 100.0f );
				key.speed_out = lifted;
			}

			comp::project_stamp++;
		}
	}
}

void workbench::graph_switch ( draw::rect names ) {
	float tall = studio::px ( 28.0f );
	draw::rect row { names.x + studio::px ( 12.0f ), names.y + names.h - tall + studio::px ( 2.0f ), studio::px ( 64.0f ), tall - studio::px ( 4.0f ) };

	if ( studio::button ( studio::stage_id ( "graph_value" ), row, "Value", graph_now.speed ? studio::button_kind::PLAIN : studio::button_kind::PRIMARY ) )
		graph_now.speed = false;

	row.x += row.w + studio::px ( 4.0f );

	if ( studio::button ( studio::stage_id ( "graph_speed" ), row, "Speed", graph_now.speed ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) )
		graph_now.speed = true;
}

void workbench::graph_view ( comp::composition& in, draw::rect names, draw::rect body, float pixels_per_second ) {
	draw::surface& target = *studio::stage_now.target;
	comp::layer* chosen = comp::composition_layer ( in, comp::project_now.selected );
	draw::rect kept = target.clip;
	float tall = studio::px ( 28.0f );
	float edge = studio::px ( 12.0f );
	draw::rect plot { body.x, body.y + edge, body.w, body.h - edge * 2.0f };
	int32_t shown = 0;

	studio::stage_mark ( studio::stage_id ( "spot_graph" ), body );

	if ( !chosen ) {
		studio::pane_hint ( names, "Graph editor", "Select a layer" );
		studio::pane_hint ( body, "No curves to show", "Keyframe a property to see its curve" );

		return;
	}

	target.clip = draw::overlap ( kept, body );

	for ( int32_t line = 1; line < 4; line++ )
		draw::fill ( target, draw::rect { plot.x, base::round ( plot.y + plot.h * static_cast < float > ( line ) / 4.0f ), plot.w, 1.0f }, studio::ink ( studio::tone::LINE, 0.5f ) );

	target.clip = kept;

	for ( int32_t index = 0; index < chosen->properties.count ( ) && shown < graph_curves; index++ ) {
		comp::property& each = chosen->properties [ index ];

		if ( each.keys.empty ( ) && each.expression.empty ( ) )
			continue;

		draw::color tint = draw::from_hex ( graph_tints [ shown ] );
		draw::rect row { names.x, names.y + tall * static_cast < float > ( shown ), names.w, tall };
		int32_t parts = base::least ( each.size, 2 );
		float low = 0.0f;
		float high = 1.0f;
		float now [ 4 ] = { };
		base::writer title;
		base::writer value;
		uint64_t id = studio::stage_id ( index, studio::stage_id ( static_cast < int64_t > ( chosen->id ), studio::stage_id ( "graph" ) ) );

		graph_range ( in, *chosen, each, low, high );
		anim::property_value ( in, *chosen, each, in.time, now );
		title.letter ( base::upper ( each.name.get ( ) [ 0 ] ) );

		for ( int32_t i = 1; each.name.get ( ) [ i ]; i++ )
			title.letter ( each.name.get ( ) [ i ] == '_' ? ' ' : each.name.get ( ) [ i ] );

		value.fixed ( now [ 0 ], 1 );

		if ( parts > 1 )
			value.add ( ", " ).fixed ( now [ 1 ], 1 );

		if ( row.y + row.h <= names.y + names.h ) {
			float wide = studio::label_width ( value.get ( ), draw::type_role::NUMBERS );

			draw::fill ( target, draw::rect { row.x + studio::px ( 16.0f ), row.y + studio::px ( 10.0f ), studio::px ( 8.0f ), studio::px ( 8.0f ) }, tint );
			studio::label ( draw::rect { row.x + studio::px ( 40.0f ), row.y, row.w - studio::px ( 64.0f ) - wide, row.h }, title.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::INK ) );
			studio::label ( draw::rect { row.x, row.y, row.w - studio::px ( 12.0f ), row.h }, value.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_SOFT ), studio::align::RIGHT );
		}

		target.clip = draw::overlap ( kept, body );

		if ( graph_now.speed ) {
			float top = 0.0f;
			float before = 0.0f;

			for ( int32_t i = 0; i <= 128; i++ )
				top = base::most ( top, graph_speed ( in, *chosen, each, in.duration * static_cast < double > ( i ) / 128.0 ) );

			for ( const comp::keyframe& key : each.keys )
				top = base::most ( top, base::most ( key.speed_in, key.speed_out ) );

			top = base::most ( top * 1.15f, 0.001f );

			float first = base::most ( base::floor ( target.clip.x - plot.x ) - 1.0f, 0.0f );
			float last = base::least ( target.clip.x + target.clip.w - plot.x + 1.0f, plot.w );

			for ( float x = first; x < last; x += 1.0f ) {
				float y = base::round ( graph_y ( plot, graph_speed ( in, *chosen, each, static_cast < double > ( x / pixels_per_second ) ), 0.0f, top ) );
				float upper = x > first ? base::least ( y, before ) : y;
				float lower = x > first ? base::most ( y, before ) : y;

				draw::fill ( target, draw::rect { plot.x + x, upper, 1.0f, lower - upper + 1.0f }, tint );
				before = y;
			}

			graph_handles ( in, *chosen, each, index, plot, top, pixels_per_second, tint );
			target.clip = kept;
			shown++;

			continue;
		}

		for ( int32_t c = 0; c < parts; c++ ) {
			float before = 0.0f;

			tint.a = c == 0 ? 1.0f : 0.55f;

			float first = base::most ( base::floor ( target.clip.x - plot.x ) - 1.0f, 0.0f );
			float last = base::least ( target.clip.x + target.clip.w - plot.x + 1.0f, plot.w );

			for ( float x = first; x < last; x += 1.0f ) {
				float sample [ 4 ] = { };

				anim::property_value ( in, *chosen, each, static_cast < double > ( x / pixels_per_second ), sample );

				float y = base::round ( graph_y ( plot, sample [ c ], low, high ) );
				float top = x > first ? base::least ( y, before ) : y;
				float bottom = x > first ? base::most ( y, before ) : y;

				draw::fill ( target, draw::rect { plot.x + x, top, 1.0f, bottom - top + 1.0f }, tint );
				before = y;
			}
		}

		tint.a = 1.0f;

		for ( int32_t k = 0; k < each.keys.count ( ); k++ ) {
			for ( int32_t c = 0; c < parts; c++ ) {
				comp::keyframe& key = each.keys [ k ];
				float x = base::round ( plot.x + static_cast < float > ( key.time ) * pixels_per_second );
				float y = base::round ( graph_y ( plot, key.value [ c ], low, high ) );
				float half = studio::px ( 4.0f );
				draw::rect dot { x - half, y - half, half * 2.0f, half * 2.0f };
				uint64_t key_id = studio::stage_id ( k * 4 + c, id );
				bool dragging = studio::stage_drag ( key_id, dot );

				draw::fill ( target, dot, studio::ink ( studio::tone::SUNKEN ) );
				draw::fill ( target, draw::inset ( dot, 1.0f ), dragging || studio::stage_over ( dot ) ? studio::ink ( studio::tone::INK ) : tint );

				if ( dragging && graph_now.drag != key_id ) {
					graph_now.drag = key_id;
					graph_now.marked = false;
					graph_now.low = low;
					graph_now.high = high;
				}

				if ( !dragging && graph_now.drag == key_id )
					graph_now.drag = 0;

				if ( !dragging || graph_now.drag != key_id )
					continue;

				double earliest = k > 0 ? each.keys [ k - 1 ].time + 1.0 / in.rate : 0.0;
				double latest = k + 1 < each.keys.count ( ) ? each.keys [ k + 1 ].time - 1.0 / in.rate : in.duration;
				double frame = base::round ( ( studio::stage_now.mouse.x - plot.x ) / pixels_per_second * static_cast < float > ( in.rate ) );
				double time = base::clamp ( frame / in.rate, earliest, base::most ( latest, earliest ) );
				float lifted = graph_now.low + ( plot.y + plot.h - studio::stage_now.mouse.y ) / plot.h * ( graph_now.high - graph_now.low );

				if ( !graph_now.marked && time == key.time && base::absolute ( lifted - key.value [ c ] ) < ( graph_now.high - graph_now.low ) * 0.01f )
					continue;

				if ( !graph_now.marked ) {
					base::writer label;

					comp::history_mark ( label.add ( "Move " ).add ( each.name.get ( ) ).add ( " keyframe" ).get ( ) );
				}

				graph_now.marked = true;
				key.time = time;
				key.value [ c ] = base::round ( lifted * 10.0f ) / 10.0f;
				comp::project_stamp++;
			}
		}

		target.clip = kept;
		shown++;
	}

	if ( shown == 0 ) {
		studio::pane_hint ( names, chosen->name.get ( ), "No animated properties" );
		studio::pane_hint ( body, "No curves to show", "Keyframe a property to see its curve" );

		return;
	}

	graph_switch ( names );
}