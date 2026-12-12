#include "draw/gpu_compose/gpu_compose.h"
#include "draw/gpu_kernels/gpu_kernels.h"

draw::gpu_kernels_state draw::gpu_kernels_now;

bool draw::gpu_ready ( bool software ) {
	if ( host::gpu_now.ready && host::gpu_now.software == software && gpu_kernels_now.built )
		return gpu_kernels_now.over != nullptr;

	gpu_forget ( );

	if ( !host::gpu_open ( software ) )
		return false;

	base::list < uint8_t > code;

	kernel_over ( code );
	gpu_kernels_now.over = host::gpu_kernel ( code.data ( ), code.count ( ) );
	gpu_kernels_now.built = true;

	return gpu_kernels_now.over != nullptr;
}

void draw::gpu_forget ( ) {
	host::gpu_release ( gpu_kernels_now.over );
	gpu_kernels_now = gpu_kernels_state { };
	host::gpu_close ( );
}

bool draw::gpu_over ( canvas& target, const canvas& layer, float opacity ) {
	host::gpu_buffer under;
	host::gpu_buffer over;
	host::gpu_buffer settings;
	over_settings values;
	int32_t count = target.width * target.height;

	if ( !gpu_kernels_now.over || count < 1 || layer.width != target.width || layer.height != target.height )
		return false;

	values.count = static_cast < uint32_t > ( count );
	values.opacity = opacity;

	bool fine = host::gpu_make ( under, target.rgba.data ( ), count, 16, true ) && host::gpu_make ( over, layer.rgba.data ( ), count, 16, false ) && host::gpu_constants ( settings, &values, sizeof ( values ) );

	fine = fine && host::gpu_run ( gpu_kernels_now.over, settings, &over, 1, under, ( count + kernel_group - 1 ) / kernel_group );
	fine = fine && host::gpu_fetch ( under, target.rgba.data ( ), count * 16 );
	host::gpu_free ( under );
	host::gpu_free ( over );
	host::gpu_free ( settings );

	return fine;
}