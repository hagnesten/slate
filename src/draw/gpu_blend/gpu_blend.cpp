#include "draw/gpu_blend/gpu_blend.h"
#include "draw/gpu_compose/gpu_compose.h"
#include "draw/shader_tree/shader_tree.h"
#include "draw/gpu_program/gpu_program.h"
#include "host/gpu/gpu.h"
#include "base/memory/memory.h"

draw::gpu_blend_state draw::gpu_blend_now;

void draw::blend_channel_source ( blend_mode mode, base::writer& out ) {
	switch ( mode ) {
		case blend_mode::DARKEN: out.add ( "mixed = min(u, t);" ); break;
		case blend_mode::MULTIPLY: out.add ( "mixed = u * t;" ); break;
		case blend_mode::COLOR_BURN:
		case blend_mode::CLASSIC_COLOR_BURN: out.add ( "mixed = mix(1 - min(1, (1 - u) / max(t, 0.000000000001)), 0, step(t, 0));" ); break;
		case blend_mode::LINEAR_BURN: out.add ( "mixed = max(u + t - 1, 0);" ); break;
		case blend_mode::ADD:
		case blend_mode::LINEAR_DODGE:
		case blend_mode::LUMINESCENT_PREMUL: out.add ( "mixed = min(u + t, 1);" ); break;
		case blend_mode::LIGHTEN: out.add ( "mixed = max(u, t);" ); break;
		case blend_mode::SCREEN: out.add ( "mixed = u + t - u * t;" ); break;
		case blend_mode::COLOR_DODGE:
		case blend_mode::CLASSIC_COLOR_DODGE: out.add ( "mixed = mix(min(1, u / max(1 - t, 0.000000000001)), 1, step(1, t));" ); break;
		case blend_mode::OVERLAY: out.add ( "mixed = mix(1 - 2 * (1 - u) * (1 - t), 2 * u * t, step(u, 0.5));" ); break;
		case blend_mode::HARD_LIGHT: out.add ( "mixed = mix(1 - 2 * (1 - u) * (1 - t), 2 * u * t, step(t, 0.5));" ); break;
		case blend_mode::SOFT_LIGHT: out.add ( "curve = mix(sqrt(u), ((16 * u - 12) * u + 4) * u, step(u, 0.25)); mixed = mix(u + (2 * t - 1) * (curve - u), u - (1 - 2 * t) * u * (1 - u), step(t, 0.5));" ); break;
		case blend_mode::LINEAR_LIGHT: out.add ( "mixed = clamp(u + 2 * t - 1, 0, 1);" ); break;
		case blend_mode::VIVID_LIGHT: out.add ( "low = mix(1 - min(1, (1 - u) / max(2 * t, 0.000000000001)), 0, step(t, 0)); high = mix(min(1, u / max(2 * (1 - t), 0.000000000001)), 1, step(1, t)); mixed = mix(high, low, step(t, 0.5));" ); break;
		case blend_mode::PIN_LIGHT: out.add ( "mixed = mix(max(u, 2 * t - 1), min(u, 2 * t), step(t, 0.5));" ); break;
		case blend_mode::HARD_MIX: out.add ( "mixed = step(1, u + t);" ); break;
		case blend_mode::DIFFERENCE:
		case blend_mode::CLASSIC_DIFFERENCE: out.add ( "mixed = abs(u - t);" ); break;
		case blend_mode::EXCLUSION: out.add ( "mixed = u + t - 2 * u * t;" ); break;
		case blend_mode::SUBTRACT: out.add ( "mixed = max(u - t, 0);" ); break;
		case blend_mode::DIVIDE: out.add ( "mixed = mix(min(u / max(t, 0.000000000001), 1), 1, step(t, 0));" ); break;
		case blend_mode::DARKER_COLOR: out.add ( "mixed = mix(u, t, 1 - step(dot3(u, w), dot3(t, w)));" ); break;
		case blend_mode::LIGHTER_COLOR: out.add ( "mixed = mix(t, u, 1 - step(dot3(u, w), dot3(t, w)));" ); break;
		case blend_mode::HUE:
		case blend_mode::SATURATION:
		case blend_mode::COLOR:
		case blend_mode::LUMINOSITY: {
			bool keep_under = mode == blend_mode::SATURATION || mode == blend_mode::LUMINOSITY;

			out.add ( keep_under ? "s = u;" : "s = t;" );

			if ( mode == blend_mode::HUE || mode == blend_mode::SATURATION ) {
				out.add ( mode == blend_mode::HUE ? "src = u;" : "src = t;" );
				out.add ( "spread = max(src.x, max(src.y, src.z)) - min(src.x, min(src.y, src.z));" );
				out.add ( "lo = min(s.x, min(s.y, s.z)); hi = max(s.x, max(s.y, s.z));" );
				out.add ( "s = (s - lo) * spread / max(hi - lo, 0.000000000001) * (1 - step(hi, lo));" );
			}

			out.add ( mode == blend_mode::LUMINOSITY ? "target = dot3(t, w);" : "target = dot3(u, w);" );
			out.add ( "s = s + (target - dot3(s, w));" );
			out.add ( "now = dot3(s, w); lo = min(s.x, min(s.y, s.z)); hi = max(s.x, max(s.y, s.z));" );
			out.add ( "s = mix(s, now + (s - now) * now / max(now - lo, 0.000000000001), 1 - step(0, lo));" );
			out.add ( "s = mix(s, now + (s - now) * (1 - now) / max(hi - now, 0.000000000001), 1 - step(hi, 1));" );
			out.add ( "mixed = s;" );
			break;
		}
		default: out.add ( "mixed = t;" ); break;
	}
}

void draw::blend_source ( blend_mode mode, base::writer& out ) {
	out.add ( "w = vec(0.2126, 0.7152, 0.0722, 0);" );
	out.add ( "o = in0; ow = o.w;" );
	out.add ( "straight = o / max(ow, 0.000000000000000000000000000001);" );
	out.add ( "alpha = ow * p0.x;" );
	out.add ( "ua = under.w;" );
	out.add ( "live = (1 - step(ow, 0)) * (1 - step(alpha, 0));" );
	blend_body ( mode, out );
}

void draw::blend_body ( blend_mode mode, base::writer& out ) {
	if ( mode == blend_mode::STENCIL_ALPHA || mode == blend_mode::STENCIL_LUMA || mode == blend_mode::SILHOUETTE_ALPHA || mode == blend_mode::SILHOUETTE_LUMA ) {
		bool by_alpha = mode == blend_mode::STENCIL_ALPHA || mode == blend_mode::SILHOUETTE_ALPHA;
		bool stencil = mode == blend_mode::STENCIL_ALPHA || mode == blend_mode::STENCIL_LUMA;

		out.add ( by_alpha ? "amount = alpha;" : "amount = alpha * dot3(straight, w);" );
		out.add ( stencil ? "keep = amount;" : "keep = 1 - amount;" );
		out.add ( "out = mix(under, under * keep, live);" );

		return;
	}

	blend_mode inner = mode;

	if ( mode == blend_mode::DISSOLVE || mode == blend_mode::DANCING_DISSOLVE ) {
		out.add ( mode == blend_mode::DANCING_DISSOLVE ? "n = hash_layer(vec(pos.x, pos.y, 0, 0));" : "n = hash(vec(pos.x, pos.y, 0, 0));" );
		out.add ( "live = live * (1 - step(alpha, n));" );
		out.add ( "alpha = 1;" );
		inner = blend_mode::NORMAL;
	}

	out.add ( "keep = 1 - alpha;" );
	out.add ( "flat = straight * alpha + under * keep;" );
	out.add ( inner == blend_mode::ALPHA_ADD ? "flat = vec(flat.x, flat.y, flat.z, min(alpha + ua, 1));" : "flat = vec(flat.x, flat.y, flat.z, alpha + ua * keep);" );

	if ( inner == blend_mode::NORMAL || inner == blend_mode::ALPHA_ADD ) {
		out.add ( "out = mix(under, flat, live);" );

		return;
	}

	out.add ( "u = clamp(under / max(ua, 0.000000000000000000000000000001), 0, 1);" );
	out.add ( "t = clamp(straight, 0, 1);" );
	blend_channel_source ( inner, out );
	out.add ( "source = t * (1 - ua) + mixed * ua;" );
	out.add ( "rich = source * alpha + under * (1 - alpha);" );
	out.add ( "rich = vec(rich.x, rich.y, rich.z, alpha + ua * (1 - alpha));" );
	out.add ( "made = mix(rich, flat, step(ua, 0));" );
	out.add ( "out = mix(under, made, live);" );
}

void* draw::gpu_blend_kernel ( blend_mode mode ) {
	int32_t index = static_cast < int32_t > ( mode );
	base::writer text;
	base::writer error;
	base::list < uint8_t > code;

	if ( index < 0 || index >= blend_count || gpu_blend_now.failed [ index ] )
		return nullptr;

	if ( gpu_blend_now.kernels [ index ] )
		return gpu_blend_now.kernels [ index ];

	blend_source ( mode, text );

	if ( shader_compile ( text.get ( ), code, error ) )
		gpu_blend_now.kernels [ index ] = gpu_program ( code.data ( ), code.count ( ) );

	gpu_blend_now.failed [ index ] = !gpu_blend_now.kernels [ index ];

	return gpu_blend_now.kernels [ index ];
}

void draw::gpu_blend_forget ( ) {
	for ( void* each : gpu_blend_now.kernels )
		host::gpu_release ( each );

	gpu_blend_now = gpu_blend_state { };
}

bool draw::gpu_merge ( canvas& target, const canvas& layer, float opacity, blend_mode mode, uint32_t seed ) {
	float params [ 60 ] = { };
	const canvas* inputs [ 1 ] = { &layer };

	if ( !host::gpu_now.ready || layer.width != target.width || layer.height != target.height )
		return false;

	void* kernel = gpu_blend_kernel ( mode );

	if ( !kernel )
		return false;

	params [ 0 ] = opacity;
	base::copy ( &params [ 57 ], &seed, 4 );

	return gpu_shade ( kernel, target, inputs, 1, params, 60 );
}