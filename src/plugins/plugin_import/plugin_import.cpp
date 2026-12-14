#include "plugins/plugin_import/plugin_import.h"
#include "plugins/plugin_guard/plugin_guard.h"
#include "plugins/plugin_effect/plugin_effect.h"

void plugins::plugin_reading_call ( void* user ) {
	plugin_reading* job = static_cast < plugin_reading* > ( user );

	if ( job->step == 0 )
		job->answer = job->importer->probe ( &plugins_now.host, job->data, job->size );
	else if ( job->step == 1 )
		job->answer = job->importer->measure ( &plugins_now.host, job->data, job->size, &job->width, &job->height );
	else
		job->answer = job->importer->decode ( &plugins_now.host, job->data, job->size, &job->target );
}

bool plugins::plugin_import_try ( int32_t plugin, int32_t part, const uint8_t* data, int64_t size, draw::canvas& out, bool& claimed ) {
	plugin_record& record = plugins_now.loaded [ plugin ];
	const slate_importer& importer = record.table->importers [ part ];
	plugin_reading job;
	uint32_t signal = 0;

	claimed = false;
	job.importer = &importer;
	job.data = data;
	job.size = size;
	record.calls++;

	for ( int step = 0; step < 3; step++ ) {
		job.step = step;
		job.answer = 0;

		if ( step == 2 ) {
			draw::canvas_size ( out, job.width, job.height );

			for ( float& each : out.rgba )
				each = 0.0f;

			job.target.pixels = out.rgba.data ( );
			job.target.width = out.width;
			job.target.height = out.height;
		}

		plugins_now.pending_crash = 0;

		bool finished = guard_run ( plugin_reading_call, &job, signal );

		if ( !finished || plugins_now.pending_crash ) {
			plugin_fail ( plugin, "importer", importer.name, finished ? plugins_now.pending_signal : signal );
			plugins_now.pending_crash = 0;

			return false;
		}

		if ( job.answer == 0 )
			return false;

		claimed = true;

		if ( step == 1 && ( job.width < 1 || job.height < 1 || job.width > 32768 || job.height > 32768 || static_cast < int64_t > ( job.width ) * job.height > 400000000ll ) )
			return false;
	}

	for ( int32_t i = 0; i < out.width * out.height; i++ ) {
		float* pixel = out.rgba.data ( ) + static_cast < int64_t > ( i ) * 4;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] *= pixel [ 3 ];
	}

	return true;
}

bool plugins::plugin_import_still ( const uint8_t* data, int64_t size, draw::canvas& out ) {
	for ( int32_t p = 0; p < plugins_now.loaded.count ( ); p++ ) {
		plugin_record& record = plugins_now.loaded [ p ];

		for ( int32_t i = 0; record.enabled && i < record.importers; i++ ) {
			bool claimed = false;

			if ( plugin_import_try ( p, i, data, size, out, claimed ) )
				return true;

			if ( claimed )
				return false;
		}
	}

	return false;
}