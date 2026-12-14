#include "host/vdec/vdec.h"
#include "host/gpu/gpu.h"
#include "host/threads/threads.h"

#if defined ( _WIN32 )

#include "host/win32/win32.h"
#include "host/d3d11/d3d11.h"

#endif

host::vdec_state host::vdec_now;

#if defined ( _WIN32 )

bool host::vdec_available ( ) {
	if ( !vdec_now.enabled )
		return false;

	if ( vdec_now.ready || !vdec_now.tried )
		return true;

	return false;
}

bool host::vdec_open ( int32_t width, int32_t height ) {
	if ( !vdec_now.enabled )
		return false;

	if ( vdec_now.ready && vdec_now.width == width && vdec_now.height == height )
		return true;

	vdec_close ( );
	vdec_now.tried = true;
	vdec_now.library = LoadLibraryW ( L"d3d11.dll" );

	if ( !vdec_now.library )
		return false;

	d3d11::create_device make = reinterpret_cast < d3d11::create_device > ( GetProcAddress ( vdec_now.library, "D3D11CreateDevice" ) );
	const uint32_t levels [ 1 ] = { 0xb000u };
	uint32_t level = 0;

	if ( !make || make ( nullptr, d3d11::driver_hardware, nullptr, d3d11::create_video_support, levels, 1, d3d11::sdk_version, &vdec_now.device, &level, &vdec_now.context ) < 0 || !vdec_now.device || !vdec_now.context ) {
		vdec_close ( );

		return false;
	}

	bool fine = reinterpret_cast < d3d11::query_call > ( gpu_table ( vdec_now.device ) [ d3d11::unknown_query ] ) ( vdec_now.device, &vdec_video_device, &vdec_now.video_device ) >= 0;

	fine = fine && reinterpret_cast < d3d11::query_call > ( gpu_table ( vdec_now.context ) [ d3d11::unknown_query ] ) ( vdec_now.context, &vdec_video_context, &vdec_now.video_context ) >= 0;

	int32_t supported = 0;

	fine = fine && reinterpret_cast < d3d11::check_format_call > ( gpu_table ( vdec_now.video_device ) [ d3d11::video_check_format ] ) ( vdec_now.video_device, &vdec_h264, d3d11::format_nv12, &supported ) >= 0 && supported;

	vdec_decoder_desc desc;
	uint32_t count = 0;
	vdec_config chosen;
	bool found = false;

	desc.profile = vdec_h264;
	desc.width = static_cast < uint32_t > ( width );
	desc.height = static_cast < uint32_t > ( height );
	desc.format = d3d11::format_nv12;
	fine = fine && reinterpret_cast < d3d11::config_count_call > ( gpu_table ( vdec_now.video_device ) [ d3d11::video_config_count ] ) ( vdec_now.video_device, &desc, &count ) >= 0;

	for ( uint32_t i = 0; fine && i < count; i++ ) {
		vdec_config config;

		if ( reinterpret_cast < d3d11::config_call > ( gpu_table ( vdec_now.video_device ) [ d3d11::video_config ] ) ( vdec_now.video_device, &desc, i, &config ) < 0 )
			continue;

		if ( config.raw == 2 || ( config.raw == 1 && !found ) ) {
			chosen = config;
			found = true;
		}
	}

	fine = fine && found && chosen.raw == 2;
	fine = fine && reinterpret_cast < d3d11::create_decoder_call > ( gpu_table ( vdec_now.video_device ) [ d3d11::video_create_decoder ] ) ( vdec_now.video_device, &desc, &chosen, &vdec_now.decoder ) >= 0;

	vdec_texture_desc texture;

	texture.width = static_cast < uint32_t > ( width );
	texture.height = static_cast < uint32_t > ( height );
	texture.array = vdec_surfaces;
	texture.format = d3d11::format_nv12;
	texture.bind = d3d11::bind_decoder;
	fine = fine && reinterpret_cast < d3d11::create_texture_call > ( gpu_table ( vdec_now.device ) [ d3d11::device_create_texture ] ) ( vdec_now.device, &texture, nullptr, &vdec_now.surfaces ) >= 0;

	for ( int32_t i = 0; fine && i < vdec_surfaces; i++ ) {
		vdec_view_desc view;

		view.profile = vdec_h264;
		view.slice = static_cast < uint32_t > ( i );
		fine = reinterpret_cast < d3d11::create_output_view_call > ( gpu_table ( vdec_now.video_device ) [ d3d11::video_create_output_view ] ) ( vdec_now.video_device, vdec_now.surfaces, &view, &vdec_now.views [ i ] ) >= 0;
	}

	vdec_texture_desc staging;

	staging.width = static_cast < uint32_t > ( width );
	staging.height = static_cast < uint32_t > ( height );
	staging.format = d3d11::format_nv12;
	staging.usage = d3d11::usage_staging;
	staging.cpu = d3d11::cpu_read;
	fine = fine && reinterpret_cast < d3d11::create_texture_call > ( gpu_table ( vdec_now.device ) [ d3d11::device_create_texture ] ) ( vdec_now.device, &staging, nullptr, &vdec_now.staging ) >= 0;

	vdec_texture_desc kept;

	kept.width = static_cast < uint32_t > ( width );
	kept.height = static_cast < uint32_t > ( height );
	kept.array = vdec_kept;
	kept.format = d3d11::format_nv12;
	kept.bind = d3d11::bind_decoder;

	if ( fine && reinterpret_cast < d3d11::create_texture_call > ( gpu_table ( vdec_now.device ) [ d3d11::device_create_texture ] ) ( vdec_now.device, &kept, nullptr, &vdec_now.kept ) < 0 )
		vdec_now.kept = nullptr;

	if ( !fine ) {
		vdec_close ( );
		vdec_now.tried = true;

		return false;
	}

	vdec_now.width = width;
	vdec_now.height = height;
	vdec_now.raw = static_cast < int32_t > ( chosen.raw );
	vdec_now.ready = true;
	vdec_now.generation++;

	return true;
}

void host::vdec_close ( ) {
	for ( void*& view : vdec_now.views ) {
		if ( view )
			reinterpret_cast < d3d11::release_call > ( gpu_table ( view ) [ d3d11::device_release ] ) ( view );

		view = nullptr;
	}

	void* const owned [ 8 ] = { vdec_now.kept, vdec_now.staging, vdec_now.surfaces, vdec_now.decoder, vdec_now.video_context, vdec_now.video_device, vdec_now.context, vdec_now.device };

	for ( void* each : owned )
		if ( each )
			reinterpret_cast < d3d11::release_call > ( gpu_table ( each ) [ d3d11::device_release ] ) ( each );

	if ( vdec_now.library )
		FreeLibrary ( vdec_now.library );

	bool enabled = vdec_now.enabled;
	int64_t decoded = vdec_now.decoded;
	int32_t generation = vdec_now.generation;

	vdec_now = vdec_state { };
	vdec_now.enabled = enabled;
	vdec_now.decoded = decoded;
	vdec_now.generation = generation + 1;
}

bool host::vdec_decode ( int32_t surface, const void* params, int32_t params_size, const void* matrix, int32_t matrix_size, const void* slices, int32_t slices_size, const uint8_t* stream, int32_t stream_size, int32_t blocks ) {
	if ( !vdec_now.ready || surface < 0 || surface >= vdec_surfaces )
		return false;

	void* video = vdec_now.video_context;
	void** table = gpu_table ( video );
	int32_t began = -1;

	for ( int32_t tries = 0; tries < 200; tries++ ) {
		began = reinterpret_cast < d3d11::begin_frame_call > ( table [ d3d11::decode_begin ] ) ( video, vdec_now.decoder, vdec_now.views [ surface ], 0, nullptr );

		if ( static_cast < uint32_t > ( began ) != d3d11::decode_pending )
			break;

		Sleep ( 1 );
	}

	if ( began < 0 )
		return false;

	const void* sources [ 4 ] = { params, matrix, slices, stream };
	const int32_t sizes [ 4 ] = { params_size, matrix_size, slices_size, stream_size };
	const uint32_t kinds [ 4 ] = { 0, 4, 5, 6 };
	vdec_buffer_desc buffers [ 4 ];
	bool fine = true;

	for ( int32_t i = 0; i < 4 && fine; i++ ) {
		uint32_t room = 0;
		void* target = nullptr;

		fine = reinterpret_cast < d3d11::get_buffer_call > ( table [ d3d11::decode_get_buffer ] ) ( video, vdec_now.decoder, kinds [ i ], &room, &target ) >= 0 && target && room >= static_cast < uint32_t > ( sizes [ i ] );

		if ( fine ) {
			const uint8_t* from = static_cast < const uint8_t* > ( sources [ i ] );
			uint8_t* to = static_cast < uint8_t* > ( target );

			for ( int32_t k = 0; k < sizes [ i ]; k++ )
				to [ k ] = from [ k ];
		}

		if ( target )
			reinterpret_cast < d3d11::release_buffer_call > ( table [ d3d11::decode_release_buffer ] ) ( video, vdec_now.decoder, kinds [ i ] );

		buffers [ i ].kind = kinds [ i ];
		buffers [ i ].size = static_cast < uint32_t > ( sizes [ i ] );
	}

	buffers [ 2 ].blocks = static_cast < uint32_t > ( blocks );
	buffers [ 3 ].blocks = static_cast < uint32_t > ( blocks );
	fine = fine && reinterpret_cast < d3d11::submit_call > ( table [ d3d11::decode_submit ] ) ( video, vdec_now.decoder, 4, buffers ) >= 0;

	bool ended = reinterpret_cast < d3d11::end_frame_call > ( table [ d3d11::decode_end ] ) ( video, vdec_now.decoder ) >= 0;

	if ( fine && ended )
		vdec_now.decoded++;

	return fine && ended;
}

void host::vdec_read_rows ( void* context, int32_t first, int32_t last ) {
	vdec_read_job& job = *static_cast < vdec_read_job* > ( context );
	const uint8_t* chroma = job.bytes + static_cast < int64_t > ( job.height ) * job.pitch;
	int32_t half = job.width / 2;

	for ( int32_t y = first; y < last; y++ ) {
		for ( int32_t k = 0; k < 2; k++ ) {
			const uint8_t* row = job.bytes + static_cast < int64_t > ( y * 2 + k ) * job.pitch;
			uint16_t* out = job.luma + static_cast < int64_t > ( y * 2 + k ) * job.width;

			for ( int32_t x = 0; x < job.width; x++ )
				out [ x ] = row [ x ];
		}

		const uint8_t* row = chroma + static_cast < int64_t > ( y ) * job.pitch;
		uint16_t* out_blue = job.blue + static_cast < int64_t > ( y ) * half;
		uint16_t* out_red = job.red + static_cast < int64_t > ( y ) * half;

		for ( int32_t x = 0; x < half; x++ ) {
			out_blue [ x ] = row [ x * 2 ];
			out_red [ x ] = row [ x * 2 + 1 ];
		}
	}
}

bool host::vdec_read ( int32_t surface, uint16_t* luma, uint16_t* blue, uint16_t* red, int32_t width, int32_t height ) {
	if ( !vdec_now.ready || surface < 0 || surface >= vdec_surfaces || width != vdec_now.width || height != vdec_now.height )
		return false;

	return vdec_unpack ( vdec_now.surfaces, surface, luma, blue, red );
}

bool host::vdec_keep ( int32_t surface, int32_t place ) {
	if ( !vdec_now.ready || !vdec_now.kept || surface < 0 || surface >= vdec_surfaces || place < 0 || place >= vdec_kept )
		return false;

	reinterpret_cast < d3d11::copy_region_call > ( gpu_table ( vdec_now.context ) [ d3d11::context_copy_region ] ) ( vdec_now.context, vdec_now.kept, static_cast < uint32_t > ( place ), 0, 0, 0, vdec_now.surfaces, static_cast < uint32_t > ( surface ), nullptr );

	return true;
}

bool host::vdec_read_kept ( int32_t place, uint16_t* luma, uint16_t* blue, uint16_t* red, int32_t width, int32_t height ) {
	if ( !vdec_now.ready || !vdec_now.kept || place < 0 || place >= vdec_kept || width != vdec_now.width || height != vdec_now.height )
		return false;

	return vdec_unpack ( vdec_now.kept, place, luma, blue, red );
}

bool host::vdec_unpack ( void* texture, int32_t sub, uint16_t* luma, uint16_t* blue, uint16_t* red ) {
	d3d11::mapped mapped;
	int32_t width = vdec_now.width;
	int32_t height = vdec_now.height;

	reinterpret_cast < d3d11::copy_region_call > ( gpu_table ( vdec_now.context ) [ d3d11::context_copy_region ] ) ( vdec_now.context, vdec_now.staging, 0, 0, 0, 0, texture, static_cast < uint32_t > ( sub ), nullptr );

	if ( reinterpret_cast < d3d11::map_call > ( gpu_table ( vdec_now.context ) [ d3d11::context_map ] ) ( vdec_now.context, vdec_now.staging, 0, d3d11::map_read, 0, &mapped ) < 0 || !mapped.data )
		return false;

	vdec_read_job job;

	job.bytes = static_cast < const uint8_t* > ( mapped.data );
	job.pitch = static_cast < int32_t > ( mapped.pitch );
	job.width = width;
	job.height = height;
	job.luma = luma;
	job.blue = blue;
	job.red = red;
	share_rows ( vdec_read_rows, &job, height / 2, 4 );

	reinterpret_cast < d3d11::unmap_call > ( gpu_table ( vdec_now.context ) [ d3d11::context_unmap ] ) ( vdec_now.context, vdec_now.staging, 0 );

	return true;
}

#else

void host::vdec_read_rows ( void* context, int32_t first, int32_t last ) {
}

bool host::vdec_available ( ) {
	return false;
}

bool host::vdec_open ( int32_t width, int32_t height ) {
	return false;
}

void host::vdec_close ( ) {
}

bool host::vdec_decode ( int32_t surface, const void* params, int32_t params_size, const void* matrix, int32_t matrix_size, const void* slices, int32_t slices_size, const uint8_t* stream, int32_t stream_size, int32_t blocks ) {
	return false;
}

bool host::vdec_read ( int32_t surface, uint16_t* luma, uint16_t* blue, uint16_t* red, int32_t width, int32_t height ) {
	return false;
}

bool host::vdec_keep ( int32_t surface, int32_t place ) {
	return false;
}

bool host::vdec_read_kept ( int32_t place, uint16_t* luma, uint16_t* blue, uint16_t* red, int32_t width, int32_t height ) {
	return false;
}

bool host::vdec_unpack ( void* texture, int32_t sub, uint16_t* luma, uint16_t* blue, uint16_t* red ) {
	return false;
}

#endif