#include "proof/draw_proof/draw_proof.h"
#include "draw/svg/svg.h"
#include "draw/gpu_compose/gpu_compose.h"
#include "draw/gpu_kernels/gpu_kernels.h"
#include "draw/gpu_program/gpu_program.h"
#include "draw/gpu_blend/gpu_blend.h"
#include "draw/gpu_place/gpu_place.h"
#include "draw/shader_tree/shader_tree.h"
#include "base/digest/digest.h"
#include "base/memory/memory.h"
#include "host/files/files.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "comp/letters/letters.h"
#include "actions/script/script.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool proof::svg_pictures_draw_their_shapes ( ) {
	const char* picture = "<?xml version=\"1.0\"?>\n<!-- a <b> test -->\n<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"200\" height=\"100\" viewBox=\"0 0 100 50\">\n<defs><rect width=\"100\" height=\"50\" fill=\"red\"/></defs>\n<rect width=\"100\" height=\"50\" fill=\"#102030\"/>\n<g transform=\"translate(10,10)\" style=\"fill:#ffcc00\"><rect width=\"20\" height=\"20\"/></g>\n<path d=\"M50 10 h20 v20 h-20 z\" fill=\"none\" stroke=\"white\" stroke-width=\"2\"/>\n<circle cx=\"85\" cy=\"20\" r=\"8\" fill=\"rgb(0,255,0)\"/>\n<rect x=\"0\" y=\"40\" width=\"100\" height=\"10\" fill=\"blue\" display=\"none\"/>\n<path d=\"M10 45 A5 5 0 0 1 20 45 Z\" fill=\"lime\"/>\n</svg>";
	const char* broken = "<svg width=\"0\" height=\"10\"></svg>";
	draw::canvas made;
	draw::outline arc;
	const uint8_t* bytes = reinterpret_cast < const uint8_t* > ( picture );

	if ( !draw::svg_is ( bytes, base::length ( picture ) ) || !draw::svg_read ( bytes, base::length ( picture ), made ) || made.width != 200 || made.height != 100 )
		return false;

	bool filled = draw::canvas_pixel ( made, 40, 40 ) == 0xFFFFCC00u && draw::canvas_pixel ( made, 190, 5 ) == 0xFF102030u && draw::canvas_pixel ( made, 170, 40 ) == 0xFF00FF00u;
	bool stroked = draw::canvas_pixel ( made, 100, 40 ) == 0xFFFFFFFFu && draw::canvas_pixel ( made, 120, 40 ) == 0xFF102030u;
	bool hidden = draw::canvas_pixel ( made, 150, 90 ) == 0xFF102030u && draw::canvas_pixel ( made, 30, 86 ) == 0xFF00FF00u && draw::canvas_pixel ( made, 30, 94 ) == 0xFF102030u;
	const char* skipped = "M0 0 A10 10 0 0 1 20 0";
	const uint8_t* empty = reinterpret_cast < const uint8_t* > ( broken );

	draw::svg_path ( skipped, arc );

	bool half = arc.ends.count ( ) == 1 && base::absolute ( arc.xs.back ( ) - 20.0f ) < 0.01f && base::absolute ( arc.ys.back ( ) ) < 0.01f;

	for ( int32_t i = 0; half && i < arc.xs.count ( ); i++ )
		half = arc.ys [ i ] <= 0.01f;

	return filled && stroked && hidden && half && !draw::svg_read ( empty, base::length ( broken ), made ) && !draw::svg_is ( reinterpret_cast < const uint8_t* > ( "<svgx>" ), 6 );
}

bool proof::gpu_matches_the_processor ( ) {
	uint8_t sum [ 16 ];
	const uint8_t empty_sum [ 16 ] = { 0xd4, 0x1d, 0x8c, 0xd9, 0x8f, 0x00, 0xb2, 0x04, 0xe9, 0x80, 0x09, 0x98, 0xec, 0xf8, 0x42, 0x7e };
	const uint8_t fox_sum [ 16 ] = { 0x9e, 0x10, 0x7d, 0x9d, 0x37, 0x2b, 0xb6, 0x82, 0x6b, 0xd8, 0x1d, 0x35, 0x42, 0xa4, 0x19, 0xd6 };
	const char* fox = "The quick brown fox jumps over the lazy dog";
	base::list < uint8_t > code;
	base::list < uint8_t > checked;

	base::md5 ( reinterpret_cast < const uint8_t* > ( "" ), 0, sum );

	bool hashed = base::same ( sum, empty_sum, 16 );

	base::md5 ( reinterpret_cast < const uint8_t* > ( fox ), base::length ( fox ), sum );
	hashed = hashed && base::same ( sum, fox_sum, 16 );

	draw::kernel_over ( code );
	checked = code;
	draw::words_checksum ( checked.data ( ), checked.count ( ), checked.data ( ) + 4 );

	bool packed = code.count ( ) == 452 && base::same ( code.data ( ), "DXBC", 4 ) && code [ 24 ] + code [ 25 ] * 256 == code.count ( ) && code [ 76 ] == 'S' && code [ 77 ] == 'H' && code [ 78 ] == 'E' && code [ 79 ] == 'X' && base::same ( checked.data ( ), code.data ( ), 452 ) && code [ 4 ] == 0x66 && code [ 5 ] == 0x53 && code [ 18 ] == 0x73 && code [ 19 ] == 0x67;

	if ( !draw::gpu_ready ( true ) )
		return hashed && packed && !host::gpu_now.ready;

	draw::canvas under;
	draw::canvas over;
	draw::canvas expected;
	uint32_t seed = 3;
	float worst = 0.0f;

	draw::canvas_size ( under, 37, 19 );
	draw::canvas_size ( over, 37, 19 );

	for ( int32_t i = 0; i < 37 * 19; i++ ) {
		float alpha [ 2 ] = { };

		for ( int32_t layer = 0; layer < 2; layer++ ) {
			seed = seed * 1664525u + 1013904223u;
			alpha [ layer ] = static_cast < float > ( seed >> 24 ) / 255.0f;

			for ( int32_t part = 0; part < 3; part++ ) {
				seed = seed * 1664525u + 1013904223u;
				( layer ? over : under ).rgba [ i * 4 + part ] = static_cast < float > ( seed >> 20 ) / 4096.0f * alpha [ layer ];
			}

			( layer ? over : under ).rgba [ i * 4 + 3 ] = alpha [ layer ];
		}
	}

	expected = under;
	draw::canvas_merge ( expected, over, 0.6f, draw::blend_mode::NORMAL, 0 );

	draw::canvas original = under;

	bool ran = draw::gpu_over ( under, over, 0.6f );

	for ( int32_t i = 0; ran && i < under.rgba.count ( ); i++ )
		worst = base::most ( worst, base::absolute ( under.rgba [ i ] - expected.rgba [ i ] ) );

	base::list < uint8_t > program;
	base::writer error;
	const char* blend = "// over, written in the shader language\nfade = p0.x;\nout = in0 * fade + under * (1 - in0.w * fade);\n";
	const char* busy = "c = in0;\ngray = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));\nout = vec(mix(c.x, gray.x, p0.y), sqrt(abs(c.y - 0.5)), clamp(c.z * 2 - 0.3, 0, 1), step(0.5, c.w) + pow(c.w + 0.25, 2) - fract(c.x * 3.5) + floor(-c.y * 2) / max(p0.z, 1));\n";
	const float params [ 4 ] = { 0.6f, 0.35f, 4.0f, 0.0f };
	float busy_worst = 0.0f;
	bool compiled = draw::shader_compile ( blend, program, error );
	void* kernel = compiled ? draw::gpu_program ( program.data ( ), program.count ( ) ) : nullptr;
	const draw::canvas* inputs [ 1 ] = { &over };
	draw::canvas again = original;
	bool shaded_fine = kernel && draw::gpu_shade ( kernel, again, inputs, 1, params, 4 );

	host::gpu_release ( kernel );
	kernel = nullptr;

	draw::canvas source = over;
	draw::canvas busy_out = over;

	compiled = compiled && draw::shader_compile ( busy, program, error );
	kernel = compiled ? draw::gpu_program ( program.data ( ), program.count ( ) ) : nullptr;
	inputs [ 0 ] = &source;
	shaded_fine = shaded_fine && kernel && draw::gpu_shade ( kernel, busy_out, inputs, 1, params, 4 );
	host::gpu_release ( kernel );

	for ( int32_t i = 0; shaded_fine && i < 37 * 19; i++ ) {
		const float* c = source.rgba.data ( ) + i * 4;
		float gray = c [ 0 ] * 0.2126f + c [ 1 ] * 0.7152f + c [ 2 ] * 0.0722f;
		float lit = c [ 3 ] + 0.25f;
		float spread = c [ 0 ] * 3.5f;
		float want [ 4 ] = { c [ 0 ] + ( gray - c [ 0 ] ) * 0.35f, base::root ( base::absolute ( c [ 1 ] - 0.5f ) ), base::clamp ( c [ 2 ] * 2.0f - 0.3f, 0.0f, 1.0f ), ( c [ 3 ] >= 0.5f ? 1.0f : 0.0f ) + lit * lit - ( spread - base::floor ( spread ) ) + base::floor ( -c [ 1 ] * 2.0f ) / 4.0f };

		for ( int32_t part = 0; part < 4; part++ )
			busy_worst = base::most ( busy_worst, base::absolute ( busy_out.rgba [ i * 4 + part ] - want [ part ] ) );
	}

	bool refused = !draw::shader_compile ( "out = wobble(1);", program, error ) && !draw::shader_compile ( "x = 1;", program, error ) && !draw::shader_compile ( "out = in0 +;", program, error ) && !draw::shader_compile ( "p1 = 2; out = p1;", program, error );
	float blend_worst = 0.0f;

	for ( int32_t i = 0; shaded_fine && i < again.rgba.count ( ); i++ )
		blend_worst = base::most ( blend_worst, base::absolute ( again.rgba [ i ] - expected.rgba [ i ] ) );

	draw::gpu_forget ( );

	return hashed && packed && ran && worst < 1.0e-5f && shaded_fine && blend_worst < 1.0e-5f && busy_worst < 2.0e-4f && refused;
}

bool proof::gpu_blends_match_the_processor ( ) {
	draw::canvas under;
	draw::canvas over;
	uint32_t seed = 5;
	bool fine = true;
	int32_t tested = 0;

	if ( !draw::gpu_ready ( true ) )
		return !host::gpu_now.ready;

	draw::canvas_size ( under, 29, 17 );
	draw::canvas_size ( over, 29, 17 );

	for ( int32_t i = 0; i < 29 * 17; i++ ) {
		for ( int32_t layer = 0; layer < 2; layer++ ) {
			draw::canvas& into = layer ? over : under;

			seed = seed * 1664525u + 1013904223u;

			float alpha = i % 9 == 0 ? 0.0f : i % 11 == 0 ? 1.0f : static_cast < float > ( seed >> 24 ) / 255.0f;

			for ( int32_t c = 0; c < 3; c++ ) {
				seed = seed * 1664525u + 1013904223u;
				into.rgba [ i * 4 + c ] = static_cast < float > ( seed >> 20 ) / 4096.0f * alpha;
			}

			into.rgba [ i * 4 + 3 ] = alpha;
		}
	}

	for ( int32_t mode = 0; mode < draw::blend_count && fine; mode++ ) {
		draw::canvas processor = under;
		draw::canvas graphics = under;

		draw::canvas_merge ( processor, over, 0.7f, static_cast < draw::blend_mode > ( mode ), 4242u );
		fine = draw::gpu_merge ( graphics, over, 0.7f, static_cast < draw::blend_mode > ( mode ), 4242u );

		for ( int32_t i = 0; fine && i < processor.rgba.count ( ); i++ )
			fine = base::absolute ( processor.rgba [ i ] - graphics.rgba [ i ] ) < 0.002f;

		tested += fine ? 1 : 0;
	}

	draw::canvas source;
	const float turns [ 4 ] = { 0.0f, 17.0f, -40.0f, 90.0f };
	const float scales [ 4 ] = { 1.0f, 0.3f, 2.5f, 0.6f };

	draw::canvas_size ( source, 23, 17 );

	for ( int32_t i = 0; i < 23 * 17 * 4; i++ ) {
		seed = seed * 1664525u + 1013904223u;
		source.rgba [ i ] = static_cast < float > ( seed >> 24 ) / 255.0f;
	}

	for ( int32_t i = 0; i < 23 * 17; i++ )
		for ( int32_t c = 0; c < 3; c++ )
			source.rgba [ i * 4 + c ] *= source.rgba [ i * 4 + 3 ];

	for ( int32_t k = 0; k < 4 && fine; k++ ) {
		draw::canvas processor = under;
		draw::canvas graphics = under;
		draw::affine place = draw::affine_join ( draw::affine_move ( 14.5f, 8.25f ), draw::affine_join ( draw::affine_turn ( turns [ k ] ), draw::affine_scale ( scales [ k ], scales [ k ] * 1.1f ) ) );

		draw::canvas_place ( processor, source, place );
		fine = draw::gpu_place ( graphics, source, place );

		for ( int32_t i = 0; fine && i < processor.rgba.count ( ); i++ )
			fine = base::absolute ( processor.rgba [ i ] - graphics.rgba [ i ] ) < 0.002f;
	}

	draw::gpu_forget ( );

	return fine && tested == draw::blend_count;
}

float proof::cover_sum ( const draw::cover& from ) {
	float sum = 0.0f;

	for ( float each : from.alpha )
		sum += each;

	return sum;
}

bool proof::unscaled_places_stay_sharp ( ) {
	draw::canvas source;
	draw::canvas target;
	draw::canvas shifted;
	draw::affine near;
	draw::affine half;
	bool fine = true;

	draw::canvas_size ( source, 64, 48 );
	draw::canvas_size ( target, 80, 60 );
	draw::canvas_size ( shifted, 80, 60 );

	for ( int32_t i = 0; i < 64 * 48; i++ ) {
		float value = static_cast < float > ( ( i * 37 ) % 101 ) / 100.0f;

		source.rgba [ i * 4 ] = value * 0.5f;
		source.rgba [ i * 4 + 1 ] = value * 0.25f;
		source.rgba [ i * 4 + 2 ] = value;
		source.rgba [ i * 4 + 3 ] = 1.0f;
	}

	for ( float& each : target.rgba )
		each = 0.0f;

	for ( float& each : shifted.rgba )
		each = 0.0f;

	near.a = 0.99999994f;
	near.d = 1.0000001f;
	near.x = 10.0002f;
	near.y = 3.9998f;
	draw::canvas_place ( target, source, near );

	for ( int32_t y = 0; y < 60 && fine; y++ ) {
		for ( int32_t x = 0; x < 80 && fine; x++ ) {
			int32_t sx = x - 10;
			int32_t sy = y - 4;
			bool inside = sx >= 0 && sy >= 0 && sx < 64 && sy < 48;

			for ( int32_t c = 0; c < 4 && fine; c++ )
				fine = target.rgba [ ( y * 80 + x ) * 4 + c ] == ( inside ? source.rgba [ ( sy * 64 + sx ) * 4 + c ] : 0.0f );
		}
	}

	half.x = 10.5f;
	half.y = 4.0f;
	draw::canvas_place ( shifted, source, half );

	bool blended = false;

	for ( int32_t x = 12; x < 60 && !blended; x++ )
		blended = shifted.rgba [ ( 20 * 80 + x ) * 4 + 2 ] != source.rgba [ ( 16 * 64 + x - 10 ) * 4 + 2 ];

	return fine && blended;
}

bool proof::blend_modes_match_their_formulas ( ) {
	float under [ 3 ] = { 0.5f, 0.25f, 0.8f };
	float over [ 3 ] = { 0.5f, 0.6f, 0.1f };
	float out [ 3 ] = { };
	float pixel [ 4 ] = { 0.5f, 0.25f, 0.8f, 1.0f };
	float hole [ 4 ] = { 0.4f, 0.4f, 0.4f, 0.8f };
	float white [ 3 ] = { 1.0f, 1.0f, 1.0f };

	for ( int32_t i = 0; i < draw::blend_count; i++ ) {
		if ( draw::blend_from ( draw::blend_names [ i ] ) != i )
			return false;

		for ( int32_t k = i + 1; k < draw::blend_count; k++ )
			if ( base::equal ( draw::blend_names [ i ], draw::blend_names [ k ] ) )
				return false;
	}

	draw::blend_color ( draw::blend_mode::MULTIPLY, under, over, out );

	bool multiplied = base::absolute ( out [ 0 ] - 0.25f ) < 0.0001f && base::absolute ( out [ 1 ] - 0.15f ) < 0.0001f;

	draw::blend_color ( draw::blend_mode::SCREEN, under, over, out );

	bool screened = base::absolute ( out [ 0 ] - 0.75f ) < 0.0001f && base::absolute ( out [ 2 ] - 0.82f ) < 0.0001f;

	draw::blend_color ( draw::blend_mode::DIFFERENCE, under, over, out );

	bool differed = base::absolute ( out [ 1 ] - 0.35f ) < 0.0001f && base::absolute ( out [ 2 ] - 0.7f ) < 0.0001f;

	draw::blend_color ( draw::blend_mode::LUMINOSITY, under, over, out );

	bool lit = base::absolute ( draw::blend_luma ( out ) - draw::blend_luma ( over ) ) < 0.001f;

	draw::blend_color ( draw::blend_mode::COLOR, under, over, out );

	bool colored = base::absolute ( draw::blend_luma ( out ) - draw::blend_luma ( under ) ) < 0.001f;

	draw::blend_over ( pixel, over, 0.5f, draw::blend_mode::ADD, 0, 0, 0 );

	bool added = base::absolute ( pixel [ 0 ] - 0.75f ) < 0.0001f && base::absolute ( pixel [ 1 ] - 0.55f ) < 0.0001f && pixel [ 3 ] == 1.0f;

	draw::blend_over ( hole, white, 0.5f, draw::blend_mode::SILHOUETTE_ALPHA, 0, 0, 0 );

	bool cut = base::absolute ( hole [ 3 ] - 0.4f ) < 0.0001f && base::absolute ( hole [ 0 ] - 0.2f ) < 0.0001f;
	int32_t kept = 0;

	for ( uint32_t i = 0; i < 4000; i++ ) {
		float spot [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

		draw::blend_over ( spot, white, 0.25f, draw::blend_mode::DISSOLVE, i % 80, i / 80, 3 );

		if ( spot [ 0 ] == 1.0f )
			kept++;
		else if ( spot [ 0 ] != 0.0f )
			return false;
	}

	return multiplied && screened && differed && lit && colored && added && cut && kept > 850 && kept < 1150;
}

bool proof::paths_cover_the_right_area ( ) {
	draw::outline shape;
	draw::cover made;

	draw::outline_rect ( shape, 10.25f, 20.5f, 100.0f, 50.0f, 0.0f );
	draw::outline_cover ( shape, 400, 300, made );

	bool boxed = base::absolute ( cover_sum ( made ) - 5000.0f ) < 0.5f && made.x == 10 && made.y == 20;

	draw::outline_clear ( shape );
	draw::outline_ellipse ( shape, 200.0f, 150.0f, 120.0f, 60.0f );
	draw::outline_cover ( shape, 400, 300, made );

	bool round = base::absolute ( cover_sum ( made ) - base::pi * 120.0f * 60.0f ) < 0.004f * base::pi * 120.0f * 60.0f;

	draw::outline_clear ( shape );
	draw::outline_rect ( shape, -50.0f, -50.0f, 100.0f, 100.0f, 0.0f );
	draw::outline_cover ( shape, 400, 300, made );

	bool clipped = base::absolute ( cover_sum ( made ) - 2500.0f ) < 0.5f && made.x == 0 && made.y == 0;

	draw::outline_clear ( shape );
	draw::outline_rect ( shape, 100.0f, 100.0f, 100.0f, 100.0f, 0.0f );
	draw::outline_point ( shape, 125.0f, 125.0f );
	draw::outline_point ( shape, 125.0f, 175.0f );
	draw::outline_point ( shape, 175.0f, 175.0f );
	draw::outline_point ( shape, 175.0f, 125.0f );
	draw::outline_close ( shape );
	draw::outline_cover ( shape, 400, 300, made );

	bool holed = base::absolute ( cover_sum ( made ) - 7500.0f ) < 0.5f;

	draw::outline_clear ( shape );
	draw::outline_rect ( shape, 0.0f, 0.0f, 80.0f, 80.0f, 20.0f );
	draw::outline_place ( shape, draw::affine_join ( draw::affine_move ( 200.0f, 150.0f ), draw::affine_turn ( 33.0f ) ) );
	draw::outline_cover ( shape, 400, 300, made );

	float rounded_area = 6400.0f - ( 4.0f - base::pi ) * 400.0f;
	bool turned = base::absolute ( cover_sum ( made ) - rounded_area ) < 0.004f * rounded_area;

	draw::outline_clear ( shape );
	draw::outline_rect ( shape, 500.0f, 500.0f, 10.0f, 10.0f, 0.0f );
	draw::outline_cover ( shape, 400, 300, made );

	return boxed && round && clipped && holed && turned && made.alpha.empty ( );
}

bool proof::strokes_have_their_width ( ) {
	draw::outline line;
	draw::outline edge;
	draw::cover made;

	draw::outline_point ( line, 50.0f, 100.0f );
	draw::outline_point ( line, 250.0f, 100.0f );
	draw::outline_close ( line );
	draw::outline_stroke ( line, 10.0f, edge );
	draw::outline_cover_union ( edge, 400, 300, made );

	float expected = 200.0f * 10.0f + base::pi * 25.0f;
	bool straight = base::absolute ( cover_sum ( made ) - expected ) < 0.01f * expected;

	draw::outline_clear ( line );
	draw::outline_clear ( edge );
	draw::outline_ellipse ( line, 200.0f, 150.0f, 80.0f, 80.0f );
	draw::outline_stroke ( line, 6.0f, edge );
	draw::outline_cover_union ( edge, 400, 300, made );

	float ring = 2.0f * base::pi * 80.0f * 6.0f;

	return straight && base::absolute ( cover_sum ( made ) - ring ) < 0.01f * ring;
}

bool proof::shape_layers_draw_and_animate ( ) {
	base::writer out;
	draw::canvas frame;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=Shapes width=400 height=300\nlayer_add_shape name=Disc shape=ellipse width=100 color=#ff0000\nlayer_add_shape name=Box width=60 height=40 color=#0000ff stroke=#00ff00 stroke_width=8\nproperty_set layer=Box property=position value=320,60\nkey_add layer=Disc property=size time=0 value=100,100\nkey_add layer=Disc property=size time=2 value=300,100\nlayer_add_shape name=Star shape=star points=5 width=80 color=#ffffff\nproperty_set layer=Star property=position value=60,240", out );
	comp::composition* shapes = comp::project_find ( "Shapes" );

	if ( failed != 0 || !shapes )
		return false;

	comp::compose_frame ( *shapes, 0.0, frame );

	bool drawn = draw::canvas_pixel ( frame, 200, 150 ) == 0xFFFF0000u && draw::canvas_pixel ( frame, 280, 150 ) == 0xFF000000u && draw::canvas_pixel ( frame, 320, 60 ) == 0xFF0000FFu && draw::canvas_pixel ( frame, 320, 37 ) == 0xFF00FF00u && draw::canvas_pixel ( frame, 320, 30 ) == 0xFF000000u && draw::canvas_pixel ( frame, 60, 240 ) == 0xFFFFFFFFu && draw::canvas_pixel ( frame, 60, 205 ) == 0xFFFFFFFFu && draw::canvas_pixel ( frame, 85, 205 ) == 0xFF000000u;

	comp::compose_frame ( *shapes, 2.0, frame );

	bool grown = draw::canvas_pixel ( frame, 280, 150 ) == 0xFFFF0000u && draw::canvas_pixel ( frame, 200, 210 ) == 0xFF000000u;
	int32_t fitting = 0;

	for ( const comp::layer& each : shapes->layers ) {
		bool star = each.form.is ( "star" );

		if ( comp::layer_shows ( each, "roundness" ) == each.form.is ( "rectangle" ) && comp::layer_shows ( each, "inner" ) == star && comp::layer_shows ( each, "points" ) == star && comp::layer_shows ( each, "position" ) )
			fitting++;
	}

	grown = grown && fitting == 3;

	failed = actions::script_run ( "layer_set layer=Box shape=ellipse\nlayer_add_shape shape=blob\nlayer_set layer=Disc text=hello", out );
	comp::project_reset ( );

	return drawn && grown && failed == 2;
}

bool proof::text_layers_draw_words ( ) {
	base::writer out;
	draw::canvas frame;
	comp::letters_style style;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=Words width=600 height=300\nlayer_add_text text=HELLO size=100 bold=true color=#ffffff", out );
	comp::composition* words = comp::project_find ( "Words" );

	if ( failed != 0 || !words )
		return false;

	comp::compose_frame ( *words, 0.0, frame );

	int32_t lit = 0;
	int32_t left = 600;
	int32_t right = 0;
	int32_t top = 300;
	int32_t bottom = 0;

	for ( int32_t y = 0; y < 300; y++ ) {
		for ( int32_t x = 0; x < 600; x++ ) {
			if ( ( draw::canvas_pixel ( frame, x, y ) & 0xFF ) < 128 )
				continue;

			lit++;
			left = base::least ( left, x );
			right = base::most ( right, x );
			top = base::least ( top, y );
			bottom = base::most ( bottom, y );
		}
	}

	style.size = 100.0f;
	style.bold = true;

	float wide = comp::letters_width ( "HELLO", style );
	bool placed = base::absolute ( static_cast < float > ( left + right ) * 0.5f - 300.0f ) < 10.0f && bottom <= 153 && bottom >= 147 && top > 60 && top < 90 && base::absolute ( static_cast < float > ( right - left ) - wide ) < 32.0f;
	bool inked = lit > 6000 && lit < 32000;

	failed = actions::script_run ( "layer_set text=\"A\\nB\" align=left\nproperty_set property=font_size value=40", out );
	comp::compose_frame ( *words, 0.0, frame );

	int32_t first_line = 0;
	int32_t second_line = 0;

	for ( int32_t y = 0; y < 300; y++ ) {
		for ( int32_t x = 300; x < 340; x++ ) {
			if ( ( draw::canvas_pixel ( frame, x, y ) & 0xFF ) < 128 )
				continue;

			if ( y <= 150 )
				first_line++;
			else
				second_line++;
		}
	}

	bool lines = failed == 0 && first_line > 80 && second_line > 80 && words->layers [ 0 ].words.size == 3;

	failed = actions::script_run ( "layer_add_text text=\"\"\nlayer_add_text text=x align=middle", out );
	comp::project_reset ( );

	return placed && inked && lines && failed == 2;
}

bool proof::blend_modes_change_the_frame ( ) {
	base::writer out;
	draw::canvas frame;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=Blend width=200 height=100\ncomp_set background=#808080\nlayer_add_solid name=Top color=#808080 width=100 height=100\nproperty_set property=position value=50,50\nlayer_set blend=multiply", out );
	comp::composition* blend = comp::project_find ( "Blend" );

	if ( failed != 0 || !blend )
		return false;

	comp::compose_frame ( *blend, 0.0, frame );

	uint32_t plain = draw::canvas_pixel ( frame, 150, 50 ) & 0xFF;
	uint32_t darker = draw::canvas_pixel ( frame, 50, 50 ) & 0xFF;

	failed = actions::script_run ( "layer_set blend=screen", out );
	comp::compose_frame ( *blend, 0.0, frame );

	uint32_t lighter = draw::canvas_pixel ( frame, 50, 50 ) & 0xFF;

	failed += actions::script_run ( "layer_set blend=difference", out );
	comp::compose_frame ( *blend, 0.0, frame );

	uint32_t none = draw::canvas_pixel ( frame, 50, 50 ) & 0xFF;

	failed += actions::script_run ( "layer_set blend=stencil_alpha\nproperty_set property=opacity value=50", out );
	comp::compose_frame ( *blend, 0.0, frame );

	uint32_t cut = draw::canvas_pixel ( frame, 50, 50 ) >> 24;
	int32_t refused = actions::script_run ( "layer_set blend=sparkle", out );

	comp::project_reset ( );

	return failed == 0 && plain == 128 && darker >= 60 && darker <= 64 && lighter >= 165 && lighter <= 169 && none == 0 && cut >= 126 && cut <= 129 && refused == 1;
}

bool proof::shapes_and_text_survive_saving ( ) {
	base::writer out;
	base::json first;
	base::json second;
	base::json again;
	base::writer before;
	base::writer after;

	comp::project_reset ( );
	actions::script_run ( "comp_create name=Keep\nlayer_add_shape name=Star shape=star points=7 color=#e6c34a stroke=#ffffff\nlayer_set blend=overlay\nlayer_add_text text=\"Two\\nlines\" size=64 align=right bold=true", out );
	comp::project_write ( first );
	base::json_write ( first, before );
	comp::project_reset ( );

	if ( !base::json_parse ( before.get ( ), before.size ( ), second ) || !comp::project_read ( second ) )
		return false;

	comp::project_write ( again );
	base::json_write ( again, after );

	comp::composition* keep = comp::project_find ( "Keep" );
	bool kept = keep && keep->layers.count ( ) == 2 && keep->layers [ 0 ].words.is ( "Two\nlines" ) && keep->layers [ 0 ].align.is ( "right" ) && keep->layers [ 0 ].bold && keep->layers [ 1 ].form.is ( "star" ) && keep->layers [ 1 ].blend == static_cast < int32_t > ( draw::blend_mode::OVERLAY );

	comp::project_reset ( );

	return kept && base::equal ( before.get ( ), after.get ( ) );
}