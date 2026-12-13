#include "media/sound/aac_sbr_bands/aac_sbr_bands.h"
#include "media/sound/aac_sbr_tables/aac_sbr_tables.h"
#include "base/math/math.h"

int32_t media::sbr_round_even ( float value ) {
	double whole = static_cast < double > ( static_cast < int64_t > ( value ) );
	double fraction = static_cast < double > ( value ) - whole;
	int64_t result = static_cast < int64_t > ( whole );

	if ( fraction > 0.5 || ( fraction == 0.5 && ( result & 1 ) ) )
		result++;
	else if ( fraction < -0.5 || ( fraction == -0.5 && ( result & 1 ) ) )
		result--;

	return static_cast < int32_t > ( result );
}

void media::sbr_sort ( int16_t* values, int32_t count ) {
	for ( int32_t i = 1; i < count; i++ ) {
		int16_t value = values [ i ];
		int32_t j = i - 1;

		while ( j >= 0 && values [ j ] > value ) {
			values [ j + 1 ] = values [ j ];
			j--;
		}

		values [ j + 1 ] = value;
	}
}

void media::sbr_turnoff ( sbr_state& sbr ) {
	sbr.start = false;
	sbr.ready = false;
	sbr.kx [ 1 ] = 32;
	sbr.m [ 1 ] = 0;
	sbr.data [ 0 ].e_a [ 1 ] = -1;
	sbr.data [ 1 ].e_a [ 1 ] = -1;
	sbr.spectrum = sbr_spectrum { };
}

void media::sbr_make_bands ( int16_t* bands, int32_t start, int32_t stop, int32_t count ) {
	float ratio = static_cast < float > ( stop ) / static_cast < float > ( start );
	float base = static_cast < float > ( base::power_wide ( static_cast < double > ( ratio ), static_cast < double > ( 1.0f / static_cast < float > ( count ) ) ) );
	float product = static_cast < float > ( start );
	int32_t previous = start;

	for ( int32_t k = 0; k < count - 1; k++ ) {
		product *= base;

		int32_t present = sbr_round_even ( product );

		bands [ k ] = static_cast < int16_t > ( present - previous );
		previous = present;
	}

	bands [ count - 1 ] = static_cast < int16_t > ( stop - previous );
}

bool media::sbr_master ( sbr_state& sbr ) {
	int32_t row = 0;

	switch ( sbr.sample_rate ) {
		case 16000:
			row = 0;
			break;
		case 22050:
			row = 1;
			break;
		case 24000:
			row = 2;
			break;
		case 32000:
			row = 3;
			break;
		case 44100:
		case 48000:
		case 64000:
			row = 4;
			break;
		case 88200:
		case 96000:
		case 128000:
		case 176400:
		case 192000:
			row = 5;
			break;
		default:
			return false;
	}

	const sbr_spectrum& spectrum = sbr.spectrum;
	uint32_t temp = sbr.sample_rate < 32000 ? 3000u : sbr.sample_rate < 64000 ? 4000u : 5000u;
	uint32_t rate = static_cast < uint32_t > ( sbr.sample_rate );
	int32_t start_min = static_cast < int32_t > ( ( ( temp << 7 ) + ( rate >> 1 ) ) / rate );
	int32_t stop_min = static_cast < int32_t > ( ( ( temp << 8 ) + ( rate >> 1 ) ) / rate );

	sbr.k [ 0 ] = start_min + sbr_start_offsets [ row * 16 + spectrum.start_freq ];

	if ( spectrum.stop_freq < 14 ) {
		int16_t stop_dk [ 13 ] = { };

		sbr.k [ 2 ] = stop_min;
		sbr_make_bands ( stop_dk, stop_min, 64, 13 );
		sbr_sort ( stop_dk, 13 );

		for ( int32_t k = 0; k < spectrum.stop_freq; k++ )
			sbr.k [ 2 ] += stop_dk [ k ];
	}
	else if ( spectrum.stop_freq == 14 )
		sbr.k [ 2 ] = 2 * sbr.k [ 0 ];
	else if ( spectrum.stop_freq == 15 )
		sbr.k [ 2 ] = 3 * sbr.k [ 0 ];
	else
		return false;

	sbr.k [ 2 ] = base::least ( 64, sbr.k [ 2 ] );

	int32_t max_subbands = sbr.sample_rate <= 32000 ? 48 : sbr.sample_rate == 44100 ? 35 : 32;

	if ( sbr.k [ 2 ] - sbr.k [ 0 ] > max_subbands )
		return false;

	if ( !spectrum.freq_scale ) {
		int32_t dk = spectrum.alter_scale + 1;

		sbr.n_master = ( ( sbr.k [ 2 ] - sbr.k [ 0 ] + ( dk & 2 ) ) >> dk ) << 1;

		if ( sbr.n_master <= 0 || spectrum.xover_band >= sbr.n_master )
			return false;

		for ( int32_t k = 1; k <= sbr.n_master; k++ )
			sbr.f_master [ k ] = static_cast < uint16_t > ( dk );

		int32_t difference = sbr.k [ 2 ] - sbr.k [ 0 ] - sbr.n_master * dk;

		if ( difference < 0 ) {
			sbr.f_master [ 1 ]--;
			sbr.f_master [ 2 ] = static_cast < uint16_t > ( sbr.f_master [ 2 ] - ( difference < -1 ? 1 : 0 ) );
		}
		else if ( difference )
			sbr.f_master [ sbr.n_master ]++;

		sbr.f_master [ 0 ] = static_cast < uint16_t > ( sbr.k [ 0 ] );

		for ( int32_t k = 1; k <= sbr.n_master; k++ )
			sbr.f_master [ k ] = static_cast < uint16_t > ( sbr.f_master [ k ] + sbr.f_master [ k - 1 ] );

		return true;
	}

	int32_t half_bands = 7 - spectrum.freq_scale;
	bool two_regions = 49 * sbr.k [ 2 ] > 110 * sbr.k [ 0 ];
	int16_t vk0 [ 49 ] = { };

	sbr.k [ 1 ] = two_regions ? 2 * sbr.k [ 0 ] : sbr.k [ 2 ];

	float ratio0 = static_cast < float > ( sbr.k [ 1 ] ) / static_cast < float > ( sbr.k [ 0 ] );
	float log0 = static_cast < float > ( base::logarithm_wide ( static_cast < double > ( ratio0 ) ) / 0.6931471805599453 );
	int32_t bands0 = sbr_round_even ( static_cast < float > ( half_bands ) * log0 ) * 2;

	if ( bands0 <= 0 )
		return false;

	sbr_make_bands ( vk0 + 1, sbr.k [ 0 ], sbr.k [ 1 ], bands0 );
	sbr_sort ( vk0 + 1, bands0 );

	int32_t vdk0_max = vk0 [ bands0 ];

	vk0 [ 0 ] = static_cast < int16_t > ( sbr.k [ 0 ] );

	for ( int32_t k = 1; k <= bands0; k++ ) {
		if ( vk0 [ k ] <= 0 )
			return false;

		vk0 [ k ] = static_cast < int16_t > ( vk0 [ k ] + vk0 [ k - 1 ] );
	}

	if ( two_regions ) {
		int16_t vk1 [ 49 ] = { };
		float warp = spectrum.alter_scale ? 0.76923076923076923077f : 1.0f;
		float ratio1 = static_cast < float > ( sbr.k [ 2 ] ) / static_cast < float > ( sbr.k [ 1 ] );
		float log1 = static_cast < float > ( base::logarithm_wide ( static_cast < double > ( ratio1 ) ) / 0.6931471805599453 );
		int32_t bands1 = sbr_round_even ( static_cast < float > ( half_bands ) * warp * log1 ) * 2;

		sbr_make_bands ( vk1 + 1, sbr.k [ 1 ], sbr.k [ 2 ], bands1 );

		int32_t vdk1_min = vk1 [ 1 ];

		for ( int32_t k = 2; k <= bands1; k++ )
			vdk1_min = base::least ( vdk1_min, static_cast < int32_t > ( vk1 [ k ] ) );

		if ( vdk1_min < vdk0_max ) {
			sbr_sort ( vk1 + 1, bands1 );

			int32_t change = base::least ( vdk0_max - vk1 [ 1 ], ( vk1 [ bands1 ] - vk1 [ 1 ] ) >> 1 );

			vk1 [ 1 ] = static_cast < int16_t > ( vk1 [ 1 ] + change );
			vk1 [ bands1 ] = static_cast < int16_t > ( vk1 [ bands1 ] - change );
		}

		sbr_sort ( vk1 + 1, bands1 );
		vk1 [ 0 ] = static_cast < int16_t > ( sbr.k [ 1 ] );

		for ( int32_t k = 1; k <= bands1; k++ ) {
			if ( vk1 [ k ] <= 0 )
				return false;

			vk1 [ k ] = static_cast < int16_t > ( vk1 [ k ] + vk1 [ k - 1 ] );
		}

		sbr.n_master = bands0 + bands1;

		if ( sbr.n_master <= 0 || spectrum.xover_band >= sbr.n_master )
			return false;

		for ( int32_t k = 0; k <= bands0; k++ )
			sbr.f_master [ k ] = static_cast < uint16_t > ( vk0 [ k ] );

		for ( int32_t k = 0; k < bands1; k++ )
			sbr.f_master [ bands0 + 1 + k ] = static_cast < uint16_t > ( vk1 [ k + 1 ] );
	}
	else {
		sbr.n_master = bands0;

		if ( sbr.n_master <= 0 || spectrum.xover_band >= sbr.n_master )
			return false;

		for ( int32_t k = 0; k <= bands0; k++ )
			sbr.f_master [ k ] = static_cast < uint16_t > ( vk0 [ k ] );
	}

	return true;
}

bool media::sbr_patches ( sbr_state& sbr ) {
	int32_t last_k = -1;
	int32_t last_msb = -1;
	int32_t sb = 0;
	int32_t msb = sbr.k [ 0 ];
	int32_t usb = sbr.kx [ 1 ];
	int32_t goal = ( ( 1000 << 11 ) + ( sbr.sample_rate >> 1 ) ) / sbr.sample_rate;
	int32_t k = 0;

	sbr.num_patches = 0;

	if ( goal < sbr.kx [ 1 ] + sbr.m [ 1 ] ) {
		while ( sbr.f_master [ k ] < goal )
			k++;
	}
	else
		k = sbr.n_master;

	do {
		int32_t odd = 0;

		if ( k == last_k && msb == last_msb )
			return false;

		last_k = k;
		last_msb = msb;

		for ( int32_t i = k; i == k || sb > ( sbr.k [ 0 ] - 1 + msb - odd ); i-- ) {
			sb = sbr.f_master [ i ];
			odd = ( sb + sbr.k [ 0 ] ) & 1;
		}

		if ( sbr.num_patches > 5 )
			return false;

		sbr.patch_count [ sbr.num_patches ] = static_cast < uint8_t > ( base::most ( sb - usb, 0 ) );
		sbr.patch_start [ sbr.num_patches ] = static_cast < uint8_t > ( sbr.k [ 0 ] - odd - sbr.patch_count [ sbr.num_patches ] );

		if ( sbr.patch_count [ sbr.num_patches ] > 0 ) {
			usb = sb;
			msb = sb;
			sbr.num_patches++;
		}
		else
			msb = sbr.kx [ 1 ];

		if ( sbr.f_master [ k ] - sb < 3 )
			k = sbr.n_master;
	} while ( sb != sbr.kx [ 1 ] + sbr.m [ 1 ] );

	if ( sbr.num_patches > 1 && sbr.patch_count [ sbr.num_patches - 1 ] < 3 )
		sbr.num_patches--;

	return true;
}

void media::sbr_limiter_table ( sbr_state& sbr ) {
	if ( sbr.limiter_bands <= 0 ) {
		sbr.f_lim [ 0 ] = sbr.f_low [ 0 ];
		sbr.f_lim [ 1 ] = sbr.f_low [ sbr.n [ 0 ] ];
		sbr.n_lim = 1;

		return;
	}

	const float warped [ 3 ] = { 1.32715174233856803909f, 1.18509277094158210129f, 1.11987160404675912501f };
	float per_octave = warped [ sbr.limiter_bands - 1 ];
	int16_t borders [ 7 ] = { };
	int16_t sorted [ 30 ] = { };

	borders [ 0 ] = static_cast < int16_t > ( sbr.kx [ 1 ] );

	for ( int32_t k = 1; k <= sbr.num_patches; k++ )
		borders [ k ] = static_cast < int16_t > ( borders [ k - 1 ] + sbr.patch_count [ k - 1 ] );

	for ( int32_t k = 0; k <= sbr.n [ 0 ]; k++ )
		sorted [ k ] = static_cast < int16_t > ( sbr.f_low [ k ] );

	for ( int32_t k = 1; k < sbr.num_patches; k++ )
		sorted [ sbr.n [ 0 ] + k ] = borders [ k ];

	sbr_sort ( sorted, sbr.num_patches + sbr.n [ 0 ] );

	for ( int32_t k = 0; k < 30; k++ )
		sbr.f_lim [ k ] = static_cast < uint16_t > ( sorted [ k ] );

	sbr.n_lim = sbr.n [ 0 ] + sbr.num_patches - 1;

	int32_t in = 1;
	int32_t out = 0;

	while ( out < sbr.n_lim ) {
		bool in_border = false;
		bool out_border = false;

		for ( int32_t i = 0; i <= sbr.num_patches; i++ ) {
			in_border = in_border || borders [ i ] == static_cast < int16_t > ( sbr.f_lim [ in ] );
			out_border = out_border || borders [ i ] == static_cast < int16_t > ( sbr.f_lim [ out ] );
		}

		if ( static_cast < float > ( sbr.f_lim [ in ] ) >= static_cast < float > ( sbr.f_lim [ out ] ) * per_octave )
			sbr.f_lim [ ++out ] = sbr.f_lim [ in++ ];
		else if ( sbr.f_lim [ in ] == sbr.f_lim [ out ] || !in_border ) {
			in++;
			sbr.n_lim--;
		}
		else if ( !out_border ) {
			sbr.f_lim [ out ] = sbr.f_lim [ in++ ];
			sbr.n_lim--;
		}
		else
			sbr.f_lim [ ++out ] = sbr.f_lim [ in++ ];
	}
}

bool media::sbr_derived ( sbr_state& sbr ) {
	sbr.n [ 1 ] = sbr.n_master - sbr.spectrum.xover_band;
	sbr.n [ 0 ] = ( sbr.n [ 1 ] + 1 ) >> 1;

	for ( int32_t k = 0; k <= sbr.n [ 1 ]; k++ )
		sbr.f_high [ k ] = sbr.f_master [ sbr.spectrum.xover_band + k ];

	sbr.m [ 1 ] = sbr.f_high [ sbr.n [ 1 ] ] - sbr.f_high [ 0 ];
	sbr.kx [ 1 ] = sbr.f_high [ 0 ];

	if ( sbr.kx [ 1 ] + sbr.m [ 1 ] > 64 || sbr.kx [ 1 ] > 32 )
		return false;

	sbr.f_low [ 0 ] = sbr.f_high [ 0 ];

	int32_t odd = sbr.n [ 1 ] & 1;

	for ( int32_t k = 1; k <= sbr.n [ 0 ]; k++ )
		sbr.f_low [ k ] = sbr.f_high [ 2 * k - odd ];

	float ratio = static_cast < float > ( sbr.k [ 2 ] ) / static_cast < float > ( sbr.kx [ 1 ] );
	float octaves = static_cast < float > ( base::logarithm_wide ( static_cast < double > ( ratio ) ) / 0.6931471805599453 );

	sbr.n_q = base::most ( 1, sbr_round_even ( static_cast < float > ( sbr.spectrum.noise_bands ) * octaves ) );

	if ( sbr.n_q > 5 ) {
		sbr.n_q = 1;

		return false;
	}

	sbr.f_noise [ 0 ] = sbr.f_low [ 0 ];

	int32_t temp = 0;

	for ( int32_t k = 1; k <= sbr.n_q; k++ ) {
		temp += ( sbr.n [ 0 ] - temp ) / ( sbr.n_q + 1 - k );
		sbr.f_noise [ k ] = sbr.f_low [ temp ];
	}

	if ( !sbr_patches ( sbr ) )
		return false;

	sbr_limiter_table ( sbr );
	sbr.data [ 0 ].index_noise = 0;
	sbr.data [ 1 ].index_noise = 0;

	return true;
}

void media::sbr_reset_tables ( sbr_state& sbr ) {
	if ( !sbr_master ( sbr ) || !sbr_derived ( sbr ) )
		sbr_turnoff ( sbr );
}