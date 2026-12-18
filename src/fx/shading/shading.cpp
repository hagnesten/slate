#include "fx/shading/shading.h"
#include "draw/gpu_compose/gpu_compose.h"
#include "draw/shader_tree/shader_tree.h"
#include "draw/gpu_program/gpu_program.h"
#include "base/strings/strings.h"
#include "base/memory/memory.h"
#include "base/math/math.h"
#include "host/gpu/gpu.h"

fx::shading_state fx::shading_now;

void fx::shading_forget ( ) {
	for ( shade_kernel& each : shading_now.kernels )
		for ( void* pass : each.passes )
			host::gpu_release ( pass );

	shading_now.kernels.clear ( );
	draw::gpu_forget ( );
}

bool fx::shading_ready ( ) {
	if ( host::gpu_now.ready && host::gpu_now.software == shading_now.software )
		return true;

	shading_forget ( );

	return draw::gpu_ready ( shading_now.software );
}

const fx::shade_kernel* fx::shading_kernel ( const kind& of ) {
	base::list < uint8_t > code;
	base::list < char > part;
	base::writer error;

	for ( shade_kernel& each : shading_now.kernels )
		if ( each.of == &of )
			return each.failed ? nullptr : &each;

	shade_kernel& made = shading_now.kernels.emplace ( );

	made.of = &of;
	made.failed = !of.shade;

	for ( const char* at = of.shade; at && *at && !made.failed; ) {
		int32_t cut = base::find ( at, "---" );
		int32_t size = cut < 0 ? base::length ( at ) : cut;

		part.clear ( );

		for ( int32_t i = 0; i < size; i++ )
			part.push ( at [ i ] );

		part.push ( 0 );
		made.failed = !draw::shader_compile ( part.data ( ), code, error );

		void* kernel = made.failed ? nullptr : draw::gpu_program ( code.data ( ), code.count ( ) );

		made.failed = made.failed || !kernel;
		made.passes.push ( kernel );
		at += cut < 0 ? size : cut + 3;
	}

	made.failed = made.failed || made.passes.empty ( );

	return made.failed ? nullptr : &made;
}

bool fx::shade_apply ( const kind& of, draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	if ( !of.shade || !shading_ready ( ) )
		return false;

	const shade_kernel* found = shading_kernel ( of );
	draw::canvas table;
	base::list < float > entries;
	float params [ 60 ] = { };

	if ( !found )
		return false;

	for ( int32_t i = 0; i < param_room; i++ )
		for ( int32_t c = 0; c < 4; c++ )
			params [ i * 4 + c ] = values [ i ] [ c ];

	params [ 56 ] = static_cast < float > ( when.time );
	base::copy ( &params [ 57 ], &when.seed, 4 );

	if ( of.rounds || of.prepare )
		draw::gpu_settle ( picture );

	if ( of.rounds ) {
		draw::canvas start = picture;

		for ( int32_t round = 0; ; round++ ) {
			if ( !of.rounds ( start, picture, values, when, round, params + param_room * 4, entries ) )
				return true;

			shading_table ( entries, table );

			if ( !draw::gpu_passes ( found->passes.data ( ), found->passes.count ( ), picture, table, params, 60 ) )
				return false;
		}
	}

	if ( of.prepare )
		of.prepare ( picture, values, when, params + param_room * 4, entries );

	shading_table ( entries, table );

	return draw::gpu_passes ( found->passes.data ( ), found->passes.count ( ), picture, table, params, 60 );
}

void fx::shading_table ( const base::list < float >& entries, draw::canvas& table ) {
	draw::canvas_size ( table, base::most ( entries.count ( ) / 4, 1 ), 1 );

	for ( int32_t i = 0; i < table.rgba.count ( ); i++ )
		table.rgba [ i ] = i < entries.count ( ) ? entries [ i ] : 0.0f;
}