#include "plugins/plugin_export/plugin_export.h"
#include "plugins/plugin_guard/plugin_guard.h"
#include "plugins/plugin_effect/plugin_effect.h"
#include "base/strings/strings.h"

plugins::export_state plugins::exports_now;

bool plugins::exporter_find ( const char* name, int32_t& plugin, int32_t& part ) {
	for ( int32_t p = 0; name && p < plugins_now.loaded.count ( ); p++ ) {
		const plugin_record& record = plugins_now.loaded [ p ];

		for ( int32_t i = 0; record.table && i < record.exporters; i++ ) {
			if ( base::equal ( record.table->exporters [ i ].name, name ) ) {
				plugin = p;
				part = i;

				return true;
			}
		}
	}

	return false;
}

bool plugins::exporter_for_path ( const char* path, int32_t& plugin, int32_t& part ) {
	for ( int32_t p = 0; path && p < plugins_now.loaded.count ( ); p++ ) {
		const plugin_record& record = plugins_now.loaded [ p ];

		for ( int32_t i = 0; record.table && record.enabled && i < record.exporters; i++ ) {
			const char* ending = record.table->exporters [ i ].ending;

			if ( ending && ending [ 0 ] && base::ends_loose ( path, ending ) ) {
				plugin = p;
				part = i;

				return true;
			}
		}
	}

	return false;
}

int plugins::export_write ( void* sink, const void* bytes, long long size ) {
	export_session* session = export_session_find ( static_cast < uint64_t > ( reinterpret_cast < uintptr_t > ( sink ) ) );

	if ( !session || size < 0 || ( size > 0 && !bytes ) )
		return 0;

	if ( !host::stream_write ( session->disk, bytes, static_cast < int64_t > ( size ) ) ) {
		session->wrote_fail = true;

		return 0;
	}

	return 1;
}

void plugins::export_job_call ( void* user ) {
	export_job* job = static_cast < export_job* > ( user );

	if ( job->step == 0 )
		job->answer = job->exporter->begin ? job->exporter->begin ( &plugins_now.host, job->out ) : 1;
	else if ( job->step == 1 )
		job->answer = job->exporter->frame ( &plugins_now.host, job->out, job->picture, job->index );
	else
		job->answer = job->exporter->finish ? job->exporter->finish ( &plugins_now.host, job->out ) : 1;
}

plugins::export_session* plugins::export_session_find ( uint64_t job ) {
	for ( export_session& each : exports_now.sessions )
		if ( each.job == job )
			return &each;

	return nullptr;
}

bool plugins::export_call ( export_session& session, int32_t step, const slate_image* picture, int32_t index, base::writer& note ) {
	plugin_record& record = plugins_now.loaded [ session.plugin ];
	export_job job;
	uint32_t signal = 0;

	if ( !record.enabled || !record.table || session.part < 0 || session.part >= record.exporters ) {
		note.add ( "The plugin " ).add ( record.name.get ( ) ).add ( " is turned off or was unloaded" );

		return false;
	}

	const slate_exporter& exporter = record.table->exporters [ session.part ];

	job.exporter = &exporter;
	job.out = &session.out;
	job.picture = picture;
	job.step = step;
	job.index = index;
	plugins_now.pending_crash = 0;
	record.calls++;

	bool finished = guard_run ( export_job_call, &job, signal );

	if ( !finished || plugins_now.pending_crash ) {
		plugin_fail ( session.plugin, "exporter", exporter.name, finished ? plugins_now.pending_signal : signal );
		plugins_now.pending_crash = 0;
		note.add ( plugins_now.loaded [ session.plugin ].problem.get ( ) );

		return false;
	}

	if ( job.answer == 0 || session.wrote_fail ) {
		note.add ( session.wrote_fail ? "Could not write the file" : "The plugin exporter " ).add ( session.wrote_fail ? "" : exporter.name ).add ( session.wrote_fail ? "" : " failed" );

		return false;
	}

	return true;
}

bool plugins::export_frame ( uint64_t job, const char* format, const char* path, int32_t index, int32_t frames, double rate, const draw::canvas& frame, int32_t space, base::writer& note ) {
	export_session* session = export_session_find ( job );

	if ( !session ) {
		int32_t plugin = -1;
		int32_t part = -1;

		if ( !exporter_find ( format, plugin, part ) ) {
			note.add ( "No plugin exporter named " ).add ( format );

			return false;
		}

		session = &exports_now.sessions.emplace ( );
		session->job = job;
		session->plugin = plugin;
		session->part = part;
		session->out.sink = reinterpret_cast < void* > ( static_cast < uintptr_t > ( job ) );
		session->out.write = export_write;
		session->out.width = frame.width;
		session->out.height = frame.height;
		session->out.rate = rate;
		session->out.frames = frames;
		session->out.user = nullptr;

		if ( !host::stream_open ( session->disk, path ) ) {
			note.add ( "Could not create the file" );
			export_drop ( job );

			return false;
		}

		if ( !export_call ( *session, 0, nullptr, 0, note ) ) {
			export_drop ( job );
			host::remove_file ( path );

			return false;
		}

		session = export_session_find ( job );
	}

	base::list < uint8_t > bytes;
	base::list < float > floats;
	slate_image picture;

	draw::canvas_pack_space ( frame, space, bytes );
	floats.resize ( bytes.count ( ) );

	for ( int32_t i = 0; i < bytes.count ( ); i++ )
		floats [ i ] = static_cast < float > ( bytes [ i ] ) / 255.0f;

	picture.pixels = floats.data ( );
	picture.width = frame.width;
	picture.height = frame.height;

	if ( !export_call ( *session, 1, &picture, index, note ) ) {
		export_drop ( job );

		if ( index == 0 )
			host::remove_file ( path );

		return false;
	}

	return true;
}

bool plugins::export_finish ( uint64_t job, base::writer& note ) {
	export_session* session = export_session_find ( job );

	if ( !session ) {
		note.add ( "The plugin export was not started" );

		return false;
	}

	bool fine = export_call ( *session, 2, nullptr, 0, note );

	session = export_session_find ( job );

	if ( session && !host::stream_close ( session->disk ) && fine ) {
		note.add ( "Could not write the file" );
		fine = false;
	}

	export_drop ( job );

	return fine;
}

void plugins::export_drop ( uint64_t job ) {
	for ( int32_t i = 0; i < exports_now.sessions.count ( ); i++ ) {
		if ( exports_now.sessions [ i ].job != job )
			continue;

		host::stream_close ( exports_now.sessions [ i ].disk );
		exports_now.sessions.remove_at ( i );

		return;
	}
}