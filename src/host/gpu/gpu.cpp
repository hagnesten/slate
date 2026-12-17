#include "host/gpu/gpu.h"
#include "base/memory/memory.h"

#if defined ( _WIN32 )

#include "host/win32/win32.h"
#include "host/d3d11/d3d11.h"

#endif

#include "host/vulkan/vulkan.h"
#include "host/metal/metal.h"

host::gpu_state host::gpu_now;

void** host::gpu_table ( void* object ) {
	return *reinterpret_cast < void*** > ( object );
}

void host::gpu_release ( void* object ) {
#if defined ( _WIN32 )
	if ( object )
		reinterpret_cast < d3d11::release_call > ( gpu_table ( object ) [ d3d11::device_release ] ) ( object );
#elif defined ( __linux__ )
	vulkan_release ( object );
#elif defined ( __APPLE__ )
	metal_release ( object );
#endif
}

bool host::gpu_open ( bool software ) {
#if defined ( _WIN32 )
	if ( gpu_now.ready && gpu_now.software == software )
		return true;

	gpu_close ( );
	gpu_now.tried = true;
	gpu_now.library = LoadLibraryW ( L"d3d11.dll" );

	if ( !gpu_now.library )
		return false;

	d3d11::create_device make = reinterpret_cast < d3d11::create_device > ( GetProcAddress ( gpu_now.library, "D3D11CreateDevice" ) );
	const uint32_t levels [ 1 ] = { 0xb000u };
	uint32_t level = 0;

	if ( !make )
		return false;

	if ( make ( nullptr, software ? d3d11::driver_software : d3d11::driver_hardware, nullptr, 0, levels, 1, d3d11::sdk_version, &gpu_now.device, &level, &gpu_now.context ) < 0 || !gpu_now.device || !gpu_now.context ) {
		gpu_close ( );
		gpu_now.tried = true;

		return false;
	}

	gpu_now.ready = true;
	gpu_now.software = software;

	return true;
#elif defined ( __linux__ )
	if ( gpu_now.ready && gpu_now.software == software )
		return true;

	gpu_close ( );
	gpu_now.tried = true;

	if ( !vulkan_open ( software ) ) {
		vulkan_close ( );

		return false;
	}

	gpu_now.device = vulkan_now.device;
	gpu_now.context = vulkan_now.queue;
	gpu_now.ready = true;
	gpu_now.software = software;

	return true;
#elif defined ( __APPLE__ )
	if ( gpu_now.ready && gpu_now.software == software )
		return true;

	gpu_close ( );
	gpu_now.tried = true;

	if ( !metal_open ( ) ) {
		metal_close ( );

		return false;
	}

	gpu_now.device = metal_now.device;
	gpu_now.context = metal_now.queue;
	gpu_now.ready = true;
	gpu_now.software = software;

	return true;
#else
	gpu_now.tried = true;

	return false;
#endif
}

host::gpu_pool host::gpu_pool_now;

bool host::gpu_reuse ( gpu_buffer& out, const void* data, int32_t bytes, int32_t stride, bool writable, bool constants ) {
	for ( int32_t i = gpu_pool_now.spares.count ( ) - 1; i >= 0; i-- ) {
		gpu_buffer& spare = gpu_pool_now.spares [ i ];

		if ( spare.bytes != bytes || spare.stride != stride || spare.writable != writable || spare.constants != constants )
			continue;

		out = spare;
		gpu_pool_now.spares.remove_at ( i );

		if ( data ) {
#if defined ( _WIN32 )
			reinterpret_cast < d3d11::update_call > ( gpu_table ( gpu_now.context ) [ d3d11::context_update ] ) ( gpu_now.context, out.buffer, 0, nullptr, data, 0, 0 );
#elif defined ( __linux__ )
			base::copy ( static_cast < vulkan_buffer* > ( out.buffer )->mapped, data, static_cast < size_t > ( bytes ) );
#elif defined ( __APPLE__ )
			base::copy ( static_cast < metal_buffer* > ( out.buffer )->contents, data, static_cast < size_t > ( bytes ) );
#endif
		}

		return true;
	}

	return false;
}

void host::gpu_drain ( ) {
	for ( gpu_buffer& each : gpu_pool_now.spares ) {
		gpu_release ( each.access );
		gpu_release ( each.view );
		gpu_release ( each.buffer );
	}

	gpu_pool_now.spares.clear ( );
	gpu_release ( gpu_pool_now.staging );
	gpu_pool_now.staging = nullptr;
	gpu_pool_now.staging_bytes = 0;
}

void host::gpu_close ( ) {
	gpu_drain ( );

#if defined ( _WIN32 )
	gpu_release ( gpu_now.context );
	gpu_release ( gpu_now.device );

	if ( gpu_now.library )
		FreeLibrary ( gpu_now.library );
#elif defined ( __linux__ )
	vulkan_close ( );
#elif defined ( __APPLE__ )
	metal_close ( );
#endif

	gpu_now = gpu_state { };
}

void* host::gpu_kernel ( const uint8_t* code, int32_t size ) {
	void* made = nullptr;

#if defined ( _WIN32 )
	if ( !gpu_now.ready || reinterpret_cast < d3d11::create_compute_call > ( gpu_table ( gpu_now.device ) [ d3d11::device_create_compute ] ) ( gpu_now.device, code, static_cast < size_t > ( size ), nullptr, &made ) < 0 )
		return nullptr;
#elif defined ( __linux__ )
	if ( gpu_now.ready )
		made = vulkan_kernel_make ( code, size );
#endif

	return made;
}

bool host::gpu_make ( gpu_buffer& out, const void* data, int32_t count, int32_t stride, bool writable ) {
	gpu_free ( out );

	if ( gpu_now.ready && count > 0 && gpu_reuse ( out, data, count * stride, stride, writable, false ) )
		return true;

	out.stride = stride;
	out.writable = writable;
	out.constants = false;

#if defined ( _WIN32 )
	d3d11::buffer_desc desc;
	d3d11::initial_data first;

	if ( !gpu_now.ready || count < 1 || stride < 4 )
		return false;

	desc.bytes = static_cast < uint32_t > ( count * stride );
	desc.usage = d3d11::usage_default;
	desc.bind = d3d11::bind_shader_resource | ( writable ? d3d11::bind_unordered_access : 0u );
	desc.misc = d3d11::misc_structured;
	desc.stride = static_cast < uint32_t > ( stride );
	first.data = data;

	void** table = gpu_table ( gpu_now.device );

	if ( reinterpret_cast < d3d11::create_buffer_call > ( table [ d3d11::device_create_buffer ] ) ( gpu_now.device, &desc, data ? &first : nullptr, &out.buffer ) < 0 )
		return false;

	out.bytes = count * stride;

	if ( reinterpret_cast < d3d11::create_view_call > ( table [ d3d11::device_create_resource_view ] ) ( gpu_now.device, out.buffer, nullptr, &out.view ) < 0 ) {
		gpu_free ( out );

		return false;
	}

	if ( writable && reinterpret_cast < d3d11::create_view_call > ( table [ d3d11::device_create_access_view ] ) ( gpu_now.device, out.buffer, nullptr, &out.access ) < 0 ) {
		gpu_free ( out );

		return false;
	}

	return true;
#elif defined ( __linux__ )
	vulkan_buffer* made = nullptr;

	if ( !gpu_now.ready || count < 1 || stride < 4 || !vulkan_buffer_make ( made, data, count * stride, vk::usage_storage ) )
		return false;

	out.buffer = made;
	out.bytes = count * stride;

	return true;
#elif defined ( __APPLE__ )
	metal_buffer* made = nullptr;

	if ( !gpu_now.ready || count < 1 || stride < 4 || !metal_buffer_make ( made, data, count * stride ) )
		return false;

	out.buffer = made;
	out.bytes = count * stride;

	return true;
#else
	return false;
#endif
}

bool host::gpu_constants ( gpu_buffer& out, const void* data, int32_t bytes ) {
	gpu_free ( out );

	if ( gpu_now.ready && bytes >= 16 && gpu_reuse ( out, data, bytes, 0, false, true ) )
		return true;

	out.stride = 0;
	out.writable = false;
	out.constants = true;

#if defined ( _WIN32 )
	d3d11::buffer_desc desc;
	d3d11::initial_data first;

	if ( !gpu_now.ready || bytes < 16 || bytes % 16 )
		return false;

	desc.bytes = static_cast < uint32_t > ( bytes );
	desc.usage = d3d11::usage_default;
	desc.bind = d3d11::bind_constants;
	first.data = data;

	if ( reinterpret_cast < d3d11::create_buffer_call > ( gpu_table ( gpu_now.device ) [ d3d11::device_create_buffer ] ) ( gpu_now.device, &desc, &first, &out.buffer ) < 0 )
		return false;

	out.bytes = bytes;

	return true;
#elif defined ( __linux__ )
	vulkan_buffer* made = nullptr;

	if ( !gpu_now.ready || bytes < 16 || bytes % 16 || !vulkan_buffer_make ( made, data, bytes, vk::usage_uniform ) )
		return false;

	out.buffer = made;
	out.bytes = bytes;

	return true;
#elif defined ( __APPLE__ )
	metal_buffer* made = nullptr;

	if ( !gpu_now.ready || bytes < 16 || bytes % 16 || !metal_buffer_make ( made, data, bytes ) )
		return false;

	out.buffer = made;
	out.bytes = bytes;

	return true;
#else
	return false;
#endif
}

void host::gpu_free ( gpu_buffer& which ) {
	if ( gpu_now.ready && which.buffer && which.bytes > 0 ) {
		if ( gpu_pool_now.spares.count ( ) >= 48 ) {
			gpu_buffer& oldest = gpu_pool_now.spares [ 0 ];

			gpu_release ( oldest.access );
			gpu_release ( oldest.view );
			gpu_release ( oldest.buffer );
			gpu_pool_now.spares.remove_at ( 0 );
		}

		gpu_pool_now.spares.push ( which );
		which = gpu_buffer { };

		return;
	}

	gpu_release ( which.access );
	gpu_release ( which.view );
	gpu_release ( which.buffer );
	which = gpu_buffer { };
}

bool host::gpu_run ( void* kernel, gpu_buffer& constants, gpu_buffer* reads, int32_t read_count, gpu_buffer& target, int32_t groups ) {
#if defined ( _WIN32 )
	void* views [ 8 ] = { };
	void* nothing [ 8 ] = { };
	uint32_t counts [ 1 ] = { 0xFFFFFFFFu };

	if ( !gpu_now.ready || !kernel || !target.access || read_count > 8 || groups < 1 )
		return false;

	for ( int32_t i = 0; i < read_count; i++ )
		views [ i ] = reads [ i ].view;

	void* context = gpu_now.context;
	void** table = gpu_table ( context );

	reinterpret_cast < d3d11::set_shader_call > ( table [ d3d11::context_cs_shader ] ) ( context, kernel, nullptr, 0 );
	reinterpret_cast < d3d11::set_views_call > ( table [ d3d11::context_cs_constants ] ) ( context, 0, 1, &constants.buffer );
	reinterpret_cast < d3d11::set_views_call > ( table [ d3d11::context_cs_resources ] ) ( context, 0, static_cast < uint32_t > ( read_count ), views );
	reinterpret_cast < d3d11::set_access_call > ( table [ d3d11::context_cs_access ] ) ( context, 0, 1, &target.access, counts );
	reinterpret_cast < d3d11::dispatch_call > ( table [ d3d11::context_dispatch ] ) ( context, static_cast < uint32_t > ( groups ), 1, 1 );
	reinterpret_cast < d3d11::set_access_call > ( table [ d3d11::context_cs_access ] ) ( context, 0, 1, nothing, counts );
	reinterpret_cast < d3d11::set_views_call > ( table [ d3d11::context_cs_resources ] ) ( context, 0, static_cast < uint32_t > ( read_count ), nothing );

	return true;
#elif defined ( __linux__ )
	vulkan_buffer* inputs [ 8 ] = { };

	if ( !gpu_now.ready || !kernel || !target.buffer || read_count > 8 || groups < 1 )
		return false;

	for ( int32_t i = 0; i < read_count; i++ )
		inputs [ i ] = static_cast < vulkan_buffer* > ( reads [ i ].buffer );

	if ( vulkan_run ( static_cast < vulkan_kernel* > ( kernel ), static_cast < vulkan_buffer* > ( constants.buffer ), inputs, read_count, static_cast < vulkan_buffer* > ( target.buffer ), groups ) )
		return true;

	gpu_now.failures++;

	return false;
#elif defined ( __APPLE__ )
	metal_buffer* inputs [ 8 ] = { };

	if ( !gpu_now.ready || !kernel || !target.buffer || read_count > 8 || groups < 1 )
		return false;

	for ( int32_t i = 0; i < read_count; i++ )
		inputs [ i ] = static_cast < metal_buffer* > ( reads [ i ].buffer );

	return metal_run ( static_cast < metal_kernel* > ( kernel ), static_cast < metal_buffer* > ( constants.buffer ), inputs, read_count, static_cast < metal_buffer* > ( target.buffer ), groups );
#else
	return false;
#endif
}

bool host::gpu_copy ( gpu_buffer& to, const gpu_buffer& from ) {
#if defined ( _WIN32 )
	if ( !gpu_now.ready || !to.buffer || !from.buffer || to.bytes != from.bytes )
		return false;

	reinterpret_cast < d3d11::copy_call > ( gpu_table ( gpu_now.context ) [ d3d11::context_copy_resource ] ) ( gpu_now.context, to.buffer, from.buffer );

	return true;
#elif defined ( __linux__ )
	return gpu_now.ready && vulkan_copy ( static_cast < vulkan_buffer* > ( to.buffer ), static_cast < const vulkan_buffer* > ( from.buffer ) );
#elif defined ( __APPLE__ )
	metal_buffer* into = static_cast < metal_buffer* > ( to.buffer );
	const metal_buffer* source = static_cast < const metal_buffer* > ( from.buffer );

	if ( !gpu_now.ready || !into || !source || into->bytes != source->bytes )
		return false;

	base::copy ( into->contents, source->contents, static_cast < size_t > ( source->bytes ) );

	return true;
#else
	return false;
#endif
}

bool host::gpu_fetch ( const gpu_buffer& from, void* out, int32_t bytes ) {
#if defined ( _WIN32 )
	d3d11::buffer_desc desc;
	d3d11::mapped seen;
	void* staging = nullptr;

	if ( !gpu_now.ready || !from.buffer || bytes > from.bytes )
		return false;

	desc.bytes = static_cast < uint32_t > ( from.bytes );
	desc.usage = d3d11::usage_staging;
	desc.cpu = d3d11::cpu_read;

	if ( gpu_pool_now.staging && gpu_pool_now.staging_bytes == from.bytes )
		staging = gpu_pool_now.staging;
	else {
		gpu_release ( gpu_pool_now.staging );
		gpu_pool_now.staging = nullptr;
		gpu_pool_now.staging_bytes = 0;

		if ( reinterpret_cast < d3d11::create_buffer_call > ( gpu_table ( gpu_now.device ) [ d3d11::device_create_buffer ] ) ( gpu_now.device, &desc, nullptr, &staging ) < 0 ) {
			gpu_now.failures++;

			return false;
		}

		gpu_pool_now.staging = staging;
		gpu_pool_now.staging_bytes = from.bytes;
	}

	void** table = gpu_table ( gpu_now.context );

	reinterpret_cast < d3d11::copy_call > ( table [ d3d11::context_copy_resource ] ) ( gpu_now.context, staging, from.buffer );

	bool fine = reinterpret_cast < d3d11::map_call > ( table [ d3d11::context_map ] ) ( gpu_now.context, staging, 0, d3d11::map_read, 0, &seen ) >= 0 && seen.data;

	if ( fine ) {
		base::copy ( out, seen.data, static_cast < size_t > ( bytes ) );
		reinterpret_cast < d3d11::unmap_call > ( table [ d3d11::context_unmap ] ) ( gpu_now.context, staging, 0 );
	}
	else
		gpu_now.failures++;

	return fine;
#elif defined ( __linux__ )
	const vulkan_buffer* held = static_cast < const vulkan_buffer* > ( from.buffer );

	if ( !gpu_now.ready || !held || !held->mapped || bytes > held->bytes )
		return false;

	base::copy ( out, held->mapped, static_cast < size_t > ( bytes ) );

	return true;
#elif defined ( __APPLE__ )
	const metal_buffer* held = static_cast < const metal_buffer* > ( from.buffer );

	if ( !gpu_now.ready || !held || !held->contents || bytes > held->bytes )
		return false;

	base::copy ( out, held->contents, static_cast < size_t > ( bytes ) );

	return true;
#else
	return false;
#endif
}