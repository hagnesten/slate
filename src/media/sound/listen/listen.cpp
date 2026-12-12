#include "media/sound/listen/listen.h"
#include "base/math/math.h"

void media::listen_levels ( const sound& from, int32_t window, int32_t hop, base::list < float >& out ) {
	int32_t frames = sound_frames ( from );

	out.clear ( );

	if ( window < 1 || hop < 1 || from.channels < 1 )
		return;

	for ( int32_t first = 0; first + window <= frames; first += hop ) {
		double sum = 0.0;

		for ( int32_t i = 0; i < window; i++ ) {
			float mixed = 0.0f;

			for ( int32_t c = 0; c < from.channels; c++ )
				mixed += from.samples [ ( first + i ) * from.channels + c ];

			mixed /= static_cast < float > ( from.channels );
			sum += static_cast < double > ( mixed ) * mixed;
		}

		out.push ( base::root ( static_cast < float > ( sum / window ) ) );
	}
}

void media::speech_spans ( const sound& from, double gap, double shortest, base::list < span >& out ) {
	base::list < float > levels;
	int32_t window = base::most ( from.rate / 50, 1 );
	int32_t counts [ 101 ] = { };
	double each = static_cast < double > ( window ) / static_cast < double > ( base::most ( from.rate, 1 ) );
	float quiet = -100.0f;
	float loud = -100.0f;
	int32_t seen = 0;

	out.clear ( );
	listen_levels ( from, window, window, levels );

	if ( levels.empty ( ) )
		return;

	for ( float& level : levels ) {
		level = base::clamp ( sound_decibels ( level ), -100.0f, 0.0f );
		counts [ static_cast < int32_t > ( level + 100.0f ) ]++;
	}

	for ( int32_t bin = 0; bin <= 100; bin++ ) {
		int32_t before = seen;

		seen += counts [ bin ];

		if ( before * 10 < levels.count ( ) && seen * 10 >= levels.count ( ) )
			quiet = static_cast < float > ( bin ) - 100.0f;

		if ( before * 20 < levels.count ( ) * 19 && seen * 20 >= levels.count ( ) * 19 )
			loud = static_cast < float > ( bin ) - 100.0f;
	}

	if ( loud < -55.0f )
		return;

	float line = loud - quiet < 9.0f ? -55.0f : base::most ( quiet + ( loud - quiet ) * 0.4f, -55.0f );
	int32_t start = -1;
	int32_t last = -1;
	int32_t allowed = static_cast < int32_t > ( gap / each + 0.5 );

	for ( int32_t i = 0; i <= levels.count ( ); i++ ) {
		bool live = i < levels.count ( ) && levels [ i ] > line;

		if ( live && start < 0 )
			start = i;

		if ( live )
			last = i;

		if ( start >= 0 && ( i == levels.count ( ) || i - last > allowed ) ) {
			double begin = base::most ( static_cast < double > ( start ) * each - 0.06, 0.0 );
			double end = base::least ( static_cast < double > ( last + 1 ) * each + 0.08, sound_length ( from ) );

			if ( end - begin >= shortest ) {
				span& made = out.emplace ( );

				made.from = begin;
				made.to = end;
			}

			start = -1;
		}
	}

	for ( int32_t i = 0; i + 1 < out.count ( ); i++ )
		if ( out [ i ].to > out [ i + 1 ].from )
			out [ i ].to = out [ i + 1 ].from;
}

void media::beat_times ( const sound& from, double sensitivity, base::list < double >& out ) {
	base::list < float > levels;
	base::list < float > rise;
	int32_t hop = base::most ( from.rate / 100, 1 );
	double each = static_cast < double > ( hop ) / static_cast < double > ( base::most ( from.rate, 1 ) );
	float needed = 1.5f + static_cast < float > ( 100.0 - base::clamp ( sensitivity, 0.0, 100.0 ) ) * 0.05f;
	float top = 0.0f;
	int32_t before = -100;

	out.clear ( );
	listen_levels ( from, hop * 2, hop, levels );
	rise.resize ( levels.count ( ) );

	for ( int32_t i = 0; i < levels.count ( ); i++ ) {
		rise [ i ] = i > 0 ? base::most ( levels [ i ] - levels [ i - 1 ], 0.0f ) : 0.0f;
		top = base::most ( top, rise [ i ] );
	}

	if ( top < 0.002f )
		return;

	for ( int32_t i = 1; i < rise.count ( ); i++ ) {
		float around = 0.0f;
		int32_t counted = 0;
		bool peak = rise [ i ] > top * 0.08f;

		for ( int32_t k = base::most ( i - 40, 0 ); k < base::least ( i + 40, rise.count ( ) ); k++ ) {
			around += rise [ k ];
			counted++;
			peak = peak && ( base::absolute ( static_cast < float > ( k - i ) ) > 6.0f || rise [ k ] <= rise [ i ] );
		}

		if ( !peak || rise [ i ] < around / static_cast < float > ( counted ) * needed || i - before < 12 )
			continue;

		out.push ( static_cast < double > ( i ) * each );
		before = i;
	}
}