#include "fx/shading/shading.h"
#include "draw/gpu_compose/gpu_compose.h"
#include "draw/shader_tree/shader_tree.h"
#include "host/gpu/gpu.h"

fx::shading_state fx::shading_now;

void fx::shading_forget ( ) {
	for ( shade_kernel& each : shading_now.kernels )
		host::gpu_release ( each.kernel );

	shading_now.kernels.clear ( );
	draw::gpu_forget ( );
}

bool fx::shading_ready ( ) {
	if ( host::gpu_now.ready && host::gpu_now.software == shading_now.software )
		return true;

	shading_forget ( );

	return draw::gpu_ready ( shading_now.software );
}

void* fx::shading_kernel ( const kind& of ) {
	base::list < uint8_t > code;
	base::writer error;

	for ( shade_kernel& each : shading_now.kernels )
		if ( each.of == &of )
			return each.failed ? nullptr : each.kernel;

	shade_kernel& made = shading_now.kernels.emplace ( );

	made.of = &of;
	made.failed = !of.shade || !draw::shader_compile ( of.shade, code, error );

	if ( !made.failed )
		made.kernel = host::gpu_kernel ( code.data ( ), code.count ( ) );

	made.failed = made.failed || !made.kernel;

	return made.kernel;
}

bool fx::shade_apply ( const kind& of, draw::canvas& picture, const float values [ param_room ] [ 4 ] ) {
	if ( !of.shade || !shading_ready ( ) )
		return false;

	void* kernel = shading_kernel ( of );

	return kernel && draw::gpu_shade ( kernel, picture, nullptr, 0, &values [ 0 ] [ 0 ], param_room * 4 );
}