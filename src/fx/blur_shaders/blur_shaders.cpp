#include "fx/blur_shaders/blur_shaders.h"

const char* const fx::gaussian_shade =
	"r = floor(p0.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p0.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p0.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p0.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p0.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p0.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);";

const char* const fx::box_shade =
	"r = floor(p0.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p0.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p0.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);";

const char* const fx::sharpen_shade =
	"r = floor(p1.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, k, 0); } out = sum / (r * 2 + 1);"
	"---"
	"r = floor(p1.x * 0.6 + 0.5); sum = 0; repeat k from -r to r { sum = sum + fetch(in0, 0, k); } out = sum / (r * 2 + 1);"
	"---"
	"rgb = clamp(in1 + (in1 - under) * (p0.x / 100), 0, in1.w);"
	"out = vec(rgb.x, rgb.y, rgb.z, in1.w);";

void fx::blur_shaders_add ( ) {
	shade_named ( "gaussian_blur", gaussian_shade );
	shade_named ( "box_blur", box_shade );
	shade_named ( "sharpen", sharpen_shade );

	shade_named ( "directional_blur",
		"spot = pos + 0.5;"
		"a = p0.x * 3.14159265 / 180;"
		"taps = clamp(floor(p1.x), 1, 96);"
		"sx = cos(a) * p1.x / taps; sy = sin(a) * p1.x / taps;"
		"sum = 0;"
		"repeat t from -taps to taps { sum = sum + sample(vec(spot.x + sx * t * 0.5, spot.y + sy * t * 0.5, 0, 0)); }"
		"out = mix(sum / (taps * 2 + 1), under, 1 - step(0.5, p1.x));" );
}