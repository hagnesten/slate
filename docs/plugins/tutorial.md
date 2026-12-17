# Tutorial: a first effect

This builds an effect that turns the picture to shades of one color, from an empty file to the effect in Slate's Effects panel. It takes about fifty lines.

## 1. The file

Make a folder next to the SDK, for example `sdk/samples/tint`, and a file `tint.c` in it:

```c
#include "../../slate_plugin.h"
```

The header is all a plugin needs. It includes nothing else.

## 2. The settings

The effect has two settings: the color to tint toward and how much.

```c
const slate_param tint_params [ 2 ] = {
	{ "color", "The color the picture turns", SLATE_COLOR, { 1.0f, 0.6f, 0.2f, 1.0f }, 0.0f, 0.0f },
	{ "amount", "How much, from 0 to 100 percent", SLATE_NUMBER, { 100.0f }, 0.0f, 100.0f }
};
```

## 3. The work

Pixels are four floats each, linear light with premultiplied alpha. The work function handles a slice of rows so Slate can run several slices at once:

```c
typedef struct tint_job {
	const slate_frame* frame;
} tint_job;

void tint_rows ( void* user, int first, int last ) {
	const slate_frame* frame = ( ( tint_job* ) user )->frame;
	const float* color = frame->values [ 0 ];
	float amount = frame->values [ 1 ] [ 0 ] / 100.0f;
	int width = frame->source->width;

	for ( int y = first; y < last; y++ ) {
		for ( int x = 0; x < width; x++ ) {
			long long at = ( ( long long ) y * width + x ) * 4;
			const float* from = frame->source->pixels + at;
			float* to = frame->target->pixels + at;
			float luma = from [ 0 ] * 0.2126f + from [ 1 ] * 0.7152f + from [ 2 ] * 0.0722f;

			for ( int c = 0; c < 3; c++ )
				to [ c ] = from [ c ] + ( luma * color [ c ] - from [ c ] ) * amount;

			to [ 3 ] = from [ 3 ];
		}
	}
}
```

Because alpha is premultiplied, the brightness of a half-transparent pixel is already halved, and multiplying by the color keeps it right.

## 4. Render

`render` hands the rows to Slate's thread pool and returns 1 when it drew the frame:

```c
int tint_render ( const slate_host* host, const slate_frame* frame ) {
	tint_job job = { frame };

	host->parallel ( tint_rows, &job, frame->source->height );

	return 1;
}
```

## 5. Describe the plugin

```c
const slate_effect tint_effects [ 1 ] = {
	{ "tint_toward", "Tint Toward", "Color", "Turns the picture to shades of one color.", tint_params, 2, tint_render }
};

const slate_plugin tint_plugin = { SLATE_PLUGIN_VERSION, "Tint Toward", "A first plugin.", tint_effects, 1, 0, 0 };

SLATE_EXPORT const slate_plugin* slate_plugin_main ( const slate_host* host ) {
	return host->version >= SLATE_PLUGIN_VERSION ? &tint_plugin : 0;
}
```

## 6. Build

On Windows, with the clang that comes with Visual Studio:

```bash
clang --target=x86_64-pc-windows-msvc -O2 -shared -nostdlib -ffreestanding -fno-builtin -mno-stack-arg-probe -fvisibility=hidden -fuse-ld=lld -Wl,/NOENTRY -Wl,/NOIMPLIB -o tint.slx tint.c
```

On Linux:

```bash
clang -O2 -shared -fPIC -nostdlib -ffreestanding -fno-builtin -fvisibility=hidden -fuse-ld=lld -Wl,-z,defs -o tint.slx tint.c
```

## 7. Use it

The output can just as well be named `tint.dll` on Windows or `tint.so` on Linux; Slate loads either. Put the file in the `plugins` folder next to Slate and start Slate, or load it while Slate runs:

```
plugin_load path=tint.slx
fx_tint_toward layer=Background amount=60
```

The effect is now in the Effects panel under Color, its settings are in the inspector with stopwatches for keyframes, and scripts can add it as `fx_tint_toward` in all three languages. `plugin_list` shows it loaded, and a crash inside it turns the plugin off instead of taking Slate down. After changing `tint.c`, build it again over the same file while Slate runs and run `plugin_reload` (or press Reload in the Plugins panel); layers keep the effect and pick up the new build.