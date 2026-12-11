#include "workbench/timecode/timecode.h"

void workbench::timecode_write ( base::writer& out, int64_t frame, int32_t rate ) {
	if ( rate <= 0 )
		rate = 1;

	if ( frame < 0 ) {
		out.letter ( '-' );
		frame = -frame;
	}

	int64_t seconds = frame / rate;

	out.padded ( seconds / 3600, 2 ).letter ( ':' ).padded ( seconds / 60 % 60, 2 ).letter ( ':' ).padded ( seconds % 60, 2 ).letter ( ':' ).padded ( frame % rate, 2 );
}

float workbench::ruler_step ( float pixels_per_second, float least_gap ) {
	const float steps [ ] = { 1.0f, 2.0f, 5.0f, 10.0f, 15.0f, 30.0f, 60.0f, 120.0f, 300.0f, 600.0f, 1800.0f, 3600.0f };

	for ( float step : steps )
		if ( step * pixels_per_second >= least_gap )
			return step;

	return 3600.0f;
}