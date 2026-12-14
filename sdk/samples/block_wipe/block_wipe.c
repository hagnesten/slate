#include "../../slate_plugin.h"

typedef struct wipe_job {
	const slate_image* source;
	slate_image* target;
	int block;
	float completion;
	float softness;
	unsigned int seed;
} wipe_job;

unsigned int wipe_hash ( unsigned int x, unsigned int y, unsigned int seed ) {
	unsigned int h = x * 374761393u + y * 668265263u + seed * 2246822519u;

	h = ( h ^ ( h >> 13 ) ) * 1274126177u;

	return h ^ ( h >> 16 );
}

void wipe_rows ( void* user, int first, int last ) {
	wipe_job* job = ( wipe_job* ) user;
	int width = job->source->width;

	for ( int y = first; y < last; y++ ) {
		for ( int x = 0; x < width; x++ ) {
			long long at = ( ( long long ) y * width + x ) * 4;
			unsigned int bx = ( unsigned int ) ( x / job->block );
			unsigned int by = ( unsigned int ) ( y / job->block );
			float order = ( float ) ( wipe_hash ( bx, by, job->seed ) & 0xFFFFu ) / 65535.0f;
			float edge = job->completion * ( 1.0f + job->softness ) - job->softness;
			float shown = edge <= order ? 1.0f : edge >= order + job->softness ? 0.0f : 1.0f - ( edge - order ) / job->softness;

			for ( int c = 0; c < 4; c++ )
				job->target->pixels [ at + c ] = job->source->pixels [ at + c ] * shown;
		}
	}
}

int wipe_render ( const slate_host* host, const slate_frame* frame ) {
	wipe_job job;
	float block = frame->values [ 1 ] [ 0 ] * frame->scale;

	job.source = frame->source;
	job.target = frame->target;
	job.completion = frame->values [ 0 ] [ 0 ] / 100.0f;
	job.block = block < 1.0f ? 1 : ( int ) ( block + 0.5f );
	job.softness = frame->values [ 2 ] [ 0 ] / 100.0f + 0.0001f;
	job.seed = ( unsigned int ) frame->values [ 3 ] [ 0 ];
	host->parallel ( wipe_rows, &job, frame->source->height );

	return 1;
}

const slate_param wipe_params [ 4 ] = {
	{ "completion", "How far the transition has gone, from 0 to 100 percent", SLATE_NUMBER, { 0.0f }, 0.0f, 100.0f },
	{ "block_size", "The size of each block, in pixels", SLATE_NUMBER, { 32.0f }, 2.0f, 1000.0f },
	{ "softness", "How gradually each block fades, in percent of the transition", SLATE_NUMBER, { 10.0f }, 0.0f, 100.0f },
	{ "seed", "Changes the order the blocks go in", SLATE_NUMBER, { 1.0f }, 0.0f, 100000.0f }
};

const slate_effect wipe_effects [ 1 ] = {
	{ "sample_block_wipe", "Sample Block Wipe", "Transition", "Hides the layer block by block in a scattered order as completion goes from 0 to 100, from the plugin SDK's transition sample.", wipe_params, 4, wipe_render }
};

const slate_plugin wipe_plugin = { SLATE_PLUGIN_VERSION, "Sample Block Wipe", "The plugin SDK's transition sample.", wipe_effects, 1, 0, 0 };

SLATE_EXPORT const slate_plugin* slate_plugin_main ( const slate_host* host ) {
	return host->version >= SLATE_PLUGIN_VERSION ? &wipe_plugin : 0;
}