#include "fx/simulate/simulate.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::simulate_cover ( float* pixel, const float* rgb, float cover ) {
	if ( cover <= 0.0f )
		return;

	cover = base::least ( cover, 1.0f );

	for ( int32_t c = 0; c < 3; c++ )
		pixel [ c ] = rgb [ c ] * cover + pixel [ c ] * ( 1.0f - cover );

	pixel [ 3 ] = cover + pixel [ 3 ] * ( 1.0f - cover );
}

void fx::simulate_dot ( draw::canvas& picture, float x, float y, float radius, const float* rgb, float alpha ) {
	int32_t left = base::most ( static_cast < int32_t > ( base::floor ( x - radius - 1.0f ) ), 0 );
	int32_t right = base::least ( static_cast < int32_t > ( base::ceil ( x + radius + 1.0f ) ), picture.width - 1 );
	int32_t top = base::most ( static_cast < int32_t > ( base::floor ( y - radius - 1.0f ) ), 0 );
	int32_t bottom = base::least ( static_cast < int32_t > ( base::ceil ( y + radius + 1.0f ) ), picture.height - 1 );

	if ( alpha <= 0.0f || radius <= 0.0f )
		return;

	for ( int32_t py = top; py <= bottom; py++ ) {
		for ( int32_t px = left; px <= right; px++ ) {
			float dx = static_cast < float > ( px ) + 0.5f - x;
			float dy = static_cast < float > ( py ) + 0.5f - y;
			float cover = base::clamp ( radius + 0.5f - base::root ( dx * dx + dy * dy ), 0.0f, 1.0f );

			if ( radius < 0.5f )
				cover *= radius * 2.0f;

			simulate_cover ( picture.rgba.data ( ) + ( py * picture.width + px ) * 4, rgb, cover * alpha );
		}
	}
}

void fx::particles ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float px = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float py = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	double rate = values [ 1 ] [ 0 ];
	double life = base::most ( values [ 2 ] [ 0 ], 0.05f );
	float speed = values [ 3 ] [ 0 ];
	float gravity = values [ 4 ] [ 0 ];
	float size = values [ 5 ] [ 0 ];
	float rgb [ 3 ] = { linear ( values [ 6 ] [ 0 ] ), linear ( values [ 6 ] [ 1 ] ), linear ( values [ 6 ] [ 2 ] ) };
	uint32_t seed = static_cast < uint32_t > ( values [ 7 ] [ 0 ] ) * 7919u + 17u;

	for ( int32_t i = 0; i < picture.rgba.count ( ); i++ )
		picture.rgba [ i ] = 0.0f;

	if ( rate <= 0.0 || when.time < 0.0 )
		return;

	int32_t first = static_cast < int32_t > ( base::most ( base::ceil ( static_cast < float > ( ( when.time - life ) * rate ) ), 0.0f ) );
	int32_t last = static_cast < int32_t > ( base::floor ( static_cast < float > ( when.time * rate ) ) );

	first = base::most ( first, last - 20000 );

	for ( int32_t k = first; k <= last; k++ ) {
		float age = static_cast < float > ( when.time - static_cast < double > ( k ) / rate );
		float spent = base::clamp ( age / static_cast < float > ( life ), 0.0f, 1.0f );
		float angle = noise_at ( static_cast < uint32_t > ( k ), 1u, seed ) * 2.0f * base::pi;
		float pace = speed * ( 0.35f + 0.65f * noise_at ( static_cast < uint32_t > ( k ), 2u, seed ) );
		float x = px + base::cosine ( angle ) * pace * age;
		float y = py + base::sine ( angle ) * pace * age + 0.5f * gravity * age * age;

		simulate_dot ( picture, x, y, size * ( 1.0f - 0.6f * spent ), rgb, 1.0f - spent );
	}
}

void fx::star_burst ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float cx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	int32_t count = static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f );
	float speed = values [ 2 ] [ 0 ];
	float size = values [ 3 ] [ 0 ];
	float rgb [ 3 ] = { linear ( values [ 4 ] [ 0 ] ), linear ( values [ 4 ] [ 1 ] ), linear ( values [ 4 ] [ 2 ] ) };
	uint32_t seed = static_cast < uint32_t > ( values [ 5 ] [ 0 ] ) * 7919u + 67u;
	float reach = base::root ( static_cast < float > ( picture.width * picture.width + picture.height * picture.height ) ) * 0.03f;

	for ( int32_t i = 0; i < picture.rgba.count ( ); i++ )
		picture.rgba [ i ] = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {
		uint32_t n = static_cast < uint32_t > ( i );
		float angle = noise_at ( n, 1u, seed ) * 2.0f * base::pi;
		float trip = noise_at ( n, 2u, seed ) - speed * ( 0.5f + 0.5f * noise_at ( n, 3u, seed ) ) * static_cast < float > ( when.time );
		float z = trip - base::floor ( trip );
		float distance = reach / base::most ( z, 0.02f );
		float near = 1.0f - z;

		simulate_dot ( picture, cx + base::cosine ( angle ) * distance, cy + base::sine ( angle ) * distance, size * ( 0.2f + near * 1.5f ), rgb, base::clamp ( near * 1.5f, 0.0f, 1.0f ) );
	}
}

void fx::shatter ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t across = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 2, 64 );
	float hx = static_cast < float > ( picture.width ) * values [ 1 ] [ 0 ] / 100.0f;
	float hy = static_cast < float > ( picture.height ) * values [ 1 ] [ 1 ] / 100.0f;
	float age = static_cast < float > ( when.time ) - values [ 2 ] [ 0 ];
	float force = values [ 3 ] [ 0 ];
	float gravity = values [ 4 ] [ 0 ];
	float spin = values [ 5 ] [ 0 ] * base::pi / 180.0f;
	uint32_t seed = static_cast < uint32_t > ( values [ 6 ] [ 0 ] ) * 7919u + 79u;
	float cell = static_cast < float > ( picture.width ) / static_cast < float > ( across );
	int32_t down = static_cast < int32_t > ( base::ceil ( static_cast < float > ( picture.height ) / cell ) );
	float diagonal = base::root ( static_cast < float > ( picture.width * picture.width + picture.height * picture.height ) );
	draw::canvas source;

	if ( age <= 0.0f )
		return;

	copy_canvas ( picture, source );

	for ( int32_t i = 0; i < picture.rgba.count ( ); i++ )
		picture.rgba [ i ] = 0.0f;

	for ( int32_t row = 0; row < down; row++ ) {
		for ( int32_t column = 0; column < across; column++ ) {
			uint32_t n = static_cast < uint32_t > ( row * across + column );
			float cx = ( static_cast < float > ( column ) + 0.5f ) * cell;
			float cy = ( static_cast < float > ( row ) + 0.5f ) * cell;
			float dx = cx - hx;
			float dy = cy - hy;
			float distance = base::most ( base::root ( dx * dx + dy * dy ), 0.001f );
			float push = force * ( 0.6f + 0.8f * noise_at ( n, 1u, seed ) ) / ( 1.0f + distance / ( diagonal * 0.25f ) );
			float turn = spin * ( noise_at ( n, 2u, seed ) * 2.0f - 1.0f ) * age;
			float tx = cx + dx / distance * push * age;
			float ty = cy + dy / distance * push * age + 0.5f * gravity * age * age;
			float c = base::cosine ( turn );
			float s = base::sine ( turn );
			float reach = cell * 0.75f;
			int32_t left = base::most ( static_cast < int32_t > ( tx - reach ), 0 );
			int32_t right = base::least ( static_cast < int32_t > ( tx + reach ) + 1, picture.width - 1 );
			int32_t top = base::most ( static_cast < int32_t > ( ty - reach ), 0 );
			int32_t bottom = base::least ( static_cast < int32_t > ( ty + reach ) + 1, picture.height - 1 );

			for ( int32_t py = top; py <= bottom; py++ ) {
				for ( int32_t px = left; px <= right; px++ ) {
					float ox = static_cast < float > ( px ) + 0.5f - tx;
					float oy = static_cast < float > ( py ) + 0.5f - ty;
					float lx = ox * c + oy * s;
					float ly = -ox * s + oy * c;
					float found [ 4 ];

					if ( base::absolute ( lx ) > cell * 0.5f || base::absolute ( ly ) > cell * 0.5f )
						continue;

					draw::canvas_sample ( source, cx + lx, cy + ly, found );

					float* pixel = picture.rgba.data ( ) + ( py * picture.width + px ) * 4;

					for ( int32_t k = 0; k < 4; k++ )
						pixel [ k ] = found [ k ] + pixel [ k ] * ( 1.0f - found [ 3 ] );
				}
			}
		}
	}
}

void fx::drizzle ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	double rate = values [ 0 ] [ 0 ];
	double life = base::most ( values [ 1 ] [ 0 ], 0.1f );
	float speed = values [ 2 ] [ 0 ];
	float strength = values [ 3 ] [ 0 ];
	float width = base::most ( values [ 4 ] [ 0 ], 2.0f );
	uint32_t seed = static_cast < uint32_t > ( values [ 5 ] [ 0 ] ) * 7919u + 97u;
	int32_t pixels = picture.width * picture.height;
	base::list < float > shift;
	draw::canvas source;

	if ( rate <= 0.0 || strength <= 0.0f || when.time < 0.0 )
		return;

	shift.resize ( pixels * 2 );

	for ( int32_t i = 0; i < pixels * 2; i++ )
		shift [ i ] = 0.0f;

	int32_t first = static_cast < int32_t > ( base::most ( base::ceil ( static_cast < float > ( ( when.time - life ) * rate ) ), 0.0f ) );
	int32_t last = static_cast < int32_t > ( base::floor ( static_cast < float > ( when.time * rate ) ) );

	first = base::most ( first, last - 500 );

	for ( int32_t k = first; k <= last; k++ ) {
		uint32_t n = static_cast < uint32_t > ( k );
		float age = static_cast < float > ( when.time - static_cast < double > ( k ) / rate );
		float fade = 1.0f - base::clamp ( age / static_cast < float > ( life ), 0.0f, 1.0f );
		float cx = noise_at ( n, 1u, seed ) * static_cast < float > ( picture.width );
		float cy = noise_at ( n, 2u, seed ) * static_cast < float > ( picture.height );
		float radius = speed * age;
		float reach = radius + width;
		int32_t left = base::most ( static_cast < int32_t > ( cx - reach ), 0 );
		int32_t right = base::least ( static_cast < int32_t > ( cx + reach ) + 1, picture.width - 1 );
		int32_t top = base::most ( static_cast < int32_t > ( cy - reach ), 0 );
		int32_t bottom = base::least ( static_cast < int32_t > ( cy + reach ) + 1, picture.height - 1 );

		for ( int32_t py = top; py <= bottom; py++ ) {
			for ( int32_t px = left; px <= right; px++ ) {
				float dx = static_cast < float > ( px ) + 0.5f - cx;
				float dy = static_cast < float > ( py ) + 0.5f - cy;
				float distance = base::root ( dx * dx + dy * dy );
				float band = ( distance - radius ) / width;

				if ( band <= -1.0f || band >= 1.0f || distance < 0.001f )
					continue;

				float amount = strength * fade * base::sine ( band * base::pi ) * ( 1.0f - base::absolute ( band ) );
				int32_t at = ( py * picture.width + px ) * 2;

				shift [ at ] += dx / distance * amount;
				shift [ at + 1 ] += dy / distance * amount;
			}
		}
	}

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ )
		for ( int32_t x = 0; x < picture.width; x++ )
			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f + shift [ ( y * picture.width + x ) * 2 ], static_cast < float > ( y ) + 0.5f + shift [ ( y * picture.width + x ) * 2 + 1 ], picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
}

void fx::caustics ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float scale = base::most ( values [ 0 ] [ 0 ], 2.0f );
	float speed = values [ 1 ] [ 0 ];
	float sharp = base::most ( values [ 2 ] [ 0 ], 0.5f );
	float bright = values [ 3 ] [ 0 ] / 100.0f;
	float rgb [ 3 ] = { linear ( values [ 4 ] [ 0 ] ), linear ( values [ 4 ] [ 1 ] ), linear ( values [ 4 ] [ 2 ] ) };
	uint32_t seed = static_cast < uint32_t > ( values [ 5 ] [ 0 ] ) * 7919u + 109u;
	float drift = static_cast < float > ( when.time ) * speed;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			if ( pixel [ 3 ] <= 0.0f )
				continue;

			float u = ( static_cast < float > ( x ) + 0.5f ) / scale;
			float v = ( static_cast < float > ( y ) + 0.5f ) / scale;
			float first = noise_smooth ( u, v, drift, seed );
			float second = noise_smooth ( u * 1.31f + 5.2f, v * 1.31f + 3.7f, drift * 1.4f + 9.0f, seed + 1u );
			float line = 1.0f - base::clamp ( base::absolute ( first - second ) * sharp * 4.0f, 0.0f, 1.0f );
			float light = line * line * line * line * bright * pixel [ 3 ];

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::least ( pixel [ c ] + rgb [ c ] * light, pixel [ 3 ] );
		}
	}
}

void fx::ball_action ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float spacing = base::most ( values [ 0 ] [ 0 ], 2.0f );
	float size = values [ 1 ] [ 0 ] / 100.0f;
	float scatter = values [ 2 ] [ 0 ];
	float twist = values [ 3 ] [ 0 ] * base::pi / 180.0f;
	uint32_t seed = static_cast < uint32_t > ( values [ 4 ] [ 0 ] ) * 7919u + 127u;
	float cx = static_cast < float > ( picture.width ) * 0.5f;
	float cy = static_cast < float > ( picture.height ) * 0.5f;
	float reach = base::root ( cx * cx + cy * cy );
	int32_t across = static_cast < int32_t > ( base::ceil ( static_cast < float > ( picture.width ) / spacing ) );
	int32_t down = static_cast < int32_t > ( base::ceil ( static_cast < float > ( picture.height ) / spacing ) );
	draw::canvas source;

	copy_canvas ( picture, source );

	for ( int32_t i = 0; i < picture.rgba.count ( ); i++ )
		picture.rgba [ i ] = 0.0f;

	for ( int32_t row = 0; row < down; row++ ) {
		for ( int32_t column = 0; column < across; column++ ) {
			uint32_t n = static_cast < uint32_t > ( row * across + column );
			float x = ( static_cast < float > ( column ) + 0.5f ) * spacing;
			float y = ( static_cast < float > ( row ) + 0.5f ) * spacing;
			float found [ 4 ];

			draw::canvas_sample ( source, base::least ( x, static_cast < float > ( picture.width ) - 0.5f ), base::least ( y, static_cast < float > ( picture.height ) - 0.5f ), found );

			if ( found [ 3 ] <= 0.001f )
				continue;

			float rgb [ 3 ] = { found [ 0 ] / found [ 3 ], found [ 1 ] / found [ 3 ], found [ 2 ] / found [ 3 ] };
			float dx = x - cx;
			float dy = y - cy;
			float turn = twist * base::root ( dx * dx + dy * dy ) / base::most ( reach, 1.0f );
			float c = base::cosine ( turn );
			float s = base::sine ( turn );
			float sx = cx + dx * c - dy * s + ( noise_at ( n, 1u, seed ) * 2.0f - 1.0f ) * scatter;
			float sy = cy + dx * s + dy * c + ( noise_at ( n, 2u, seed ) * 2.0f - 1.0f ) * scatter;

			simulate_dot ( picture, sx, sy, spacing * 0.5f * size, rgb, found [ 3 ] );
		}
	}
}

void fx::simulate_add ( ) {
	kind& world = catalog_add ( "particles", "Particle world", "Simulation", "Sprays glowing particles from a point; they fly out, fall under gravity, shrink and fade over their life.", particles );

	with_point ( world, "producer", 50.0f, 40.0f, "Where particles are born, in percent of width and height" );
	with_number ( world, "birth_rate", 60.0f, 0.0f, 2000.0f, "Particles born each second" );
	with_number ( world, "longevity", 2.0f, 0.05f, 20.0f, "How long each particle lives, in seconds" );
	with_number ( world, "velocity", 220.0f, 0.0f, 5000.0f, "Top launch speed in pixels a second" );
	with_number ( world, "gravity", 200.0f, -5000.0f, 5000.0f, "Pull downward in pixels a second squared; below zero floats up" );
	with_number ( world, "size", 4.0f, 0.5f, 200.0f, "Radius at birth in pixels" );
	with_color ( world, "color", 0xF2B134, "Particle color" );
	with_number ( world, "seed", 1.0f, 0.0f, 10000.0f, "Picks a different spray" );

	kind& stars = catalog_add ( "star_burst", "Star burst", "Simulation", "Streams stars out from a center as if flying through space.", star_burst );

	with_point ( stars, "center", 50.0f, 50.0f, "Where the stars come from, in percent of width and height" );
	with_number ( stars, "amount", 400.0f, 0.0f, 10000.0f, "Number of stars" );
	with_number ( stars, "speed", 0.6f, 0.0f, 10.0f, "Trips from far to near each second" );
	with_number ( stars, "size", 2.0f, 0.2f, 50.0f, "Radius of the nearest stars in pixels" );
	with_color ( stars, "color", 0xFFFFFF, "Star color" );
	with_number ( stars, "seed", 1.0f, 0.0f, 10000.0f, "Picks different stars" );

	kind& broken = catalog_add ( "shatter", "Shatter", "Simulation", "Breaks the layer into square pieces that blow away from a point, spin and fall.", shatter );

	with_number ( broken, "pieces", 12.0f, 2.0f, 64.0f, "Pieces across the frame" );
	with_point ( broken, "center", 50.0f, 50.0f, "Where the blast comes from, in percent of width and height" );
	with_number ( broken, "start", 0.5f, 0.0f, 600.0f, "When the layer breaks, in seconds" );
	with_number ( broken, "force", 400.0f, 0.0f, 5000.0f, "Blast speed in pixels a second" );
	with_number ( broken, "gravity", 600.0f, -5000.0f, 5000.0f, "Pull downward in pixels a second squared" );
	with_number ( broken, "spin", 180.0f, 0.0f, 3600.0f, "Most spin in degrees a second" );
	with_number ( broken, "seed", 1.0f, 0.0f, 10000.0f, "Picks a different break" );

	kind& drops = catalog_add ( "drizzle", "Drizzle", "Simulation", "Rings of ripples spread across the layer as if rain were landing on water.", drizzle );

	with_number ( drops, "drops", 6.0f, 0.0f, 200.0f, "Drops landing each second" );
	with_number ( drops, "longevity", 1.6f, 0.1f, 10.0f, "How long a ripple lasts, in seconds" );
	with_number ( drops, "ripple_speed", 120.0f, 1.0f, 3000.0f, "How fast the rings spread, in pixels a second" );
	with_number ( drops, "displacement", 8.0f, 0.0f, 100.0f, "How far the rings bend the picture, in pixels" );
	with_number ( drops, "ripple_width", 20.0f, 2.0f, 200.0f, "Width of each ring in pixels" );
	with_number ( drops, "seed", 1.0f, 0.0f, 10000.0f, "Picks different drops" );

	kind& water = catalog_add ( "caustics", "Caustics", "Simulation", "Plays the shifting net of light seen on the floor of a pool over the layer.", caustics );

	with_number ( water, "scale", 60.0f, 2.0f, 2000.0f, "Size of the light cells in pixels" );
	with_number ( water, "speed", 0.5f, 0.0f, 20.0f, "How fast the pattern changes" );
	with_number ( water, "sharpness", 3.0f, 0.5f, 20.0f, "How thin the light lines are" );
	with_number ( water, "brightness", 100.0f, 0.0f, 400.0f, "Strength of the light in percent" );
	with_color ( water, "color", 0xBFE8FF, "Light color" );
	with_number ( water, "seed", 1.0f, 0.0f, 10000.0f, "Picks a different pattern" );

	kind& balls = catalog_add ( "ball_action", "Ball action", "Simulation", "Rebuilds the layer from a grid of colored balls that can twist and scatter.", ball_action );

	with_number ( balls, "spacing", 12.0f, 2.0f, 400.0f, "Distance between balls in pixels" );
	with_number ( balls, "size", 90.0f, 0.0f, 400.0f, "Ball size against the spacing, in percent" );
	with_number ( balls, "scatter", 0.0f, 0.0f, 5000.0f, "How far the balls fly apart, in pixels" );
	with_number ( balls, "twist", 0.0f, -3600.0f, 3600.0f, "Turn of the outer balls around the center, in degrees" );
	with_number ( balls, "seed", 1.0f, 0.0f, 10000.0f, "Picks a different scatter" );
}