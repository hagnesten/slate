#include "../../slate_plugin.h"

typedef struct sky_job {
	const slate_frame* frame;
} sky_job;

void sky_rows ( void* user, int first, int last ) {
	const sky_job* job = ( const sky_job* ) user;
	const slate_frame* frame = job->frame;
	slate_image* target = frame->target;
	const float* top = frame->values [ 0 ];
	const float* bottom = frame->values [ 1 ];
	const float* glow = frame->values [ 2 ];
	float horizon = frame->values [ 3 ] [ 0 ] / 100.0f;
	float height = ( float ) ( target->height > 1 ? target->height - 1 : 1 );

	for ( int y = first; y < last; y++ ) {
		float down = ( float ) y / height;
		float blend = down < horizon ? down / ( horizon > 0.001f ? horizon : 0.001f ) : 1.0f;
		float near = down - horizon;
		float shine = near < 0.0f ? -near : near;

		shine = 1.0f - shine * 6.0f;
		shine = shine > 0.0f ? shine * shine : 0.0f;

		float* row = target->pixels + ( long long ) y * target->width * 4;

		for ( int x = 0; x < target->width; x++ ) {
			for ( int c = 0; c < 3; c++ )
				row [ x * 4 + c ] = top [ c ] + ( bottom [ c ] - top [ c ] ) * blend + glow [ c ] * shine;

			row [ x * 4 + 3 ] = 1.0f;
		}
	}
}

int sky_render ( const slate_host* host, const slate_frame* frame ) {
	sky_job job = { frame };

	host->parallel ( sky_rows, &job, frame->target->height );

	return 1;
}

const slate_param sky_params [ 4 ] = {
	{ "top", "Color at the top of the sky", SLATE_COLOR, { 0.02f, 0.05f, 0.18f, 1.0f }, 0.0f, 0.0f },
	{ "bottom", "Color at the horizon and below", SLATE_COLOR, { 0.9f, 0.45f, 0.2f, 1.0f }, 0.0f, 0.0f },
	{ "glow", "Light added in a band around the horizon", SLATE_COLOR, { 0.5f, 0.3f, 0.1f, 1.0f }, 0.0f, 0.0f },
	{ "horizon", "Where the horizon sits, in percent from the top", SLATE_NUMBER, { 70.0f }, 0.0f, 100.0f }
};

const char sky_shade [ ] =
	"down = pos.y / max(size.y - 1, 1);"
	"h = p3.x / 100;"
	"blend = mix(down / max(h, 0.001), 1, step(h, down));"
	"shine = max(1 - abs(down - h) * 6, 0);"
	"shine = shine * shine;"
	"rgb = p0 + (p1 - p0) * blend + p2 * shine;"
	"out = vec(rgb.x, rgb.y, rgb.z, 1);";

const slate_effect sky_effects [ 1 ] = {
	{ "sample_sky", "Sample Sky", "Generate", "Draws a sky that blends from one color at the top to another at the horizon, with a glow along it.", sky_params, 4, sky_render, sky_shade }
};

const slate_layer_type sky_types [ 2 ] = {
	{ "sky", "Sky", "Adds a full-frame sky layer.", "sample_sky", 0 },
	{ "night_sky", "Night sky", "Adds a dark sky with a faint blue horizon.", "sample_sky", "{\"top\": \"#000005\", \"bottom\": \"#0b1a3a\", \"glow\": \"#0a1430\", \"horizon\": 80}" }
};

const slate_plugin sky_plugin = { SLATE_PLUGIN_VERSION, "Sample Sky Layer", "The plugin SDK's layer type sample: a sky generator and two layer types that add it as a layer of its own.", sky_effects, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, sky_types, 2 };

SLATE_EXPORT const slate_plugin* slate_plugin_main ( const slate_host* host ) {
	return host->version >= SLATE_PLUGIN_VERSION ? &sky_plugin : 0;
}