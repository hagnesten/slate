#include "draw/gpu_program/gpu_program.h"
#include "draw/shader_spirv/shader_spirv.h"
#include "draw/shader_metal/shader_metal.h"
#include "host/gpu/gpu.h"
#include "host/metal/metal.h"

void* draw::gpu_program ( const uint8_t* code, int32_t size ) {
#if defined ( _WIN32 )
	return host::gpu_kernel ( code, size );
#elif defined ( __APPLE__ )
	base::writer text;
	uint32_t group = 64;

	if ( !host::gpu_now.ready || !shader_to_metal ( code, size, text, group ) )
		return nullptr;

	return host::metal_kernel_make ( text.get ( ), group );
#else
	base::list < uint8_t > words;

	if ( !shader_to_spirv ( code, size, words ) )
		return nullptr;

	return host::gpu_kernel ( words.data ( ), words.count ( ) );
#endif
}