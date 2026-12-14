#include "../../slate_plugin.h"

typedef struct glow_job {
	const slate_image* source;
	slate_image* target;
	float* light;
	float* spare;
	int width;
	int height;
	int radius;
	float threshold;
	float strength;
	float tint [ 3 ];
} glow_job;

void glow_bright ( void* user, int first, int last ) {
	glow_job* job = ( glow_job* ) user;

	for ( int y = first; y < last; y++ ) {
		for ( int x = 0; x < job->width; x++ ) {
			const float* from = job->source->pixels + ( ( long long ) y * job->width + x ) * 4;
			float* to = job->light + ( ( long long ) y * job->width + x ) * 4;
			float luma = from [ 0 ] * 0.2126f + from [ 1 ] * 0.7152f + from [ 2 ] * 0.0722f;
			float keep = luma > job->threshold && luma > 0.00001f ? ( luma - job->threshold ) / luma : 0.0f;

			for ( int c = 0; c < 4; c++ )
				to [ c ] = from [ c ] * keep;
		}
	}
}

void glow_across ( void* user, int first, int last ) {
	glow_job* job = ( glow_job* ) user;
	float share = 1.0f / ( float ) ( job->radius * 2 + 1 );

	for ( int y = first; y < last; y++ ) {
		const float* row = job->light + ( long long ) y * job->width * 4;
		float* out = job->spare + ( long long ) y * job->width * 4;
		float sum [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

		for ( int x = -job->radius; x <= job->radius; x++ )
			if ( x >= 0 && x < job->width )
				for ( int c = 0; c < 4; c++ )
					sum [ c ] += row [ x * 4 + c ];

		for ( int x = 0; x < job->width; x++ ) {
			int enter = x + job->radius + 1;
			int leave = x - job->radius;

			for ( int c = 0; c < 4; c++ )
				out [ x * 4 + c ] = sum [ c ] * share;

			for ( int c = 0; c < 4; c++ ) {
				if ( enter < job->width )
					sum [ c ] += row [ enter * 4 + c ];

				if ( leave >= 0 )
					sum [ c ] -= row [ leave * 4 + c ];
			}
		}
	}
}

void glow_down ( void* user, int first, int last ) {
	glow_job* job = ( glow_job* ) user;
	float share = 1.0f / ( float ) ( job->radius * 2 + 1 );
	long long stride = ( long long ) job->width * 4;

	for ( int x = first; x < last; x++ ) {
		const float* column = job->spare + x * 4;
		float* out = job->light + x * 4;
		float sum [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

		for ( int y = -job->radius; y <= job->radius; y++ )
			if ( y >= 0 && y < job->height )
				for ( int c = 0; c < 4; c++ )
					sum [ c ] += column [ y * stride + c ];

		for ( int y = 0; y < job->height; y++ ) {
			int enter = y + job->radius + 1;
			int leave = y - job->radius;

			for ( int c = 0; c < 4; c++ )
				out [ y * stride + c ] = sum [ c ] * share;

			for ( int c = 0; c < 4; c++ ) {
				if ( enter < job->height )
					sum [ c ] += column [ enter * stride + c ];

				if ( leave >= 0 )
					sum [ c ] -= column [ leave * stride + c ];
			}
		}
	}
}

void glow_mix ( void* user, int first, int last ) {
	glow_job* job = ( glow_job* ) user;

	for ( int y = first; y < last; y++ ) {
		for ( int x = 0; x < job->width; x++ ) {
			long long at = ( ( long long ) y * job->width + x ) * 4;
			const float* from = job->source->pixels + at;
			const float* light = job->light + at;
			float* to = job->target->pixels + at;
			float alpha = from [ 3 ] + light [ 3 ] * job->strength;

			for ( int c = 0; c < 3; c++ )
				to [ c ] = from [ c ] + light [ c ] * job->strength * job->tint [ c ];

			to [ 3 ] = alpha > 1.0f ? 1.0f : alpha;
		}
	}
}

int glow_render ( const slate_host* host, const slate_frame* frame ) {
	glow_job job;
	unsigned long long bytes = ( unsigned long long ) frame->source->width * frame->source->height * 4 * sizeof ( float );
	float radius = frame->values [ 1 ] [ 0 ] * frame->scale;

	job.source = frame->source;
	job.target = frame->target;
	job.width = frame->source->width;
	job.height = frame->source->height;
	job.threshold = frame->values [ 0 ] [ 0 ];
	job.radius = radius < 1.0f ? 1 : ( int ) ( radius + 0.5f );
	job.strength = frame->values [ 2 ] [ 0 ];

	for ( int c = 0; c < 3; c++ )
		job.tint [ c ] = frame->values [ 3 ] [ c ];

	job.light = ( float* ) host->memory ( bytes );
	job.spare = ( float* ) host->memory ( bytes );

	if ( !job.light || !job.spare ) {
		host->release ( job.light );
		host->release ( job.spare );

		return 0;
	}

	host->parallel ( glow_bright, &job, job.height );

	for ( int pass = 0; pass < 2; pass++ ) {
		host->parallel ( glow_across, &job, job.height );
		host->parallel ( glow_down, &job, job.width );
	}

	host->parallel ( glow_mix, &job, job.height );
	host->release ( job.light );
	host->release ( job.spare );

	return 1;
}

const slate_param glow_params [ 4 ] = {
	{ "threshold", "How bright a pixel must be to glow, from 0 to 1", SLATE_NUMBER, { 0.6f }, 0.0f, 1.0f },
	{ "radius", "How far the glow spreads, in pixels", SLATE_NUMBER, { 20.0f }, 0.0f, 400.0f },
	{ "intensity", "How strong the glow is", SLATE_NUMBER, { 1.0f }, 0.0f, 8.0f },
	{ "color", "The color the glow is tinted", SLATE_COLOR, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f, 0.0f }
};

const slate_effect glow_effects [ 1 ] = {
	{ "sample_glow", "Sample Glow", "Plugins", "Makes the bright parts of the picture glow, from the plugin SDK's glow sample.", glow_params, 4, glow_render }
};

const slate_plugin glow_plugin = { SLATE_PLUGIN_VERSION, "Sample Glow", "The plugin SDK's glow sample: one effect drawn on Slate's thread pool.", glow_effects, 1, 0, 0 };

SLATE_EXPORT const slate_plugin* slate_plugin_main ( const slate_host* host ) {
	if ( host->version < SLATE_PLUGIN_VERSION )
		return 0;

	return &glow_plugin;
}