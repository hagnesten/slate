#include "comp/puppet/puppet.h"
#include "base/math/math.h"

void comp::puppet_move ( const float* rest, const float* now, int32_t pins, float x, float y, float& out_x, float& out_y ) {
	float total = 0.0f;
	float rest_x = 0.0f;
	float rest_y = 0.0f;
	float now_x = 0.0f;
	float now_y = 0.0f;
	float turn_re = 0.0f;
	float turn_im = 0.0f;
	float weights [ puppet_most ] = { };

	out_x = x;
	out_y = y;

	if ( pins < 1 )
		return;

	for ( int32_t i = 0; i < pins; i++ ) {
		float dx = rest [ i * 2 ] - x;
		float dy = rest [ i * 2 + 1 ] - y;
		float far = dx * dx + dy * dy;

		if ( far < 0.000001f ) {
			out_x = now [ i * 2 ];
			out_y = now [ i * 2 + 1 ];

			return;
		}

		weights [ i ] = 1.0f / far;
		total += weights [ i ];
		rest_x += weights [ i ] * rest [ i * 2 ];
		rest_y += weights [ i ] * rest [ i * 2 + 1 ];
		now_x += weights [ i ] * now [ i * 2 ];
		now_y += weights [ i ] * now [ i * 2 + 1 ];
	}

	rest_x /= total;
	rest_y /= total;
	now_x /= total;
	now_y /= total;

	for ( int32_t i = 0; i < pins; i++ ) {
		float px = rest [ i * 2 ] - rest_x;
		float py = rest [ i * 2 + 1 ] - rest_y;
		float qx = now [ i * 2 ] - now_x;
		float qy = now [ i * 2 + 1 ] - now_y;

		turn_re += weights [ i ] * ( px * qx + py * qy );
		turn_im += weights [ i ] * ( px * qy - py * qx );
	}

	float dx = x - rest_x;
	float dy = y - rest_y;
	float rx = dx * turn_re - dy * turn_im;
	float ry = dx * turn_im + dy * turn_re;
	float length = base::root ( rx * rx + ry * ry );
	float reach = base::root ( dx * dx + dy * dy );

	if ( length < 0.000001f ) {
		out_x = dx + now_x;
		out_y = dy + now_y;

		return;
	}

	out_x = rx / length * reach + now_x;
	out_y = ry / length * reach + now_y;
}

void comp::puppet_triangle ( const draw::canvas& source, const float* from, const float* to, base::list < uint8_t >& written, draw::canvas& picture ) {
	float area = ( to [ 2 ] - to [ 0 ] ) * ( to [ 5 ] - to [ 1 ] ) - ( to [ 4 ] - to [ 0 ] ) * ( to [ 3 ] - to [ 1 ] );

	if ( base::absolute ( area ) < 0.0001f )
		return;

	int32_t left = base::most ( static_cast < int32_t > ( base::floor ( base::least ( to [ 0 ], base::least ( to [ 2 ], to [ 4 ] ) ) ) ), 0 );
	int32_t right = base::least ( static_cast < int32_t > ( base::ceil ( base::most ( to [ 0 ], base::most ( to [ 2 ], to [ 4 ] ) ) ) ), picture.width - 1 );
	int32_t top = base::most ( static_cast < int32_t > ( base::floor ( base::least ( to [ 1 ], base::least ( to [ 3 ], to [ 5 ] ) ) ) ), 0 );
	int32_t bottom = base::least ( static_cast < int32_t > ( base::ceil ( base::most ( to [ 1 ], base::most ( to [ 3 ], to [ 5 ] ) ) ) ), picture.height - 1 );

	for ( int32_t y = top; y <= bottom; y++ ) {
		for ( int32_t x = left; x <= right; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float a = ( ( to [ 2 ] - px ) * ( to [ 5 ] - py ) - ( to [ 4 ] - px ) * ( to [ 3 ] - py ) ) / area;
			float b = ( ( to [ 4 ] - px ) * ( to [ 1 ] - py ) - ( to [ 0 ] - px ) * ( to [ 5 ] - py ) ) / area;
			float c = 1.0f - a - b;

			float closest = base::least ( a, base::least ( b, c ) );
			uint8_t& seen = written [ y * picture.width + x ];

			if ( closest < -0.0005f || ( seen && closest < 0.0005f ) )
				continue;

			float found [ 4 ];
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			draw::canvas_sample ( source, from [ 0 ] * a + from [ 2 ] * b + from [ 4 ] * c, from [ 1 ] * a + from [ 3 ] * b + from [ 5 ] * c, found );

			for ( int32_t k = 0; k < 4; k++ )
				pixel [ k ] = seen ? found [ k ] + pixel [ k ] * ( 1.0f - found [ 3 ] ) : found [ k ];

			seen = 1;
		}
	}
}

void comp::puppet_warp ( const float* rest, const float* now, int32_t pins, const puppet_shape& shape, const draw::affine& place, draw::canvas& picture ) {
	int32_t across = base::clamp ( shape.across, 1, 256 );
	int32_t down = base::clamp ( shape.down, 1, 256 );
	base::list < float > from;
	base::list < float > to;
	base::list < uint8_t > written;
	draw::canvas source = picture;

	if ( pins < 1 || shape.wide <= 0.0f || shape.tall <= 0.0f )
		return;

	from.resize ( ( across + 1 ) * ( down + 1 ) * 2 );
	to.resize ( ( across + 1 ) * ( down + 1 ) * 2 );
	written.resize ( picture.width * picture.height );

	for ( int32_t i = 0; i < written.count ( ); i++ )
		written [ i ] = 0;

	for ( int32_t i = 0; i < picture.rgba.count ( ); i++ )
		picture.rgba [ i ] = 0.0f;

	for ( int32_t row = 0; row <= down; row++ ) {
		for ( int32_t column = 0; column <= across; column++ ) {
			float x = shape.left + shape.wide * static_cast < float > ( column ) / static_cast < float > ( across );
			float y = shape.top + shape.tall * static_cast < float > ( row ) / static_cast < float > ( down );
			float mx = 0.0f;
			float my = 0.0f;
			int32_t at = ( row * ( across + 1 ) + column ) * 2;

			puppet_move ( rest, now, pins, x, y, mx, my );
			draw::affine_apply ( place, x, y, from [ at ], from [ at + 1 ] );
			draw::affine_apply ( place, mx, my, to [ at ], to [ at + 1 ] );
		}
	}

	for ( int32_t row = 0; row < down; row++ ) {
		for ( int32_t column = 0; column < across; column++ ) {
			int32_t corner [ 4 ] = { row * ( across + 1 ) + column, row * ( across + 1 ) + column + 1, ( row + 1 ) * ( across + 1 ) + column, ( row + 1 ) * ( across + 1 ) + column + 1 };
			int32_t halves [ 2 ] [ 3 ] = { { corner [ 0 ], corner [ 1 ], corner [ 2 ] }, { corner [ 1 ], corner [ 3 ], corner [ 2 ] } };

			for ( int32_t h = 0; h < 2; h++ ) {
				float source_points [ 6 ];
				float target_points [ 6 ];

				for ( int32_t k = 0; k < 3; k++ ) {
					source_points [ k * 2 ] = from [ halves [ h ] [ k ] * 2 ];
					source_points [ k * 2 + 1 ] = from [ halves [ h ] [ k ] * 2 + 1 ];
					target_points [ k * 2 ] = to [ halves [ h ] [ k ] * 2 ];
					target_points [ k * 2 + 1 ] = to [ halves [ h ] [ k ] * 2 + 1 ];
				}

				puppet_triangle ( source, source_points, target_points, written, picture );
			}
		}
	}
}

void comp::puppet_write ( const base::list < puppet_pin >& from, base::json& out ) {
	out.kind = base::json_kind::ARRAY;

	for ( const puppet_pin& each : from ) {
		base::json& made = base::json_add ( out );

		base::json_put ( made, "name", each.name.get ( ) );
		base::json_put ( made, "x", static_cast < double > ( each.rest [ 0 ] ) );
		base::json_put ( made, "y", static_cast < double > ( each.rest [ 1 ] ) );
	}
}

bool comp::puppet_read ( const base::json& from, base::list < puppet_pin >& out ) {
	out.clear ( );

	for ( const base::json& each : from.items ) {
		puppet_pin& made = out.emplace ( );

		made.name = base::text ( base::json_text ( each, "name", "" ) );
		made.rest [ 0 ] = static_cast < float > ( base::json_number ( each, "x", 0.0 ) );
		made.rest [ 1 ] = static_cast < float > ( base::json_number ( each, "y", 0.0 ) );

		if ( made.name.empty ( ) )
			return false;
	}

	return out.count ( ) <= puppet_most;
}