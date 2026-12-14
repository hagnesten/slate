#include "script/jit/jit_run/jit_run.h"
#include "script/jit/jit_compile/jit_compile.h"
#include "script/jit/jit_memory/jit_memory.h"

script::jit_settings script::jit_now;

void script::jit_fast ( machine& m ) {
	if ( m.frames.empty ( ) )
		return;

	frame& now = m.frames.back ( );

	while ( m.jitted.count ( ) < m.code->protos.count ( ) )
		m.jitted.emplace ( );

	jit_code& code = m.jitted [ now.proto ];

	if ( code.state == 0 ) {
		code.state = jit_compile ( m, now.proto, code ) ? 1 : 2;

		if ( code.state == 1 )
			jit_now.compiled++;
	}

	if ( code.state != 1 || now.pc < 0 || now.pc >= code.table.count ( ) )
		return;

	jit_now.entered++;
	reinterpret_cast < jit_entry > ( code.memory ) ( &m, &now, code.table.data ( ), now.pc );
}

void script::jit_release ( machine& m ) {
	for ( jit_code& each : m.jitted ) {
		jit_memory_give ( each.memory, each.size );
		each.memory = nullptr;
		each.size = 0;
		each.state = 0;
	}

	m.jitted.clear ( );
}