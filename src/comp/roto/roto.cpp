#include "comp/roto/roto.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void comp::roto_color ( const float* pixel, float* rgb ) {
	float alpha = pixel [ 3 ];

	for ( int32_t c = 0; c < 3; c++ )
		rgb [ c ] = alpha > 0.0001f ? draw::to_encoded ( base::clamp ( pixel [ c ] / alpha, 0.0f, 1.0f ) ) : 0.0f;
}

void comp::roto_cluster ( const base::list < float >& samples, int32_t wanted, base::list < float >& centers ) {
	int32_t count = samples.count ( ) / 3;
	int32_t k = base::least ( wanted, count );
	base::list < float > sums;
	base::list < int32_t > sizes;

	centers.clear ( );

	if ( k < 1 )
		return;

	for ( int32_t i = 0; i < k; i++ )
		for ( int32_t c = 0; c < 3; c++ )
			centers.push ( samples [ ( i * count / k ) * 3 + c ] );

	sums.resize ( k * 3 );
	sizes.resize ( k );

	for ( int32_t round = 0; round < 10; round++ ) {
		for ( int32_t i = 0; i < k * 3; i++ )
			sums [ i ] = 0.0f;

		for ( int32_t i = 0; i < k; i++ )
			sizes [ i ] = 0;

		for ( int32_t s = 0; s < count; s++ ) {
			int32_t best = 0;
			float nearest = 1.0e30f;

			for ( int32_t i = 0; i < k; i++ ) {
				float dr = samples [ s * 3 ] - centers [ i * 3 ];
				float dg = samples [ s * 3 + 1 ] - centers [ i * 3 + 1 ];
				float db = samples [ s * 3 + 2 ] - centers [ i * 3 + 2 ];
				float far = dr * dr + dg * dg + db * db;

				if ( far < nearest ) {
					nearest = far;
					best = i;
				}
			}

			for ( int32_t c = 0; c < 3; c++ )
				sums [ best * 3 + c ] += samples [ s * 3 + c ];

			sizes [ best ]++;
		}

		for ( int32_t i = 0; i < k; i++ )
			if ( sizes [ i ] > 0 )
				for ( int32_t c = 0; c < 3; c++ )
					centers [ i * 3 + c ] = sums [ i * 3 + c ] / static_cast < float > ( sizes [ i ] );
	}
}

void comp::roto_region ( const base::list < float >& points, float dx, float dy, float radius, int32_t width, int32_t height, base::list < float >& cover ) {
	int32_t count = points.count ( ) / 2;

	cover.resize ( width * height );

	for ( int32_t i = 0; i < width * height; i++ )
		cover [ i ] = 0.0f;

	for ( int32_t s = 0; s < base::most ( count - 1, 1 ) && count > 0; s++ ) {
		float ax = points [ s * 2 ] + dx;
		float ay = points [ s * 2 + 1 ] + dy;
		float bx = count > 1 ? points [ s * 2 + 2 ] + dx : ax;
		float by = count > 1 ? points [ s * 2 + 3 ] + dy : ay;
		float vx = bx - ax;
		float vy = by - ay;
		float span = vx * vx + vy * vy;
		int32_t left = base::most ( static_cast < int32_t > ( base::least ( ax, bx ) - radius - 1.0f ), 0 );
		int32_t right = base::least ( static_cast < int32_t > ( base::most ( ax, bx ) + radius + 1.0f ), width - 1 );
		int32_t top = base::most ( static_cast < int32_t > ( base::least ( ay, by ) - radius - 1.0f ), 0 );
		int32_t bottom = base::least ( static_cast < int32_t > ( base::most ( ay, by ) + radius + 1.0f ), height - 1 );

		for ( int32_t y = top; y <= bottom; y++ ) {
			for ( int32_t x = left; x <= right; x++ ) {
				float px = static_cast < float > ( x ) + 0.5f - ax;
				float py = static_cast < float > ( y ) + 0.5f - ay;
				float along = span > 0.0001f ? base::clamp ( ( px * vx + py * vy ) / span, 0.0f, 1.0f ) : 0.0f;
				float ex = px - vx * along;
				float ey = py - vy * along;
				float here = base::clamp ( radius + 0.5f - base::root ( ex * ex + ey * ey ), 0.0f, 1.0f );
				float& kept = cover [ y * width + x ];

				kept = base::most ( kept, here );
			}
		}
	}
}

bool comp::roto_learn ( const draw::canvas& picture, roto& into ) {
	base::list < float > inside;
	base::list < float > around;
	base::list < float > keep_samples;
	base::list < float > drop_samples;
	float brush = base::most ( into.size * 0.5f, 1.0f );
	int32_t pixels = picture.width * picture.height;
	int32_t stride = base::most ( pixels / 400000, 1 );

	roto_region ( into.keep, 0.0f, 0.0f, brush, picture.width, picture.height, inside );

	if ( into.drop.empty ( ) ) {
		base::list < float > outer;
		base::list < float > inner;

		roto_region ( into.keep, 0.0f, 0.0f, into.reach + brush + into.size, picture.width, picture.height, outer );
		roto_region ( into.keep, 0.0f, 0.0f, into.reach + brush, picture.width, picture.height, inner );
		around.resize ( pixels );

		for ( int32_t i = 0; i < pixels; i++ )
			around [ i ] = outer [ i ] > 0.5f && inner [ i ] < 0.5f ? 1.0f : 0.0f;
	} else {
		roto_region ( into.drop, 0.0f, 0.0f, brush, picture.width, picture.height, around );
	}

	for ( int32_t i = 0; i < pixels; i += stride ) {
		const float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( pixel [ 3 ] < 0.05f )
			continue;

		roto_color ( pixel, rgb );

		base::list < float >& into_list = inside [ i ] > 0.5f ? keep_samples : drop_samples;

		if ( inside [ i ] <= 0.5f && around [ i ] <= 0.5f )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			into_list.push ( rgb [ c ] );
	}

	roto_cluster ( keep_samples, roto_colors, into.keep_colors );
	roto_cluster ( drop_samples, roto_colors, into.drop_colors );

	return !into.keep_colors.empty ( );
}

void comp::roto_offset ( const roto& from, double time, double rate, float& dx, float& dy ) {
	int32_t frames = from.shift.count ( ) / 2;
	int32_t index = base::clamp ( static_cast < int32_t > ( time * rate + 0.5 ) - from.first_frame, 0, base::most ( frames - 1, 0 ) );

	dx = frames > 0 ? from.shift [ index * 2 ] : 0.0f;
	dy = frames > 0 ? from.shift [ index * 2 + 1 ] : 0.0f;
}

float comp::roto_chance ( const roto& from, const float* rgb ) {
	float keep = 1.0e30f;
	float drop = 1.0e30f;

	for ( int32_t i = 0; i + 2 < from.keep_colors.count ( ); i += 3 ) {
		float dr = rgb [ 0 ] - from.keep_colors [ i ];
		float dg = rgb [ 1 ] - from.keep_colors [ i + 1 ];
		float db = rgb [ 2 ] - from.keep_colors [ i + 2 ];

		keep = base::least ( keep, dr * dr + dg * dg + db * db );
	}

	for ( int32_t i = 0; i + 2 < from.drop_colors.count ( ); i += 3 ) {
		float dr = rgb [ 0 ] - from.drop_colors [ i ];
		float dg = rgb [ 1 ] - from.drop_colors [ i + 1 ];
		float db = rgb [ 2 ] - from.drop_colors [ i + 2 ];

		drop = base::least ( drop, dr * dr + dg * dg + db * db );
	}

	if ( from.drop_colors.empty ( ) )
		return keep < 0.01f ? 1.0f : 0.0f;

	keep = base::root ( keep );
	drop = base::root ( drop );

	return drop / base::most ( keep + drop, 0.000001f );
}

void comp::roto_matte ( const roto& from, double time, double rate, const draw::canvas& picture, base::list < float >& matte ) {
	float dx = 0.0f;
	float dy = 0.0f;
	int32_t pixels = picture.width * picture.height;
	float steep = 1.0f + from.contrast / 10.0f;
	draw::canvas soft;

	roto_offset ( from, time, rate, dx, dy );
	roto_region ( from.keep, dx, dy, from.reach + from.size * 0.5f, picture.width, picture.height, matte );

	for ( int32_t i = 0; i < pixels; i++ ) {
		const float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( matte [ i ] <= 0.0f || pixel [ 3 ] <= 0.0f ) {
			matte [ i ] = 0.0f;

			continue;
		}

		roto_color ( pixel, rgb );
		matte [ i ] *= roto_chance ( from, rgb );
	}

	draw::canvas_size ( soft, picture.width, picture.height );

	for ( int32_t i = 0; i < pixels; i++ )
		for ( int32_t c = 0; c < 4; c++ )
			soft.rgba [ i * 4 + c ] = matte [ i ];

	fx::blur_canvas ( soft, 1.5f, 1.5f );

	for ( int32_t i = 0; i < pixels; i++ )
		soft.rgba [ i * 4 ] = soft.rgba [ i * 4 + 1 ] = soft.rgba [ i * 4 + 2 ] = soft.rgba [ i * 4 + 3 ] = base::clamp ( 0.5f + ( soft.rgba [ i * 4 ] - 0.5f ) * steep - from.choke / 100.0f, 0.0f, 1.0f );

	if ( from.feather > 0.25f )
		fx::blur_canvas ( soft, from.feather, from.feather );

	for ( int32_t i = 0; i < pixels; i++ )
		matte [ i ] = base::clamp ( soft.rgba [ i * 4 ], 0.0f, 1.0f );
}

void comp::roto_apply ( const roto& from, double time, double rate, draw::canvas& picture ) {
	base::list < float > matte;

	if ( !from.on || from.keep_colors.empty ( ) )
		return;

	roto_matte ( from, time, rate, picture, matte );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ )
		for ( int32_t c = 0; c < 4; c++ )
			picture.rgba [ i * 4 + c ] *= matte [ i ];
}

void comp::roto_write ( const roto& from, base::json& out ) {
	const base::list < float >* lists [ 5 ] = { &from.keep, &from.drop, &from.keep_colors, &from.drop_colors, &from.shift };
	const char* names [ 5 ] = { "keep", "drop", "keep_colors", "drop_colors", "shift" };

	base::json_put ( out, "on", from.on );
	base::json_put ( out, "at", from.at );
	base::json_put ( out, "size", static_cast < double > ( from.size ) );
	base::json_put ( out, "reach", static_cast < double > ( from.reach ) );
	base::json_put ( out, "feather", static_cast < double > ( from.feather ) );
	base::json_put ( out, "choke", static_cast < double > ( from.choke ) );
	base::json_put ( out, "contrast", static_cast < double > ( from.contrast ) );
	base::json_put ( out, "first_frame", static_cast < double > ( from.first_frame ) );

	for ( int32_t k = 0; k < 5; k++ ) {
		base::json& list = base::json_set ( out, names [ k ] );

		list.kind = base::json_kind::ARRAY;

		for ( float each : *lists [ k ] ) {
			base::json& part = base::json_add ( list );

			part.kind = base::json_kind::NUMBER;
			part.number = each;
		}
	}
}

bool comp::roto_read ( const base::json& from, roto& out ) {
	base::list < float >* lists [ 5 ] = { &out.keep, &out.drop, &out.keep_colors, &out.drop_colors, &out.shift };
	const char* names [ 5 ] = { "keep", "drop", "keep_colors", "drop_colors", "shift" };

	out = roto { };
	out.on = base::json_flag ( from, "on", false );
	out.at = base::json_number ( from, "at", 0.0 );
	out.size = static_cast < float > ( base::json_number ( from, "size", 20.0 ) );
	out.reach = static_cast < float > ( base::json_number ( from, "reach", 60.0 ) );
	out.feather = static_cast < float > ( base::json_number ( from, "feather", 2.0 ) );
	out.choke = static_cast < float > ( base::json_number ( from, "choke", 0.0 ) );
	out.contrast = static_cast < float > ( base::json_number ( from, "contrast", 50.0 ) );
	out.first_frame = static_cast < int32_t > ( base::json_number ( from, "first_frame", 0.0 ) );

	for ( int32_t k = 0; k < 5; k++ ) {
		const base::json* list = base::json_find ( from, names [ k ] );

		for ( int32_t i = 0; list && i < list->items.count ( ); i++ )
			lists [ k ]->push ( static_cast < float > ( list->items [ i ].number ) );
	}

	return out.keep.count ( ) % 2 == 0 && out.keep_colors.count ( ) % 3 == 0;
}