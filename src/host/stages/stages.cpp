#include "host/stages/stages.h"
#include "host/clock/clock.h"

host::stage_state host::stages_now;

const char* const host::stage_names [ stage_count ] = { "other", "decode", "draw", "effects", "blend", "convert", "encode", "write", "sound" };

void host::stages_start ( ) {
	stages_now = stage_state { };
	stages_now.on = true;
	stages_now.since = seconds_now ( );
}

void host::stages_stop ( ) {
	if ( !stages_now.on )
		return;

	stage_charge ( );
	stages_now.on = false;
}

void host::stage_charge ( ) {
	double now = seconds_now ( );

	stages_now.spent [ stages_now.deep > 0 && stages_now.deep <= stage_depth ? stages_now.stack [ stages_now.deep - 1 ] : 0 ] += now - stages_now.since;
	stages_now.since = now;
}

void host::stage_begin ( stage which ) {
	if ( !stages_now.on )
		return;

	stage_charge ( );

	if ( stages_now.deep < stage_depth )
		stages_now.stack [ stages_now.deep ] = static_cast < int32_t > ( which );

	stages_now.deep++;
}

void host::stage_end ( ) {
	if ( !stages_now.on || stages_now.deep < 1 )
		return;

	stage_charge ( );
	stages_now.deep--;
}