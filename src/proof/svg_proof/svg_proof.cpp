#include "proof/svg_proof/svg_proof.h"
#include "draw/svg/svg.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool proof::svg_near ( uint32_t pixel, uint32_t want, int32_t slack ) {
	for ( int32_t shift = 0; shift < 32; shift += 8 ) {
		int32_t a = static_cast < int32_t > ( ( pixel >> shift ) & 255u );
		int32_t b = static_cast < int32_t > ( ( want >> shift ) & 255u );

		if ( a - b > slack || b - a > slack )
			return false;
	}

	return true;
}

bool proof::svg_paints_gradients_clips_dashes_and_text ( ) {
	const char* picture = "<svg xmlns=\"http://www.w3.org/2000/svg\" xmlns:xlink=\"http://www.w3.org/1999/xlink\" width=\"200\" height=\"200\">"
		"<defs><linearGradient id=\"across\"><stop offset=\"0\" stop-color=\"#ff0000\"/><stop offset=\"1\" stop-color=\"#0000ff\"/></linearGradient>"
		"<radialGradient id=\"glow\" cx=\"0.5\" cy=\"0.5\" r=\"0.5\"><stop offset=\"0%\" style=\"stop-color:#ffffff\"/><stop offset=\"100%\" style=\"stop-color:#000000\"/></radialGradient>"
		"<linearGradient id=\"bounce\" xlink:href=\"#across\" x1=\"0\" x2=\"0.25\" spreadMethod=\"reflect\"/>"
		"<clipPath id=\"round\"><circle cx=\"150\" cy=\"50\" r=\"30\"/></clipPath></defs>"
		"<rect x=\"0\" y=\"0\" width=\"100\" height=\"40\" fill=\"url(#across)\"/>"
		"<rect x=\"100\" y=\"0\" width=\"100\" height=\"100\" fill=\"#00ff00\" clip-path=\"url(#round)\"/>"
		"<rect x=\"0\" y=\"50\" width=\"80\" height=\"80\" fill=\"url(#glow)\"/>"
		"<path d=\"M0 140 h60 v60 h-60 z M15 155 h30 v30 h-30 z\" fill=\"#ffff00\" fill-rule=\"evenodd\"/>"
		"<path d=\"M100 140 h60 v60 h-60 z M115 155 h30 v30 h-30 z\" fill=\"#ff00ff\"/>"
		"<line x1=\"100\" y1=\"120\" x2=\"200\" y2=\"120\" stroke=\"#ffffff\" stroke-width=\"4\" stroke-dasharray=\"10 10\"/>"
		"<rect x=\"0\" y=\"40\" width=\"200\" height=\"8\" fill=\"url(#bounce)\"/>"
		"<text x=\"30\" y=\"110\" font-size=\"40\" text-anchor=\"middle\" fill=\"#00ffff\">A<tspan fill=\"#ff8800\">b</tspan> &amp;</text>"
		"<text/><rect x=\"190\" y=\"190\" width=\"10\" height=\"10\" fill=\"#ffffff\"/></svg>";
	const uint8_t* bytes = reinterpret_cast < const uint8_t* > ( picture );
	draw::canvas made;

	if ( !draw::svg_read ( bytes, base::length ( picture ), made ) || made.width != 200 || made.height != 200 )
		return false;

	uint32_t middle = draw::canvas_pixel ( made, 50, 20 );
	bool linear = svg_near ( draw::canvas_pixel ( made, 0, 20 ), 0xFFFF0000u, 12 ) && svg_near ( draw::canvas_pixel ( made, 99, 20 ), 0xFF0000FFu, 12 ) && ( ( middle >> 16 ) & 255u ) > 90u && ( middle & 255u ) > 90u;
	bool clipped = svg_near ( draw::canvas_pixel ( made, 150, 50 ), 0xFF00FF00u, 2 ) && ( draw::canvas_pixel ( made, 104, 4 ) >> 24 ) == 0u && ( draw::canvas_pixel ( made, 110, 92 ) >> 24 ) == 0u;
	bool radial = ( draw::canvas_pixel ( made, 40, 90 ) & 255u ) > 230u && ( draw::canvas_pixel ( made, 1, 51 ) & 255u ) < 40u;
	bool even = ( draw::canvas_pixel ( made, 30, 170 ) >> 24 ) == 0u && svg_near ( draw::canvas_pixel ( made, 5, 170 ), 0xFFFFFF00u, 2 ) && svg_near ( draw::canvas_pixel ( made, 130, 170 ), 0xFFFF00FFu, 2 );
	bool dashed = svg_near ( draw::canvas_pixel ( made, 105, 120 ), 0xFFFFFFFFu, 2 ) && ( draw::canvas_pixel ( made, 115, 120 ) >> 24 ) == 0u && svg_near ( draw::canvas_pixel ( made, 125, 120 ), 0xFFFFFFFFu, 2 );
	bool reflected = svg_near ( draw::canvas_pixel ( made, 1, 44 ), 0xFFFF0000u, 16 ) && ( draw::canvas_pixel ( made, 50, 44 ) & 255u ) > 220u && ( ( draw::canvas_pixel ( made, 99, 44 ) >> 16 ) & 255u ) > 220u;
	int32_t cyan = 0;
	int32_t orange = 0;

	for ( int32_t y = 70; y < 115; y++ ) {
		for ( int32_t x = 0; x < 100; x++ ) {
			uint32_t pixel = draw::canvas_pixel ( made, x, y );

			cyan += svg_near ( pixel, 0xFF00FFFFu, 8 ) ? 1 : 0;
			orange += svg_near ( pixel, 0xFFFF8800u, 8 ) ? 1 : 0;
		}
	}

	bool written = cyan > 60 && orange > 40;
	bool after = svg_near ( draw::canvas_pixel ( made, 195, 195 ), 0xFFFFFFFFu, 2 );
	draw::outline line;
	draw::outline dashes;
	const float pattern [ 2 ] = { 10.0f, 10.0f };

	draw::outline_point ( line, 0.0f, 0.0f );
	draw::outline_point ( line, 100.0f, 0.0f );
	draw::outline_end ( line, true );
	draw::outline_dash ( line, pattern, 2, 5.0f, dashes );

	bool split = dashes.ends.count ( ) == 6 && base::absolute ( dashes.xs [ 1 ] - 5.0f ) < 0.01f && base::absolute ( dashes.xs [ 2 ] - 15.0f ) < 0.01f;

	return linear && clipped && radial && even && dashed && reflected && written && after && split;
}