#include "studio/scale/scale.h"
#include "base/math/math.h"

float studio::scale_now = 1.0f;

void studio::scale_set ( float scale ) {
	scale_now = base::round ( base::clamp ( scale, 1.0f, 3.0f ) * 4.0f ) * 0.25f;
}

float studio::px ( float units ) {
	return base::round ( units * scale_now );
}