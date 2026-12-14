#include "../../slate_plugin.h"

typedef struct pulse_job {
	const slate_image* source;
	slate_image* target;
	float gain;
} pulse_job;

void pulse_rows ( void* user, int first, int last ) {
	pulse_job* job = ( pulse_job* ) user;
	int width = job->source->width;

	for ( int y = first; y < last; y++ ) {
		for ( int x = 0; x < width; x++ ) {
			long long at = ( ( long long ) y * width + x ) * 4;

			for ( int c = 0; c < 3; c++ )
				job->target->pixels [ at + c ] = job->source->pixels [ at + c ] * job->gain;

			job->target->pixels [ at + 3 ] = job->source->pixels [ at + 3 ];
		}
	}
}

int pulse_render ( const slate_host* host, const slate_frame* frame ) {
	pulse_job job;
	double window = frame->values [ 1 ] [ 0 ];
	float level = host->loudness ( frame, frame->time - window, frame->time );
	float strength = frame->values [ 0 ] [ 0 ];
	float floor = frame->values [ 2 ] [ 0 ];

	job.source = frame->source;
	job.target = frame->target;
	job.gain = floor + strength * level;
	host->parallel ( pulse_rows, &job, frame->source->height );

	return 1;
}

const slate_param pulse_params [ 3 ] = {
	{ "strength", "How much the loudness brightens the picture", SLATE_NUMBER, { 4.0f }, 0.0f, 40.0f },
	{ "window", "How many seconds of sound before the frame are measured", SLATE_NUMBER, { 0.1f }, 0.01f, 2.0f },
	{ "base", "How bright the picture is in silence, 1 is unchanged", SLATE_NUMBER, { 1.0f }, 0.0f, 4.0f }
};

const slate_effect pulse_effects [ 1 ] = {
	{ "sample_beat_pulse", "Sample Beat Pulse", "Plugins", "Brightens the picture with the loudness of the composition's sound, so it pulses on the beat, from the plugin SDK's beat-reactive sample.", pulse_params, 3, pulse_render }
};

const slate_plugin pulse_plugin = { SLATE_PLUGIN_VERSION, "Sample Beat Pulse", "The plugin SDK's beat-reactive sample.", pulse_effects, 1, 0, 0 };

SLATE_EXPORT const slate_plugin* slate_plugin_main ( const slate_host* host ) {
	return host->version >= SLATE_PLUGIN_VERSION ? &pulse_plugin : 0;
}