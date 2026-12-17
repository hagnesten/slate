#include "script/py_library/py_library.h"
#include "script/py_modules/py_async/py_async.h"
#include "script/py_modules/py_asyncio/py_asyncio.h"
#include "script/py_modules/py_base/py_base.h"
#include "base/strings/strings.h"

bool script::py_module_find ( const char* name, py_module_source& out ) {
	const py_module_source known [ 1 ] = {
		{ "asyncio", "", py_asyncio_source }
	};

	for ( const py_module_source& each : known ) {
		if ( base::equal ( each.name, name ) ) {
			out = each;

			return true;
		}
	}

	return false;
}

void script::py_library_add ( const char* name, base::list < base::text >& done, base::writer& out ) {
	py_module_source found;

	for ( const base::text& each : done )
		if ( each.is ( name ) )
			return;

	if ( !py_module_find ( name, found ) )
		return;

	done.push ( base::text ( name ) );

	base::writer one;

	for ( int32_t i = 0; ; i++ ) {
		char letter = found.needs [ i ];

		if ( letter == ',' || letter == 0 ) {
			if ( one.size ( ) )
				py_library_add ( one.get ( ), done, out );

			one.clear ( );

			if ( letter == 0 )
				break;
		} else {
			one.letter ( letter );
		}
	}

	out.add ( found.source );
}

bool script::py_library_build ( const tree& parsed, base::writer& out ) {
	const char* hints [ 8 ] = { "__awaitable__", "__asyncgen__", "__aiter_of__", "__async_collect__", "__anext_step__", "__async_yield__", "aiter", "anext" };
	base::list < base::text > done;
	bool waits = false;

	out.add ( py_base_source );

	for ( const node& each : parsed.nodes ) {
		if ( each.kind == node_kind::NAME )
			for ( const char* hint : hints )
				waits = waits || each.text.is ( hint );

		if ( each.kind == node_kind::IMPORT && each.text.is ( "asyncio" ) )
			waits = true;
	}

	if ( waits )
		out.add ( py_async_source );

	for ( const node& each : parsed.nodes )
		if ( each.kind == node_kind::IMPORT && !each.text.empty ( ) )
			py_library_add ( each.text.get ( ), done, out );

	return out.size ( ) > 0;
}