#include "comp/compose/compose.h"
#include "comp/proxy/proxy.h"
#include "comp/scene/scene.h"
#include "comp/look/look.h"
#include "draw/working/working.h"
#include "draw/flow/flow.h"
#include "comp/operators/operators.h"
#include "draw/gpu_blend/gpu_blend.h"
#include "draw/gpu_place/gpu_place.h"
#include "draw/gpu_depth/gpu_depth.h"
#include "draw/gpu_compose/gpu_compose.h"
#include "draw/gpu_mask/gpu_mask.h"
#include "host/gpu/gpu.h"
#include "host/stages/stages.h"
#include "fx/shading/shading.h"
#include "fx/tools/tools.h"
#include "comp/letters/letters.h"
#include "comp/solve/solve.h"
#include "comp/mix/mix.h"
#include "comp/project/project.h"
#include "anim/expressions/run/run.h"
#include "anim/expressions/faults/faults.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

comp::compose_state comp::compose_now;

bool comp::compose_draftable ( const composition& in, bool effects ) {
	for ( const layer& each : in.layers ) {
		bool fixed = each.kind == layer_kind::ADJUSTMENT || each.kind == layer_kind::CAMERA || each.kind == layer_kind::LIGHT || each.deep;

		if ( fixed || ( !effects && !each.effects.empty ( ) ) || !each.masks.empty ( ) || !each.strokes.empty ( ) || !each.pins.empty ( ) || !each.fills.empty ( ) || each.cutout.on )
			return false;
	}

	return true;
}

float comp::compose_draft ( int32_t depth ) {
	if ( depth == 0 )
		return compose_now.draft;

	return depth > 0 && depth < compose_scale_room ? compose_now.scales [ depth ] : 1.0f;
}

float comp::compose_collapse_scale ( const draw::affine& place ) {
	float shown = base::root ( base::absolute ( place.a * place.d - place.b * place.c ) );

	if ( shown <= 0.0f )
		return 1.0f;

	return base::clamp ( shown, compose_collapse_least, compose_collapse_most );
}

int32_t comp::compose_size ( int32_t full, int32_t depth ) {
	float draft = compose_draft ( depth );

	return draft == 1.0f ? full : base::most ( static_cast < int32_t > ( static_cast < float > ( full ) * draft + 0.5f ), 1 );
}

const comp::layer* comp::compose_layer ( const composition& in, uint64_t id ) {
	for ( const layer& each : in.layers )
		if ( each.id == id )
			return &each;

	return nullptr;
}

void comp::layer_value ( const composition& in, const layer& which, const char* name, double time, float* out ) {
	const property* found = layer_property ( which, name );

	if ( found )
		anim::property_value ( in, which, *found, time, out );
}

double comp::layer_source_length ( const layer& which ) {
	if ( which.kind == layer_kind::NESTED ) {
		const composition* inner = project_comp ( which.source );

		return inner ? inner->duration : 0.0;
	}

	const footage* source = which.kind == layer_kind::FOOTAGE || which.kind == layer_kind::AUDIO ? project_footage ( which.source ) : nullptr;

	return source ? footage_length ( *source ) : 0.0;
}

bool comp::layer_time_plain ( const layer& which ) {
	return which.stretch == 100.0 && !which.reversed && !layer_property ( which, "time_remap" );
}

double comp::layer_time ( const composition& in, const layer& which, double time ) {
	const property* remap = layer_property ( which, "time_remap" );
	float mapped [ 4 ] = { };

	if ( remap ) {
		anim::property_value ( in, which, *remap, time, mapped );

		return static_cast < double > ( mapped [ 0 ] );
	}

	double local = ( time - which.start ) * 100.0 / ( which.stretch > 0.0 ? which.stretch : 100.0 );
	double length = which.reversed ? layer_source_length ( which ) : 0.0;

	return which.reversed && length > 0.0 ? length - local : local;
}

draw::affine comp::layer_place ( const composition& in, const layer& which, double time, int32_t depth ) {
	float anchor [ 4 ] = { };
	float position [ 4 ] = { };
	float scale [ 4 ] = { 100.0f, 100.0f, 100.0f, 0.0f };
	float rotation [ 4 ] = { };

	layer_value ( in, which,"anchor", time, anchor );
	layer_value ( in, which,"position", time, position );
	layer_value ( in, which,"scale", time, scale );
	layer_value ( in, which,"rotation", time, rotation );

	if ( which.oriented )
		rotation [ 0 ] += layer_heading ( in, which, time );

	draw::affine made = draw::affine_join ( draw::affine_move ( position [ 0 ], position [ 1 ] ), draw::affine_join ( draw::affine_turn ( rotation [ 0 ] ), draw::affine_join ( draw::affine_scale ( scale [ 0 ] / 100.0f, scale [ 1 ] / 100.0f ), draw::affine_move ( -anchor [ 0 ], -anchor [ 1 ] ) ) ) );
	const layer* parent = which.parent && depth < 64 ? compose_layer ( in, which.parent ) : nullptr;

	if ( parent )
		made = draw::affine_join ( layer_place ( in, *parent, time, depth + 1 ), made );

	return made;
}

bool comp::layer_holds_still ( const composition& in, const layer& which, double time, double span ) {
	if ( which.kind != layer_kind::FOOTAGE || !which.effects.empty ( ) || !which.masks.empty ( ) )
		return false;

	draw::affine first = layer_place ( in, which, time - span * 0.5 );
	draw::affine middle = layer_place ( in, which, time );
	draw::affine last = layer_place ( in, which, time + span * 0.5 );
	float opacity_first = layer_opacity ( in, which, time - span * 0.5 );
	float opacity_last = layer_opacity ( in, which, time + span * 0.5 );

	return first.a == middle.a && first.b == middle.b && first.c == middle.c && first.d == middle.d && first.x == middle.x && first.y == middle.y && last.a == middle.a && last.b == middle.b && last.c == middle.c && last.d == middle.d && last.x == middle.x && last.y == middle.y && opacity_first == opacity_last;
}

float comp::layer_heading ( const composition& in, const layer& which, double time ) {
	double step = 0.5 / ( in.rate > 0.0 ? in.rate : 30.0 );

	for ( int32_t reach = 1; reach <= 64; reach *= 2 ) {
		float before [ 4 ] = { };
		float after [ 4 ] = { };

		layer_value ( in, which, "position", time - step * static_cast < double > ( reach ), before );
		layer_value ( in, which, "position", time + step * static_cast < double > ( reach ), after );

		float dx = after [ 0 ] - before [ 0 ];
		float dy = after [ 1 ] - before [ 1 ];

		if ( dx * dx + dy * dy > 0.0001f )
			return base::angle_of ( dy, dx ) * 180.0f / base::pi;
	}

	return 0.0f;
}

bool comp::layer_drawn ( const composition& in, const layer& which, double time ) {
	bool any_solo = false;

	for ( const layer& each : in.layers )
		if ( each.solo )
			any_solo = true;

	return layer_live ( which, time ) && ( which.picture_until < 0.0 || time < which.picture_until ) && ( !any_solo || which.solo ) && ( !which.guide || layer_guides_now );
}

float comp::layer_opacity ( const composition& in, const layer& which, double time ) {
	float value [ 4 ] = { 100.0f, 0.0f, 0.0f, 0.0f };

	layer_value ( in, which,"opacity", time, value );

	return base::clamp ( value [ 0 ] / 100.0f, 0.0f, 1.0f );
}

bool comp::layer_outline ( const composition& in, const layer& which, double time, draw::outline& out ) {
	draw::outline_clear ( out );

	if ( which.kind == layer_kind::SOLID || which.kind == layer_kind::ADJUSTMENT ) {
		draw::outline_rect ( out, 0.0f, 0.0f, which.width, which.height, 0.0f );

		return true;
	}

	if ( which.kind == layer_kind::SHAPE ) {
		float size [ 4 ] = { which.width, which.height, 0.0f, 0.0f };
		float roundness [ 4 ] = { };
		float points [ 4 ] = { 5.0f, 0.0f, 0.0f, 0.0f };
		float inner [ 4 ] = { 50.0f, 0.0f, 0.0f, 0.0f };

		layer_value ( in, which,"size", time, size );
		layer_value ( in, which,"roundness", time, roundness );
		layer_value ( in, which,"points", time, points );
		layer_value ( in, which,"inner", time, inner );

		if ( size [ 0 ] <= 0.0f || size [ 1 ] <= 0.0f )
			return false;

		if ( which.form.is ( "path" ) ) {
			bezier shape;

			path_at ( which.path, which.path_keys, time, shape );
			bezier_outline ( shape, out );
		} else if ( which.form.is ( "ellipse" ) ) {
			draw::outline_ellipse ( out, 0.0f, 0.0f, size [ 0 ] * 0.5f, size [ 1 ] * 0.5f );
		} else if ( which.form.is ( "star" ) || which.form.is ( "polygon" ) ) {
			draw::outline_star ( out, 0.0f, 0.0f, static_cast < int32_t > ( points [ 0 ] + 0.5f ), size [ 0 ] * 0.5f, which.form.is ( "star" ) ? size [ 0 ] * 0.5f * base::clamp ( inner [ 0 ], 1.0f, 100.0f ) / 100.0f : 0.0f );
		} else {
			draw::outline_rect ( out, -size [ 0 ] * 0.5f, -size [ 1 ] * 0.5f, size [ 0 ], size [ 1 ], roundness [ 0 ] );
		}

		shape_operators ( in, which, time, out );

		for ( const shape_part& each : which.parts ) {
			draw::outline piece;

			part_outline ( each, piece );
			shape_operators ( in, which, time, piece );
			draw::outline_join ( out, piece );
		}

		if ( layer_property ( which, "trim_end" ) ) {
			draw::outline whole;
			float start [ 4 ] = { };
			float end [ 4 ] = { 100.0f, 0.0f, 0.0f, 0.0f };
			float offset [ 4 ] = { };

			layer_value ( in, which, "trim_start", time, start );
			layer_value ( in, which, "trim_end", time, end );
			layer_value ( in, which, "trim_offset", time, offset );
			draw::outline_join ( whole, out );
			draw::outline_trim ( whole, start [ 0 ], end [ 0 ], offset [ 0 ], out );
		}

		if ( layer_property ( which, "repeat_copies" ) ) {
			draw::outline one;
			float copies [ 4 ] = { 1.0f, 0.0f, 0.0f, 0.0f };
			float shift [ 4 ] = { };
			float turn [ 4 ] = { };
			float grow [ 4 ] = { 100.0f, 0.0f, 0.0f, 0.0f };

			layer_value ( in, which, "repeat_copies", time, copies );
			layer_value ( in, which, "repeat_offset", time, shift );
			layer_value ( in, which, "repeat_rotation", time, turn );
			layer_value ( in, which, "repeat_scale", time, grow );
			draw::outline_join ( one, out );

			int32_t count = base::clamp ( static_cast < int32_t > ( copies [ 0 ] + 0.5f ), 1, 500 );

			for ( int32_t copy = 1; copy < count; copy++ ) {
				float step = static_cast < float > ( copy );
				float angle = turn [ 0 ] * step * base::pi / 180.0f;
				float size = base::power ( base::most ( grow [ 0 ], 0.01f ) / 100.0f, step );
				float turn_x = base::cosine ( angle ) * size;
				float turn_y = base::sine ( angle ) * size;
				int32_t shift_at = out.xs.count ( );

				for ( int32_t i = 0; i < one.xs.count ( ); i++ )
					draw::outline_point ( out, one.xs [ i ] * turn_x - one.ys [ i ] * turn_y + shift [ 0 ] * step, one.xs [ i ] * turn_y + one.ys [ i ] * turn_x + shift [ 1 ] * step );

				for ( int32_t i = 0; i < one.ends.count ( ); i++ ) {
					out.ends.push ( one.ends [ i ] + shift_at );
					out.open.push ( one.open [ i ] );
				}
			}
		}

		return true;
	}

	if ( which.kind == layer_kind::TEXT ) {
		letters_style style;

		text_style ( in, which, time, style );
		base::text words;

		text_words ( in, which, time, words );
		letters_outline ( words.get ( ), style, out );

		return !out.ends.empty ( );
	}

	return false;
}

void comp::text_style ( const composition& in, const layer& which, double time, letters_style& style ) {
	text_style_plain ( in, which, time, style );

	anim::text_override over;
	base::text words;

	if ( which.words_expression.empty ( ) || !anim::expression_words ( in, which, time, words, over ) || !over.active )
		return;

	if ( over.sized )
		style.size = over.size;

	if ( over.tracked )
		style.tracking = over.tracking;

	if ( over.spaced )
		style.leading = over.leading;

	if ( over.bolded )
		style.bold = over.bold;

	if ( over.lined )
		style.underline = over.underline;

	if ( !over.font.empty ( ) && !over.font.is ( which.font.get ( ) ? which.font.get ( ) : "" ) )
		style.font = anim::engine_font ( over.font.get ( ) );

	if ( !over.justify.empty ( ) && letters_align_find ( over.justify.get ( ) ) >= 0 )
		style.align = letters_align_find ( over.justify.get ( ) );
}

void comp::text_style_plain ( const composition& in, const layer& which, double time, letters_style& style ) {
	float size [ 4 ] = { 72.0f, 0.0f, 0.0f, 0.0f };
	float tracking [ 4 ] = { };
	float leading [ 4 ] = { 120.0f, 0.0f, 0.0f, 0.0f };

	layer_value ( in, which, "font_size", time, size );
	layer_value ( in, which, "tracking", time, tracking );
	layer_value ( in, which, "leading", time, leading );
	style.size = size [ 0 ];
	style.tracking = tracking [ 0 ];
	style.leading = leading [ 0 ];
	style.align = letters_align_find ( which.align.get ( ) ) >= 0 ? letters_align_find ( which.align.get ( ) ) : 1;
	style.indent_left = which.paragraph [ 0 ];
	style.indent_right = which.paragraph [ 1 ];
	style.indent_first = which.paragraph [ 2 ];
	style.space_before = which.paragraph [ 3 ];
	style.space_after = which.paragraph [ 4 ];
	style.bold = which.bold;
	style.underline = which.underline;
	style.font = which.font.get ( );
	style.font_style = which.font_style.get ( );
	style.unit = which.range_unit.is ( "words" ) ? 1 : which.range_unit.is ( "lines" ) ? 2 : 0;
	style.box_width = which.box_width;
	style.box_height = which.box_height;

	if ( layer_property ( which, "range_start" ) ) {
		float start [ 4 ] = { };
		float end [ 4 ] = { 100.0f, 0.0f, 0.0f, 0.0f };
		float soft [ 4 ] = { };
		float shift [ 4 ] = { };
		float grow [ 4 ] = { 100.0f, 0.0f, 0.0f, 0.0f };
		float turn [ 4 ] = { };

		layer_value ( in, which, "range_start", time, start );
		layer_value ( in, which, "range_end", time, end );
		layer_value ( in, which, "range_soft", time, soft );
		layer_value ( in, which, "char_offset", time, shift );
		layer_value ( in, which, "char_scale", time, grow );
		layer_value ( in, which, "char_rotation", time, turn );
		style.lively = true;
		style.range_start = start [ 0 ];
		style.range_end = end [ 0 ];
		style.range_soft = soft [ 0 ];
		style.shift_x = shift [ 0 ];
		style.shift_y = shift [ 1 ];
		style.grow = base::most ( grow [ 0 ], 0.0f );
		style.turn = turn [ 0 ];
	}
}

void comp::shape_operators ( const composition& in, const layer& which, double time, draw::outline& path ) {
	float offset [ 4 ] = { };
	float zig [ 4 ] = { };
	float ridges [ 4 ] = { 5.0f, 0.0f, 0.0f, 0.0f };
	float twist [ 4 ] = { };
	float wiggle [ 4 ] = { };
	float detail [ 4 ] = { 2.0f, 0.0f, 0.0f, 0.0f };

	if ( !layer_property ( which, "offset_path" ) && !layer_property ( which, "zig_size" ) && !layer_property ( which, "twist" ) && !layer_property ( which, "wiggle_size" ) )
		return;

	layer_value ( in, which, "offset_path", time, offset );
	layer_value ( in, which, "zig_size", time, zig );
	layer_value ( in, which, "zig_ridges", time, ridges );
	layer_value ( in, which, "twist", time, twist );
	layer_value ( in, which, "wiggle_size", time, wiggle );
	layer_value ( in, which, "wiggle_detail", time, detail );

	if ( offset [ 0 ] != 0.0f )
		path_offset ( path, offset [ 0 ] );

	if ( zig [ 0 ] != 0.0f )
		path_zigzag ( path, zig [ 0 ], static_cast < int32_t > ( base::clamp ( ridges [ 0 ], 1.0f, 100.0f ) + 0.5f ) );

	if ( twist [ 0 ] != 0.0f )
		path_twist ( path, twist [ 0 ] );

	if ( wiggle [ 0 ] != 0.0f )
		path_wiggle ( path, wiggle [ 0 ], detail [ 0 ], time, static_cast < uint32_t > ( which.id ) );
}

void comp::shape_cover ( const composition& in, const layer& which, double time, const draw::affine& place, int32_t width, int32_t height, draw::cover& out ) {
	draw::outline main;
	layer bare = which;

	bare.parts.clear ( );
	layer_outline ( in, bare, time, main );
	draw::outline_place ( main, place );
	draw::outline_cover ( main, width, height, out );

	for ( const shape_part& each : which.parts ) {
		draw::outline piece;
		draw::cover covered;

		part_outline ( each, piece );
		shape_operators ( in, which, time, piece );
		draw::outline_place ( piece, place );
		draw::outline_cover ( piece, width, height, covered );
		cover_merge ( out, covered, base::most ( merge_find ( each.merge.get ( ) ), 0 ) );
	}
}

bool comp::layer_inner_expressions ( const layer& which ) {
	for ( const effect& each : which.effects )
		for ( const property& one : each.properties )
			if ( !one.expression.empty ( ) )
				return true;

	for ( const mask& each : which.masks )
		for ( const property& one : each.properties )
			if ( !one.expression.empty ( ) )
				return true;

	return false;
}

void comp::layer_bake_inner ( const composition& in, layer& into, double time, int32_t depth ) {
	const layer kept = into;

	for ( int32_t e = 0; e < into.effects.count ( ); e++ ) {
		for ( int32_t p = 0; p < into.effects [ e ].properties.count ( ); p++ ) {
			property& one = into.effects [ e ].properties [ p ];
			float value [ 4 ] = { };

			if ( one.expression.empty ( ) )
				continue;

			anim::property_value ( in, kept, kept.effects [ e ].properties [ p ], time, value, depth + 1 );
			one.keys.clear ( );
			one.expression = base::text ( "" );
			property_set ( one, value );
		}
	}

	for ( int32_t m = 0; m < into.masks.count ( ); m++ ) {
		for ( int32_t p = 0; p < into.masks [ m ].properties.count ( ); p++ ) {
			property& one = into.masks [ m ].properties [ p ];
			float value [ 4 ] = { };

			if ( one.expression.empty ( ) )
				continue;

			anim::property_value ( in, kept, kept.masks [ m ].properties [ p ], time, value, depth + 1 );
			one.keys.clear ( );
			one.expression = base::text ( "" );
			property_set ( one, value );
		}
	}
}

void comp::text_words ( const composition& in, const layer& which, double time, base::text& out ) {
	anim::text_override over;

	if ( which.words_expression.empty ( ) ) {
		out = which.words;

		return;
	}

	anim::expression_words ( in, which, time, out, over );
}

void comp::text_paint ( const composition& in, const layer& which, double time, float* fill, float* stroke, float* stroke_width ) {
	anim::text_override over;
	base::text words;

	if ( which.kind != layer_kind::TEXT || which.words_expression.empty ( ) || !anim::expression_words ( in, which, time, words, over ) || !over.active )
		return;

	for ( int32_t i = 0; i < 3; i++ ) {
		if ( over.filled )
			fill [ i ] = over.fill [ i ];

		if ( over.stroked )
			stroke [ i ] = over.stroke [ i ];
	}

	if ( over.widened )
		stroke_width [ 0 ] = over.stroke_width;

	if ( over.fill_off )
		fill [ 3 ] = 0.0f;

	if ( over.stroke_off )
		stroke_width [ 0 ] = 0.0f;
}

bool comp::text_pieced ( const layer& which ) {
	return which.kind == layer_kind::TEXT && ( layer_property ( which, "char_opacity" ) || layer_property ( which, "char_fill" ) );
}

void comp::cover_ink ( const draw::cover& covered, draw::box& ink ) {
	draw::box_add ( ink, covered.x, covered.y, covered.x + covered.width, covered.y + covered.height );
}

int32_t comp::compose_slot ( const draw::canvas& picture ) {
	for ( int32_t i = 0; i < 16; i++ )
		if ( &picture == &compose_now.pictures [ i ] )
			return i;

	return -1;
}

void comp::layer_inked ( const draw::canvas& picture, int32_t slot, const draw::box& mark, draw::box* ink ) {
	if ( slot >= 0 ) {
		compose_trace& trace = compose_now.traces [ slot ];

		trace.data = picture.rgba.data ( );
		trace.width = picture.width;
		trace.height = picture.height;
		trace.ink = mark;
	}

	if ( ink )
		*ink = mark;
}

void comp::text_letters_draw ( const composition& in, const layer& which, double time, const draw::affine& place, draw::canvas& picture, uint32_t seed, draw::box& ink ) {
	letters_style style;
	draw::outline letters;
	base::list < int32_t > ends;
	base::list < float > weights;
	float fill [ 4 ] = { which.color [ 0 ], which.color [ 1 ], which.color [ 2 ], which.color [ 3 ] };
	float tint [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	float faded [ 4 ] = { 100.0f, 0.0f, 0.0f, 0.0f };
	float stroke [ 4 ] = { };
	float stroke_width [ 4 ] = { };
	bool tinted = layer_property ( which, "char_fill" ) != nullptr;

	text_style ( in, which, time, style );
	base::text words;

	text_words ( in, which, time, words );
	letters_outline ( words.get ( ), style, letters, &ends, &weights );
	layer_value ( in, which, "fill", time, fill );
	layer_value ( in, which, "char_fill", time, tint );
	layer_value ( in, which, "char_opacity", time, faded );
	layer_value ( in, which, "stroke", time, stroke );
	layer_value ( in, which, "stroke_width", time, stroke_width );
	text_paint ( in, which, time, fill, stroke, stroke_width );

	for ( int32_t i = 0; i < ends.count ( ); i++ ) {
		draw::outline part;
		draw::outline edge;
		draw::cover covered;
		float weight = weights [ i ];
		float alpha = 1.0f + ( base::clamp ( faded [ 0 ] / 100.0f, 0.0f, 1.0f ) - 1.0f ) * weight;
		float color [ 4 ];
		float line [ 4 ] = { stroke [ 0 ], stroke [ 1 ], stroke [ 2 ], stroke [ 3 ] * alpha };

		draw::outline_rings ( letters, i > 0 ? ends [ i - 1 ] : 0, ends [ i ], part );

		if ( part.ends.empty ( ) || alpha <= 0.0f )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			color [ c ] = tinted ? fill [ c ] + ( tint [ c ] - fill [ c ] ) * weight : fill [ c ];

		color [ 3 ] = fill [ 3 ] * alpha;

		if ( stroke_width [ 0 ] > 0.0f && stroke [ 3 ] > 0.0f )
			draw::outline_stroke ( part, stroke_width [ 0 ], edge );

		draw::outline_place ( part, place );
		draw::outline_place ( edge, place );

		if ( which.caption && !edge.ends.empty ( ) ) {
			draw::outline_cover_union ( edge, picture.width, picture.height, covered );
			draw::canvas_cover ( picture, covered, line, 1.0f, draw::blend_mode::NORMAL, seed );
			cover_ink ( covered, ink );
		}

		draw::outline_cover ( part, picture.width, picture.height, covered );
		draw::canvas_cover ( picture, covered, color, 1.0f, draw::blend_mode::NORMAL, seed );
		cover_ink ( covered, ink );

		if ( !which.caption && !edge.ends.empty ( ) ) {
			draw::outline_cover_union ( edge, picture.width, picture.height, covered );
			draw::canvas_cover ( picture, covered, line, 1.0f, draw::blend_mode::NORMAL, seed );
			cover_ink ( covered, ink );
		}
	}
}

bool comp::layer_vector ( const layer& which ) {
	return which.kind == layer_kind::SOLID || which.kind == layer_kind::SHAPE || which.kind == layer_kind::TEXT;
}

bool comp::layer_masks_gpu ( const layer& which, double time, const draw::affine& place, draw::canvas& picture ) {
	draw::canvas total;
	bool first = true;

	for ( const mask& each : which.masks )
		if ( !each.mode.is ( "none" ) && ( mask_value ( each, "expansion", time ) != 0.0f || mask_value ( each, "feather", time ) > 0.0f || ( !each.point_feather.empty ( ) && each.form.is ( "path" ) ) ) )
			return false;

	if ( !draw::gpu_mask_built ( ) )
		return false;

	for ( const mask& each : which.masks ) {
		draw::outline shape;
		float strength = base::clamp ( mask_value ( each, "opacity", time ) / 100.0f, 0.0f, 1.0f );
		int32_t mode = 6;

		if ( each.mode.is ( "none" ) )
			continue;

		for ( int32_t m = 0; m < mask_mode_count; m++ )
			if ( each.mode.is ( mask_modes [ m ] ) )
				mode = m;

		if ( first ) {
			float start = each.mode.is ( "subtract" ) || each.mode.is ( "intersect" ) || each.mode.is ( "darken" ) ? 1.0f : 0.0f;
			float fill [ 4 ] = { start, start, start, start };

			draw::canvas_size ( total, picture.width, picture.height );
			draw::canvas_clear ( total, fill );
			first = false;
		}

		mask_outline ( each, time, shape );
		draw::outline_place ( shape, place );

		if ( !draw::gpu_mask_cover ( total, shape, mode, strength, each.inverted ) )
			return false;
	}

	return first || draw::gpu_mask_apply ( picture, total );
}

void comp::layer_masks ( const layer& which, double time, const draw::affine& place, draw::canvas& picture ) {
	base::list < float > total;
	base::list < float > one;
	int32_t count = picture.width * picture.height;
	bool first = true;

	if ( fx::shading_now.device == fx::render_device::GPU && layer_masks_gpu ( which, time, place, picture ) )
		return;

	draw::gpu_settle ( picture );

	for ( const mask& each : which.masks ) {
		draw::outline shape;
		draw::outline edge;
		draw::cover covered;
		float expansion = mask_value ( each, "expansion", time );
		float feather = mask_value ( each, "feather", time );
		float strength = base::clamp ( mask_value ( each, "opacity", time ) / 100.0f, 0.0f, 1.0f );

		if ( each.mode.is ( "none" ) )
			continue;

		mask_outline ( each, time, shape );

		if ( expansion != 0.0f )
			draw::outline_stroke ( shape, base::absolute ( expansion ) * 2.0f, edge );

		draw::outline_place ( shape, place );
		draw::outline_place ( edge, place );
		draw::outline_cover ( shape, picture.width, picture.height, covered );
		one.clear ( );
		one.resize ( count );

		for ( int32_t y = 0; y < covered.height; y++ )
			for ( int32_t x = 0; x < covered.width; x++ )
				one [ ( covered.y + y ) * picture.width + covered.x + x ] = covered.alpha [ y * covered.width + x ];

		if ( expansion != 0.0f ) {
			draw::outline_cover_union ( edge, picture.width, picture.height, covered );

			for ( int32_t y = 0; y < covered.height; y++ ) {
				for ( int32_t x = 0; x < covered.width; x++ ) {
					float& spot = one [ ( covered.y + y ) * picture.width + covered.x + x ];
					float band = covered.alpha [ y * covered.width + x ];

					spot = expansion > 0.0f ? base::most ( spot, band ) : spot * ( 1.0f - band );
				}
			}
		}

		if ( !each.point_feather.empty ( ) && each.form.is ( "path" ) )
			mask_feather_cover ( each, time, place, picture.width, picture.height, one );

		if ( feather > 0.0f )
			draw::blur_alpha ( one, picture.width, picture.height, feather );

		if ( first ) {
			float start = each.mode.is ( "subtract" ) || each.mode.is ( "intersect" ) || each.mode.is ( "darken" ) ? 1.0f : 0.0f;

			total.resize ( count );

			for ( int32_t i = 0; i < count; i++ )
				total [ i ] = start;

			first = false;
		}

		for ( int32_t i = 0; i < count; i++ ) {
			float now = ( each.inverted ? 1.0f - one [ i ] : one [ i ] ) * strength;

			total [ i ] = mask_combine ( each.mode.get ( ), total [ i ], now );
		}
	}

	if ( first )
		return;

	for ( int32_t i = 0; i < count; i++ ) {
		float keep = base::clamp ( total [ i ], 0.0f, 1.0f );
		float* pixel = picture.rgba.data ( ) + i * 4;

		pixel [ 0 ] *= keep;
		pixel [ 1 ] *= keep;
		pixel [ 2 ] *= keep;
		pixel [ 3 ] *= keep;
	}
}

void comp::layer_matte ( const composition& in, const layer& which, double time, draw::canvas& picture, int32_t depth ) {
	const layer* source = compose_layer ( in, which.matte );
	draw::canvas shape;
	bool luma = which.matte_mode.is ( "luma" ) || which.matte_mode.is ( "luma_inverted" );
	bool inverted = which.matte_mode.is ( "alpha_inverted" ) || which.matte_mode.is ( "luma_inverted" );

	if ( !source || source == &which || depth >= compose_depth )
		return;

	layer_picture ( in, *source, time, shape, depth + 1 );

	float strength = layer_opacity ( in, *source, time );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		const float* from = shape.rgba.data ( ) + i * 4;
		float* pixel = picture.rgba.data ( ) + i * 4;
		float amount = ( luma ? draw::blend_luma ( from ) : from [ 3 ] ) * strength;
		float keep = base::clamp ( inverted ? 1.0f - amount : amount, 0.0f, 1.0f );

		pixel [ 0 ] *= keep;
		pixel [ 1 ] *= keep;
		pixel [ 2 ] *= keep;
		pixel [ 3 ] *= keep;
	}
}

bool comp::layer_fetch_other ( const void* from, int32_t id, double time, draw::canvas& out ) {
	const layer_fetching* fetching = static_cast < const layer_fetching* > ( from );

	if ( !fetching || !fetching->in || !fetching->which || fetching->depth >= compose_depth || id < 1 )
		return false;

	const layer* other = compose_layer ( *fetching->in, static_cast < uint64_t > ( id ) );

	if ( !other )
		return false;

	if ( other == fetching->which )
		return layer_fetch ( from, time, out );

	layer_picture ( *fetching->in, *other, base::clamp ( time, 0.0, fetching->in->duration ), out, fetching->depth + 1 );

	return true;
}

bool comp::layer_fetch_mask ( const void* from, int32_t index, double time, draw::outline& out ) {
	const layer_fetching* fetching = static_cast < const layer_fetching* > ( from );

	draw::outline_clear ( out );

	if ( !fetching || !fetching->in || !fetching->which || index < 1 || index > fetching->which->masks.count ( ) )
		return false;

	mask_outline ( fetching->which->masks [ index - 1 ], time, out );
	draw::outline_place ( out, layer_place ( *fetching->in, *fetching->which, time ) );

	return out.xs.count ( ) > 1;
}

bool comp::layer_fetch_sound ( const void* from, double start, double end, base::list < float >& out ) {
	const layer_fetching* fetching = static_cast < const layer_fetching* > ( from );
	media::sound mixed;

	out.clear ( );

	if ( !fetching || !fetching->in || end <= start || fetching->depth >= compose_depth )
		return false;

	mix_range ( *fetching->in, start, end, mixed, fetching->depth + 1 );

	int32_t frames = media::sound_frames ( mixed );

	for ( int32_t i = 0; i < frames; i++ ) {
		float sum = 0.0f;

		for ( int32_t c = 0; c < mixed.channels; c++ )
			sum += mixed.samples [ i * mixed.channels + c ];

		out.push ( sum / static_cast < float > ( base::most ( mixed.channels, 1 ) ) );
	}

	return !out.empty ( );
}

void comp::layer_puppet ( const composition& in, const layer& which, double time, const draw::affine& place, draw::canvas& picture ) {
	float rest [ puppet_most * 2 ] = { };
	float now [ puppet_most * 2 ] = { };
	int32_t pins = base::least ( which.pins.count ( ), puppet_most );
	bool centered = which.kind == layer_kind::SHAPE || which.kind == layer_kind::TEXT;
	puppet_shape shape;

	for ( int32_t i = 0; i < pins; i++ ) {
		float value [ 4 ] = { which.pins [ i ].rest [ 0 ], which.pins [ i ].rest [ 1 ], 0.0f, 0.0f };

		layer_value ( in, which, which.pins [ i ].name.get ( ), time, value );
		rest [ i * 2 ] = which.pins [ i ].rest [ 0 ];
		rest [ i * 2 + 1 ] = which.pins [ i ].rest [ 1 ];
		now [ i * 2 ] = value [ 0 ];
		now [ i * 2 + 1 ] = value [ 1 ];
	}

	shape.wide = which.width;
	shape.tall = which.height;
	shape.left = centered ? -which.width * 0.5f : 0.0f;
	shape.top = centered ? -which.height * 0.5f : 0.0f;

	float cell = base::most ( base::most ( which.width, which.height ) / 48.0f, 4.0f );

	shape.across = base::clamp ( static_cast < int32_t > ( base::ceil ( which.width / cell ) ), 1, 128 );
	shape.down = base::clamp ( static_cast < int32_t > ( base::ceil ( which.height / cell ) ), 1, 128 );
	puppet_warp ( rest, now, pins, shape, place, picture );
}

void comp::layer_fill_time ( const composition& in, const layer& which, const fill& each, const base::list < float >& cover, int32_t depth, draw::canvas& filled ) {
	int32_t width = filled.width;
	int32_t left = width;
	int32_t right = -1;
	int32_t top = filled.height;
	int32_t bottom = -1;
	int32_t count = base::clamp ( each.samples, 3, 31 );
	double start = base::clamp ( each.from, 0.0, in.duration );
	double end = each.to < 0.0 ? in.duration : base::clamp ( each.to, start, in.duration );
	layer plain = which;
	base::list < float > stack;
	float values [ 32 ];

	for ( int32_t i = 0; i < cover.count ( ); i++ ) {
		if ( cover [ i ] <= 0.0f )
			continue;

		left = base::least ( left, i % width );
		right = base::most ( right, i % width );
		top = base::least ( top, i / width );
		bottom = base::most ( bottom, i / width );
	}

	if ( right < left || bottom < top )
		return;

	int32_t span_x = right - left + 1;
	int32_t span_y = bottom - top + 1;

	plain.fills.clear ( );
	plain.cutout = roto { };
	stack.resize ( count * span_x * span_y * 4 );

	for ( int32_t k = 0; k < count; k++ ) {
		draw::canvas frame;
		double at = start + ( end - start ) * static_cast < double > ( k ) / static_cast < double > ( count - 1 );

		layer_picture ( in, plain, at, frame, depth + 1, 0 );

		for ( int32_t y = 0; y < span_y; y++ )
			for ( int32_t x = 0; x < span_x; x++ )
				for ( int32_t c = 0; c < 4; c++ )
					stack [ ( ( k * span_y + y ) * span_x + x ) * 4 + c ] = frame.rgba [ ( ( top + y ) * width + left + x ) * 4 + c ];
	}

	for ( int32_t y = 0; y < span_y; y++ ) {
		for ( int32_t x = 0; x < span_x; x++ ) {
			int32_t at = ( top + y ) * width + left + x;

			if ( cover [ at ] <= 0.0f )
				continue;

			for ( int32_t c = 0; c < 4; c++ ) {
				for ( int32_t k = 0; k < count; k++ )
					values [ k ] = stack [ ( ( k * span_y + y ) * span_x + x ) * 4 + c ];

				filled.rgba [ at * 4 + c ] = fill_middle ( values, count );
			}
		}
	}
}

void comp::layer_fills ( const composition& in, const layer& which, double time, const draw::affine& place, draw::canvas& picture, int32_t depth ) {
	for ( const fill& each : which.fills ) {
		base::list < float > cover;
		draw::canvas filled = picture;

		if ( time < each.from || ( each.to >= 0.0 && time > each.to ) )
			continue;

		fill_cover ( each, place, picture.width, picture.height, cover );

		if ( each.method == fill_method::TIME && depth + 1 < compose_depth )
			layer_fill_time ( in, which, each, cover, depth, filled );
		else
			fill_edges ( filled, cover );

		if ( each.soften > 0.25f ) {
			draw::canvas soft;

			draw::canvas_size ( soft, picture.width, picture.height );

			for ( int32_t i = 0; i < cover.count ( ); i++ )
				for ( int32_t c = 0; c < 4; c++ )
					soft.rgba [ i * 4 + c ] = cover [ i ];

			fx::blur_canvas ( soft, each.soften, each.soften );

			for ( int32_t i = 0; i < cover.count ( ); i++ )
				cover [ i ] = base::most ( cover [ i ] > 0.5f ? 1.0f : 0.0f, soft.rgba [ i * 4 ] );
		}

		for ( int32_t i = 0; i < cover.count ( ); i++ )
			for ( int32_t c = 0; c < 4; c++ )
				picture.rgba [ i * 4 + c ] = base::mix ( picture.rgba [ i * 4 + c ], filled.rgba [ i * 4 + c ], cover [ i ] );
	}
}

bool comp::layer_fetch ( const void* from, double time, draw::canvas& out ) {
	const layer_fetching* fetching = static_cast < const layer_fetching* > ( from );

	if ( !fetching || !fetching->in || !fetching->which || fetching->depth >= compose_depth )
		return false;

	layer_picture ( *fetching->in, *fetching->which, base::clamp ( time, 0.0, fetching->in->duration ), out, fetching->depth + 1, fetching->upto );

	return true;
}

bool comp::layer_fetch_source ( const void* from, double time, draw::canvas& out ) {
	const layer_fetching* fetching = static_cast < const layer_fetching* > ( from );

	if ( !fetching || !fetching->in || !fetching->which || fetching->depth >= compose_depth )
		return false;

	layer_picture ( *fetching->in, *fetching->which, base::clamp ( time, 0.0, fetching->in->duration ), out, fetching->depth + 1, 0 );

	return true;
}

bool comp::layer_fetch_setting ( const void* from, int32_t setting, double time, float* out ) {
	const layer_fetching* fetching = static_cast < const layer_fetching* > ( from );

	if ( !fetching || !fetching->which || fetching->upto < 0 || fetching->upto >= fetching->which->effects.count ( ) )
		return false;

	const effect& made = fetching->which->effects [ fetching->upto ];
	const fx::kind* known = fx::catalog_find ( made.kind.get ( ) );

	if ( !known || setting < 0 || setting >= known->param_count )
		return false;

	const fx::param& wanted = known->params [ setting ];

	for ( int32_t c = 0; c < 4; c++ )
		out [ c ] = wanted.start [ c ];

	for ( const property& each : made.properties )
		if ( each.name.is ( wanted.name ) )
			property_at ( each, time, out );

	if ( wanted.size == 1 )
		out [ 0 ] = base::clamp ( out [ 0 ], wanted.low, wanted.high );

	for ( int32_t c = 0; wanted.pixels && c < wanted.size; c++ )
		out [ c ] *= compose_draft ( fetching->depth );

	if ( wanted.tint )
		draw::working_param ( out );

	return true;
}

bool comp::layer_fetch_words ( const void* from, int32_t id, double time, char* out, int32_t room ) {
	const layer_fetching* fetching = static_cast < const layer_fetching* > ( from );

	if ( !fetching || !fetching->in || !fetching->which || room < 1 )
		return false;

	const layer* other = id < 1 ? fetching->which : compose_layer ( *fetching->in, static_cast < uint64_t > ( id ) );

	if ( !other || other->kind != layer_kind::TEXT )
		return false;

	base::text words;
	int32_t at = 0;

	text_words ( *fetching->in, *other, time, words );

	for ( const char* letter = words.get ( ); letter && *letter && at + 1 < room; letter++ )
		out [ at++ ] = *letter;

	out [ at ] = 0;

	return true;
}

void comp::layer_picture ( const composition& in, const layer& which, double time, draw::canvas& picture, int32_t depth, int32_t upto, draw::box* ink ) {
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	draw::affine place = layer_place ( in, which, time );
	uint32_t seed = static_cast < uint32_t > ( which.id );
	bool framed = layer_flat_now && flat_frame_now.on;
	int32_t slot = compose_slot ( picture );
	draw::box mark;

	if ( framed )
		place = draw::affine_join ( draw::affine_scale ( flat_frame_now.scale, flat_frame_now.scale ), draw::affine_join ( draw::affine_move ( -flat_frame_now.origin [ 0 ], -flat_frame_now.origin [ 1 ] ), place ) );
	else if ( compose_draft ( depth ) != 1.0f )
		place = draw::affine_join ( draw::affine_scale ( compose_draft ( depth ), compose_draft ( depth ) ), place );

	host::stage_begin ( host::stage::DRAW );
	draw::canvas_size ( picture, framed ? flat_frame_now.width : compose_size ( in.width, depth ), framed ? flat_frame_now.height : compose_size ( in.height, depth ) );

	bool traced = slot >= 0 && compose_now.traces [ slot ].data == picture.rgba.data ( ) && compose_now.traces [ slot ].width == picture.width && compose_now.traces [ slot ].height == picture.height && !compose_now.traces [ slot ].ink.whole;

	if ( traced )
		draw::canvas_wipe ( picture, compose_now.traces [ slot ].ink );
	else
		draw::canvas_clear ( picture, clear );

	if ( slot >= 0 )
		compose_now.traces [ slot ].data = nullptr;

	if ( text_pieced ( which ) ) {
		text_letters_draw ( in, which, time, place, picture, seed, mark );
	} else if ( layer_vector ( which ) || which.kind == layer_kind::ADJUSTMENT ) {
		draw::outline shape;
		draw::outline edge;
		draw::cover covered;
		float fill [ 4 ] = { which.color [ 0 ], which.color [ 1 ], which.color [ 2 ], which.color [ 3 ] };
		float stroke [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		float stroke_width [ 4 ] = { };

		if ( !layer_outline ( in, which, time, shape ) ) {
			host::stage_end ( );
			layer_inked ( picture, slot, mark, ink );

			return;
		}

		layer_value ( in, which,"fill", time, fill );
		layer_value ( in, which,"stroke", time, stroke );
		layer_value ( in, which,"stroke_width", time, stroke_width );
		text_paint ( in, which, time, fill, stroke, stroke_width );

		if ( stroke_width [ 0 ] > 0.0f && stroke [ 3 ] > 0.0f )
			draw::outline_stroke ( shape, stroke_width [ 0 ], edge );

		draw::outline_place ( shape, place );
		draw::outline_place ( edge, place );
		if ( which.caption ) {
			draw::outline_cover_union ( edge, picture.width, picture.height, covered );
			draw::canvas_cover ( picture, covered, stroke, 1.0f, draw::blend_mode::NORMAL, seed );
			cover_ink ( covered, mark );
		}

		if ( which.parts.empty ( ) )
			draw::outline_cover ( shape, picture.width, picture.height, covered );
		else
			shape_cover ( in, which, time, place, picture.width, picture.height, covered );

		if ( which.draft )
			draw::cover_harden ( covered );

		draw::canvas_cover ( picture, covered, fill, 1.0f, draw::blend_mode::NORMAL, seed );
		cover_ink ( covered, mark );

		if ( !which.caption ) {
			draw::outline_cover_union ( edge, picture.width, picture.height, covered );
			draw::canvas_cover ( picture, covered, stroke, 1.0f, draw::blend_mode::NORMAL, seed );
			cover_ink ( covered, mark );
		}
	} else {
		mark.whole = true;
	}

	if ( which.kind == layer_kind::FOOTAGE ) {
		const footage* source = project_footage ( which.source );

		double at = layer_time ( in, which, time );
		double exact = source ? base::most ( at, 0.0 ) * source->film.rate : 0.0;
		int32_t whole = static_cast < int32_t > ( exact + 0.0001 );
		float part = static_cast < float > ( exact - static_cast < double > ( whole ) );

		if ( source && !source->missing && in.blend_on && ( which.blended || which.flowed ) && part > 0.01f && whole + 1 < source->film.frames.count ( ) ) {
			draw::canvas mixed;
			const draw::canvas& first = footage_frame ( *source, at );

			mixed.width = first.width;
			mixed.height = first.height;
			mixed.rgba = first.rgba;

			const draw::canvas& second = footage_frame ( *source, ( static_cast < double > ( whole ) + 1.5 ) / source->film.rate );

			if ( which.flowed && second.width == mixed.width && second.height == mixed.height ) {
				draw::canvas earlier;
				draw::flow_field field;

				earlier.width = mixed.width;
				earlier.height = mixed.height;
				earlier.rgba = static_cast < base::list < float >&& > ( mixed.rgba );
				draw::flow_estimate ( earlier, second, field );
				draw::flow_blend ( earlier, second, field, part, mixed );
			} else {
				for ( int32_t i = 0; i < mixed.rgba.count ( ) && i < second.rgba.count ( ); i++ )
					mixed.rgba [ i ] = base::mix ( mixed.rgba [ i ], second.rgba [ i ], part );
			}

			if ( fx::shading_now.device != fx::render_device::GPU || !draw::gpu_place ( picture, mixed, place ) )
				draw::canvas_place ( picture, mixed, place );
		} else if ( source && !source->missing ) {
			const draw::canvas* frame = footage_proxies_now ? footage_proxy_frame ( *source, at ) : nullptr;
			draw::affine spot = place;

			if ( !frame && compose_draft ( depth ) <= 0.5f )
				frame = footage_half_frame ( *source, at );

			if ( frame && frame->width > 0 )
				spot = draw::affine_join ( place, draw::affine_scale ( static_cast < float > ( source->film.width ) / static_cast < float > ( frame->width ), static_cast < float > ( source->film.height ) / static_cast < float > ( frame->height ) ) );
			else
				frame = &footage_frame ( *source, at );

			if ( fx::shading_now.device != fx::render_device::GPU || !draw::gpu_place ( picture, *frame, spot ) )
				draw::canvas_place ( picture, *frame, spot );
		}
	}

	if ( which.kind == layer_kind::NESTED ) {
		const composition* inner = project_comp ( which.source );
		draw::canvas frame;

		if ( inner && inner != &in && depth < compose_depth ) {
			bool guides = layer_guides_now;
			float factor = which.collapsed ? compose_collapse_scale ( place ) : 1.0f;
			float kept_scale = depth + 1 < compose_scale_room ? compose_now.scales [ depth + 1 ] : 1.0f;
			draw::affine spot = factor != 1.0f ? draw::affine_join ( place, draw::affine_scale ( 1.0f / factor, 1.0f / factor ) ) : place;

			if ( depth + 1 < compose_scale_room )
				compose_now.scales [ depth + 1 ] = factor;

			layer_guides_now = false;
			compose_frame ( *inner, base::clamp ( layer_time ( in, which, time ), 0.0, inner->duration ), frame, depth + 1, false );
			layer_guides_now = guides;

			if ( depth + 1 < compose_scale_room )
				compose_now.scales [ depth + 1 ] = kept_scale;

			if ( fx::shading_now.device != fx::render_device::GPU || !draw::gpu_place ( picture, frame, spot ) )
				draw::canvas_place ( picture, frame, spot );
		}
	}

	layer baked;
	const layer* inner = &which;

	if ( layer_inner_expressions ( which ) ) {
		baked = which;
		layer_bake_inner ( in, baked, time, depth );
		inner = &baked;
	}

	if ( ink && slot >= 0 && fx::shading_now.device == fx::render_device::GPU && host::gpu_now.ready && ( !which.masks.empty ( ) || !which.effects.empty ( ) ) )
		draw::gpu_keep_layer ( picture );

	if ( !which.masks.empty ( ) )
		layer_masks ( *inner, time, place, picture );

	if ( !which.fills.empty ( ) ) {
		draw::gpu_settle ( picture );
		layer_fills ( in, which, time, place, picture, depth );
		mark.whole = true;
	}

	if ( which.cutout.on ) {
		draw::gpu_settle ( picture );
		roto_apply ( which.cutout, time, in.rate, picture );
		mark.whole = true;
	}

	int32_t last = upto < 0 ? which.effects.count ( ) : base::least ( upto, which.effects.count ( ) );

	host::stage_begin ( host::stage::EFFECTS );

	for ( int32_t i = 0; i < last && which.kind != layer_kind::ADJUSTMENT && !which.effects_off; i++ ) {
		layer_fetching fetching { &in, &which, depth, i };
		fx::context start;

		start.rate = in.rate;
		start.length = in.duration;
		start.fetch = layer_fetch;
		start.fetch_layer = layer_fetch_other;
		start.fetch_mask = layer_fetch_mask;
		start.fetch_sound = layer_fetch_sound;
		start.fetch_source = layer_fetch_source;
		start.fetch_setting = layer_fetch_setting;
		start.fetch_words = layer_fetch_words;
		start.from = &fetching;
		fx::extent_offer ( mark );
		effect_apply ( inner->effects [ i ], time, static_cast < uint32_t > ( time * in.rate + 0.5 ) + static_cast < uint32_t > ( which.id ) * 131u + static_cast < uint32_t > ( i ), picture, start, compose_draft ( depth ) );

		if ( !fx::extent_result ( mark ) )
			mark.whole = true;
	}

	host::stage_end ( );

	if ( upto >= 0 ) {
		host::stage_end ( );
		layer_inked ( picture, slot, mark, ink );

		return;
	}

	if ( !which.strokes.empty ( ) || !which.pins.empty ( ) || ( which.deep && !layer_flat_now ) )
		mark.whole = true;

	if ( !which.strokes.empty ( ) || !which.pins.empty ( ) || which.matte || ( which.deep && !layer_flat_now ) )
		draw::gpu_settle ( picture );

	if ( !which.strokes.empty ( ) ) {
		draw::canvas painted;
		bool centered = which.kind == layer_kind::SHAPE || which.kind == layer_kind::TEXT;

		for ( const stroke& each : which.strokes ) {
			if ( each.tool == stroke_tool::CLONE && stroke_live ( each, time ) )
				painted = picture;

			stroke_draw ( each, time, place, centered ? 0.0f : which.width, centered ? 0.0f : which.height, painted, picture );
		}
	}

	if ( !which.pins.empty ( ) )
		layer_puppet ( in, which, time, place, picture );

	if ( which.matte )
		layer_matte ( in, which, time, picture, depth );

	if ( which.deep && !layer_flat_now )
		layer_depth ( in, which, time, picture );

	host::stage_end ( );
	layer_inked ( picture, slot, mark, ink );
}

void comp::layer_depth ( const composition& in, const layer& which, double time, draw::canvas& picture ) {
	float pivot [ 4 ] = { };
	float tilt [ 4 ] = { };
	float swing [ 4 ] = { };
	float eye [ 4 ] = { static_cast < float > ( in.width ) * 0.5f, static_cast < float > ( in.height ) * 0.5f, -static_cast < float > ( in.width ) * 1.3889f, 0.0f };
	float zoom [ 4 ] = { static_cast < float > ( in.width ) * 1.3889f, 0.0f, 0.0f, 0.0f };
	float aim [ 6 ] = { };
	float pan [ 4 ] = { };
	float lean [ 4 ] = { };
	float roll [ 4 ] = { };
	draw::canvas flat;

	layer_value ( in, which, "position", time, pivot );
	layer_value ( in, which, "rotation_x", time, tilt );
	layer_value ( in, which, "rotation_y", time, swing );

	for ( const layer& each : in.layers ) {
		if ( each.kind != layer_kind::CAMERA || !layer_live ( each, time ) )
			continue;

		layer_value ( in, each, "position", time, eye );
		layer_value ( in, each, "zoom", time, zoom );
		layer_value ( in, each, "rotation_y", time, pan );
		layer_value ( in, each, "rotation_x", time, lean );
		layer_value ( in, each, "rotation", time, roll );

		break;
	}

	look_camera ( in, eye, zoom, pan, lean, roll );
	aim [ 3 ] = pan [ 0 ];
	aim [ 4 ] = lean [ 0 ];
	aim [ 5 ] = roll [ 0 ];

	bool turned = aim [ 3 ] != 0.0f || aim [ 4 ] != 0.0f || aim [ 5 ] != 0.0f;

	const layer* lamp = nullptr;
	float lamp_at [ 4 ] = { };
	float lamp_tint [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	float lamp_power [ 4 ] = { 100.0f, 0.0f, 0.0f, 0.0f };
	float lamp_floor [ 4 ] = { 20.0f, 0.0f, 0.0f, 0.0f };

	for ( const layer& each : in.layers ) {
		if ( each.kind != layer_kind::LIGHT || !layer_live ( each, time ) )
			continue;

		lamp = &each;
		layer_value ( in, each, "position", time, lamp_at );
		layer_value ( in, each, "color", time, lamp_tint );
		layer_value ( in, each, "intensity", time, lamp_power );
		layer_value ( in, each, "ambient", time, lamp_floor );

		break;
	}

	if ( !lamp && !turned && pivot [ 2 ] == 0.0f && tilt [ 0 ] == 0.0f && swing [ 0 ] == 0.0f && eye [ 0 ] == static_cast < float > ( in.width ) * 0.5f && eye [ 1 ] == static_cast < float > ( in.height ) * 0.5f && eye [ 2 ] == -zoom [ 0 ] )
		return;

	float lamp_linear [ 3 ];

	draw::working_color ( lamp_tint, lamp_linear );

	float cos_x = base::cosine ( tilt [ 0 ] * base::pi / 180.0f );
	float sin_x = base::sine ( tilt [ 0 ] * base::pi / 180.0f );
	float cos_y = base::cosine ( swing [ 0 ] * base::pi / 180.0f );
	float sin_y = base::sine ( swing [ 0 ] * base::pi / 180.0f );
	float across [ 3 ] = { cos_y, 0.0f, -sin_y };
	float down [ 3 ] = { sin_x * sin_y, cos_x, sin_x * cos_y };
	float facing [ 3 ] = { cos_x * sin_y, -sin_x, cos_x * cos_y };
	float center [ 2 ] = { pivot [ 0 ], pivot [ 1 ] };

	if ( turned ) {
		float view_x [ 3 ];
		float view_y [ 3 ];
		float view_z [ 3 ];
		float* vectors [ 3 ] = { across, down, facing };
		float* points [ 2 ] = { pivot, lamp_at };

		solve_axes ( aim, view_x, view_y, view_z );

		for ( int32_t k = 0; k < 3; k++ ) {
			float v [ 3 ] = { vectors [ k ] [ 0 ], vectors [ k ] [ 1 ], vectors [ k ] [ 2 ] };

			vectors [ k ] [ 0 ] = view_x [ 0 ] * v [ 0 ] + view_x [ 1 ] * v [ 1 ] + view_x [ 2 ] * v [ 2 ];
			vectors [ k ] [ 1 ] = view_y [ 0 ] * v [ 0 ] + view_y [ 1 ] * v [ 1 ] + view_y [ 2 ] * v [ 2 ];
			vectors [ k ] [ 2 ] = view_z [ 0 ] * v [ 0 ] + view_z [ 1 ] * v [ 1 ] + view_z [ 2 ] * v [ 2 ];
		}

		for ( int32_t k = 0; k < 2; k++ ) {
			float v [ 3 ] = { points [ k ] [ 0 ] - eye [ 0 ], points [ k ] [ 1 ] - eye [ 1 ], points [ k ] [ 2 ] - eye [ 2 ] };

			points [ k ] [ 0 ] = eye [ 0 ] + view_x [ 0 ] * v [ 0 ] + view_x [ 1 ] * v [ 1 ] + view_x [ 2 ] * v [ 2 ];
			points [ k ] [ 1 ] = eye [ 1 ] + view_y [ 0 ] * v [ 0 ] + view_y [ 1 ] * v [ 1 ] + view_y [ 2 ] * v [ 2 ];
			points [ k ] [ 2 ] = eye [ 2 ] + view_z [ 0 ] * v [ 0 ] + view_z [ 1 ] * v [ 1 ] + view_z [ 2 ] * v [ 2 ];
		}
	}

	float reach = facing [ 0 ] * ( pivot [ 0 ] - eye [ 0 ] ) + facing [ 1 ] * ( pivot [ 1 ] - eye [ 1 ] ) + facing [ 2 ] * ( pivot [ 2 ] - eye [ 2 ] );
	float focal = base::most ( zoom [ 0 ], 1.0f );

	if ( fx::shading_now.device == fx::render_device::GPU ) {
		draw::depth_view view;

		for ( int32_t c = 0; c < 3; c++ ) {
			view.pivot [ c ] = pivot [ c ];
			view.across [ c ] = across [ c ];
			view.down [ c ] = down [ c ];
			view.facing [ c ] = facing [ c ];
			view.eye [ c ] = eye [ c ];
			view.lamp_at [ c ] = lamp_at [ c ];
			view.lamp_tint [ c ] = lamp_linear [ c ];
		}

		view.center [ 0 ] = center [ 0 ];
		view.center [ 1 ] = center [ 1 ];
		view.reach = reach;
		view.focal = focal;
		view.lamp = lamp != nullptr;
		view.lamp_power = lamp_power [ 0 ] / 100.0f;
		view.lamp_floor = base::clamp ( lamp_floor [ 0 ] / 100.0f, 0.0f, 1.0f );

		if ( draw::gpu_depth ( picture, view ) )
			return;
	}

	flat.width = picture.width;
	flat.height = picture.height;
	flat.rgba = picture.rgba;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float ray [ 3 ] = { static_cast < float > ( x ) + 0.5f - static_cast < float > ( in.width ) * 0.5f, static_cast < float > ( y ) + 0.5f - static_cast < float > ( in.height ) * 0.5f, focal };
			float toward = facing [ 0 ] * ray [ 0 ] + facing [ 1 ] * ray [ 1 ] + facing [ 2 ] * ray [ 2 ];
			float along = base::absolute ( toward ) > 0.00001f ? reach / toward : -1.0f;

			pixel [ 0 ] = 0.0f;
			pixel [ 1 ] = 0.0f;
			pixel [ 2 ] = 0.0f;
			pixel [ 3 ] = 0.0f;

			if ( along <= 0.0f )
				continue;

			float hit [ 3 ] = { eye [ 0 ] + ray [ 0 ] * along - pivot [ 0 ], eye [ 1 ] + ray [ 1 ] * along - pivot [ 1 ], eye [ 2 ] + ray [ 2 ] * along - pivot [ 2 ] };

			draw::canvas_sample ( flat, center [ 0 ] + hit [ 0 ] * across [ 0 ] + hit [ 1 ] * across [ 1 ] + hit [ 2 ] * across [ 2 ], center [ 1 ] + hit [ 0 ] * down [ 0 ] + hit [ 1 ] * down [ 1 ] + hit [ 2 ] * down [ 2 ], pixel );

			if ( !lamp || pixel [ 3 ] <= 0.0f )
				continue;

			float to_lamp [ 3 ] = { lamp_at [ 0 ] - pivot [ 0 ] - hit [ 0 ], lamp_at [ 1 ] - pivot [ 1 ] - hit [ 1 ], lamp_at [ 2 ] - pivot [ 2 ] - hit [ 2 ] };
			float far = base::root ( to_lamp [ 0 ] * to_lamp [ 0 ] + to_lamp [ 1 ] * to_lamp [ 1 ] + to_lamp [ 2 ] * to_lamp [ 2 ] );
			float side = reach > 0.0f ? -1.0f : 1.0f;
			float facing_lamp = far > 0.0001f ? side * ( facing [ 0 ] * to_lamp [ 0 ] + facing [ 1 ] * to_lamp [ 1 ] + facing [ 2 ] * to_lamp [ 2 ] ) / far : 1.0f;
			float floor = base::clamp ( lamp_floor [ 0 ] / 100.0f, 0.0f, 1.0f );
			float lit = floor + ( 1.0f - floor ) * base::clamp ( facing_lamp, 0.0f, 1.0f ) * base::most ( lamp_power [ 0 ] / 100.0f, 0.0f );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::least ( pixel [ c ] * lit * lamp_linear [ c ], pixel [ 3 ] );
		}
	}
}

int32_t comp::compose_layer ( const composition& in, double time, draw::canvas& out, int32_t i, int32_t depth, draw::canvas& picture, draw::cover& covered ) {
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	const layer& each = in.layers [ i ];

	if ( each.deep && each.kind != layer_kind::CAMERA && each.kind != layer_kind::LIGHT && each.kind != layer_kind::ADJUSTMENT ) {
		int32_t first = i;

		while ( first > 0 && in.layers [ first - 1 ].deep && in.layers [ first - 1 ].kind != layer_kind::ADJUSTMENT )
			first--;

		if ( scene_needed ( in, time, first, i ) ) {
			draw::gpu_settle ( out );
			scene_draw ( in, time, first, i, depth, out );

			return first;
		}
	}

	draw::blend_mode mode = static_cast < draw::blend_mode > ( base::clamp ( each.blend, 0, draw::blend_count - 1 ) );
	float opacity = layer_opacity ( in, each, time );
	uint32_t seed = static_cast < uint32_t > ( time * in.rate + 0.5 ) + static_cast < uint32_t > ( each.id ) * 977u;
	float stroke_width [ 4 ] = { };

	if ( !layer_drawn ( in, each, time ) || opacity <= 0.0f || each.kind == layer_kind::AUDIO || each.kind == layer_kind::CAMERA || each.kind == layer_kind::LIGHT )
		return i;

	layer_value ( in, each,"stroke_width", time, stroke_width );

	if ( each.kind == layer_kind::TEXT && !each.words_expression.empty ( ) ) {
		float paint_fill [ 4 ] = { };
		float paint_stroke [ 4 ] = { };

		text_paint ( in, each, time, paint_fill, paint_stroke, stroke_width );
	}

	if ( each.kind == layer_kind::ADJUSTMENT ) {
		draw::canvas changed;

		if ( each.effects.empty ( ) || each.effects_off )
			return i;

		draw::gpu_settle ( out );
		changed.width = out.width;
		changed.height = out.height;
		changed.rgba = out.rgba;

		host::stage_begin ( host::stage::EFFECTS );

		for ( int32_t k = 0; k < each.effects.count ( ); k++ )
			effect_apply ( each.effects [ k ], time, seed + static_cast < uint32_t > ( k ), changed, fx::context ( ), compose_draft ( depth ) );

		host::stage_end ( );
		layer_picture ( in, each, time, picture, depth );

		for ( int32_t p = 0; p < out.width * out.height; p++ ) {
			float amount = base::clamp ( picture.rgba [ p * 4 + 3 ] * opacity, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 4; c++ )
				out.rgba [ p * 4 + c ] = base::mix ( out.rgba [ p * 4 + c ], changed.rgba [ p * 4 + c ], amount );
		}

		return i;
	}

	if ( each.blurred && in.blur_on && in.blur_samples > 1 && in.shutter > 0.0 && !layer_holds_still ( in, each, time, in.shutter / 360.0 / in.rate ) ) {
		draw::canvas streak;
		int32_t samples = base::clamp ( in.blur_samples, 2, 64 );
		float share = 1.0f / static_cast < float > ( samples );

		draw::canvas_size ( streak, out.width, out.height );
		draw::canvas_clear ( streak, clear );

		for ( int32_t k = 0; k < samples; k++ ) {
			double moment = time + ( ( static_cast < double > ( k ) + 0.5 ) / static_cast < double > ( samples ) - 0.5 ) * in.shutter / 360.0 / in.rate;

			draw::place_now.rough = each.draft;
			layer_picture ( in, each, moment, picture, depth );
			draw::place_now.rough = false;

			for ( int32_t p = 0; p < streak.rgba.count ( ); p++ )
				streak.rgba [ p ] += picture.rgba [ p ] * share;
		}

		if ( fx::shading_now.device != fx::render_device::GPU || !draw::gpu_merge ( out, streak, opacity, mode, seed ) ) {
			draw::gpu_settle ( out );
			draw::canvas_merge ( out, streak, opacity, mode, seed );
		}

		return i;
	}

	if ( layer_vector ( each ) && !text_pieced ( each ) && each.parts.empty ( ) && each.masks.empty ( ) && each.effects.empty ( ) && each.strokes.empty ( ) && each.pins.empty ( ) && each.fills.empty ( ) && !each.cutout.on && !each.matte && !each.deep && !each.preserve && stroke_width [ 0 ] <= 0.0f ) {
		draw::outline shape;
		float fill [ 4 ] = { each.color [ 0 ], each.color [ 1 ], each.color [ 2 ], each.color [ 3 ] };

		if ( !layer_outline ( in, each, time, shape ) )
			return i;

		float unused_stroke [ 4 ] = { };
		float unused_width [ 4 ] = { };

		layer_value ( in, each,"fill", time, fill );
		text_paint ( in, each, time, fill, unused_stroke, unused_width );
		draw::outline_place ( shape, draw::affine_join ( draw::affine_scale ( compose_draft ( depth ), compose_draft ( depth ) ), layer_place ( in, each, time ) ) );
		if ( fx::shading_now.device == fx::render_device::GPU && draw::gpu_cover_fill ( out, shape, fill, opacity, mode, seed ) )
			return i;

		draw::outline_cover ( shape, out.width, out.height, covered );

		if ( each.draft )
			draw::cover_harden ( covered );

		draw::gpu_settle ( out );
		draw::canvas_cover ( out, covered, fill, opacity, mode, seed );

		return i;
	}

	if ( compose_footage_direct ( in, each, time, out, depth, opacity, mode, seed ) )
		return i;

	draw::box ink;

	draw::place_now.rough = each.draft;
	layer_picture ( in, each, time, picture, depth, -1, &ink );
	draw::place_now.rough = false;

	if ( each.preserve ) {
		draw::gpu_settle ( out );
		draw::gpu_settle ( picture );
		compose_preserving ( out, picture, opacity, mode, seed );
	} else if ( fx::shading_now.device != fx::render_device::GPU || !draw::gpu_merge ( out, picture, opacity, mode, seed ) ) {
		draw::gpu_settle ( out );
		draw::gpu_settle ( picture );
		draw::canvas_merge ( out, picture, opacity, mode, seed, &ink );
	}

	draw::gpu_drop ( picture );

	return i;
}

bool comp::compose_footage_direct ( const composition& in, const layer& each, double time, draw::canvas& out, int32_t depth, float opacity, draw::blend_mode mode, uint32_t seed ) {
	if ( each.kind != layer_kind::FOOTAGE || fx::shading_now.device == fx::render_device::GPU || footage_proxies_now || compose_draft ( depth ) <= 0.5f )
		return false;

	if ( !each.effects.empty ( ) || !each.masks.empty ( ) || !each.fills.empty ( ) || !each.strokes.empty ( ) || !each.pins.empty ( ) || each.cutout.on || each.matte || each.deep || each.preserve || each.blended || each.flowed )
		return false;

	const footage* source = project_footage ( each.source );
	draw::affine place = layer_place ( in, each, time );
	draw::affine inverse;

	if ( compose_draft ( depth ) != 1.0f )
		place = draw::affine_join ( draw::affine_scale ( compose_draft ( depth ), compose_draft ( depth ) ), place );

	if ( !source || source->missing || !draw::affine_invert ( place, inverse ) )
		return false;

	float near_x = base::round ( inverse.x );
	float near_y = base::round ( inverse.y );
	bool whole = base::absolute ( inverse.a - 1.0f ) < 0.00001f && base::absolute ( inverse.d - 1.0f ) < 0.00001f && base::absolute ( inverse.b ) < 0.00001f && base::absolute ( inverse.c ) < 0.00001f && base::absolute ( inverse.x - near_x ) < 0.001f && base::absolute ( inverse.y - near_y ) < 0.001f;

	if ( !whole )
		return false;

	host::stage_begin ( host::stage::DRAW );

	const draw::canvas& frame = footage_frame ( *source, layer_time ( in, each, time ) );

	host::stage_end ( );

	if ( frame.width > 0 && frame.height > 0 )
		draw::canvas_merge_moved ( out, frame, static_cast < int32_t > ( near_x ), static_cast < int32_t > ( near_y ), opacity, mode, seed );

	return true;
}

void comp::compose_preserving ( draw::canvas& out, draw::canvas& picture, float opacity, draw::blend_mode mode, uint32_t seed ) {
	int32_t count = base::least ( out.width * out.height, picture.width * picture.height );
	base::list < float > under;

	under.resize ( count );

	for ( int32_t p = 0; p < count; p++ ) {
		float alpha = out.rgba [ p * 4 + 3 ];

		under [ p ] = alpha;

		for ( int32_t c = 0; c < 4; c++ )
			picture.rgba [ p * 4 + c ] *= alpha;
	}

	draw::canvas_merge ( out, picture, opacity, mode, seed );

	for ( int32_t p = 0; p < count; p++ ) {
		float now = out.rgba [ p * 4 + 3 ];
		float wanted = under [ p ];
		float scale = now > 0.000001f ? wanted / now : 0.0f;

		for ( int32_t c = 0; c < 3; c++ )
			out.rgba [ p * 4 + c ] *= scale;

		out.rgba [ p * 4 + 3 ] = wanted;
	}
}

void comp::compose_frame ( const composition& in, double time, draw::canvas& out, int32_t depth, bool backdrop ) {
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	draw::canvas spare_picture;
	draw::cover spare_cover;
	bool kept_slot = depth >= 0 && depth < 16;
	draw::canvas& picture = kept_slot ? compose_now.pictures [ depth ] : spare_picture;
	draw::cover& covered = kept_slot ? compose_now.covers [ depth ] : spare_cover;
	draw::region kept = draw::region_now;
	bool flat = layer_flat_now;

	layer_flat_now = false;

	if ( depth > 0 )
		draw::region_now.on = false;

	draw::canvas_size ( out, compose_size ( in.width, depth ), compose_size ( in.height, depth ) );

	bool resident = depth == 0 && fx::shading_now.device == fx::render_device::GPU && host::gpu_now.ready;
	float backing [ 4 ];

	draw::clear_value ( backdrop ? in.background : clear, backing );

	if ( !resident || !draw::gpu_keep_blank ( out, backing ) )
		draw::canvas_flood ( out, backing );

	host::stage_begin ( host::stage::BLEND );

	for ( int32_t i = in.layers.count ( ) - 1; i >= 0; i-- )
		i = compose_layer ( in, time, out, i, depth, picture, covered );

	host::stage_end ( );

	if ( resident )
		draw::gpu_let_go ( out );

	draw::region_now = kept;
	layer_flat_now = flat;
}