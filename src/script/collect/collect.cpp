#include "script/collect/collect.h"
#include "base/memory/memory.h"

void script::collect_mark ( heap& memory, base::list < object* >& work, object* one ) {
	if ( !one || one->seen == memory.epoch )
		return;

	one->seen = memory.epoch;
	work.push ( one );
}

int64_t script::collect_size ( const object& one ) {
	return static_cast < int64_t > ( sizeof ( object ) ) + one.text.size + static_cast < int64_t > ( one.digits.count ( ) ) * 4;
}

script::collect_report script::collect_garbage ( machine& m, const base::list < value >& roots ) {
	heap& memory = *m.memory;
	base::list < object* > work;
	collect_report report;

	memory.epoch++;

	if ( memory.epoch == 0 ) {
		for ( object* each : memory.all )
			each->seen = 0;

		memory.epoch = 1;
	}

	collect_mark ( memory, work, m.globals );
	collect_mark ( memory, work, m.natives );
	collect_mark ( memory, work, m.thrown.ref );
	collect_mark ( memory, work, m.last.ref );

	for ( const value& each : m.stack )
		collect_mark ( memory, work, each.ref );

	for ( const frame& each : m.frames ) {
		collect_mark ( memory, work, each.closure );
		collect_mark ( memory, work, each.made );
		collect_mark ( memory, work, each.generator );
	}

	for ( object* each : m.open_ups )
		collect_mark ( memory, work, each );

	for ( const value& each : roots )
		collect_mark ( memory, work, each.ref );

	while ( !work.empty ( ) ) {
		object* now = work.back ( );

		work.pop ( );

		for ( const value& each : now->items )
			collect_mark ( memory, work, each.ref );

		for ( const value& each : now->keys )
			collect_mark ( memory, work, each.ref );

		collect_mark ( memory, work, now->held.ref );

		for ( object* each : now->ups )
			collect_mark ( memory, work, each );
	}

	int32_t kept = 0;

	report.before = memory.all.count ( );

	for ( int32_t i = 0; i < memory.all.count ( ); i++ ) {
		object* each = memory.all [ i ];

		if ( each->seen == memory.epoch ) {
			memory.all [ kept++ ] = each;
			report.bytes += collect_size ( *each );
			continue;
		}

		each->~object ( );
		base::release ( each );
	}

	memory.all.resize ( kept );
	memory.bytes = report.bytes;
	report.after = kept;

	return report;
}