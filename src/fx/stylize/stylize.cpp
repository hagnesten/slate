#include "fx/stylize/stylize.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"
#include "host/threads/threads.h"

fx::glow_state fx::glow_now;

fx::shadow_state fx::shadow_now;

void fx::mosaic ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t cell = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 1, 4096 );

	for ( int32_t top = 0; top < picture.height && cell > 1; top += cell ) {
		for ( int32_t left = 0; left < picture.width; left += cell ) {
			int32_t right = base::least ( left + cell, picture.width );
			int32_t bottom = base::least ( top + cell, picture.height );
			float sum [ 4 ] = { };

			for ( int32_t y = top; y < bottom; y++ )
				for ( int32_t x = left; x < right; x++ )
					for ( int32_t c = 0; c < 4; c++ )
						sum [ c ] += picture.rgba [ ( y * picture.width + x ) * 4 + c ];

			float scale = 1.0f / static_cast < float > ( ( right - left ) * ( bottom - top ) );

			for ( int32_t y = top; y < bottom; y++ )
				for ( int32_t x = left; x < right; x++ )
					for ( int32_t c = 0; c < 4; c++ )
						picture.rgba [ ( y * picture.width + x ) * 4 + c ] = sum [ c ] * scale;
		}
	}
}

void fx::noise ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 0 ] [ 0 ] / 100.0f;
	bool colored = values [ 1 ] [ 0 ] >= 0.5f;
	uint32_t seed = values [ 2 ] [ 0 ] >= 0.5f ? when.seed : 7;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float rgb [ 3 ];

			if ( !color_get ( pixel, rgb ) )
				continue;

			float grain = noise_at ( static_cast < uint32_t > ( x ), static_cast < uint32_t > ( y ), seed ) - 0.5f;

			for ( int32_t c = 0; c < 3; c++ ) {
				float each = colored ? noise_at ( static_cast < uint32_t > ( x ), static_cast < uint32_t > ( y ), seed + 31u * static_cast < uint32_t > ( c + 1 ) ) - 0.5f : grain;

				rgb [ c ] = base::clamp ( rgb [ c ] + each * amount, 0.0f, 1.0f );
			}

			color_put ( pixel, rgb );
		}
	}
}

void fx::vignette ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 0 ] [ 0 ] / 100.0f;
	float size = base::most ( values [ 1 ] [ 0 ] / 100.0f, 0.01f );
	float soft = base::most ( values [ 2 ] [ 0 ] / 100.0f, 0.01f );
	float half_w = static_cast < float > ( picture.width ) * 0.5f;
	float half_h = static_cast < float > ( picture.height ) * 0.5f;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = ( static_cast < float > ( x ) + 0.5f - half_w ) / half_w;
			float dy = ( static_cast < float > ( y ) + 0.5f - half_h ) / half_h;
			float far = base::root ( dx * dx + dy * dy ) / 1.41421356f;
			float edge = base::clamp ( ( far - size ) / soft, 0.0f, 1.0f );
			float keep = 1.0f - amount * edge * edge * ( 3.0f - 2.0f * edge );
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			pixel [ 0 ] *= keep;
			pixel [ 1 ] *= keep;
			pixel [ 2 ] *= keep;
		}
	}
}

void fx::glow_pick_rows ( void* context, int32_t first, int32_t last ) {
	glow_job& job = *static_cast < glow_job* > ( context );
	int32_t width = job.picture->width;

	for ( int32_t y = job.y0 + first; y < job.y0 + last; y++ ) {
		for ( int32_t i = y * width + job.x0; i < y * width + job.x1; i++ ) {
			const float* from = job.picture->rgba.data ( ) + static_cast < int64_t > ( i ) * 4;
			float* pixel = job.bright->rgba.data ( ) + static_cast < int64_t > ( i ) * 4;
			float rgb [ 3 ];

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] = from [ c ];

			float keep = color_get ( pixel, rgb ) ? base::clamp ( ( luma_of ( rgb ) - job.level ) / base::most ( 1.0f - job.level, 0.0001f ), 0.0f, 1.0f ) : 0.0f;

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] *= keep;
		}
	}
}

void fx::glow_add_rows ( void* context, int32_t first, int32_t last ) {
	glow_job& job = *static_cast < glow_job* > ( context );
	int32_t width = job.picture->width;

	for ( int32_t y = job.y0 + first; y < job.y0 + last; y++ ) {
		for ( int32_t i = y * width + job.x0; i < y * width + job.x1; i++ ) {
			float* pixel = job.picture->rgba.data ( ) + static_cast < int64_t > ( i ) * 4;
			const float* light = job.bright->rgba.data ( ) + static_cast < int64_t > ( i ) * 4;
			float alpha = base::least ( pixel [ 3 ] + light [ 3 ] * job.strength, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::least ( pixel [ c ] + light [ c ] * job.strength, alpha );

			pixel [ 3 ] = alpha;
		}
	}
}

void fx::glow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	glow_job job;
	draw::canvas& bright = glow_now.bright;
	const draw::box* within = extent_within ( );
	draw::box inside;
	draw::box wrote;

	inside.whole = true;

	if ( within )
		inside = *within;

	draw::box_fit ( inside, picture.width, picture.height );

	bool kept = within && bright.width == picture.width && bright.height == picture.height && !glow_now.used.whole;

	draw::canvas_size ( bright, picture.width, picture.height );

	if ( kept )
		draw::canvas_wipe ( bright, glow_now.used );
	else if ( within )
		base::fill ( bright.rgba.data ( ), 0, static_cast < size_t > ( bright.rgba.count ( ) ) * sizeof ( float ) );

	glow_now.used = draw::box { };
	glow_now.used.whole = !within;
	job.picture = &picture;
	job.bright = &bright;
	job.level = values [ 0 ] [ 0 ] / 100.0f;
	job.strength = values [ 2 ] [ 0 ] / 100.0f;
	job.x0 = inside.x0;
	job.x1 = inside.x1;
	job.y0 = inside.y0;

	if ( inside.y1 > inside.y0 && inside.x1 > inside.x0 )
		host::share_rows ( glow_pick_rows, &job, inside.y1 - inside.y0 );

	blur_canvas ( bright, values [ 1 ] [ 0 ], values [ 1 ] [ 0 ], within, &wrote );
	draw::box_join ( inside, wrote );
	draw::box_fit ( inside, picture.width, picture.height );
	job.x0 = inside.x0;
	job.x1 = inside.x1;
	job.y0 = inside.y0;

	if ( inside.y1 > inside.y0 && inside.x1 > inside.x0 )
		host::share_rows ( glow_add_rows, &job, inside.y1 - inside.y0 );

	if ( within )
		glow_now.used = inside;

	extent_tell ( wrote.x0, wrote.y0, wrote.x1, wrote.y1 );
}

void fx::drop_shadow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas& shade = shadow_now.shade;
	float angle = values [ 2 ] [ 0 ] * base::pi / 180.0f;
	int32_t shift_x = static_cast < int32_t > ( base::round ( base::cosine ( angle ) * values [ 3 ] [ 0 ] ) );
	int32_t shift_y = static_cast < int32_t > ( base::round ( base::sine ( angle ) * values [ 3 ] [ 0 ] ) );
	float strength = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float tone [ 3 ] = { linear ( values [ 0 ] [ 0 ] ), linear ( values [ 0 ] [ 1 ] ), linear ( values [ 0 ] [ 2 ] ) };

	int32_t width = picture.width;
	int32_t height = picture.height;
	int32_t left = width;
	int32_t right = -1;
	int32_t top = height;
	int32_t bottom = -1;
	draw::box inside;

	inside.whole = true;

	if ( extent_within ( ) )
		inside = *extent_within ( );

	draw::box_fit ( inside, width, height );
	extent_tell ( 0, 0, 0, 0 );

	for ( int32_t y = inside.y0; y < inside.y1; y++ ) {
		const float* row = picture.rgba.data ( ) + static_cast < int64_t > ( y ) * width * 4;
		int32_t low = inside.x0;
		int32_t high = inside.x1 - 1;

		while ( low < inside.x1 && row [ low * 4 + 3 ] == 0.0f )
			low++;

		if ( low == inside.x1 )
			continue;

		while ( row [ high * 4 + 3 ] == 0.0f )
			high--;

		left = base::least ( left, low );
		right = base::most ( right, high );
		top = base::least ( top, y );
		bottom = y;
	}

	if ( right < 0 )
		return;

	if ( shade.width != width || shade.height != height ) {
		draw::canvas_size ( shade, width, height );
		base::fill ( shade.rgba.data ( ), 0, static_cast < size_t > ( width ) * height * 4 * sizeof ( float ) );
		shadow_now.x1 = 0;
		shadow_now.y1 = 0;
	}

	for ( int32_t y = shadow_now.y0; y < shadow_now.y1 && shadow_now.x1 > shadow_now.x0; y++ )
		base::fill ( shade.rgba.data ( ) + ( static_cast < int64_t > ( y ) * width + shadow_now.x0 ) * 4, 0, static_cast < size_t > ( shadow_now.x1 - shadow_now.x0 ) * 4 * sizeof ( float ) );

	int32_t reach = static_cast < int32_t > ( values [ 4 ] [ 0 ] * 0.6f + 0.5f );
	int32_t pad = base::most ( reach, 0 ) * 3 + 2;
	int32_t fill_x0 = base::clamp ( left + shift_x, 0, width );
	int32_t fill_x1 = base::clamp ( right + 1 + shift_x, 0, width );
	int32_t fill_y0 = base::clamp ( top + shift_y, 0, height );
	int32_t fill_y1 = base::clamp ( bottom + 1 + shift_y, 0, height );

	shadow_now.x0 = base::most ( fill_x0 - pad, 0 );
	shadow_now.x1 = base::least ( fill_x1 + pad, width );
	shadow_now.y0 = base::most ( fill_y0 - pad, 0 );
	shadow_now.y1 = base::least ( fill_y1 + pad, height );
	extent_tell ( shadow_now.x0, shadow_now.y0, shadow_now.x1, shadow_now.y1 );

	for ( int32_t y = fill_y0; y < fill_y1; y++ )
		for ( int32_t x = fill_x0; x < fill_x1; x++ )
			shade.rgba [ ( y * width + x ) * 4 + 3 ] = picture.rgba [ ( ( y - shift_y ) * width + x - shift_x ) * 4 + 3 ];

	if ( fill_x1 <= fill_x0 || fill_y1 <= fill_y0 )
		return;

	draw::box filled;

	draw::box_add ( filled, fill_x0, fill_y0, fill_x1, fill_y1 );
	blur_canvas ( shade, values [ 4 ] [ 0 ], values [ 4 ] [ 0 ], &filled );

	for ( int32_t y = shadow_now.y0; y < shadow_now.y1; y++ ) {
		for ( int32_t x = shadow_now.x0; x < shadow_now.x1; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( static_cast < int64_t > ( y ) * width + x ) * 4;
			float under = shade.rgba [ ( static_cast < int64_t > ( y ) * width + x ) * 4 + 3 ] * strength;
			float keep = 1.0f - pixel [ 3 ];

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] += tone [ c ] * under * keep;

			pixel [ 3 ] += under * keep;
		}
	}
}

void fx::outline ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas wide;
	float tone [ 3 ] = { linear ( values [ 0 ] [ 0 ] ), linear ( values [ 0 ] [ 1 ] ), linear ( values [ 0 ] [ 2 ] ) };
	float reach = base::most ( values [ 1 ] [ 0 ], 0.5f );

	copy_canvas ( picture, wide );
	blur_canvas ( wide, reach * 1.2f, reach * 1.2f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float around = base::clamp ( wide.rgba [ i * 4 + 3 ] * 4.0f, 0.0f, 1.0f );
		float keep = 1.0f - pixel [ 3 ];

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] += tone [ c ] * around * keep;

		pixel [ 3 ] += around * keep;
	}
}

void fx::emboss ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float angle = values [ 0 ] [ 0 ] * base::pi / 180.0f;
	float step_x = base::cosine ( angle ) * values [ 1 ] [ 0 ];
	float step_y = base::sine ( angle ) * values [ 1 ] [ 0 ];

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float ahead [ 4 ] = { };
			float behind [ 4 ] = { };

			if ( pixel [ 3 ] <= 0.0f )
				continue;

			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f + step_x, static_cast < float > ( y ) + 0.5f + step_y, ahead );
			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f - step_x, static_cast < float > ( y ) + 0.5f - step_y, behind );

			float slope = ( ahead [ 0 ] + ahead [ 1 ] + ahead [ 2 ] - behind [ 0 ] - behind [ 1 ] - behind [ 2 ] ) / 3.0f;
			float made = linear ( base::clamp ( 0.5f + slope * 2.0f, 0.0f, 1.0f ) ) * pixel [ 3 ];

			pixel [ 0 ] = made;
			pixel [ 1 ] = made;
			pixel [ 2 ] = made;
		}
	}
}

void fx::find_edges ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float amount = values [ 0 ] [ 0 ] / 100.0f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float gx [ 3 ] = { };
			float gy [ 3 ] = { };

			for ( int32_t dy = -1; dy <= 1; dy++ ) {
				for ( int32_t dx = -1; dx <= 1; dx++ ) {
					const float* near = source.rgba.data ( ) + ( base::clamp ( y + dy, 0, picture.height - 1 ) * picture.width + base::clamp ( x + dx, 0, picture.width - 1 ) ) * 4;
					float wx = static_cast < float > ( dx ) * ( dy == 0 ? 2.0f : 1.0f );
					float wy = static_cast < float > ( dy ) * ( dx == 0 ? 2.0f : 1.0f );

					for ( int32_t c = 0; c < 3; c++ ) {
						gx [ c ] += near [ c ] * wx;
						gy [ c ] += near [ c ] * wy;
					}
				}
			}

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::clamp ( base::root ( gx [ c ] * gx [ c ] + gy [ c ] * gy [ c ] ) * amount, 0.0f, pixel [ 3 ] );
		}
	}
}

void fx::scanlines ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t spacing = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 2, 1024 );
	float keep = 1.0f - base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		if ( y % spacing >= spacing / 2 )
			continue;

		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			pixel [ 0 ] *= keep;
			pixel [ 1 ] *= keep;
			pixel [ 2 ] *= keep;
		}
	}
}

void fx::halftone ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float cell = base::most ( values [ 0 ] [ 0 ], 2.0f );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float rgb [ 3 ];

			if ( !color_get ( pixel, rgb ) )
				continue;

			float cx = ( base::floor ( static_cast < float > ( x ) / cell ) + 0.5f ) * cell;
			float cy = ( base::floor ( static_cast < float > ( y ) / cell ) + 0.5f ) * cell;
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float reach = base::root ( 1.0f - luma_of ( rgb ) ) * cell * 0.7071f;
			float ink = base::clamp ( reach - base::root ( dx * dx + dy * dy ) + 0.5f, 0.0f, 1.0f );
			float made = 1.0f - ink;

			rgb [ 0 ] = made;
			rgb [ 1 ] = made;
			rgb [ 2 ] = made;
			color_put ( pixel, rgb );
		}
	}
}

void fx::stylize_add ( ) {
	with_number ( catalog_add ( "mosaic", "Mosaic", "Stylize", "Turns the layer into large flat blocks.", mosaic ), "size", 16.0f, 1.0f, 1024.0f, "Block size in pixels" );
	with_number ( with_number ( with_number ( catalog_add ( "noise", "Noise", "Stylize", "Adds film-like grain to the layer.", noise ), "amount", 20.0f, 0.0f, 100.0f, "Strength in percent" ), "colored", 0.0f, 0.0f, 1.0f, "1 for colored grain, 0 for gray" ), "moving", 1.0f, 0.0f, 1.0f, "1 changes the grain every frame, 0 keeps it still" );
	with_number ( with_number ( with_number ( catalog_add ( "vignette", "Vignette", "Stylize", "Darkens the corners of the frame.", vignette ), "amount", 50.0f, 0.0f, 100.0f, "Darkness in percent" ), "size", 50.0f, 0.0f, 100.0f, "How far from the center the darkening starts, in percent" ), "softness", 50.0f, 1.0f, 100.0f, "Width of the falloff, in percent" );
	with_number ( with_number ( with_number ( catalog_add ( "glow", "Glow", "Stylize", "Makes bright areas bleed light around them.", glow ), "threshold", 60.0f, 0.0f, 100.0f, "Brightness above which pixels glow, in percent" ), "radius", 20.0f, 0.0f, 500.0f, "Spread in pixels" ), "intensity", 100.0f, 0.0f, 400.0f, "Strength in percent" );

	kind& shadow = catalog_add ( "drop_shadow", "Drop shadow", "Stylize", "Casts a soft shadow behind the layer.", drop_shadow );

	with_color ( shadow, "color", 0x000000, "Shadow color" );
	with_number ( shadow, "opacity", 50.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( shadow, "angle", 135.0f, -3600.0f, 3600.0f, "Direction the shadow falls, in degrees" );
	with_number ( shadow, "distance", 10.0f, 0.0f, 2000.0f, "Offset in pixels" );
	with_number ( shadow, "softness", 10.0f, 0.0f, 500.0f, "Blur in pixels" );
	with_number ( with_color ( catalog_add ( "outline", "Outline", "Stylize", "Draws a colored edge around the layer's shape.", outline ), "color", 0xFFFFFF, "Outline color" ), "width", 4.0f, 0.5f, 200.0f, "Thickness in pixels" );
	with_number ( with_number ( catalog_add ( "emboss", "Emboss", "Stylize", "Makes the layer look pressed into gray metal.", emboss ), "angle", 135.0f, -3600.0f, 3600.0f, "Light direction in degrees" ), "height", 2.0f, 0.5f, 50.0f, "Relief depth in pixels" );
	with_number ( catalog_add ( "find_edges", "Find edges", "Stylize", "Keeps only the edges, bright on black.", find_edges ), "amount", 100.0f, 0.0f, 1000.0f, "Strength in percent" );
	with_number ( with_number ( catalog_add ( "scanlines", "Scanlines", "Stylize", "Darkens every other band of rows, like an old screen.", scanlines ), "spacing", 4.0f, 2.0f, 1024.0f, "Rows per band pair" ), "darkness", 50.0f, 0.0f, 100.0f, "How dark the bands are, in percent" );
	with_number ( catalog_add ( "halftone", "Halftone", "Stylize", "Redraws the layer as a grid of black dots sized by brightness.", halftone ), "size", 8.0f, 2.0f, 256.0f, "Dot grid size in pixels" );
}