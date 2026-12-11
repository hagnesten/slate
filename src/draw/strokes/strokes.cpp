#include "draw/strokes/strokes.h"
#include "base/math/math.h"

float draw::segment_distance ( float px, float py, float x0, float y0, float x1, float y1 ) {
	float dx = x1 - x0;
	float dy = y1 - y0;
	float span = dx * dx + dy * dy;
	float along = span > 0.0f ? base::clamp ( ( ( px - x0 ) * dx + ( py - y0 ) * dy ) / span, 0.0f, 1.0f ) : 0.0f;
	float nx = px - ( x0 + dx * along );
	float ny = py - ( y0 + dy * along );

	return base::root ( nx * nx + ny * ny );
}

void draw::line ( surface& target, float x0, float y0, float x1, float y1, float width, color value ) {
	float half = width * 0.5f;
	int32_t left = static_cast < int32_t > ( base::floor ( base::least ( x0, x1 ) - half - 1.0f ) );
	int32_t right = static_cast < int32_t > ( base::ceil ( base::most ( x0, x1 ) + half + 1.0f ) );
	int32_t top = static_cast < int32_t > ( base::floor ( base::least ( y0, y1 ) - half - 1.0f ) );
	int32_t bottom = static_cast < int32_t > ( base::ceil ( base::most ( y0, y1 ) + half + 1.0f ) );

	left = base::most ( left, 0 );
	top = base::most ( top, 0 );
	right = base::least ( right, target.width );
	bottom = base::least ( bottom, target.height );

	for ( int32_t y = top; y < bottom; y++ ) {
		for ( int32_t x = left; x < right; x++ ) {
			float away = segment_distance ( static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, x0, y0, x1, y1 );
			float cover = base::clamp ( half + 0.5f - away, 0.0f, 1.0f );

			if ( cover > 0.0f )
				blend ( target, x, y, value, cover );
		}
	}
}

void draw::triangle ( surface& target, float x0, float y0, float x1, float y1, float x2, float y2, color value ) {
	int32_t left = base::most ( static_cast < int32_t > ( base::floor ( base::least ( x0, base::least ( x1, x2 ) ) ) ), 0 );
	int32_t right = base::least ( static_cast < int32_t > ( base::ceil ( base::most ( x0, base::most ( x1, x2 ) ) ) ), target.width );
	int32_t top = base::most ( static_cast < int32_t > ( base::floor ( base::least ( y0, base::least ( y1, y2 ) ) ) ), 0 );
	int32_t bottom = base::least ( static_cast < int32_t > ( base::ceil ( base::most ( y0, base::most ( y1, y2 ) ) ) ), target.height );
	float turn = ( x1 - x0 ) * ( y2 - y0 ) - ( y1 - y0 ) * ( x2 - x0 );
	float sign = turn < 0.0f ? -1.0f : 1.0f;

	for ( int32_t y = top; y < bottom; y++ ) {
		for ( int32_t x = left; x < right; x++ ) {
			int32_t hits = 0;

			for ( int32_t sample = 0; sample < 16; sample++ ) {
				float px = static_cast < float > ( x ) + ( static_cast < float > ( sample & 3 ) + 0.5f ) * 0.25f;
				float py = static_cast < float > ( y ) + ( static_cast < float > ( sample >> 2 ) + 0.5f ) * 0.25f;
				float a = ( ( x1 - x0 ) * ( py - y0 ) - ( y1 - y0 ) * ( px - x0 ) ) * sign;
				float b = ( ( x2 - x1 ) * ( py - y1 ) - ( y2 - y1 ) * ( px - x1 ) ) * sign;
				float c = ( ( x0 - x2 ) * ( py - y2 ) - ( y0 - y2 ) * ( px - x2 ) ) * sign;

				if ( a >= 0.0f && b >= 0.0f && c >= 0.0f )
					hits++;
			}

			if ( hits > 0 )
				blend ( target, x, y, value, static_cast < float > ( hits ) / 16.0f );
		}
	}
}

void draw::dot ( surface& target, float x, float y, float radius, color value ) {
	line ( target, x, y, x, y, radius * 2.0f, value );
}

void draw::ring ( surface& target, float x, float y, float radius, float width, color value ) {
	int32_t left = base::most ( static_cast < int32_t > ( base::floor ( x - radius - width - 1.0f ) ), 0 );
	int32_t right = base::least ( static_cast < int32_t > ( base::ceil ( x + radius + width + 1.0f ) ), target.width );
	int32_t top = base::most ( static_cast < int32_t > ( base::floor ( y - radius - width - 1.0f ) ), 0 );
	int32_t bottom = base::least ( static_cast < int32_t > ( base::ceil ( y + radius + width + 1.0f ) ), target.height );

	for ( int32_t row = top; row < bottom; row++ ) {
		for ( int32_t column = left; column < right; column++ ) {
			float dx = static_cast < float > ( column ) + 0.5f - x;
			float dy = static_cast < float > ( row ) + 0.5f - y;
			float away = base::absolute ( base::root ( dx * dx + dy * dy ) - radius );
			float cover = base::clamp ( width * 0.5f + 0.5f - away, 0.0f, 1.0f );

			if ( cover > 0.0f )
				blend ( target, column, row, value, cover );
		}
	}
}