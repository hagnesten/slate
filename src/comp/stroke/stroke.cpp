#include "comp/stroke/stroke.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const char* const comp::stroke_tool_names [ static_cast < int32_t > ( stroke_tool::COUNT ) ] = { "brush", "clone", "eraser" };

bool comp::stroke_tool_from ( const char* name, stroke_tool& out ) {
	for ( int32_t i = 0; i < static_cast < int32_t > ( stroke_tool::COUNT ); i++ ) {
		if ( base::equal ( name, stroke_tool_names [ i ] ) ) {
			out = static_cast < stroke_tool > ( i );

			return true;
		}
	}

	return false;
}

bool comp::stroke_live ( const stroke& which, double time ) {
	return time >= which.from - 0.000001 && ( which.to < 0.0 || time < which.to - 0.000001 );
}

float comp::stroke_length ( const stroke& which ) {
	float total = 0.0f;

	for ( int32_t i = 2; i + 1 < which.points.count ( ); i += 2 ) {
		float dx = which.points [ i ] - which.points [ i - 2 ];
		float dy = which.points [ i + 1 ] - which.points [ i - 1 ];

		total += base::root ( dx * dx + dy * dy );
	}

	return total;
}

float comp::stroke_drawn ( const stroke& which, double time ) {
	if ( which.write_on <= 0.0 )
		return 1.0f;

	return base::clamp ( static_cast < float > ( ( time - which.from ) / which.write_on ), 0.0f, 1.0f );
}

void comp::stroke_cover ( const stroke& which, double time, const draw::affine& place, int32_t width, int32_t height, base::list < float >& cover ) {
	float scale = base::root ( base::absolute ( place.a * place.d - place.b * place.c ) );
	float radius = base::most ( which.size * 0.5f * scale, 0.25f );
	float inner = radius * base::clamp ( which.hardness / 100.0f, 0.0f, 1.0f );
	float left_over = stroke_length ( which ) * stroke_drawn ( which, time );
	int32_t count = which.points.count ( ) / 2;

	cover.resize ( width * height );

	for ( int32_t i = 0; i < width * height; i++ )
		cover [ i ] = 0.0f;

	if ( count < 1 || !stroke_live ( which, time ) || stroke_drawn ( which, time ) <= 0.0f )
		return;

	for ( int32_t s = 0; s < base::most ( count - 1, 1 ); s++ ) {
		float x0 = which.points [ s * 2 ];
		float y0 = which.points [ s * 2 + 1 ];
		float x1 = count > 1 ? which.points [ s * 2 + 2 ] : x0;
		float y1 = count > 1 ? which.points [ s * 2 + 3 ] : y0;
		float piece = base::root ( ( x1 - x0 ) * ( x1 - x0 ) + ( y1 - y0 ) * ( y1 - y0 ) );

		if ( count > 1 && left_over <= 0.0f )
			break;

		if ( piece > left_over && piece > 0.0f ) {
			x1 = x0 + ( x1 - x0 ) * left_over / piece;
			y1 = y0 + ( y1 - y0 ) * left_over / piece;
		}

		left_over -= piece;

		float ax = 0.0f;
		float ay = 0.0f;
		float bx = 0.0f;
		float by = 0.0f;

		draw::affine_apply ( place, x0, y0, ax, ay );
		draw::affine_apply ( place, x1, y1, bx, by );

		float vx = bx - ax;
		float vy = by - ay;
		float span = vx * vx + vy * vy;
		int32_t left = base::most ( static_cast < int32_t > ( base::floor ( base::least ( ax, bx ) - radius - 1.0f ) ), 0 );
		int32_t right = base::least ( static_cast < int32_t > ( base::ceil ( base::most ( ax, bx ) + radius + 1.0f ) ), width - 1 );
		int32_t top = base::most ( static_cast < int32_t > ( base::floor ( base::least ( ay, by ) - radius - 1.0f ) ), 0 );
		int32_t bottom = base::least ( static_cast < int32_t > ( base::ceil ( base::most ( ay, by ) + radius + 1.0f ) ), height - 1 );

		for ( int32_t py = top; py <= bottom; py++ ) {
			for ( int32_t px = left; px <= right; px++ ) {
				float dx = static_cast < float > ( px ) + 0.5f - ax;
				float dy = static_cast < float > ( py ) + 0.5f - ay;
				float along = span > 0.0001f ? base::clamp ( ( dx * vx + dy * vy ) / span, 0.0f, 1.0f ) : 0.0f;
				float ex = dx - vx * along;
				float ey = dy - vy * along;
				float distance = base::root ( ex * ex + ey * ey );
				float edge = radius + 0.5f - inner;
				float t = distance <= inner ? 1.0f : base::clamp ( ( radius + 0.5f - distance ) / base::most ( edge, 0.001f ), 0.0f, 1.0f );
				float soft = t * t * ( 3.0f - 2.0f * t );
				float& here = cover [ py * width + px ];

				here = base::most ( here, soft );
			}
		}
	}
}

void comp::stroke_draw ( const stroke& which, double time, const draw::affine& place, float wide, float tall, const draw::canvas& source, draw::canvas& picture ) {
	base::list < float > cover;
	draw::affine back;
	bool clipped = wide > 0.0f && tall > 0.0f && draw::affine_invert ( place, back );
	float strength = base::clamp ( which.opacity / 100.0f, 0.0f, 1.0f );
	float paint [ 3 ] = { draw::to_linear ( which.color [ 0 ] ), draw::to_linear ( which.color [ 1 ] ), draw::to_linear ( which.color [ 2 ] ) };
	float paint_alpha = which.color [ 3 ];
	float zero_x = 0.0f;
	float zero_y = 0.0f;
	float shift_x = 0.0f;
	float shift_y = 0.0f;

	stroke_cover ( which, time, place, picture.width, picture.height, cover );
	draw::affine_apply ( place, 0.0f, 0.0f, zero_x, zero_y );
	draw::affine_apply ( place, which.clone_offset [ 0 ], which.clone_offset [ 1 ], shift_x, shift_y );
	shift_x -= zero_x;
	shift_y -= zero_y;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float amount = cover [ y * picture.width + x ] * strength;
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			if ( amount <= 0.0f )
				continue;

			if ( clipped ) {
				float lx = 0.0f;
				float ly = 0.0f;

				draw::affine_apply ( back, static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, lx, ly );

				if ( lx < 0.0f || ly < 0.0f || lx > wide || ly > tall )
					continue;
			}

			if ( which.tool == stroke_tool::ERASER ) {
				for ( int32_t c = 0; c < 4; c++ )
					pixel [ c ] *= 1.0f - amount;
			} else if ( which.tool == stroke_tool::CLONE ) {
				float found [ 4 ];

				draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f + shift_x, static_cast < float > ( y ) + 0.5f + shift_y, found );

				for ( int32_t c = 0; c < 4; c++ )
					pixel [ c ] = base::mix ( pixel [ c ], found [ c ], amount );
			} else {
				float over = amount * paint_alpha;

				for ( int32_t c = 0; c < 3; c++ )
					pixel [ c ] = paint [ c ] * over + pixel [ c ] * ( 1.0f - over );

				pixel [ 3 ] = over + pixel [ 3 ] * ( 1.0f - over );
			}
		}
	}
}

void comp::stroke_write ( const stroke& from, base::json& out ) {
	base::json_put ( out, "tool", stroke_tool_names [ static_cast < int32_t > ( from.tool ) ] );
	base::json_put ( out, "size", static_cast < double > ( from.size ) );
	base::json_put ( out, "hardness", static_cast < double > ( from.hardness ) );
	base::json_put ( out, "opacity", static_cast < double > ( from.opacity ) );
	base::json_put ( out, "from", from.from );
	base::json_put ( out, "to", from.to );
	base::json_put ( out, "write_on", from.write_on );
	base::json_put ( out, "clone_x", static_cast < double > ( from.clone_offset [ 0 ] ) );
	base::json_put ( out, "clone_y", static_cast < double > ( from.clone_offset [ 1 ] ) );

	base::json& color = base::json_set ( out, "color" );
	base::json& points = base::json_set ( out, "points" );

	color.kind = base::json_kind::ARRAY;
	points.kind = base::json_kind::ARRAY;

	for ( int32_t c = 0; c < 4; c++ ) {
		base::json& part = base::json_add ( color );

		part.kind = base::json_kind::NUMBER;
		part.number = from.color [ c ];
	}

	for ( float each : from.points ) {
		base::json& part = base::json_add ( points );

		part.kind = base::json_kind::NUMBER;
		part.number = each;
	}
}

bool comp::stroke_read ( const base::json& from, stroke& out ) {
	const base::json* color = base::json_find ( from, "color" );
	const base::json* points = base::json_find ( from, "points" );

	out = stroke { };

	if ( !stroke_tool_from ( base::json_text ( from, "tool", "" ), out.tool ) || !points )
		return false;

	out.size = static_cast < float > ( base::json_number ( from, "size", 20.0 ) );
	out.hardness = static_cast < float > ( base::json_number ( from, "hardness", 80.0 ) );
	out.opacity = static_cast < float > ( base::json_number ( from, "opacity", 100.0 ) );
	out.from = base::json_number ( from, "from", 0.0 );
	out.to = base::json_number ( from, "to", -1.0 );
	out.write_on = base::json_number ( from, "write_on", 0.0 );
	out.clone_offset [ 0 ] = static_cast < float > ( base::json_number ( from, "clone_x", 0.0 ) );
	out.clone_offset [ 1 ] = static_cast < float > ( base::json_number ( from, "clone_y", 0.0 ) );

	for ( int32_t c = 0; color && c < 4 && c < color->items.count ( ); c++ )
		out.color [ c ] = static_cast < float > ( color->items [ c ].number );

	for ( int32_t i = 0; i + 1 < points->items.count ( ); i += 2 ) {
		out.points.push ( static_cast < float > ( points->items [ i ].number ) );
		out.points.push ( static_cast < float > ( points->items [ i + 1 ].number ) );
	}

	return true;
}