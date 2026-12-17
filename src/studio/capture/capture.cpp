#include "studio/capture/capture.h"
#include "studio/frame/frame.h"
#include "studio/stage/stage.h"
#include "media/images/png/png.h"
#include "host/files/files.h"
#include "host/clock/clock.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool studio::save_surface ( const draw::surface& from, const char* path ) {
	media::picture image;
	base::list < uint8_t > file;

	image.width = from.width;
	image.height = from.height;
	image.rgba.resize ( from.width * from.height * 4 );

	for ( int32_t i = 0; i < from.width * from.height; i++ ) {
		uint32_t pixel = from.pixels [ i ];

		image.rgba [ i * 4 ] = static_cast < uint8_t > ( pixel >> 16 );
		image.rgba [ i * 4 + 1 ] = static_cast < uint8_t > ( pixel >> 8 );
		image.rgba [ i * 4 + 2 ] = static_cast < uint8_t > ( pixel );
		image.rgba [ i * 4 + 3 ] = 255;
	}

	return media::png_write ( image, false, file ) && host::write_file ( path, file.data ( ), file.count ( ) );
}

void studio::capture_draw ( draw::surface& frame, int32_t width, int32_t height, double time ) {
	pointer nowhere;

	draw::surface_size ( frame, base::clamp ( width, 320, 16384 ), base::clamp ( height, 240, 16384 ) );
	stage_begin ( frame, nowhere, time );
	frame_draw ( );
	stage_end ( );
}

void studio::capture_point ( draw::surface& frame, const capture_plan& plan, bool down, bool pressed, bool released, double time ) {
	pointer mouse;

	mouse.inside = true;
	mouse.x = plan.x;
	mouse.y = plan.y;
	mouse.down = down;
	mouse.pressed = pressed;
	mouse.released = released;
	mouse.wheel = plan.wheel;
	mouse.wheel_ctrl = plan.wheel_ctrl;
	stage_begin ( frame, mouse, time );
	frame_draw ( );
	stage_end ( );
}

bool studio::capture_spot ( const char* text, float& x, float& y ) {
	char left [ 32 ] = { };
	char right [ 32 ] = { };
	int32_t at = 0;
	int32_t n = 0;
	double first = 0.0;
	double second = 0.0;

	while ( text [ at ] && text [ at ] != ',' && n < 31 )
		left [ n++ ] = text [ at++ ];

	if ( text [ at ] != ',' )
		return false;

	at++;
	n = 0;

	while ( text [ at ] && n < 31 )
		right [ n++ ] = text [ at++ ];

	if ( !base::parse_number ( left, first ) || !base::parse_number ( right, second ) )
		return false;

	x = static_cast < float > ( first );
	y = static_cast < float > ( second );

	return true;
}

void studio::capture_time ( int32_t width, int32_t height, base::writer& report ) {
	draw::surface frame;
	workspace kept = frame_now.active;

	for ( int32_t space = 0; space < workspace_count; space++ ) {
		double total = 0.0;
		double worst = 0.0;

		frame_now.active = static_cast < workspace > ( space );
		stage_forget ( );

		for ( int32_t i = 0; i < 3; i++ )
			capture_draw ( frame, width, height, static_cast < double > ( i ) );

		for ( int32_t i = 0; i < 100; i++ ) {
			double began = host::seconds_now ( );

			capture_draw ( frame, width, height, 3.0 + static_cast < double > ( i ) );

			double took = host::seconds_now ( ) - began;

			total += took;
			worst = base::most ( worst, took );
		}

		report.add ( workspace_names [ space ] ).add ( ": " ).fixed ( total * 10.0, 2 ).add ( " ms average, " ).fixed ( worst * 1000.0, 2 ).add ( " ms worst, " ).number ( stage_now.slot_count ).add ( " motion slots\n" );
	}

	frame_now.active = kept;
	stage_forget ( );
}

bool studio::capture_frame ( const char* path, int32_t width, int32_t height ) {
	capture_plan plan;

	plan.path = path;
	plan.width = width;
	plan.height = height;

	return capture_run ( plan );
}

bool studio::capture_run ( const capture_plan& plan ) {
	draw::surface frame;
	double time = 2.0;
	bool saved = true;

	capture_draw ( frame, plan.width, plan.height, 0.0 );
	capture_draw ( frame, plan.width, plan.height, 1.0 );
	capture_draw ( frame, plan.width, plan.height, 2.0 );

	if ( !plan.pointing )
		return save_surface ( frame, plan.path );

	capture_plan now = plan;
	int32_t turns = static_cast < int32_t > ( base::absolute ( plan.wheel ) + 0.5f );
	int32_t steps = base::most ( plan.frames, turns );

	now.wheel = 0.0f;

	if ( plan.click || plan.drag ) {
		capture_point ( frame, now, false, false, false, 3.0 );
		capture_point ( frame, now, false, false, false, 4.0 );
		capture_point ( frame, now, true, true, false, 5.0 );
		time = 5.0;
	}

	if ( plan.click )
		capture_point ( frame, now, false, false, true, 5.0 );

	for ( int32_t i = 0; i < steps && saved; i++ ) {
		base::writer name;
		int32_t dot = base::length ( plan.path );
		float along = ease_at ( motion_ease::IN_OUT, static_cast < float > ( i + 1 ) / static_cast < float > ( steps ) );

		while ( dot > 0 && plan.path [ dot ] != '.' )
			dot--;

		time += plan.step;
		now.wheel = i < turns ? ( plan.wheel > 0.0f ? 1.0f : -1.0f ) : 0.0f;

		if ( plan.drag ) {
			now.x = base::round ( base::mix ( plan.x, plan.to_x, along ) );
			now.y = base::round ( base::mix ( plan.y, plan.to_y, along ) );
		}

		capture_point ( frame, now, plan.drag, false, false, time );
		name.add ( plan.path, dot > 0 ? dot : base::length ( plan.path ) ).add ( i < 10 ? "_0" : "_" ).number ( i ).add ( ".png" );

		if ( i < plan.frames )
			saved = save_surface ( frame, name.get ( ) );
	}

	now.wheel = 0.0f;

	if ( plan.drag && !plan.hold )
		capture_point ( frame, now, false, false, true, time );

	capture_point ( frame, now, plan.drag && plan.hold, false, false, time + 2.0 );
	capture_point ( frame, now, plan.drag && plan.hold, false, false, time + 3.0 );
	capture_point ( frame, now, plan.drag && plan.hold, false, false, time + 4.0 );

	return saved && save_surface ( frame, plan.path );
}