#include "draw/gpu_depth/gpu_depth.h"
#include "draw/gpu_compose/gpu_compose.h"
#include "draw/shader_tree/shader_tree.h"
#include "draw/gpu_program/gpu_program.h"
#include "host/gpu/gpu.h"

draw::gpu_depth_state draw::gpu_depth_now;

const char* const draw::depth_shade =
	"spot = pos + 0.5; area = size;"
	"ray = vec(spot.x - area.x * 0.5, spot.y - area.y * 0.5, p5.y, 0);"
	"toward = dot3(p3, ray);"
	"steep = 1 - step(abs(toward), 0.00001);"
	"along = mix(-1, p5.x / mix(1, toward, steep), steep);"
	"hit = p4 + ray * along - p0;"
	"got = sample(vec(p8.x + dot3(hit, p1), p8.y + dot3(hit, p2), 0, 0));"
	"lamp = p6 - p0 - hit;"
	"far = sqrt(dot3(lamp, lamp));"
	"side = mix(1, -1, 1 - step(p5.x, 0));"
	"facing = mix(1, side * dot3(p3, lamp) / max(far, 0.0001), 1 - step(far, 0.0001));"
	"lit = p5.w + (1 - p5.w) * clamp(facing, 0, 1) * max(p7.w, 0);"
	"shaded = min(got * lit * p7, got.w);"
	"shaded = vec(shaded.x, shaded.y, shaded.z, got.w);"
	"made = mix(got, shaded, p5.z * (1 - step(got.w, 0)));"
	"out = made * (1 - step(along, 0));";

void draw::gpu_depth_forget ( ) {
	host::gpu_release ( gpu_depth_now.kernel );
	gpu_depth_now = gpu_depth_state { };
}

bool draw::gpu_depth ( canvas& picture, const depth_view& view ) {
	float params [ 60 ] = { };
	canvas flat = picture;
	const canvas* inputs [ 1 ] = { &flat };

	if ( !host::gpu_now.ready || gpu_depth_now.failed )
		return false;

	if ( !gpu_depth_now.kernel ) {
		base::list < uint8_t > code;
		base::writer error;

		if ( shader_compile ( depth_shade, code, error ) )
			gpu_depth_now.kernel = gpu_program ( code.data ( ), code.count ( ) );

		gpu_depth_now.failed = !gpu_depth_now.kernel;

		if ( gpu_depth_now.failed )
			return false;
	}

	for ( int32_t c = 0; c < 3; c++ ) {
		params [ c ] = view.pivot [ c ];
		params [ 4 + c ] = view.across [ c ];
		params [ 8 + c ] = view.down [ c ];
		params [ 12 + c ] = view.facing [ c ];
		params [ 16 + c ] = view.eye [ c ];
		params [ 24 + c ] = view.lamp_at [ c ];
		params [ 28 + c ] = view.lamp_tint [ c ];
	}

	params [ 20 ] = view.reach;
	params [ 21 ] = view.focal;
	params [ 22 ] = view.lamp ? 1.0f : 0.0f;
	params [ 23 ] = view.lamp_floor;
	params [ 31 ] = view.lamp_power;
	params [ 32 ] = view.center [ 0 ];
	params [ 33 ] = view.center [ 1 ];

	return gpu_shade ( gpu_depth_now.kernel, picture, inputs, 1, params, 60 );
}