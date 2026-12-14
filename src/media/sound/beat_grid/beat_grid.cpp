#include "media/sound/beat_grid/beat_grid.h"
#include "base/fourier/fourier.h"
#include "base/math/math.h"

void media::beat_onsets_flatten ( base::list < float >& values ) {
	base::list < float > kept = values;
	float top = 0.0f;

	for ( int32_t i = 0; i < values.count ( ); i++ ) {
		float around = 0.0f;
		int32_t counted = 0;

		for ( int32_t k = base::most ( i - 8, 0 ); k < base::least ( i + 8, kept.count ( ) ); k++ ) {
			around += kept [ k ];
			counted++;
		}

		values [ i ] = base::most ( kept [ i ] - around / static_cast < float > ( base::most ( counted, 1 ) ), 0.0f );
		top = base::most ( top, values [ i ] );
	}

	for ( float& each : values )
		each = top > 0.0f ? each / top : 0.0f;
}

void media::beat_onsets_find ( const sound& from, beat_onsets& out ) {
	int32_t channels = base::most ( from.channels, 1 );
	int32_t frames = from.samples.count ( ) / channels;
	int32_t window = from.rate > 48000 ? 2048 : 1024;
	int32_t hop = window / 4;
	int32_t half = window / 2;
	int32_t low_top = base::most ( static_cast < int32_t > ( 150.0 * window / base::most ( from.rate, 1 ) ), 2 );
	base::list < float > shape;
	base::list < float > before;
	base::list < float > now;
	base::list < float > real;
	base::list < float > imaginary;

	out = beat_onsets { };
	out.step = static_cast < double > ( hop ) / static_cast < double > ( base::most ( from.rate, 1 ) );

	if ( frames < window * 2 )
		return;

	shape.resize ( window );
	before.resize ( half + 1 );
	now.resize ( half + 1 );
	real.resize ( window );
	imaginary.resize ( window );

	for ( int32_t i = 0; i < window; i++ )
		shape [ i ] = 0.5f - 0.5f * base::cosine ( 6.2831853f * static_cast < float > ( i ) / static_cast < float > ( window ) );

	for ( int32_t start = 0, index = 0; start + window <= frames; start += hop, index++ ) {
		for ( int32_t i = 0; i < window; i++ ) {
			float sum = 0.0f;

			for ( int32_t c = 0; c < channels; c++ )
				sum += from.samples [ ( start + i ) * channels + c ];

			real [ i ] = sum / static_cast < float > ( channels ) * shape [ i ];
			imaginary [ i ] = 0.0f;
		}

		base::fourier_transform ( real, imaginary );

		float full = 0.0f;
		float low = 0.0f;

		for ( int32_t b = 0; b <= half; b++ ) {
			now [ b ] = base::logarithm ( 1.0f + 10.0f * base::root ( real [ b ] * real [ b ] + imaginary [ b ] * imaginary [ b ] ) );

			if ( index == 0 )
				continue;

			float rise = base::most ( now [ b ] - before [ b ], 0.0f );

			full += rise;

			if ( b <= low_top )
				low += rise;
		}

		if ( index > 0 ) {
			out.full.push ( full );
			out.low.push ( low );
		}

		before = now;
	}

	beat_onsets_flatten ( out.full );
	beat_onsets_flatten ( out.low );
	out.both.resize ( out.full.count ( ) );

	for ( int32_t i = 0; i < out.full.count ( ); i++ )
		out.both [ i ] = out.full [ i ] + out.low [ i ];
}

float media::beat_onsets_at ( const base::list < float >& values, double step, double time, double reach ) {
	int32_t middle = static_cast < int32_t > ( time / step + 0.5 );
	int32_t span = static_cast < int32_t > ( reach / step + 0.5 );
	float best = 0.0f;

	for ( int32_t i = base::most ( middle - span, 0 ); i <= middle + span && i < values.count ( ); i++ )
		best = base::most ( best, values [ i ] );

	return best;
}

float media::beat_grid_score ( const base::list < float >& envelope, double period, double phase ) {
	float sum = 0.0f;
	int32_t counted = 0;

	for ( double at = phase; at < static_cast < double > ( envelope.count ( ) - 1 ); at += period ) {
		sum += envelope [ static_cast < int32_t > ( at + 0.5 ) ];
		counted++;
	}

	return counted > 0 ? sum / static_cast < float > ( counted ) : 0.0f;
}

void media::beat_grid_search ( const beat_onsets& onsets, double slowest, double fastest, double step, double& tempo, double& phase, float& score ) {
	score = -1.0f;

	for ( double bpm = slowest; bpm <= fastest + step * 0.5; bpm += step ) {
		double period = 60.0 / bpm / onsets.step;

		for ( int32_t k = 0; k < beat_grid_phases; k++ ) {
			double at = period * static_cast < double > ( k ) / static_cast < double > ( beat_grid_phases );
			float each = beat_grid_score ( onsets.both, period, at );

			if ( each <= score )
				continue;

			score = each;
			tempo = bpm;
			phase = at;
		}
	}
}

void media::beat_grid_fit ( const beat_onsets& onsets, double& period, double& phase ) {
	double weight = 0.0;
	double sum_k = 0.0;
	double sum_t = 0.0;
	double sum_kk = 0.0;
	double sum_kt = 0.0;
	int32_t points = 0;
	int32_t reach = base::most ( static_cast < int32_t > ( period * 0.12 ), 1 );

	for ( int32_t k = 0; phase + period * k < static_cast < double > ( onsets.both.count ( ) - 1 ); k++ ) {
		int32_t center = static_cast < int32_t > ( phase + period * k + 0.5 );
		int32_t peak = -1;
		float best = 0.0f;

		for ( int32_t i = base::most ( center - reach, 1 ); i <= center + reach && i < onsets.both.count ( ) - 1; i++ ) {
			if ( onsets.both [ i ] <= best )
				continue;

			best = onsets.both [ i ];
			peak = i;
		}

		if ( peak < 0 || best < 0.5f )
			continue;

		float left = onsets.both [ peak - 1 ];
		float right = onsets.both [ peak + 1 ];
		float bend = left - 2.0f * best + right;
		double exact = static_cast < double > ( peak ) + ( bend < 0.0f ? static_cast < double > ( 0.5f * ( left - right ) / bend ) : 0.0 );
		double w = static_cast < double > ( best );

		weight += w;
		sum_k += w * k;
		sum_t += w * exact;
		sum_kk += w * k * k;
		sum_kt += w * k * exact;
		points++;
	}

	double spread = weight * sum_kk - sum_k * sum_k;

	if ( points < 4 || spread <= 0.0 )
		return;

	double slope = ( weight * sum_kt - sum_k * sum_t ) / spread;

	if ( base::absolute ( static_cast < float > ( slope / period - 1.0 ) ) > 0.02f )
		return;

	period = slope;
	phase = ( sum_t - slope * sum_k ) / weight;
}

bool media::beat_grid_find ( const sound& from, beat_grid& out ) {
	beat_onsets onsets;
	double tempo = 0.0;
	double phase = 0.0;
	float score = 0.0f;
	float mean = 0.0f;

	out = beat_grid { };
	beat_onsets_find ( from, onsets );

	if ( onsets.both.count ( ) < 64 )
		return false;

	for ( float each : onsets.both )
		mean += each;

	mean /= static_cast < float > ( onsets.both.count ( ) );

	if ( mean <= 0.0f )
		return false;

	beat_grid_search ( onsets, beat_grid_slowest, beat_grid_fastest, 0.1, tempo, phase, score );

	double other_tempo = 0.0;
	double other_phase = 0.0;
	float other_score = 0.0f;

	if ( tempo < 75.0 ) {
		beat_grid_search ( onsets, tempo * 2.0 - 0.3, tempo * 2.0 + 0.3, 0.05, other_tempo, other_phase, other_score );

		if ( other_score >= score * 0.85f ) {
			tempo = other_tempo;
			phase = other_phase;
			score = other_score;
		}
	} else if ( tempo > 160.0 ) {
		beat_grid_search ( onsets, tempo * 0.5 - 0.15, tempo * 0.5 + 0.15, 0.05, other_tempo, other_phase, other_score );

		if ( other_score >= score * 0.85f ) {
			tempo = other_tempo;
			phase = other_phase;
			score = other_score;
		}
	}

	double period = 60.0 / tempo / onsets.step;

	beat_grid_fit ( onsets, period, phase );

	double duration = static_cast < double > ( from.samples.count ( ) / base::most ( from.channels, 1 ) ) / static_cast < double > ( base::most ( from.rate, 1 ) );
	double offset = static_cast < double > ( beat_grid_latency ) / static_cast < double > ( base::most ( from.rate, 1 ) ) * ( from.rate > 48000 ? 2.0 : 1.0 );

	out.beat = period * onsets.step;
	out.tempo = 60.0 / out.beat;
	out.first = phase * onsets.step + onsets.step + offset;
	out.confidence = score / mean;

	while ( out.first - out.beat >= -0.0005 )
		out.first -= out.beat;

	while ( out.first < -0.0005 )
		out.first += out.beat;

	float kicks [ 4 ] = { };
	float top = 0.0f;

	for ( double at = out.first; at < duration; at += out.beat ) {
		float hit = beat_onsets_at ( onsets.both, onsets.step, at - onsets.step - offset, 0.03 );

		kicks [ out.beats.count ( ) % 4 ] += beat_onsets_at ( onsets.low, onsets.step, at - onsets.step - offset, 0.03 );
		out.beats.push ( at );
		out.strength.push ( hit );
		top = base::most ( top, hit );
	}

	for ( float& each : out.strength )
		each = top > 0.0f ? each / top : 0.0f;

	for ( int32_t i = 1; i < 4; i++ )
		if ( kicks [ i ] > kicks [ out.downbeat ] * 1.1f )
			out.downbeat = i;

	return out.beats.count ( ) >= 2;
}

double media::beat_grid_time ( const beat_grid& grid, double index ) {
	return grid.first + index * grid.beat;
}

double media::beat_grid_snap ( const beat_grid& grid, double time, int32_t division ) {
	if ( grid.beat <= 0.0 )
		return time;

	double step = grid.beat / static_cast < double > ( base::most ( division, 1 ) );
	double count = static_cast < double > ( base::round ( static_cast < float > ( ( time - grid.first ) / step ) ) );

	return grid.first + count * step;
}

void media::beat_grid_accents ( const sound& from, const beat_grid& grid, int32_t count, base::list < beat_accent >& out ) {
	beat_onsets onsets;
	base::list < beat_accent > all;
	double offset = static_cast < double > ( beat_grid_latency ) / static_cast < double > ( base::most ( from.rate, 1 ) ) * ( from.rate > 48000 ? 2.0 : 1.0 );
	double duration = static_cast < double > ( from.samples.count ( ) / base::most ( from.channels, 1 ) ) / static_cast < double > ( base::most ( from.rate, 1 ) );

	out.clear ( );
	beat_onsets_find ( from, onsets );

	if ( grid.beat <= 0.0 || onsets.both.empty ( ) )
		return;

	double step = grid.beat / 4.0;
	int32_t index = 0;

	for ( double at = grid.first; at < duration - 0.02; at += step, index++ ) {
		beat_accent& made = all.emplace ( );

		made.time = at;
		made.beat = index / 4;
		made.sixteenth = index % 16;
		made.low = beat_onsets_at ( onsets.low, onsets.step, at - onsets.step - offset, 0.03 );
		made.full = beat_onsets_at ( onsets.full, onsets.step, at - onsets.step - offset, 0.03 );
	}

	for ( int32_t i = 0; i < all.count ( ); i++ ) {
		float near [ 17 ] = { };
		int32_t counted = 0;

		for ( int32_t k = base::most ( i - 8, 0 ); k <= base::least ( i + 8, all.count ( ) - 1 ); k++ ) {
			float value = 1.6f * all [ k ].low + all [ k ].full;
			int32_t place = counted++;

			while ( place > 0 && near [ place - 1 ] > value ) {
				near [ place ] = near [ place - 1 ];
				place--;
			}

			near [ place ] = value;
		}

		all [ i ].accent = 1.6f * all [ i ].low + all [ i ].full - near [ counted / 2 ];
	}

	while ( out.count ( ) < count ) {
		int32_t best = -1;

		for ( int32_t i = 0; i < all.count ( ); i++ ) {
			bool crowded = false;

			for ( const beat_accent& kept : out )
				crowded = crowded || base::absolute ( static_cast < float > ( kept.time - all [ i ].time ) ) < static_cast < float > ( grid.beat * 0.9 );

			if ( !crowded && all [ i ].accent > 0.0f && ( best < 0 || all [ i ].accent > all [ best ].accent ) )
				best = i;
		}

		if ( best < 0 )
			break;

		out.push ( all [ best ] );
	}

	for ( int32_t i = 1; i < out.count ( ); i++ )
		for ( int32_t k = i; k > 0 && out [ k - 1 ].time > out [ k ].time; k-- ) {
			beat_accent swap = out [ k ];

			out [ k ] = out [ k - 1 ];
			out [ k - 1 ] = swap;
		}
}