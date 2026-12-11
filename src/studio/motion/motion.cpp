#include "studio/motion/motion.h"
#include "base/math/math.h"

studio::motion_state studio::motion_shared;

float studio::ease_at ( motion_ease ease, float t ) {
	t = base::clamp ( t, 0.0f, 1.0f );

	if ( ease == motion_ease::OUT ) {
		float left = 1.0f - t;

		return 1.0f - left * left * left;
	}

	if ( ease == motion_ease::IN_OUT ) {
		if ( t < 0.5f )
			return 4.0f * t * t * t;

		float left = 2.0f - 2.0f * t;

		return 1.0f - left * left * left * 0.5f;
	}

	return t;
}

float studio::motion_length ( float seconds ) {
	if ( motion_shared.level == motion_level::OFF )
		return 0.0f;

	seconds = base::clamp ( seconds, motion_quick, motion_slow );

	if ( motion_shared.level == motion_level::REDUCED )
		return motion_quick;

	return seconds;
}

void studio::motion_begin ( double time ) {
	motion_shared.time = time;
	motion_shared.moving = 0;
}

bool studio::motion_busy ( ) {
	return motion_shared.moving > 0;
}

void studio::motion_snap ( motion_value& value, float to ) {
	value.from = to;
	value.to = to;
	value.now = to;
	value.moving = false;
}

void studio::motion_aim ( motion_value& value, float to, float seconds, motion_ease ease ) {
	if ( value.to == to && ( value.moving || value.now == to ) )
		return;

	float length = motion_length ( seconds );

	if ( length <= 0.0f ) {
		motion_snap ( value, to );

		return;
	}

	value.from = value.now;
	value.to = to;
	value.started = motion_shared.time;
	value.seconds = length;
	value.ease = ease;
	value.moving = true;
}

float studio::motion_read ( motion_value& value ) {
	if ( !value.moving )
		return value.now;

	float t = static_cast < float > ( ( motion_shared.time - value.started ) / value.seconds );

	if ( t >= 1.0f ) {
		motion_snap ( value, value.to );

		return value.now;
	}

	value.now = base::mix ( value.from, value.to, ease_at ( value.ease, t ) );
	motion_shared.moving++;

	return value.now;
}