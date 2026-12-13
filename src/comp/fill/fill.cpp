#include "comp/fill/fill.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const char* const comp::fill_method_names [ static_cast < int32_t > ( fill_method::COUNT ) ] = { "time", "edge" };

bool comp::fill_method_from ( const char* name, fill_method& out ) {
	for ( int32_t i = 0; i < static_cast < int32_t > ( fill_method::COUNT ); i++ ) {
		if ( base::equal ( name, fill_method_names [ i ] ) ) {
			out = static_cast < fill_method > ( i );

			return true;
		}
	}

	return false;
}

void comp::fill_cover ( const fill& which, const draw::affine& place, int32_t width, int32_t height, base::list < float >& cover ) {
	base::list < float > corners;
	int32_t count = which.region.count ( ) / 2;
	float left = 1.0e30f;
	float right = -1.0e30f;
	float top = 1.0e30f;
	float bottom = -1.0e30f;

	cover.resize ( width * height );

	for ( int32_t i = 0; i < width * height; i++ )
		cover [ i ] = 0.0f;

	if ( count < 3 )
		return;

	for ( int32_t i = 0; i < count; i++ ) {
		float x = 0.0f;
		float y = 0.0f;

		draw::affine_apply ( place, which.region [ i * 2 ], which.region [ i * 2 + 1 ], x, y );
		corners.push ( x );
		corners.push ( y );
		left = base::least ( left, x );
		right = base::most ( right, x );
		top = base::least ( top, y );
		bottom = base::most ( bottom, y );
	}

	int32_t x0 = base::most ( static_cast < int32_t > ( base::floor ( left ) ), 0 );
	int32_t x1 = base::least ( static_cast < int32_t > ( base::ceil ( right ) ), width - 1 );
	int32_t y0 = base::most ( static_cast < int32_t > ( base::floor ( top ) ), 0 );
	int32_t y1 = base::least ( static_cast < int32_t > ( base::ceil ( bottom ) ), height - 1 );

	for ( int32_t y = y0; y <= y1; y++ ) {
		for ( int32_t x = x0; x <= x1; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			bool inside = false;

			for ( int32_t i = 0, k = count - 1; i < count; k = i++ ) {
				float ax = corners [ i * 2 ];
				float ay = corners [ i * 2 + 1 ];
				float bx = corners [ k * 2 ];
				float by = corners [ k * 2 + 1 ];

				if ( ( ay > py ) != ( by > py ) && px < ( bx - ax ) * ( py - ay ) / ( by - ay ) + ax )
					inside = !inside;
			}

			cover [ y * width + x ] = inside ? 1.0f : 0.0f;
		}
	}
}

void comp::fill_edges ( draw::canvas& picture, const base::list < float >& cover ) {
	int32_t width = picture.width;
	int32_t height = picture.height;
	base::list < uint8_t > known;
	base::list < int32_t > hole;
	base::list < int32_t > ready;

	known.resize ( width * height );

	for ( int32_t i = 0; i < width * height; i++ ) {
		known [ i ] = cover [ i ] < 0.5f ? 1 : 0;

		if ( !known [ i ] )
			hole.push ( i );
	}

	bool changed = !hole.empty ( );

	while ( changed ) {
		changed = false;
		ready.clear ( );

		for ( int32_t at : hole ) {
			if ( known [ at ] )
				continue;

			int32_t x = at % width;
			int32_t y = at / width;
			float sum [ 4 ] = { };
			int32_t found = 0;

			for ( int32_t dy = -1; dy <= 1; dy++ ) {
				for ( int32_t dx = -1; dx <= 1; dx++ ) {
					int32_t nx = x + dx;
					int32_t ny = y + dy;

					if ( ( dx == 0 && dy == 0 ) || nx < 0 || ny < 0 || nx >= width || ny >= height || !known [ ny * width + nx ] )
						continue;

					for ( int32_t c = 0; c < 4; c++ )
						sum [ c ] += picture.rgba [ ( ny * width + nx ) * 4 + c ];

					found++;
				}
			}

			if ( found == 0 )
				continue;

			for ( int32_t c = 0; c < 4; c++ )
				picture.rgba [ at * 4 + c ] = sum [ c ] / static_cast < float > ( found );

			ready.push ( at );
		}

		for ( int32_t at : ready )
			known [ at ] = 1;

		changed = !ready.empty ( );
	}

	for ( int32_t round = 0; round < 40; round++ ) {
		for ( int32_t at : hole ) {
			int32_t x = at % width;
			int32_t y = at / width;
			int32_t sides [ 4 ] = { x > 0 ? at - 1 : at, x + 1 < width ? at + 1 : at, y > 0 ? at - width : at, y + 1 < height ? at + width : at };

			for ( int32_t c = 0; c < 4; c++ )
				picture.rgba [ at * 4 + c ] = ( picture.rgba [ sides [ 0 ] * 4 + c ] + picture.rgba [ sides [ 1 ] * 4 + c ] + picture.rgba [ sides [ 2 ] * 4 + c ] + picture.rgba [ sides [ 3 ] * 4 + c ] ) * 0.25f;
		}
	}
}

float comp::fill_middle ( float* values, int32_t count ) {
	for ( int32_t i = 1; i < count; i++ ) {
		float held = values [ i ];
		int32_t k = i - 1;

		while ( k >= 0 && values [ k ] > held ) {
			values [ k + 1 ] = values [ k ];
			k--;
		}

		values [ k + 1 ] = held;
	}

	return count > 0 ? values [ count / 2 ] : 0.0f;
}

void comp::fill_write ( const fill& from, base::json& out ) {
	base::json_put ( out, "method", fill_method_names [ static_cast < int32_t > ( from.method ) ] );
	base::json_put ( out, "samples", static_cast < double > ( from.samples ) );
	base::json_put ( out, "from", from.from );
	base::json_put ( out, "to", from.to );
	base::json_put ( out, "soften", static_cast < double > ( from.soften ) );

	base::json& region = base::json_set ( out, "region" );

	region.kind = base::json_kind::ARRAY;

	for ( float each : from.region ) {
		base::json& part = base::json_add ( region );

		part.kind = base::json_kind::NUMBER;
		part.number = each;
	}
}

bool comp::fill_read ( const base::json& from, fill& out ) {
	const base::json* region = base::json_find ( from, "region" );

	out = fill { };

	if ( !fill_method_from ( base::json_text ( from, "method", "" ), out.method ) || !region )
		return false;

	out.samples = static_cast < int32_t > ( base::json_number ( from, "samples", 9.0 ) );
	out.from = base::json_number ( from, "from", 0.0 );
	out.to = base::json_number ( from, "to", -1.0 );
	out.soften = static_cast < float > ( base::json_number ( from, "soften", 1.0 ) );

	for ( int32_t i = 0; i < region->items.count ( ); i++ )
		out.region.push ( static_cast < float > ( region->items [ i ].number ) );

	return out.region.count ( ) >= 6 && out.region.count ( ) % 2 == 0;
}