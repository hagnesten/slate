#include "fx/benders/benders.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::pulse_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table ) {
	float span = base::most ( values [ 2 ] [ 0 ], 0.01f );
	float now = values [ 1 ] [ 0 ];

	table.resize ( ( pulse_steps + 1 ) * 4 );

	for ( int32_t k = 0; k <= pulse_steps; k++ ) {
		double age = static_cast < double > ( span ) * static_cast < double > ( k ) / static_cast < double > ( pulse_steps );
		float later [ 4 ] = { now, 0.0f, 0.0f, 0.0f };
		float earlier [ 4 ] = { now, 0.0f, 0.0f, 0.0f };

		if ( when.fetch_setting ) {
			when.fetch_setting ( when.from, 1, when.time - age, later );
			when.fetch_setting ( when.from, 1, when.time - age - 0.1, earlier );
		}

		table [ k * 4 ] = ( later [ 0 ] - earlier [ 0 ] ) / 100.0f;
		table [ k * 4 + 1 ] = 0.0f;
		table [ k * 4 + 2 ] = 0.0f;
		table [ k * 4 + 3 ] = 0.0f;
	}
}

float fx::pulse_height ( const base::list < float >& table, float spot ) {
	float whole = base::least ( base::floor ( spot ), static_cast < float > ( pulse_steps - 1 ) );
	int32_t at = static_cast < int32_t > ( whole );

	return base::mix ( table [ at * 4 ], table [ at * 4 + 4 ], spot - whole );
}

void fx::ripple_pulse ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	draw::canvas source;
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );
	float reach = base::most ( base::root ( width * width + height * height ), 1.0f );
	float cx = width * values [ 0 ] [ 0 ] / 100.0f;
	float cy = height * values [ 0 ] [ 1 ] / 100.0f;
	bool bump = values [ 4 ] [ 0 ] >= 0.5f;

	pulse_table ( picture, values, when, table );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float r = base::root ( dx * dx + dy * dy );
			float lift = pulse_height ( table, base::clamp ( r / reach * static_cast < float > ( pulse_steps ), 0.0f, static_cast < float > ( pulse_steps ) ) );
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			if ( bump ) {
				float gray = draw::to_linear ( base::clamp ( 0.5f + lift * 0.5f, 0.0f, 1.0f ) );

				out [ 0 ] = gray;
				out [ 1 ] = gray;
				out [ 2 ] = gray;
				out [ 3 ] = 1.0f;

				continue;
			}

			float push = values [ 3 ] [ 0 ] * lift / base::most ( r, 0.000001f );

			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f - dx * push, static_cast < float > ( y ) + 0.5f - dy * push, out );
		}
	}
}

void fx::ripple_pulse_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );

	pulse_table ( picture, values, when, table );
	extra [ 0 ] = base::most ( base::root ( width * width + height * height ), 1.0f );
}

void fx::griddler ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float across = base::most ( values [ 0 ] [ 0 ] / 100.0f, 0.01f );
	float down = base::most ( values [ 1 ] [ 0 ] / 100.0f, 0.01f );
	float tile = base::most ( values [ 2 ] [ 0 ], 2.0f );
	float turn = values [ 3 ] [ 0 ] * base::pi / 180.0f;
	bool cut = values [ 4 ] [ 0 ] >= 0.5f;

	turn -= 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );

	float c = base::cosine ( turn );
	float s = base::sine ( turn );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float cx = ( base::floor ( px / tile ) + 0.5f ) * tile;
			float cy = ( base::floor ( py / tile ) + 0.5f ) * tile;
			float lx = px - cx;
			float ly = py - cy;
			float sx = cx + ( lx * c + ly * s ) / across;
			float sy = cy + ( -lx * s + ly * c ) / down;
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			bool inside = base::absolute ( sx - cx ) <= tile * 0.5f && base::absolute ( sy - cy ) <= tile * 0.5f;

			out [ 0 ] = out [ 1 ] = out [ 2 ] = out [ 3 ] = 0.0f;

			if ( cut && !inside )
				continue;

			draw::canvas_sample ( source, sx, sy, out );
		}
	}
}

void fx::bend_source ( const float values [ param_room ] [ 4 ], float width, float height, float qx, float qy, float* out ) {
	float ax = width * values [ 1 ] [ 0 ] / 100.0f;
	float ay = height * values [ 1 ] [ 1 ] / 100.0f;
	float ex = width * values [ 2 ] [ 0 ] / 100.0f - ax;
	float ey = height * values [ 2 ] [ 1 ] / 100.0f - ay;
	float length = base::most ( base::root ( ex * ex + ey * ey ), 0.0001f );
	float tx = ex / length;
	float ty = ey / length;
	float th = base::clamp ( values [ 0 ] [ 0 ], -180.0f, 180.0f ) * 0.0174532925f;
	float sg = th <= 0.0f ? -1.0f : 1.0f;
	float ab = base::absolute ( th );
	float nx = -ty * sg;
	float ny = tx * sg;
	float big = length / base::most ( ab, 0.0001f );
	float ox = ax + nx * big;
	float oy = ay + ny * big;
	float vx = qx - ox;
	float vy = qy - oy;
	float ph = base::angle_of ( vx * tx + vy * ty, -( vx * nx + vy * ny ) );
	float ro = base::root ( vx * vx + vy * vy );
	float ca = base::cosine ( ab );
	float sa = base::sine ( ab );
	float end_x = ox - nx * big * ca + tx * big * sa;
	float end_y = oy - ny * big * ca + ty * big * sa;
	float wx = qx - end_x;
	float wy = qy - end_y;
	bool after = ph > ab;
	bool before = ph < 0.0f;
	float s = after ? length + wx * ( tx * ca + nx * sa ) + wy * ( ty * ca + ny * sa ) : ph * big;
	float d = after ? wx * ( nx * ca - tx * sa ) + wy * ( ny * ca - ty * sa ) : big - ro;
	int32_t mode = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 3 ] [ 0 ] + 0.5f ) ), 0, 2 );
	bool live = ab >= 0.0001f;

	out [ 0 ] = ax + tx * s + nx * d;
	out [ 1 ] = ay + ty * s + ny * d;
	out [ 2 ] = 1.0f;

	if ( before && mode == 1 ) {
		out [ 0 ] = qx;
		out [ 1 ] = qy;
	}

	if ( before && mode == 0 )
		out [ 2 ] = 0.0f;

	if ( !live ) {
		out [ 0 ] = qx;
		out [ 1 ] = qy;
		out [ 2 ] = 1.0f;
	}
}

void fx::bend_it ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float found [ 3 ];
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			bend_source ( values, static_cast < float > ( picture.width ), static_cast < float > ( picture.height ), static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, found );
			draw::canvas_sample ( source, found [ 0 ], found [ 1 ], out );

			for ( int32_t c = 0; c < 4; c++ )
				out [ c ] *= found [ 2 ];
		}
	}
}

void fx::bender_source ( const float values [ param_room ] [ 4 ], float width, float height, float qx, float qy, float* out ) {
	float bx = width * values [ 4 ] [ 0 ] / 100.0f;
	float by = height * values [ 4 ] [ 1 ] / 100.0f;
	float ex = width * values [ 3 ] [ 0 ] / 100.0f - bx;
	float ey = height * values [ 3 ] [ 1 ] / 100.0f - by;
	float length = base::most ( base::root ( ex * ex + ey * ey ), 0.0001f );
	float tx = ex / length;
	float ty = ey / length;
	float s = base::most ( ( ( qx - bx ) * tx + ( qy - by ) * ty ) / length, 0.0f );
	int32_t style = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 1 ] [ 0 ] + 0.5f ) ), 0, 3 );
	float shape = 0.0f;

	if ( style == 0 )
		shape = s <= 1.0f ? s * s : 1.0f + 2.0f * ( s - 1.0f );
	else if ( style == 1 )
		shape = s <= 1.0f ? s * s * ( 3.0f - 2.0f * s ) : 1.0f;
	else if ( style == 2 )
		shape = s <= 1.0f ? base::most ( s - 0.5f, 0.0f ) * 2.0f : 1.0f + 2.0f * ( s - 1.0f );
	else
		shape = s <= 1.0f ? s * s * s : 1.0f + 3.0f * ( s - 1.0f );

	float push = values [ 0 ] [ 0 ] / 100.0f * ( values [ 2 ] [ 0 ] >= 0.5f ? length : height ) * shape;

	out [ 0 ] = qx + ty * push;
	out [ 1 ] = qy - tx * push;
}

void fx::bender ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float found [ 2 ];

			bender_source ( values, static_cast < float > ( picture.width ), static_cast < float > ( picture.height ), static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, found );
			draw::canvas_sample ( source, found [ 0 ], found [ 1 ], picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::benders_add ( ) {
	kind& pulse = catalog_add ( "ripple_pulse", "Ripple pulse", "Distort", "Sends a ring outward from a point every time the pulse level changes, pushing the picture as it passes; key the level to set off pulses.", ripple_pulse );

	with_point ( pulse, "center", 50.0f, 50.0f, "Where the rings start, in percent of width and height" );
	with_number ( pulse, "pulse_level", 0.0f, -1000.0f, 1000.0f, "Key this; each change sends out a ring as strong as the change, in percent" );
	with_number ( pulse, "time_span", 2.0f, 0.01f, 60.0f, "Seconds a ring takes to cross the frame" );
	with_number ( pulse, "amplitude", 30.0f, -1000.0f, 1000.0f, "How far a full ring pushes the picture, in pixels" );
	with_number ( pulse, "bump_map", 0.0f, 0.0f, 1.0f, "1 draws the rings as a gray height map instead" );
	with_shade ( pulse,
		"spot = pos + 0.5; area = size;"
		"dx = spot.x - area.x * p0.x / 100; dy = spot.y - area.y * p0.y / 100; r = sqrt(dx * dx + dy * dy);"
		"x = clamp(r / p8.x * 256, 0, 256); k = min(floor(x), 255);"
		"h = mix(item(k).x, item(k + 1).x, x - k);"
		"push = p3.x * h / max(r, 0.000001);"
		"moved = sample(vec(spot.x - dx * push, spot.y - dy * push, 0, 0));"
		"g = decode(clamp(0.5 + h * 0.5, 0, 1)).x;"
		"out = mix(moved, vec(g, g, g, 1), step(0.5, p4.x));" );
	prepare_named ( "ripple_pulse", ripple_pulse_prepare );

	kind& grid = catalog_add ( "griddler", "Griddler", "Distort", "Cuts the picture into square tiles and scales and turns what each tile shows around its own center.", griddler );

	with_number ( grid, "horizontal_scale", 80.0f, 1.0f, 1000.0f, "Width of each tile's picture, in percent" );
	with_number ( grid, "vertical_scale", 80.0f, 1.0f, 1000.0f, "Height of each tile's picture, in percent" );
	with_number ( grid, "tile_size", 40.0f, 2.0f, 10000.0f, "Size of a tile in pixels" );
	with_number ( grid, "rotation", 0.0f, -3600.0f, 3600.0f, "Turn of each tile's picture, in degrees" );
	with_number ( grid, "cut_tiles", 1.0f, 0.0f, 1.0f, "1 keeps each tile's picture inside its square" );
	with_shade ( grid,
		"spot = pos + 0.5; ts = max(p2.x, 2);"
		"a = p3.x * 3.14159265 / 180; a = a - 6.2831853 * floor(a / 6.2831853); c = cos(a); s = sin(a);"
		"cx = (floor(spot.x / ts) + 0.5) * ts; cy = (floor(spot.y / ts) + 0.5) * ts;"
		"lx = spot.x - cx; ly = spot.y - cy;"
		"sx = cx + (lx * c + ly * s) / max(p0.x / 100, 0.01); sy = cy + (-lx * s + ly * c) / max(p1.x / 100, 0.01);"
		"inside = step(abs(sx - cx), ts * 0.5) * step(abs(sy - cy), ts * 0.5);"
		"keep = mix(1, inside, step(0.5, p4.x));"
		"out = sample(vec(sx, sy, 0, 0)) * keep;" );

	kind& bend = catalog_add ( "bend_it", "Bend it", "Distort", "Bends the stretch of picture between a start and an end point into an arc, like a bent stick, with what lies past the end carried along.", bend_it );

	with_number ( bend, "bend", 60.0f, -180.0f, 180.0f, "How far the stretch curls, in degrees" );
	with_point ( bend, "start", 50.0f, 85.0f, "Where the bend begins, in percent of width and height" );
	with_point ( bend, "end", 50.0f, 25.0f, "Where the bend ends, in percent of width and height" );
	with_number ( bend, "prestart", 1.0f, 0.0f, 2.0f, "What happens before the start: 0 hidden, 1 left as it is, 2 bent the other way" );
	with_shade ( bend,
		"spot = pos + 0.5; area = size;"
		"ax = area.x * p1.x / 100; ay = area.y * p1.y / 100; ex = area.x * p2.x / 100 - ax; ey = area.y * p2.y / 100 - ay;"
		"len = max(sqrt(ex * ex + ey * ey), 0.0001); tx = ex / len; ty = ey / len;"
		"th = clamp(p0.x, -180, 180) * 0.0174532925; sg = 1 - 2 * step(th, 0); ab = abs(th);"
		"nx = -ty * sg; ny = tx * sg; big = len / max(ab, 0.0001);"
		"ox = ax + nx * big; oy = ay + ny * big; vx = spot.x - ox; vy = spot.y - oy;"
		"ph = angle(vec(vx * tx + vy * ty, -(vx * nx + vy * ny), 0, 0)); ro = sqrt(vx * vx + vy * vy);"
		"ca = cos(ab); sa = sin(ab);"
		"endx = ox - nx * big * ca + tx * big * sa; endy = oy - ny * big * ca + ty * big * sa;"
		"wx = spot.x - endx; wy = spot.y - endy;"
		"after = 1 - step(ph, ab); before = 1 - step(0, ph);"
		"s = mix(ph * big, len + wx * (tx * ca + nx * sa) + wy * (ty * ca + ny * sa), after);"
		"d = mix(big - ro, wx * (nx * ca - tx * sa) + wy * (ny * ca - ty * sa), after);"
		"sx = ax + tx * s + nx * d; sy = ay + ty * s + ny * d;"
		"mode = clamp(floor(p3.x + 0.5), 0, 2);"
		"still = before * step(0.5, mode) * (1 - step(1.5, mode));"
		"sx = mix(sx, spot.x, still); sy = mix(sy, spot.y, still);"
		"keep = 1 - before * (1 - step(0.5, mode));"
		"live = step(0.0001, ab);"
		"sx = mix(spot.x, sx, live); sy = mix(spot.y, sy, live); keep = mix(1, keep, live);"
		"out = sample(vec(sx, sy, 0, 0)) * keep;" );

	kind& tube = catalog_add ( "bender", "Bender", "Distort", "Bends the layer sideways from a base point toward a top point, like a flexing tube, in four curve styles.", bender );

	with_number ( tube, "amount", 40.0f, -500.0f, 500.0f, "How far the top swings sideways, in percent of the length" );
	with_number ( tube, "style", 0.0f, 0.0f, 3.0f, "0 bend, 1 marilyn, 2 sharp, 3 boxer" );
	with_number ( tube, "adjust_to_distance", 1.0f, 0.0f, 1.0f, "1 measures the swing against the base to top distance, 0 against the frame height" );
	with_point ( tube, "top", 50.0f, 20.0f, "Top of the bend, in percent of width and height" );
	with_point ( tube, "base", 50.0f, 90.0f, "Base that stays put, in percent of width and height" );
	with_shade ( tube,
		"spot = pos + 0.5; area = size;"
		"bx = area.x * p4.x / 100; by = area.y * p4.y / 100; ex = area.x * p3.x / 100 - bx; ey = area.y * p3.y / 100 - by;"
		"len = max(sqrt(ex * ex + ey * ey), 0.0001); tx = ex / len; ty = ey / len;"
		"s = max(((spot.x - bx) * tx + (spot.y - by) * ty) / len, 0); inside = step(s, 1);"
		"st = clamp(floor(p1.x + 0.5), 0, 3);"
		"f = mix(1 + 2 * (s - 1), s * s, inside);"
		"f = mix(f, mix(1, s * s * (3 - 2 * s), inside), step(0.5, st));"
		"f = mix(f, mix(1 + 2 * (s - 1), max(s - 0.5, 0) * 2, inside), step(1.5, st));"
		"f = mix(f, mix(1 + 3 * (s - 1), s * s * s, inside), step(2.5, st));"
		"push = p0.x / 100 * mix(area.y, len, step(0.5, p2.x)) * f;"
		"out = sample(vec(spot.x + ty * push, spot.y - tx * push, 0, 0));" );
}