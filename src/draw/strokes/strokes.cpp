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