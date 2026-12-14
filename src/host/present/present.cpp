#include "host/present/present.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"

#if defined ( _WIN32 )

#include "host/win32/win32.h"
#include "host/win32_desktop/win32_desktop.h"
#include "host/d3d11/d3d11.h"

#endif

host::present_state host::present_now;

void** host::present_table ( void* object ) {
	return *reinterpret_cast < void*** > ( object );
}

void host::present_release ( void*& object ) {
#if defined ( _WIN32 )
	if ( object )
		reinterpret_cast < d3d11::release_call > ( present_table ( object ) [ d3d11::device_release ] ) ( object );
#endif

	object = nullptr;
}

bool host::present_open ( void* window, int32_t width, int32_t height ) {
#if defined ( _WIN32 )
	present_state& now = present_now;

	if ( now.ready && now.window == window )
		return true;

	if ( now.tried || now.off || !window || width <= 0 || height <= 0 )
		return false;

	char chosen [ 16 ] = { };

	now.tried = true;

	if ( environment_read ( "SLATE_PRESENT", chosen, 16 ) && base::equal_loose ( chosen, "gdi" ) )
		return false;

	now.library = LoadLibraryW ( L"d3d11.dll" );

	if ( !now.library )
		return false;

	d3d11::create_device make = reinterpret_cast < d3d11::create_device > ( GetProcAddress ( now.library, "D3D11CreateDevice" ) );
	const uint32_t levels [ 1 ] = { 0xb000u };
	uint32_t level = 0;

	if ( !make || make ( nullptr, d3d11::driver_hardware, nullptr, 0x20u, levels, 1, d3d11::sdk_version, &now.device, &level, &now.context ) < 0 || !now.device || !now.context ) {
		present_close ( );

		return false;
	}

	void* dxgi = nullptr;
	void* adapter = nullptr;
	void* factory = nullptr;
	void* chain = nullptr;
	present_chain_desc desc;

	now.room_width = width > GetSystemMetrics ( 0 ) ? width : GetSystemMetrics ( 0 );
	now.room_height = height > GetSystemMetrics ( 1 ) ? height : GetSystemMetrics ( 1 );
	desc.width = static_cast < uint32_t > ( now.room_width );
	desc.height = static_cast < uint32_t > ( now.room_height );

	bool made = reinterpret_cast < present_query_call > ( present_table ( now.device ) [ 0 ] ) ( now.device, &present_dxgi_device, &dxgi ) >= 0 && dxgi;

	made = made && reinterpret_cast < present_adapter_call > ( present_table ( dxgi ) [ present_get_adapter ] ) ( dxgi, &adapter ) >= 0 && adapter;
	made = made && reinterpret_cast < present_parent_call > ( present_table ( adapter ) [ present_get_parent ] ) ( adapter, &present_dxgi_factory, &factory ) >= 0 && factory;
	made = made && reinterpret_cast < present_make_chain_call > ( present_table ( factory ) [ present_make_chain ] ) ( factory, now.device, window, &desc, nullptr, nullptr, &chain ) >= 0 && chain;

	if ( made )
		reinterpret_cast < present_association_call > ( present_table ( factory ) [ present_window_association ] ) ( factory, window, 2 );

	made = made && reinterpret_cast < present_query_call > ( present_table ( chain ) [ 0 ] ) ( chain, &present_chain_two, &now.chain ) >= 0 && now.chain;
	present_release ( chain );
	present_release ( factory );
	present_release ( adapter );
	present_release ( dxgi );

	if ( !made ) {
		present_close ( );

		return false;
	}

	reinterpret_cast < present_latency_call > ( present_table ( now.chain ) [ present_set_latency ] ) ( now.chain, 1 );
	now.waitable = reinterpret_cast < present_waitable_call > ( present_table ( now.chain ) [ present_get_waitable ] ) ( now.chain );
	now.window = window;
	now.ready = true;

	return present_resize ( width, height );
#else
	present_now.tried = true;

	return false;
#endif
}

bool host::present_resize ( int32_t width, int32_t height ) {
#if defined ( _WIN32 )
	present_state& now = present_now;

	if ( !now.ready )
		return false;

	if ( width == now.width && height == now.height )
		return true;

	if ( width > now.room_width || height > now.room_height ) {
		int32_t room_width = width > now.room_width ? width : now.room_width;
		int32_t room_height = height > now.room_height ? height : now.room_height;

		if ( reinterpret_cast < present_resize_call > ( present_table ( now.chain ) [ present_resize_buffers ] ) ( now.chain, 0, static_cast < uint32_t > ( room_width ), static_cast < uint32_t > ( room_height ), 0, 0x40u ) < 0 )
			return false;

		now.room_width = room_width;
		now.room_height = room_height;
	}

	if ( reinterpret_cast < present_source_call > ( present_table ( now.chain ) [ present_set_source ] ) ( now.chain, static_cast < uint32_t > ( width ), static_cast < uint32_t > ( height ) ) < 0 )
		return false;

	now.width = width;
	now.height = height;

	return true;
#else
	return false;
#endif
}

bool host::present_show ( void* window, const uint32_t* pixels, int32_t width, int32_t height ) {
#if defined ( _WIN32 )
	present_state& now = present_now;

	if ( !present_open ( window, width, height ) || !present_resize ( width, height ) )
		return false;

	void* buffer = nullptr;

	if ( reinterpret_cast < present_buffer_call > ( present_table ( now.chain ) [ present_get_buffer ] ) ( now.chain, 0, &present_texture, &buffer ) < 0 || !buffer )
		return false;

	present_box area;

	area.right = static_cast < uint32_t > ( width );
	area.bottom = static_cast < uint32_t > ( height );
	reinterpret_cast < d3d11::update_call > ( present_table ( now.context ) [ d3d11::context_update ] ) ( now.context, buffer, 0, &area, pixels, static_cast < uint32_t > ( width ) * 4u, 0 );
	present_release ( buffer );

	int32_t result = reinterpret_cast < present_flip_call > ( present_table ( now.chain ) [ present_flip ] ) ( now.chain, 1, 0 );

	if ( result < 0 ) {
		present_close ( );
		present_now.off = true;

		return false;
	}

	return true;
#else
	return false;
#endif
}

bool host::present_wait ( ) {
#if defined ( _WIN32 )
	if ( !present_now.ready || !present_now.waitable )
		return false;

	WaitForSingleObject ( present_now.waitable, 100 );

	return true;
#else
	return false;
#endif
}

void host::present_close ( ) {
#if defined ( _WIN32 )
	present_state& now = present_now;

	if ( now.waitable )
		CloseHandle ( now.waitable );

	now.waitable = nullptr;
	present_release ( now.chain );
	present_release ( now.context );
	present_release ( now.device );
	now.ready = false;
	now.width = 0;
	now.height = 0;
	now.window = nullptr;
#endif
}