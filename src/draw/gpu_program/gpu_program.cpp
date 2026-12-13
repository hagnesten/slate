#include "draw/gpu_program/gpu_program.h"
#include "draw/shader_spirv/shader_spirv.h"
#include "host/gpu/gpu.h"

void* draw::gpu_program ( const uint8_t* code, int32_t size ) {
#if defined ( _WIN32 )
	return host::gpu_kernel ( code, size );
#else
	base::list < uint8_t > words;

	if ( !shader_to_spirv ( code, size, words ) )
		return nullptr;

	return host::gpu_kernel ( words.data ( ), words.count ( ) );
#endif
}