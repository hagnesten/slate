#include "plugins/plugin_movies/plugin_movies.h"
#include "plugins/plugin_guard/plugin_guard.h"
#include "plugins/plugin_effect/plugin_effect.h"
#include "base/math/math.h"

void plugins::movie_reading_call ( void* user ) {
	movie_reading* job = static_cast < movie_reading* > ( user );

	if ( job->step == 0 )
		job->answer = job->importer->probe ( &plugins_now.host, job->data, job->size );
	else if ( job->step == 1 )
		job->answer = job->importer->measure ( &plugins_now.host, job->data, job->size, &job->width, &job->height, &job->rate, &job->frames );
	else
		job->answer = job->importer->decode ( &plugins_now.host, job->data, job->size, job->index, &job->target );
}

bool plugins::movie_call ( int32_t plugin, int32_t part, movie_reading& job ) {
	plugin_record& record = plugins_now.loaded [ plugin ];
	uint32_t signal = 0;

	if ( !record.enabled || !record.table || part < 0 || part >= record.movie_importers )
		return false;

	job.importer = &record.table->movie_importers [ part ];
	job.answer = 0;
	plugins_now.pending_crash = 0;
	record.calls++;

	bool finished = guard_run ( movie_reading_call, &job, signal );

	if ( !finished || plugins_now.pending_crash ) {
		plugin_fail ( plugin, "movie importer", job.importer->name, finished ? plugins_now.pending_signal : signal );
		plugins_now.pending_crash = 0;

		return false;
	}

	return job.answer != 0;
}

bool plugins::movie_decode ( int32_t plugin, int32_t part, const uint8_t* data, int64_t size, int32_t index, int32_t width, int32_t height, media::picture& out ) {
	base::list < float > floats;
	movie_reading job;

	floats.resize ( width * height * 4 );

	for ( float& each : floats )
		each = 0.0f;

	job.data = data;
	job.size = size;
	job.step = 2;
	job.index = index;
	job.target.pixels = floats.data ( );
	job.target.width = width;
	job.target.height = height;

	if ( !movie_call ( plugin, part, job ) )
		return false;

	out.width = width;
	out.height = height;
	out.rgba.resize ( width * height * 4 );

	for ( int32_t i = 0; i < floats.count ( ); i++ )
		out.rgba [ i ] = static_cast < uint8_t > ( base::clamp ( floats [ i ], 0.0f, 1.0f ) * 255.0f + 0.5f );

	return true;
}

bool plugins::movie_try ( int32_t plugin, int32_t part, base::list < uint8_t >& file, media::film& into, bool& claimed ) {
	movie_reading job;
	media::picture first;

	claimed = false;
	job.data = file.data ( );
	job.size = file.count ( );
	job.step = 0;

	if ( !movie_call ( plugin, part, job ) )
		return false;

	claimed = true;
	job.step = 1;

	if ( !movie_call ( plugin, part, job ) )
		return false;

	if ( job.width < 1 || job.height < 1 || job.width > 16384 || job.height > 16384 || job.rate <= 0.0 || job.rate > 1000.0 || job.frames < 1 || job.frames > movie_frames_most )
		return false;

	if ( !movie_decode ( plugin, part, file.data ( ), file.count ( ), 0, job.width, job.height, first ) )
		return false;

	into = media::film { };
	into.width = job.width;
	into.height = job.height;
	into.rate = job.rate;
	into.plugin = plugin;
	into.plugin_part = part;
	into.frames.resize ( job.frames );
	into.file = static_cast < base::list < uint8_t >&& > ( file );

	return true;
}

bool plugins::plugin_import_movie ( base::list < uint8_t >& file, media::film& into ) {
	for ( int32_t p = 0; p < plugins_now.loaded.count ( ); p++ ) {
		plugin_record& record = plugins_now.loaded [ p ];

		for ( int32_t i = 0; record.enabled && record.table && i < record.movie_importers; i++ ) {
			bool claimed = false;

			if ( movie_try ( p, i, file, into, claimed ) )
				return true;

			if ( claimed )
				return false;
		}
	}

	return false;
}

bool plugins::plugin_movie_picture ( const media::film& from, int32_t index, media::picture& out ) {
	if ( from.plugin < 0 || from.plugin >= plugins_now.loaded.count ( ) || from.plugin_part < 0 || from.plugin_part >= plugins_now.loaded [ from.plugin ].movie_importers )
		return false;

	return movie_decode ( from.plugin, from.plugin_part, from.file.data ( ), from.file.count ( ), index, from.width, from.height, out );
}