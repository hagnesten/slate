#include "fx/bends/bends.h"
#include "fx/tools/tools.h"
#include "base/matrix/matrix.h"
#include "base/math/math.h"

void fx::warp_source ( int32_t style, float bend, float u1, float v1, float* out ) {
	float b = bend / 100.0f;
	float turn = 2.0f * base::pi;
	float us = u1;
	float vs = v1;

	if ( style <= 2 ) {
		float tm = b * 1.5707963f;
		float ab = base::absolute ( tm );
		float sg = tm <= 0.0f ? -1.0f : 1.0f;
		float big = 1.0f / base::most ( ab, 0.0001f );
		float dy = v1 * sg - big;
		float r = base::root ( u1 * u1 + dy * dy );
		float au = ab >= 0.0001f ? base::angle_of ( u1, -dy ) * big : u1;
		float av = ab >= 0.0001f ? ( big - r ) * sg : v1;
		float w = style == 0 ? 1.0f : style == 1 ? ( v1 + 1.0f ) * 0.5f : ( 1.0f - v1 ) * 0.5f;

		us = base::mix ( u1, au, w );
		vs = base::mix ( v1, av, w );
	} else if ( style == 3 ) {
		vs = v1 + 0.5f * b * ( 1.0f - u1 * u1 );
	} else if ( style == 4 ) {
		vs = v1 / base::most ( 1.0f + 0.5f * b * ( 1.0f - u1 * u1 ), 0.05f );
	} else if ( style == 5 ) {
		vs = v1 / base::most ( 1.0f + 0.5f * b * ( 1.0f - u1 * u1 ) * ( v1 + 1.0f ) * 0.5f, 0.05f );
	} else if ( style == 6 ) {
		vs = v1 / base::most ( 1.0f + 0.5f * b * ( 1.0f - u1 * u1 ) * ( 1.0f - v1 ) * 0.5f, 0.05f );
	} else if ( style == 7 || style == 8 || style == 10 ) {
		float a = style == 7 ? u1 * 3.14159265f : style == 8 ? 3.14159265f * ( u1 + 0.5f * v1 ) : u1 * 1.5707963f;

		a -= turn * base::floor ( a / turn );
		vs = v1 + ( style == 10 ? 0.5f : 0.3f ) * b * base::sine ( a );
	} else if ( style == 9 ) {
		vs = v1 / base::most ( 1.0f + 0.5f * b * ( 1.0f - u1 ) * ( 1.0f + u1 ) * ( 1.0f - 0.5f * u1 ), 0.05f );
	} else if ( style == 11 ) {
		float r = base::root ( u1 * u1 + v1 * v1 );
		float k = 1.0f - 0.5f * b * base::most ( 1.0f - r * r, 0.0f );

		us = u1 * k;
		vs = v1 * k;
	} else if ( style == 12 ) {
		us = u1 * ( 1.0f - 0.35f * b * base::most ( 1.0f - v1 * v1, 0.0f ) );
		vs = v1 * ( 1.0f - 0.35f * b * base::most ( 1.0f - u1 * u1, 0.0f ) );
	} else if ( style == 13 ) {
		us = u1 * ( 1.0f + 0.5f * b * base::most ( 1.0f - v1 * v1, 0.0f ) );
		vs = v1 * ( 1.0f - 0.3f * b * base::most ( 1.0f - u1 * u1, 0.0f ) );
	} else {
		float r = base::root ( u1 * u1 + v1 * v1 );
		float a = b * 3.14159265f * base::most ( 1.0f - r, 0.0f );

		a -= turn * base::floor ( a / turn );

		float c = base::cosine ( a );
		float s = base::sine ( a );

		us = u1 * c + v1 * s;
		vs = -u1 * s + v1 * c;
	}

	out [ 0 ] = us;
	out [ 1 ] = vs;
}

void fx::warp_styles ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	int32_t style = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ) ), 0, 14 );
	bool upright = values [ 1 ] [ 0 ] >= 0.5f;
	float half_x = static_cast < float > ( picture.width ) * 0.5f;
	float half_y = static_cast < float > ( picture.height ) * 0.5f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float u = ( static_cast < float > ( x ) + 0.5f - half_x ) / half_x;
			float v = ( static_cast < float > ( y ) + 0.5f - half_y ) / half_y;
			float across = values [ 3 ] [ 0 ] / 100.0f;
			float down = values [ 4 ] [ 0 ] / 100.0f;
			float u1 = u / base::most ( 1.0f + 0.5f * down * v, 0.05f );
			float v1 = v / base::most ( 1.0f + 0.5f * across * u, 0.05f );
			float found [ 2 ];

			warp_source ( style, values [ 2 ] [ 0 ], upright ? v1 : u1, upright ? u1 : v1, found );

			float sx = upright ? found [ 1 ] : found [ 0 ];
			float sy = upright ? found [ 0 ] : found [ 1 ];

			draw::canvas_sample ( source, half_x + sx * half_x, half_y + sy * half_y, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::optics_compensation ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float half = base::clamp ( values [ 0 ] [ 0 ], 0.01f, 179.0f ) * base::pi / 360.0f;
	bool reverse = values [ 1 ] [ 0 ] >= 0.5f;
	int32_t orientation = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 2 ] [ 0 ] + 0.5f ) ), 0, 2 );
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );
	float reach = orientation == 0 ? width * 0.5f : orientation == 1 ? height * 0.5f : base::root ( width * width + height * height ) * 0.5f;
	float fish = reach / half;
	float flat = reach * base::cosine ( half ) / base::sine ( half );
	float cx = width * values [ 3 ] [ 0 ] / 100.0f;
	float cy = height * values [ 3 ] [ 1 ] / 100.0f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float r = base::root ( dx * dx + dy * dy );
			float bent = base::least ( r / fish, 1.55f );
			float wide = flat * base::sine ( bent ) / base::cosine ( bent );
			float narrow = fish * base::angle_of ( r, flat );
			float scale = ( reverse ? narrow : wide ) / base::most ( r, 0.000001f );

			draw::canvas_sample ( source, cx + dx * scale, cy + dy * scale, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::pin_matrix ( const float corners [ 4 ] [ 2 ], float* back ) {
	float dx1 = corners [ 1 ] [ 0 ] - corners [ 2 ] [ 0 ];
	float dx2 = corners [ 3 ] [ 0 ] - corners [ 2 ] [ 0 ];
	float dy1 = corners [ 1 ] [ 1 ] - corners [ 2 ] [ 1 ];
	float dy2 = corners [ 3 ] [ 1 ] - corners [ 2 ] [ 1 ];
	float sx = corners [ 0 ] [ 0 ] - corners [ 1 ] [ 0 ] + corners [ 2 ] [ 0 ] - corners [ 3 ] [ 0 ];
	float sy = corners [ 0 ] [ 1 ] - corners [ 1 ] [ 1 ] + corners [ 2 ] [ 1 ] - corners [ 3 ] [ 1 ];
	float under_all = dx1 * dy2 - dy1 * dx2;
	float safe = base::absolute ( under_all ) < 0.0001f ? 1.0f : under_all;
	float g = ( sx * dy2 - sy * dx2 ) / safe;
	float h = ( dx1 * sy - dy1 * sx ) / safe;
	float a = corners [ 1 ] [ 0 ] - corners [ 0 ] [ 0 ] + g * corners [ 1 ] [ 0 ];
	float b = corners [ 3 ] [ 0 ] - corners [ 0 ] [ 0 ] + h * corners [ 3 ] [ 0 ];
	float c = corners [ 0 ] [ 0 ];
	float d = corners [ 1 ] [ 1 ] - corners [ 0 ] [ 1 ] + g * corners [ 1 ] [ 1 ];
	float e = corners [ 3 ] [ 1 ] - corners [ 0 ] [ 1 ] + h * corners [ 3 ] [ 1 ];
	float f = corners [ 0 ] [ 1 ];
	float made [ 9 ] = { e - f * h, c * h - b, b * f - c * e, f * g - d, a - c * g, c * d - a * f, d * h - e * g, b * g - a * h, a * e - b * d };
	float sign = made [ 8 ] < 0.0f ? -1.0f : 1.0f;

	for ( int32_t i = 0; i < 9; i++ )
		back [ i ] = made [ i ] * sign;
}

void fx::pin_corners ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], float corners [ 4 ] [ 2 ] ) {
	const int32_t order [ 4 ] = { 0, 1, 3, 2 };

	for ( int32_t i = 0; i < 4; i++ ) {
		corners [ i ] [ 0 ] = values [ order [ i ] ] [ 0 ] / 100.0f * static_cast < float > ( picture.width );
		corners [ i ] [ 1 ] = values [ order [ i ] ] [ 1 ] / 100.0f * static_cast < float > ( picture.height );
	}
}

void fx::pin_unbend ( const float corners [ 4 ] [ 2 ], float px, float py, float* out ) {
	float ex = corners [ 1 ] [ 0 ] - corners [ 0 ] [ 0 ];
	float ey = corners [ 1 ] [ 1 ] - corners [ 0 ] [ 1 ];
	float fx = corners [ 3 ] [ 0 ] - corners [ 0 ] [ 0 ];
	float fy = corners [ 3 ] [ 1 ] - corners [ 0 ] [ 1 ];
	float gx = corners [ 0 ] [ 0 ] - corners [ 1 ] [ 0 ] + corners [ 2 ] [ 0 ] - corners [ 3 ] [ 0 ];
	float gy = corners [ 0 ] [ 1 ] - corners [ 1 ] [ 1 ] + corners [ 2 ] [ 1 ] - corners [ 3 ] [ 1 ];
	float hx = px - corners [ 0 ] [ 0 ];
	float hy = py - corners [ 0 ] [ 1 ];
	float k2 = gx * fy - gy * fx;
	float k1 = ex * fy - ey * fx + hx * gy - hy * gx;
	float k0 = hx * ey - hy * ex;
	float lean = base::absolute ( k1 ) <= 0.000001f ? 0.000001f : k1;
	float flat_v = -k0 / lean;
	float flat_under = ex * lean - gx * k0;
	float flat_u = ( hx * lean + fx * k0 ) / ( base::absolute ( flat_under ) <= 0.000001f ? 0.000001f : flat_under );
	float wide = k1 * k1 - 4.0f * k0 * k2;
	float root = base::root ( base::most ( wide, 0.0f ) );
	float half = 0.5f / ( base::absolute ( k2 ) <= 0.000001f ? 0.000001f : k2 );
	float v1 = ( -k1 - root ) * half;
	float under_1 = ex + gx * v1;
	float u1 = ( hx - fx * v1 ) / ( base::absolute ( under_1 ) <= 0.000001f ? 0.000001f : under_1 );
	float v2 = ( -k1 + root ) * half;
	float under_2 = ex + gx * v2;
	float u2 = ( hx - fx * v2 ) / ( base::absolute ( under_2 ) <= 0.000001f ? 0.000001f : under_2 );
	bool first = u1 >= 0.0f && u1 <= 1.0f && v1 >= 0.0f && v1 <= 1.0f;
	float bent_u = first ? u1 : u2;
	float bent_v = first ? v1 : v2;
	bool linear_case = base::absolute ( k2 ) <= 0.001f;
	bool missing = !linear_case && wide < 0.0f;

	out [ 0 ] = missing ? -1.0f : linear_case ? flat_u : bent_u;
	out [ 1 ] = missing ? -1.0f : linear_case ? flat_v : bent_v;
}

void fx::power_pin ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float corners [ 4 ] [ 2 ];
	float back [ 9 ];
	float depth = base::clamp ( values [ 4 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float grow = values [ 5 ] [ 0 ] / 100.0f;
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );

	pin_corners ( picture, values, corners );
	pin_matrix ( corners, back );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float w = back [ 6 ] * px + back [ 7 ] * py + back [ 8 ];
			float safe = base::most ( w, 0.000001f );
			float hu = w >= 0.000001f ? ( back [ 0 ] * px + back [ 1 ] * py + back [ 2 ] ) / safe : -1.0f;
			float hv = w >= 0.000001f ? ( back [ 3 ] * px + back [ 4 ] * py + back [ 5 ] ) / safe : -1.0f;
			float flat [ 2 ];
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			pin_unbend ( corners, px, py, flat );

			float u = base::mix ( flat [ 0 ], hu, depth );
			float v = base::mix ( flat [ 1 ], hv, depth );

			out [ 0 ] = out [ 1 ] = out [ 2 ] = out [ 3 ] = 0.0f;

			if ( u < -0.01f || v < -0.01f || u > 1.01f || v > 1.01f )
				continue;

			draw::canvas_sample ( source, ( -grow + u * ( 1.0f + 2.0f * grow ) ) * width, ( -grow + v * ( 1.0f + 2.0f * grow ) ) * height, out );
		}
	}
}

void fx::power_pin_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float corners [ 4 ] [ 2 ];

	pin_corners ( picture, values, corners );
	pin_matrix ( corners, extra );
}

void fx::bezier_points ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], float* points ) {
	float sx = static_cast < float > ( picture.width ) / 100.0f;
	float sy = static_cast < float > ( picture.height ) / 100.0f;

	for ( int32_t i = 0; i < 4; i++ ) {
		points [ i * 2 ] = values [ i ] [ 0 ] * sx;
		points [ i * 2 + 1 ] = values [ i ] [ 1 ] * sy;
		points [ 8 + i * 4 ] = values [ 4 + i ] [ 0 ] * sx;
		points [ 8 + i * 4 + 1 ] = values [ 4 + i ] [ 1 ] * sy;
		points [ 8 + i * 4 + 2 ] = values [ 4 + i ] [ 2 ] * sx;
		points [ 8 + i * 4 + 3 ] = values [ 4 + i ] [ 3 ] * sy;
	}
}

void fx::bezier_curve ( const float* a, const float* b, const float* c, const float* d, float t, float* at, float* slope ) {
	float s = 1.0f - t;

	for ( int32_t k = 0; k < 2; k++ ) {
		at [ k ] = a [ k ] * s * s * s + b [ k ] * 3.0f * s * s * t + c [ k ] * 3.0f * s * t * t + d [ k ] * t * t * t;
		slope [ k ] = ( ( b [ k ] - a [ k ] ) * s * s + ( c [ k ] - b [ k ] ) * 2.0f * s * t + ( d [ k ] - c [ k ] ) * t * t ) * 3.0f;
	}
}

void fx::bezier_solve ( const float* points, float px, float py, float* out ) {
	const float* tl = points;
	const float* tr = points + 2;
	const float* br = points + 4;
	const float* bl = points + 6;
	const float* t1 = points + 8;
	const float* t2 = points + 10;
	const float* r1 = points + 12;
	const float* r2 = points + 14;
	const float* b1 = points + 16;
	const float* b2 = points + 18;
	const float* l1 = points + 20;
	const float* l2 = points + 22;
	float u = 0.5f;
	float v = 0.5f;

	for ( int32_t n = 0; n < 16; n++ ) {
		float a = 1.0f - u;
		float c = 1.0f - v;
		float top [ 2 ];
		float top_slope [ 2 ];
		float bottom [ 2 ];
		float bottom_slope [ 2 ];
		float left [ 2 ];
		float left_slope [ 2 ];
		float right [ 2 ];
		float right_slope [ 2 ];
		float here [ 2 ];
		float along_u [ 2 ];
		float along_v [ 2 ];

		bezier_curve ( tl, t1, t2, tr, u, top, top_slope );
		bezier_curve ( bl, b2, b1, br, u, bottom, bottom_slope );
		bezier_curve ( tl, l2, l1, bl, v, left, left_slope );
		bezier_curve ( tr, r1, r2, br, v, right, right_slope );

		for ( int32_t k = 0; k < 2; k++ ) {
			float corners = tl [ k ] * a * c + tr [ k ] * u * c + bl [ k ] * a * v + br [ k ] * u * v;

			here [ k ] = top [ k ] * c + bottom [ k ] * v + left [ k ] * a + right [ k ] * u - corners;
			along_u [ k ] = top_slope [ k ] * c + bottom_slope [ k ] * v - left [ k ] + right [ k ] - ( tr [ k ] * c - tl [ k ] * c + br [ k ] * v - bl [ k ] * v );
			along_v [ k ] = bottom [ k ] - top [ k ] + left_slope [ k ] * a + right_slope [ k ] * u - ( bl [ k ] * a - tl [ k ] * a + br [ k ] * u - tr [ k ] * u );
		}

		float ex = px - here [ 0 ];
		float ey = py - here [ 1 ];
		float det = along_u [ 0 ] * along_v [ 1 ] - along_u [ 1 ] * along_v [ 0 ];

		det = base::absolute ( det ) <= 0.000001f ? 0.000001f : det;
		u += base::clamp ( ( ex * along_v [ 1 ] - ey * along_v [ 0 ] ) / det, -0.5f, 0.5f );
		v += base::clamp ( ( along_u [ 0 ] * ey - along_u [ 1 ] * ex ) / det, -0.5f, 0.5f );
	}

	out [ 0 ] = u;
	out [ 1 ] = v;
}

void fx::bezier_warp ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float points [ 24 ];
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );

	bezier_points ( picture, values, points );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float found [ 2 ];
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			bezier_solve ( points, static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, found );
			out [ 0 ] = out [ 1 ] = out [ 2 ] = out [ 3 ] = 0.0f;

			if ( found [ 0 ] < -0.01f || found [ 1 ] < -0.01f || found [ 0 ] > 1.01f || found [ 1 ] > 1.01f )
				continue;

			draw::canvas_sample ( source, found [ 0 ] * width, found [ 1 ] * height, out );
		}
	}
}

void fx::bends_add ( ) {
	const float top_handles [ 4 ] = { 33.333333f, 0.0f, 66.666667f, 0.0f };
	const float right_handles [ 4 ] = { 100.0f, 33.333333f, 100.0f, 66.666667f };
	const float bottom_handles [ 4 ] = { 66.666667f, 100.0f, 33.333333f, 100.0f };
	const float left_handles [ 4 ] = { 0.0f, 66.666667f, 0.0f, 33.333333f };
	kind& bezier = catalog_add ( "bezier_warp", "Bezier warp", "Distort", "Reshapes the picture inside four curved edges, each a Bezier curve with its own two handles, for page curls, bulges and bent screens.", bezier_warp );

	with_point ( bezier, "top_left", 0.0f, 0.0f, "Top left corner, in percent of width and height" );
	with_point ( bezier, "top_right", 100.0f, 0.0f, "Top right corner, in percent of width and height" );
	with_point ( bezier, "bottom_right", 100.0f, 100.0f, "Bottom right corner, in percent of width and height" );
	with_point ( bezier, "bottom_left", 0.0f, 100.0f, "Bottom left corner, in percent of width and height" );
	with_values ( bezier, "top_tangents", top_handles, -1000.0f, 1000.0f, "Handles of the top edge, near the left corner then the right, as x, y, x, y in percent" );
	with_values ( bezier, "right_tangents", right_handles, -1000.0f, 1000.0f, "Handles of the right edge, near the top corner then the bottom, as x, y, x, y in percent" );
	with_values ( bezier, "bottom_tangents", bottom_handles, -1000.0f, 1000.0f, "Handles of the bottom edge, near the right corner then the left, as x, y, x, y in percent" );
	with_values ( bezier, "left_tangents", left_handles, -1000.0f, 1000.0f, "Handles of the left edge, near the bottom corner then the top, as x, y, x, y in percent" );
	with_shade ( bezier,
		"sc = vec(size.x, size.y, size.x, size.y) / 100;"
		"tl = vec(p0.x, p0.y, 0, 0) * sc; tr = vec(p1.x, p1.y, 0, 0) * sc; br = vec(p2.x, p2.y, 0, 0) * sc; bl = vec(p3.x, p3.y, 0, 0) * sc;"
		"t1 = vec(p4.x, p4.y, 0, 0) * sc; t2 = vec(p4.z, p4.w, 0, 0) * sc; r1 = vec(p5.x, p5.y, 0, 0) * sc; r2 = vec(p5.z, p5.w, 0, 0) * sc;"
		"b1 = vec(p6.x, p6.y, 0, 0) * sc; b2 = vec(p6.z, p6.w, 0, 0) * sc; l1 = vec(p7.x, p7.y, 0, 0) * sc; l2 = vec(p7.z, p7.w, 0, 0) * sc;"
		"q = vec(pos.x + 0.5, pos.y + 0.5, 0, 0); u = 0.5; v = 0.5;"
		"repeat n from 0 to 15 {"
		"  a = 1 - u; c = 1 - v;"
		"  top = tl * a * a * a + t1 * 3 * a * a * u + t2 * 3 * a * u * u + tr * u * u * u;"
		"  dtop = ((t1 - tl) * a * a + (t2 - t1) * 2 * a * u + (tr - t2) * u * u) * 3;"
		"  bot = bl * a * a * a + b2 * 3 * a * a * u + b1 * 3 * a * u * u + br * u * u * u;"
		"  dbot = ((b2 - bl) * a * a + (b1 - b2) * 2 * a * u + (br - b1) * u * u) * 3;"
		"  lef = tl * c * c * c + l2 * 3 * c * c * v + l1 * 3 * c * v * v + bl * v * v * v;"
		"  dlef = ((l2 - tl) * c * c + (l1 - l2) * 2 * c * v + (bl - l1) * v * v) * 3;"
		"  rig = tr * c * c * c + r1 * 3 * c * c * v + r2 * 3 * c * v * v + br * v * v * v;"
		"  drig = ((r1 - tr) * c * c + (r2 - r1) * 2 * c * v + (br - r2) * v * v) * 3;"
		"  corners = tl * a * c + tr * u * c + bl * a * v + br * u * v;"
		"  here = top * c + bot * v + lef * a + rig * u - corners;"
		"  cu = dtop * c + dbot * v - lef + rig - (tr * c - tl * c + br * v - bl * v);"
		"  cv = bot - top + dlef * a + drig * u - (bl * a - tl * a + br * u - tr * u);"
		"  e = q - here;"
		"  det = cu.x * cv.y - cu.y * cv.x; det = mix(det, 0.000001, step(abs(det), 0.000001));"
		"  u = u + clamp((e.x * cv.y - e.y * cv.x) / det, -0.5, 0.5);"
		"  v = v + clamp((cu.x * e.y - cu.y * e.x) / det, -0.5, 0.5);"
		"}"
		"inside = step(-0.01, u) * step(u, 1.01) * step(-0.01, v) * step(v, 1.01);"
		"out = sample(vec(u * size.x, v * size.y, 0, 0)) * inside;" );

	kind& warp = catalog_add ( "warp", "Warp", "Distort", "Bends the layer into one of fifteen shapes, from arcs and flags to a fisheye or a twist, with extra horizontal and vertical perspective.", warp_styles );

	with_number ( warp, "style", 0.0f, 0.0f, 14.0f, "0 arc, 1 arc lower, 2 arc upper, 3 arch, 4 bulge, 5 shell lower, 6 shell upper, 7 flag, 8 wave, 9 fish, 10 rise, 11 fisheye, 12 inflate, 13 squeeze, 14 twist" );
	with_number ( warp, "axis", 0.0f, 0.0f, 1.0f, "0 bends along the width, 1 along the height" );
	with_number ( warp, "bend", 50.0f, -100.0f, 100.0f, "How strong the shape is, in percent; negative bends the other way" );
	with_number ( warp, "horizontal_distortion", 0.0f, -100.0f, 100.0f, "Makes one side taller than the other, in percent" );
	with_number ( warp, "vertical_distortion", 0.0f, -100.0f, 100.0f, "Makes the top wider than the bottom or the other way, in percent" );
	with_shade ( warp,
		"spot = pos + 0.5; hx = size.x * 0.5; hy = size.y * 0.5;"
		"u = (spot.x - hx) / hx; v = (spot.y - hy) / hy;"
		"u0 = u / max(1 + 0.5 * (p4.x / 100) * v, 0.05); v0 = v / max(1 + 0.5 * (p3.x / 100) * u, 0.05);"
		"up = step(0.5, p1.x); u1 = mix(u0, v0, up); v1 = mix(v0, u0, up);"
		"s = clamp(floor(p0.x + 0.5), 0, 14); b = p2.x / 100; turn = 6.2831853;"
		"tm = b * 1.5707963; ab = abs(tm); sg = 1 - 2 * step(tm, 0); big = 1 / max(ab, 0.0001);"
		"dy = v1 * sg - big; r = sqrt(u1 * u1 + dy * dy); ok = step(0.0001, ab);"
		"au = mix(u1, angle(vec(u1, -dy, 0, 0)) * big, ok); av = mix(v1, (big - r) * sg, ok);"
		"w = mix(mix(1, (v1 + 1) * 0.5, step(0.5, s)), (1 - v1) * 0.5, step(1.5, s));"
		"us = mix(u1, au, w); vs = mix(v1, av, w);"
		"t = step(2.5, s); us = mix(us, u1, t); vs = mix(vs, v1 + 0.5 * b * (1 - u1 * u1), t);"
		"t = step(3.5, s); vs = mix(vs, v1 / max(1 + 0.5 * b * (1 - u1 * u1), 0.05), t);"
		"t = step(4.5, s); vs = mix(vs, v1 / max(1 + 0.5 * b * (1 - u1 * u1) * (v1 + 1) * 0.5, 0.05), t);"
		"t = step(5.5, s); vs = mix(vs, v1 / max(1 + 0.5 * b * (1 - u1 * u1) * (1 - v1) * 0.5, 0.05), t);"
		"a = u1 * 3.14159265; a = a - turn * floor(a / turn);"
		"t = step(6.5, s); vs = mix(vs, v1 + 0.3 * b * sin(a), t);"
		"a = 3.14159265 * (u1 + 0.5 * v1); a = a - turn * floor(a / turn);"
		"t = step(7.5, s); vs = mix(vs, v1 + 0.3 * b * sin(a), t);"
		"t = step(8.5, s); vs = mix(vs, v1 / max(1 + 0.5 * b * (1 - u1) * (1 + u1) * (1 - 0.5 * u1), 0.05), t);"
		"a = u1 * 1.5707963; a = a - turn * floor(a / turn);"
		"t = step(9.5, s); vs = mix(vs, v1 + 0.5 * b * sin(a), t);"
		"r = sqrt(u1 * u1 + v1 * v1); k = 1 - 0.5 * b * max(1 - r * r, 0);"
		"t = step(10.5, s); us = mix(us, u1 * k, t); vs = mix(vs, v1 * k, t);"
		"t = step(11.5, s); us = mix(us, u1 * (1 - 0.35 * b * max(1 - v1 * v1, 0)), t); vs = mix(vs, v1 * (1 - 0.35 * b * max(1 - u1 * u1, 0)), t);"
		"t = step(12.5, s); us = mix(us, u1 * (1 + 0.5 * b * max(1 - v1 * v1, 0)), t); vs = mix(vs, v1 * (1 - 0.3 * b * max(1 - u1 * u1, 0)), t);"
		"a = b * 3.14159265 * max(1 - r, 0); a = a - turn * floor(a / turn); c = cos(a); sn = sin(a);"
		"t = step(13.5, s); us = mix(us, u1 * c + v1 * sn, t); vs = mix(vs, -u1 * sn + v1 * c, t);"
		"fx = mix(us, vs, up); fy = mix(vs, us, up);"
		"out = sample(vec(hx + fx * hx, hy + fy * hy, 0, 0));" );

	kind& optics = catalog_add ( "optics_compensation", "Optics compensation", "Distort", "Adds the barrel bend of a wide lens with a given field of view, or with reverse on takes that bend back out of footage shot through one.", optics_compensation );

	with_number ( optics, "field_of_view", 50.0f, 0.0f, 179.0f, "Field of view of the lens, in degrees; larger bends more" );
	with_number ( optics, "reverse", 0.0f, 0.0f, 1.0f, "1 removes the lens bend instead of adding it" );
	with_number ( optics, "orientation", 0.0f, 0.0f, 2.0f, "Which size the field of view spans: 0 width, 1 height, 2 diagonal" );
	with_point ( optics, "view_center", 50.0f, 50.0f, "Center of the lens, in percent of width and height" );
	with_shade ( optics,
		"spot = pos + 0.5; area = size;"
		"half = clamp(p0.x, 0.01, 179) * 3.14159265 / 360;"
		"o = clamp(floor(p2.x + 0.5), 0, 2);"
		"reach = mix(mix(area.x * 0.5, area.y * 0.5, step(0.5, o)), sqrt(area.x * area.x + area.y * area.y) * 0.5, step(1.5, o));"
		"fish = reach / half; flat = reach * cos(half) / sin(half);"
		"cx = area.x * p3.x / 100; cy = area.y * p3.y / 100;"
		"dx = spot.x - cx; dy = spot.y - cy; r = sqrt(dx * dx + dy * dy);"
		"bent = min(r / fish, 1.55);"
		"wide = flat * sin(bent) / cos(bent);"
		"narrow = fish * angle(vec(r, flat, 0, 0));"
		"k = mix(wide, narrow, step(0.5, p1.x)) / max(r, 0.000001);"
		"out = sample(vec(cx + dx * k, cy + dy * k, 0, 0));" );

	kind& pin = catalog_add ( "power_pin", "Power pin", "Distort", "Pins the four corners of the picture anywhere, with a perspective amount that eases from flat to full depth and an expansion that brings in what lies past the edges.", power_pin );

	with_point ( pin, "top_left", 0.0f, 0.0f, "Where the top left corner goes, in percent of width and height" );
	with_point ( pin, "top_right", 100.0f, 0.0f, "Where the top right corner goes, in percent of width and height" );
	with_point ( pin, "bottom_left", 0.0f, 100.0f, "Where the bottom left corner goes, in percent of width and height" );
	with_point ( pin, "bottom_right", 100.0f, 100.0f, "Where the bottom right corner goes, in percent of width and height" );
	with_number ( pin, "perspective", 100.0f, 0.0f, 100.0f, "How much depth the pinned picture keeps, in percent; 0 stretches it flat" );
	with_number ( pin, "expansion", 0.0f, -45.0f, 100.0f, "How far past each edge the pinned area reaches, in percent of the size" );
	with_shade ( pin,
		"spot = pos + 0.5; area = size;"
		"ax = p0.x / 100 * area.x; ay = p0.y / 100 * area.y; bx = p1.x / 100 * area.x; by = p1.y / 100 * area.y;"
		"cx = p3.x / 100 * area.x; cy = p3.y / 100 * area.y; dx = p2.x / 100 * area.x; dy = p2.y / 100 * area.y;"
		"w = p9.z * spot.x + p9.w * spot.y + p10.x; live = step(0.000001, w); safe = max(w, 0.000001);"
		"hu = mix(-1, (p8.x * spot.x + p8.y * spot.y + p8.z) / safe, live); hv = mix(-1, (p8.w * spot.x + p9.x * spot.y + p9.y) / safe, live);"
		"ex = bx - ax; ey = by - ay; fx = dx - ax; fy = dy - ay; gx = ax - bx + cx - dx; gy = ay - by + cy - dy; qx = spot.x - ax; qy = spot.y - ay;"
		"k2 = gx * fy - gy * fx; k1 = ex * fy - ey * fx + qx * gy - qy * gx; k0 = qx * ey - qy * ex;"
		"lean = mix(k1, 0.000001, step(abs(k1), 0.000001)); flatv = -k0 / lean;"
		"fu = ex * lean - gx * k0; flatu = (qx * lean + fx * k0) / mix(fu, 0.000001, step(abs(fu), 0.000001));"
		"wide = k1 * k1 - 4 * k0 * k2; root = sqrt(max(wide, 0)); half = 0.5 / mix(k2, 0.000001, step(abs(k2), 0.000001));"
		"v1 = (-k1 - root) * half; d1 = ex + gx * v1; u1 = (qx - fx * v1) / mix(d1, 0.000001, step(abs(d1), 0.000001));"
		"v2 = (-k1 + root) * half; d2 = ex + gx * v2; u2 = (qx - fx * v2) / mix(d2, 0.000001, step(abs(d2), 0.000001));"
		"first = step(0, u1) * step(u1, 1) * step(0, v1) * step(v1, 1);"
		"bu = mix(u2, u1, first); bv = mix(v2, v1, first);"
		"lin = step(abs(k2), 0.001); miss = (1 - lin) * (1 - step(0, wide));"
		"pu = mix(mix(bu, flatu, lin), -1, miss); pv = mix(mix(bv, flatv, lin), -1, miss);"
		"depth = clamp(p4.x / 100, 0, 1); u = mix(pu, hu, depth); v = mix(pv, hv, depth);"
		"inside = step(-0.01, u) * step(-0.01, v) * step(u, 1.01) * step(v, 1.01);"
		"g = p5.x / 100;"
		"out = sample(vec((-g + u * (1 + 2 * g)) * area.x, (-g + v * (1 + 2 * g)) * area.y, 0, 0)) * inside;" );
	prepare_named ( "power_pin", power_pin_prepare );
}