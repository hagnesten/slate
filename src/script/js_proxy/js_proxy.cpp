#include "script/js_proxy/js_proxy.h"
#include "base/strings/strings.h"

bool script::js_is_proxy ( const value& one ) {
	return one.type == kind::MAP && one.ref && one.ref->role == js_role_proxy;
}

bool script::js_proxy_callable ( const value& one ) {
	return js_is_proxy ( one ) && map_get ( *one.ref, "\x01#call" ).flag;
}

script::value script::js_proxy_target ( const value& one ) {
	return js_is_proxy ( one ) ? map_get ( *one.ref, "\x01#target" ) : make_undefined ( );
}

bool script::js_proxy_run ( machine& m, const char* verb, const value& proxy, const value* args, int32_t count, value& out ) {
	value runner = js_global_value ( m, "__proxy_run" );
	value given [ 5 ];

	if ( runner.type != kind::FUNCTION )
		return vm_raise ( m, "TypeError", "Proxy needs the JavaScript prelude" );

	given [ 0 ] = proxy;
	given [ 1 ] = make_text ( *m.memory, verb );

	for ( int32_t i = 0; i < count && i < 3; i++ )
		given [ i + 2 ] = args [ i ];

	return js_invoke ( m, runner, nullptr, given, ( count < 3 ? count : 3 ) + 2, out );
}

bool script::js_proxy_enter ( machine& m, int32_t base, int32_t count, bool receiver, bool constructing ) {
	value callee = m.stack [ base - 1 ];
	value self = receiver ? m.stack [ base ] : make_undefined ( );
	value given = make_list ( *m.memory );
	value pair [ 2 ];
	value result;

	for ( int32_t i = receiver ? 1 : 0; i < count; i++ )
		given.ref->items.push ( m.stack [ base + i ] );

	pair [ 0 ] = constructing ? given : self;
	pair [ 1 ] = constructing ? callee : given;

	if ( !js_proxy_run ( m, constructing ? "construct" : "apply", callee, pair, 2, result ) )
		return false;

	m.stack.resize ( base - 1 );
	m.stack.push ( result );

	return true;
}

bool script::js_construct ( machine& m, const value& callee, const value* args, int32_t count, value& out ) {
	int32_t depth = m.frames.count ( );

	m.stack.push ( callee );

	for ( int32_t i = 0; i < count; i++ )
		m.stack.push ( args [ i ] );

	if ( !vm_new ( m, count ) )
		return false;

	if ( m.frames.count ( ) > depth && !vm_run ( m ) )
		return false;

	out = vm_pop ( m );

	return true;
}

bool script::js_proxy_plain ( machine& m, value& one ) {
	if ( !js_is_proxy ( one ) )
		return true;

	value proxy = one;
	value made;

	if ( !js_proxy_run ( m, "plain", proxy, nullptr, 0, made ) )
		return false;

	one = made;

	return true;
}

bool script::js_proxy_call ( machine& m, js which, value* args, int32_t count, value& out ) {
	value first = count > 0 ? args [ 0 ] : make_undefined ( );
	value second = count > 1 ? args [ 1 ] : make_undefined ( );

	out = make_undefined ( );

	if ( which == js::CONSTRUCT )
		return js_construct ( m, first, count > 1 ? args + 1 : nullptr, count > 1 ? count - 1 : 0, out );

	if ( which == js::PROXY_MAKE ) {
		bool callable = first.type == kind::FUNCTION || ( first.type == kind::NATIVE && first.ref->native != -3 ) || js_proxy_callable ( first );
		value made = make_map ( *m.memory );

		made.ref->role = js_role_proxy;
		map_put ( *m.memory, *made.ref, "\x01#target", first );
		map_put ( *m.memory, *made.ref, "\x01#handler", second );
		map_put ( *m.memory, *made.ref, "\x01#call", make_bool ( callable ) );
		out = made;

		return true;
	}

	if ( !js_is_proxy ( first ) )
		return true;

	if ( which == js::PROXY_REVOKE ) {
		map_put ( *m.memory, *first.ref, "\x01#target", make_none ( ) );
		map_put ( *m.memory, *first.ref, "\x01#handler", make_none ( ) );

		return true;
	}

	value target = map_get ( *first.ref, "\x01#target" );

	if ( target.type == kind::NONE && second.type == kind::TEXT ) {
		base::writer text;

		text.add ( "Cannot perform '" ).add ( second.ref->text.get ( ) ? second.ref->text.get ( ) : "" ).add ( "' on a proxy that has been revoked" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	out = make_list ( *m.memory );
	out.ref->items.push ( target );
	out.ref->items.push ( map_get ( *first.ref, "\x01#handler" ) );

	return true;
}