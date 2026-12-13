#include "host/metal/metal.h"
#include "host/cocoa/cocoa.h"
#include "base/memory/memory.h"

#if defined ( __APPLE__ )

host::metal_state host::metal_now;

bool host::metal_open ( ) {
	metal_close ( );

	if ( !MTLCreateSystemDefaultDevice )
		return false;

	metal_now.device = MTLCreateSystemDefaultDevice ( );

	if ( !metal_now.device )
		return false;

	metal_now.queue = cocoa_send ( metal_now.device, "newCommandQueue" );

	return metal_now.queue != nullptr;
}

void host::metal_close ( ) {
	if ( metal_now.queue )
		cocoa_send ( metal_now.queue, "release" );

	if ( metal_now.device )
		cocoa_send ( metal_now.device, "release" );

	metal_now = metal_state { };
}

void host::metal_release ( void* object ) {
	if ( !object )
		return;

	uint32_t kind = *static_cast < uint32_t* > ( object );

	if ( kind == metal_buffer { }.kind ) {
		metal_buffer* buffer = static_cast < metal_buffer* > ( object );

		if ( buffer->buffer )
			cocoa_send ( buffer->buffer, "release" );

		delete buffer;
	}

	if ( kind == metal_kernel { }.kind ) {
		metal_kernel* kernel = static_cast < metal_kernel* > ( object );

		if ( kernel->pipeline )
			cocoa_send ( kernel->pipeline, "release" );

		delete kernel;
	}
}

void* host::metal_kernel_make ( const char* source, uint32_t group ) {
	if ( !metal_now.device )
		return nullptr;

	void* pool = objc_autoreleasePoolPush ( );
	void* options = cocoa_send ( cocoa_send ( cocoa_class ( "MTLCompileOptions" ), "alloc" ), "init" );
	void* text = cocoa_send_with ( cocoa_class ( "NSString" ), "stringWithUTF8String:", const_cast < char* > ( source ) );
	void* problem = nullptr;
	void* library = nullptr;
	void* function = nullptr;
	void* pipeline = nullptr;

	if ( options )
		cocoa_send_flag ( options, "setFastMathEnabled:", false );

	library = reinterpret_cast < void* ( * ) ( void*, void*, void*, void*, void** ) > ( objc_msgSend ) ( metal_now.device, sel_registerName ( "newLibraryWithSource:options:error:" ), text, options, &problem );

	if ( library )
		function = cocoa_send_with ( library, "newFunctionWithName:", cocoa_send_with ( cocoa_class ( "NSString" ), "stringWithUTF8String:", const_cast < char* > ( "slate_main" ) ) );

	if ( function )
		pipeline = reinterpret_cast < void* ( * ) ( void*, void*, void*, void** ) > ( objc_msgSend ) ( metal_now.device, sel_registerName ( "newComputePipelineStateWithFunction:error:" ), function, &problem );

	if ( function )
		cocoa_send ( function, "release" );

	if ( library )
		cocoa_send ( library, "release" );

	if ( options )
		cocoa_send ( options, "release" );

	objc_autoreleasePoolPop ( pool );

	if ( !pipeline )
		return nullptr;

	metal_kernel* made = new metal_kernel;

	made->pipeline = pipeline;
	made->group = group ? group : 64;

	return made;
}

bool host::metal_buffer_make ( metal_buffer*& out, const void* data, int32_t bytes ) {
	out = nullptr;

	if ( !metal_now.device || bytes < 1 )
		return false;

	void* made = reinterpret_cast < void* ( * ) ( void*, void*, uint64_t, uint64_t ) > ( objc_msgSend ) ( metal_now.device, sel_registerName ( "newBufferWithLength:options:" ), static_cast < uint64_t > ( bytes ), 0 );

	if ( !made )
		return false;

	metal_buffer* held = new metal_buffer;

	held->buffer = made;
	held->contents = cocoa_send ( made, "contents" );
	held->bytes = bytes;

	if ( data )
		base::copy ( held->contents, data, static_cast < size_t > ( bytes ) );
	else
		base::fill ( held->contents, 0, static_cast < size_t > ( bytes ) );

	out = held;

	return true;
}

bool host::metal_run ( metal_kernel* kernel, metal_buffer* constants, metal_buffer* const* reads, int32_t read_count, metal_buffer* target, int32_t groups ) {
	if ( !metal_now.queue || !kernel || !constants || !target || groups < 1 || read_count > 8 )
		return false;

	void* pool = objc_autoreleasePoolPush ( );
	void* commands = cocoa_send ( metal_now.queue, "commandBuffer" );
	void* encoder = commands ? cocoa_send ( commands, "computeCommandEncoder" ) : nullptr;

	if ( !encoder ) {
		objc_autoreleasePoolPop ( pool );

		return false;
	}

	cocoa_send_with ( encoder, "setComputePipelineState:", kernel->pipeline );

	for ( uint64_t i = 0; i < 10; i++ ) {
		const metal_buffer* which = i == 0 ? constants : i == 9 ? target : static_cast < int32_t > ( i ) - 1 < read_count ? reads [ i - 1 ] : target;

		reinterpret_cast < void ( * ) ( void*, void*, void*, uint64_t, uint64_t ) > ( objc_msgSend ) ( encoder, sel_registerName ( "setBuffer:offset:atIndex:" ), which->buffer, 0, i );
	}

	metal_size grid = { static_cast < uint64_t > ( groups ), 1, 1 };
	metal_size threads = { kernel->group, 1, 1 };

	reinterpret_cast < void ( * ) ( void*, void*, metal_size, metal_size ) > ( objc_msgSend ) ( encoder, sel_registerName ( "dispatchThreadgroups:threadsPerThreadgroup:" ), grid, threads );
	cocoa_send ( encoder, "endEncoding" );
	cocoa_send ( commands, "commit" );
	cocoa_send ( commands, "waitUntilCompleted" );

	bool fine = cocoa_send_whole ( commands, "status" ) == 4;

	objc_autoreleasePoolPop ( pool );

	return fine;
}

#endif