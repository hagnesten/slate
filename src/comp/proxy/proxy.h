#pragma once

#include "comp/footage/footage.h"

namespace comp {
	extern bool footage_proxies_now;

	void proxy_shrink ( const draw::canvas& from, int32_t divide, draw::canvas& out );

	bool proxy_attach ( footage& into, const char* path );

	bool proxy_make ( footage& from, int32_t divide, const char* path, base::writer& error );

	void proxy_drop ( footage& from );

	const draw::canvas* footage_proxy_frame ( const footage& from, double seconds );
}