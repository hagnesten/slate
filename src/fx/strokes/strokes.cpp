#include "fx/strokes/strokes.h"
#include "fx/tools/tools.h"
#include "base/fourier/fourier.h"
#include "base/math/math.h"

void fx::stroke_path ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t index = static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f );
	float width = values [ 2 ] [ 0 ];
	float alpha = values [ 5 ] [ 0 ] / 100.0f;
	bool alone = values [ 6 ] [ 0 ] > 0.5f;
	draw::outline path;
	draw::outline trimmed;
	draw::outline edge;
	draw::cover covered;
	const float ink [ 4 ] = { values [ 1 ] [ 0 ], values [ 1 ] [ 1 ], values [ 1 ] [ 2 ], 1.0f };

	if ( alone )
		for ( int32_t i = 0; i < picture.rgba.count ( ); i++ )
			picture.rgba [ i ] = 0.0f;

	if ( !when.fetch_mask || width <= 0.0f || alpha <= 0.0f || !when.fetch_mask ( when.from, index, when.time, path ) )
		return;

	draw::outline_trim ( path, values [ 3 ] [ 0 ], values [ 4 ] [ 0 ], 0.0f, trimmed );
	draw::outline_stroke ( trimmed, width, edge );
	draw::outline_cover_union ( edge, picture.width, picture.height, covered );
	draw::canvas_cover ( picture, covered, ink, alpha, draw::blend_mode::NORMAL, when.seed );
}

bool fx::spectrum_levels ( const context& when, int32_t bands, float top, base::list < float >& out ) {
	const int32_t size = 2048;
	const float rate = 48000.0f;
	base::list < float > heard;
	base::list < float > real;
	base::list < float > imaginary;

	out.clear ( );

	if ( !when.fetch_sound || !when.fetch_sound ( when.from, when.time - static_cast < double > ( size ) / rate, when.time, heard ) )
		return false;

	real.resize ( size );
	imaginary.resize ( size );

	for ( int32_t i = 0; i < size; i++ ) {
		int32_t at = heard.count ( ) - size + i;
		float window = 0.5f - 0.5f * base::cosine ( 2.0f * base::pi * static_cast < float > ( i ) / static_cast < float > ( size - 1 ) );

		real [ i ] = at >= 0 ? heard [ at ] * window : 0.0f;
		imaginary [ i ] = 0.0f;
	}

	if ( !base::fourier_transform ( real, imaginary ) )
		return false;

	float low = 40.0f;
	float reach = base::most ( top, low * 2.0f );

	for ( int32_t b = 0; b < bands; b++ ) {
		float f0 = low * base::power ( reach / low, static_cast < float > ( b ) / static_cast < float > ( bands ) );
		float f1 = low * base::power ( reach / low, static_cast < float > ( b + 1 ) / static_cast < float > ( bands ) );
		int32_t k0 = base::clamp ( static_cast < int32_t > ( f0 * static_cast < float > ( size ) / rate ), 1, size / 2 - 1 );
		int32_t k1 = base::clamp ( static_cast < int32_t > ( f1 * static_cast < float > ( size ) / rate ), k0, size / 2 - 1 );
		float sum = 0.0f;

		for ( int32_t k = k0; k <= k1; k++ )
			sum = base::most ( sum, base::root ( real [ k ] * real [ k ] + imaginary [ k ] * imaginary [ k ] ) );

		float level = 20.0f * base::logarithm ( sum / ( static_cast < float > ( size ) * 0.25f ) + 0.000001f ) / 2.302585f;

		out.push ( base::clamp ( ( level + 60.0f ) / 60.0f, 0.0f, 1.0f ) );
	}

	return true;
}

void fx::audio_spectrum ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float sx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float sy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float ex = static_cast < float > ( picture.width ) * values [ 1 ] [ 0 ] / 100.0f;
	float ey = static_cast < float > ( picture.height ) * values [ 1 ] [ 1 ] / 100.0f;
	int32_t bands = base::clamp ( static_cast < int32_t > ( values [ 2 ] [ 0 ] + 0.5f ), 2, 512 );
	float tallest = values [ 3 ] [ 0 ];
	float thickness = base::clamp ( values [ 5 ] [ 0 ] / 100.0f, 0.05f, 1.0f );
	const float ink [ 4 ] = { values [ 4 ] [ 0 ], values [ 4 ] [ 1 ], values [ 4 ] [ 2 ], 1.0f };
	float length = base::root ( ( ex - sx ) * ( ex - sx ) + ( ey - sy ) * ( ey - sy ) );
	base::list < float > levels;
	draw::outline bars;
	draw::cover covered;

	if ( length < 1.0f || !spectrum_levels ( when, bands, values [ 6 ] [ 0 ], levels ) )
		return;

	float dx = ( ex - sx ) / length;
	float dy = ( ey - sy ) / length;
	float nx = dy;
	float ny = -dx;
	float half = length / static_cast < float > ( bands ) * thickness * 0.5f;

	for ( int32_t b = 0; b < bands; b++ ) {
		float along = length * ( static_cast < float > ( b ) + 0.5f ) / static_cast < float > ( bands );
		float cx = sx + dx * along;
		float cy = sy + dy * along;
		float rise = base::most ( levels [ b ] * tallest, 1.0f );

		draw::outline_point ( bars, cx - dx * half, cy - dy * half );
		draw::outline_point ( bars, cx + dx * half, cy + dy * half );
		draw::outline_point ( bars, cx + dx * half + nx * rise, cy + dy * half + ny * rise );
		draw::outline_point ( bars, cx - dx * half + nx * rise, cy - dy * half + ny * rise );
		draw::outline_close ( bars );
	}

	draw::outline_cover_union ( bars, picture.width, picture.height, covered );
	draw::canvas_cover ( picture, covered, ink, 1.0f, draw::blend_mode::NORMAL, when.seed );
}

void fx::strokes_add ( ) {
	kind& line = catalog_add ( "stroke", "Stroke", "Generate", "Draws a line along one of the layer's masks, from a start to an end point that can be animated to write the line on.", stroke_path );

	with_number ( line, "mask", 1.0f, 1.0f, 100.0f, "Which mask to follow, counting from 1" );
	with_color ( line, "color", 0xE6C34A, "Line color" );
	with_number ( line, "width", 6.0f, 0.0f, 500.0f, "Line width in pixels" );
	with_number ( line, "start", 0.0f, 0.0f, 100.0f, "Where the line begins along the mask, in percent" );
	with_number ( line, "end", 100.0f, 0.0f, 100.0f, "Where the line ends along the mask, in percent" );
	with_number ( line, "opacity", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( line, "alone", 0.0f, 0.0f, 1.0f, "1 draws the line on a clear layer instead of over the picture" );

	kind& bars = catalog_add ( "audio_spectrum", "Audio spectrum", "Generate", "Draws the composition's sound as bars along a line, one per frequency band, rising with how loud that band is right now.", audio_spectrum );

	with_point ( bars, "start", 10.0f, 80.0f, "Where the line of bars starts, in percent of width and height" );
	with_point ( bars, "end", 90.0f, 80.0f, "Where it ends, in percent of width and height" );
	with_number ( bars, "bands", 48.0f, 2.0f, 512.0f, "Number of bars" );
	with_number ( bars, "height", 200.0f, 1.0f, 4000.0f, "Height of a full-volume bar in pixels" );
	with_color ( bars, "color", 0xE6C34A, "Bar color" );
	with_number ( bars, "thickness", 70.0f, 5.0f, 100.0f, "Bar width against its share of the line, in percent" );
	with_number ( bars, "top_frequency", 12000.0f, 200.0f, 24000.0f, "Highest frequency shown, in hertz" );
}