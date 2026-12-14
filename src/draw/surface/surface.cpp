#include "draw/surface/surface.h"
#include "base/math/math.h"

draw::color draw::from_hex ( uint32_t rgb, float alpha ) {
	color made;

	made.r = static_cast < float > ( ( rgb >> 16 ) & 255 ) / 255.0f;
	made.g = static_cast < float > ( ( rgb >> 8 ) & 255 ) / 255.0f;
	made.b = static_cast < float > ( rgb & 255 ) / 255.0f;
	made.a = alpha;

	return made;
}

uint32_t draw::pack ( color value ) {
	uint32_t r = static_cast < uint32_t > ( base::clamp ( value.r, 0.0f, 1.0f ) * 255.0f + 0.5f );
	uint32_t g = static_cast < uint32_t > ( base::clamp ( value.g, 0.0f, 1.0f ) * 255.0f + 0.5f );
	uint32_t b = static_cast < uint32_t > ( base::clamp ( value.b, 0.0f, 1.0f ) * 255.0f + 0.5f );

	return 0xFF000000u | ( r << 16 ) | ( g << 8 ) | b;
}

draw::rect draw::inset ( rect area, float by ) {
	rect made;

	made.x = area.x + by;
	made.y = area.y + by;
	made.w = base::most ( area.w - by * 2.0f, 0.0f );
	made.h = base::most ( area.h - by * 2.0f, 0.0f );

	return made;
}

draw::rect draw::overlap ( rect a, rect b ) {
	rect made;
	float right = base::least ( a.x + a.w, b.x + b.w );
	float bottom = base::least ( a.y + a.h, b.y + b.h );

	made.x = base::most ( a.x, b.x );
	made.y = base::most ( a.y, b.y );
	made.w = base::most ( right - made.x, 0.0f );
	made.h = base::most ( bottom - made.y, 0.0f );

	return made;
}

bool draw::inside ( rect area, float x, float y ) {
	return x >= area.x && y >= area.y && x < area.x + area.w && y < area.y + area.h;
}

void draw::surface_size_raw ( surface& target, int32_t width, int32_t height ) {
	target.width = base::most ( width, 0 );
	target.height = base::most ( height, 0 );
	target.pixels.resize_raw ( target.width * target.height );
	target.clip.x = 0.0f;
	target.clip.y = 0.0f;
	target.clip.w = static_cast < float > ( target.width );
	target.clip.h = static_cast < float > ( target.height );
}

void draw::surface_size ( surface& target, int32_t width, int32_t height ) {
	target.width = base::most ( width, 0 );
	target.height = base::most ( height, 0 );
	target.pixels.resize ( target.width * target.height );
	target.clip.x = 0.0f;
	target.clip.y = 0.0f;
	target.clip.w = static_cast < float > ( target.width );
	target.clip.h = static_cast < float > ( target.height );
}

void draw::clear ( surface& target, color value ) {
	uint32_t packed = pack ( value );

	for ( uint32_t& pixel : target.pixels )
		pixel = packed;
}

void draw::blend ( surface& target, int32_t x, int32_t y, color value, float cover ) {
	if ( x < 0 || y < 0 || x >= target.width || y >= target.height )
		return;

	float fx = static_cast < float > ( x );
	float fy = static_cast < float > ( y );

	if ( fx < target.clip.x || fy < target.clip.y || fx >= target.clip.x + target.clip.w || fy >= target.clip.y + target.clip.h )
		return;

	float alpha = base::clamp ( value.a * cover, 0.0f, 1.0f );

	if ( alpha <= 0.0f )
		return;

	uint32_t& pixel = target.pixels [ y * target.width + x ];

	if ( alpha >= 0.999f ) {
		pixel = pack ( value );

		return;
	}

	uint32_t over_r = static_cast < uint32_t > ( base::clamp ( value.r, 0.0f, 1.0f ) * 255.0f + 0.5f );
	uint32_t over_g = static_cast < uint32_t > ( base::clamp ( value.g, 0.0f, 1.0f ) * 255.0f + 0.5f );
	uint32_t over_b = static_cast < uint32_t > ( base::clamp ( value.b, 0.0f, 1.0f ) * 255.0f + 0.5f );
	uint32_t weight = static_cast < uint32_t > ( alpha * 256.0f + 0.5f );
	uint32_t under_r = ( pixel >> 16 ) & 255;
	uint32_t under_g = ( pixel >> 8 ) & 255;
	uint32_t under_b = pixel & 255;
	uint32_t r = ( under_r * ( 256 - weight ) + over_r * weight + 128 ) >> 8;
	uint32_t g = ( under_g * ( 256 - weight ) + over_g * weight + 128 ) >> 8;
	uint32_t b = ( under_b * ( 256 - weight ) + over_b * weight + 128 ) >> 8;

	pixel = 0xFF000000u | ( r << 16 ) | ( g << 8 ) | b;
}

void draw::fill_span ( surface& target, int32_t y, int32_t from, int32_t to, color value ) {
	float fy = static_cast < float > ( y );

	if ( y < 0 || y >= target.height || fy < target.clip.y || fy >= target.clip.y + target.clip.h )
		return;

	from = base::most ( from, base::most ( 0, static_cast < int32_t > ( base::ceil ( target.clip.x ) ) ) );
	to = base::least ( to, base::least ( target.width, static_cast < int32_t > ( base::ceil ( target.clip.x + target.clip.w ) ) ) );

	float alpha = base::clamp ( value.a, 0.0f, 1.0f );

	if ( from >= to || alpha <= 0.0f )
		return;

	uint32_t* row = target.pixels.data ( ) + static_cast < int64_t > ( y ) * target.width;

	if ( alpha >= 0.999f ) {
		uint32_t packed = pack ( value );

		for ( int32_t x = from; x < to; x++ )
			row [ x ] = packed;

		return;
	}

	uint32_t over_r = static_cast < uint32_t > ( base::clamp ( value.r, 0.0f, 1.0f ) * 255.0f + 0.5f );
	uint32_t over_g = static_cast < uint32_t > ( base::clamp ( value.g, 0.0f, 1.0f ) * 255.0f + 0.5f );
	uint32_t over_b = static_cast < uint32_t > ( base::clamp ( value.b, 0.0f, 1.0f ) * 255.0f + 0.5f );
	uint32_t weight = static_cast < uint32_t > ( alpha * 256.0f + 0.5f );
	uint32_t keep = 256 - weight;
	uint32_t add_r = over_r * weight + 128;
	uint32_t add_g = over_g * weight + 128;
	uint32_t add_b = over_b * weight + 128;

	for ( int32_t x = from; x < to; x++ ) {
		uint32_t pixel = row [ x ];
		uint32_t r = ( ( ( pixel >> 16 ) & 255 ) * keep + add_r ) >> 8;
		uint32_t g = ( ( ( pixel >> 8 ) & 255 ) * keep + add_g ) >> 8;
		uint32_t b = ( ( pixel & 255 ) * keep + add_b ) >> 8;

		row [ x ] = 0xFF000000u | ( r << 16 ) | ( g << 8 ) | b;
	}
}

void draw::fill ( surface& target, rect area, color value ) {
	rect seen = overlap ( area, target.clip );

	if ( seen.w <= 0.0f || seen.h <= 0.0f )
		return;

	int32_t x0 = static_cast < int32_t > ( base::floor ( seen.x ) );
	int32_t y0 = static_cast < int32_t > ( base::floor ( seen.y ) );
	int32_t x1 = static_cast < int32_t > ( base::ceil ( seen.x + seen.w ) );
	int32_t y1 = static_cast < int32_t > ( base::ceil ( seen.y + seen.h ) );
	int32_t solid_x0 = static_cast < int32_t > ( base::ceil ( seen.x ) );
	int32_t solid_x1 = static_cast < int32_t > ( base::floor ( seen.x + seen.w ) );

	for ( int32_t y = y0; y < y1; y++ ) {
		float cover_y = base::least ( static_cast < float > ( y + 1 ), seen.y + seen.h ) - base::most ( static_cast < float > ( y ), seen.y );

		if ( cover_y == 1.0f && solid_x1 > solid_x0 ) {
			for ( int32_t x = x0; x < solid_x0; x++ )
				blend ( target, x, y, value, base::least ( static_cast < float > ( x + 1 ), seen.x + seen.w ) - base::most ( static_cast < float > ( x ), seen.x ) );

			fill_span ( target, y, solid_x0, solid_x1, value );

			for ( int32_t x = solid_x1; x < x1; x++ )
				blend ( target, x, y, value, base::least ( static_cast < float > ( x + 1 ), seen.x + seen.w ) - base::most ( static_cast < float > ( x ), seen.x ) );

			continue;
		}

		for ( int32_t x = x0; x < x1; x++ ) {
			float cover_x = base::least ( static_cast < float > ( x + 1 ), seen.x + seen.w ) - base::most ( static_cast < float > ( x ), seen.x );

			blend ( target, x, y, value, cover_x * cover_y );
		}
	}
}

float draw::round_cover ( rect area, float radius, float px, float py ) {
	float half_w = area.w * 0.5f;
	float half_h = area.h * 0.5f;
	float r = base::least ( radius, base::least ( half_w, half_h ) );
	float dx = base::absolute ( px - ( area.x + half_w ) ) - ( half_w - r );
	float dy = base::absolute ( py - ( area.y + half_h ) ) - ( half_h - r );
	float outside_x = base::most ( dx, 0.0f );
	float outside_y = base::most ( dy, 0.0f );
	float distance = base::root ( outside_x * outside_x + outside_y * outside_y ) + base::least ( base::most ( dx, dy ), 0.0f ) - r;

	return base::clamp ( 0.5f - distance, 0.0f, 1.0f );
}

void draw::fill_round ( surface& target, rect area, float radius, color value ) {
	if ( radius <= 0.0f ) {
		fill ( target, area, value );

		return;
	}

	rect seen = overlap ( area, target.clip );
	int32_t x0 = static_cast < int32_t > ( base::floor ( seen.x ) );
	int32_t y0 = static_cast < int32_t > ( base::floor ( seen.y ) );
	int32_t x1 = static_cast < int32_t > ( base::ceil ( seen.x + seen.w ) );
	int32_t y1 = static_cast < int32_t > ( base::ceil ( seen.y + seen.h ) );

	for ( int32_t y = y0; y < y1; y++ ) {
		float py = static_cast < float > ( y ) + 0.5f;
		int32_t left = x0;
		int32_t right = x1 - 1;

		for ( ; left < x1; left++ ) {
			float cover = round_cover ( area, radius, static_cast < float > ( left ) + 0.5f, py );

			if ( cover == 1.0f )
				break;

			blend ( target, left, y, value, cover );
		}

		if ( left >= x1 )
			continue;

		for ( ; right > left; right-- ) {
			float cover = round_cover ( area, radius, static_cast < float > ( right ) + 0.5f, py );

			if ( cover == 1.0f )
				break;

			blend ( target, right, y, value, cover );
		}

		fill_span ( target, y, left, right + 1, value );
	}
}

void draw::outline_round ( surface& target, rect area, float radius, float width, color value ) {
	rect seen = overlap ( area, target.clip );
	rect inner = inset ( area, width );
	float inner_radius = base::most ( radius - width, 0.0f );
	int32_t x0 = static_cast < int32_t > ( base::floor ( seen.x ) );
	int32_t y0 = static_cast < int32_t > ( base::floor ( seen.y ) );
	int32_t x1 = static_cast < int32_t > ( base::ceil ( seen.x + seen.w ) );
	int32_t y1 = static_cast < int32_t > ( base::ceil ( seen.y + seen.h ) );

	for ( int32_t y = y0; y < y1; y++ ) {
		float py = static_cast < float > ( y ) + 0.5f;
		int32_t left = x0;
		int32_t right = x1 - 1;

		for ( ; left < x1; left++ ) {
			float px = static_cast < float > ( left ) + 0.5f;
			float hollow = round_cover ( inner, inner_radius, px, py );

			if ( hollow == 1.0f )
				break;

			float outer = round_cover ( area, radius, px, py );

			if ( outer > 0.0f )
				blend ( target, left, y, value, base::clamp ( outer - hollow, 0.0f, 1.0f ) );
		}

		for ( ; right > left; right-- ) {
			float px = static_cast < float > ( right ) + 0.5f;
			float hollow = round_cover ( inner, inner_radius, px, py );

			if ( hollow == 1.0f )
				break;

			float outer = round_cover ( area, radius, px, py );

			if ( outer > 0.0f )
				blend ( target, right, y, value, base::clamp ( outer - hollow, 0.0f, 1.0f ) );
		}
	}
}