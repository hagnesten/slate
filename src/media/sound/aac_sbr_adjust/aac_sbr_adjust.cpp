#include "media/sound/aac_sbr_adjust/aac_sbr_adjust.h"
#include "media/sound/aac_sbr_bands/aac_sbr_bands.h"
#include "media/sound/aac_sbr_tables/aac_sbr_tables.h"
#include "base/math/math.h"

float media::sbr_power_of_two ( int32_t exponent ) {
	if ( exponent >= -126 && exponent <= 127 ) {
		uint32_t bits = static_cast < uint32_t > ( exponent + 127 ) << 23;
		float value = 0.0f;

		__builtin_memcpy ( &value, &bits, 4 );

		return value;
	}

	if ( exponent > 127 )
		return __builtin_inff ( );

	if ( exponent > -150 ) {
		uint32_t bits = 1u << ( exponent + 149 );
		float value = 0.0f;

		__builtin_memcpy ( &value, &bits, 4 );

		return value;
	}

	return 0.0f;
}

void media::sbr_dequant ( sbr_state& sbr, int32_t element ) {
	const double root_two [ 2 ] = { 1.0, 1.4142135623730951 };

	if ( element == 1 && sbr.coupling ) {
		sbr_channel& left = sbr.data [ 0 ];
		sbr_channel& right = sbr.data [ 1 ];
		int32_t pan = left.amp_res ? 12 : 24;

		for ( int32_t e = 1; e <= left.num_env; e++ )
			for ( int32_t k = 0; k < sbr.n [ left.freq_res [ e ] ]; k++ ) {
				float first = 0.0f;
				float second = 0.0f;

				if ( left.amp_res ) {
					first = sbr_power_of_two ( left.env_q [ e ] [ k ] + 7 );
					second = sbr_power_of_two ( pan - right.env_q [ e ] [ k ] );
				}
				else {
					first = static_cast < float > ( sbr_power_of_two ( ( left.env_q [ e ] [ k ] >> 1 ) + 7 ) * root_two [ left.env_q [ e ] [ k ] & 1 ] );
					second = static_cast < float > ( sbr_power_of_two ( ( pan - right.env_q [ e ] [ k ] ) >> 1 ) * root_two [ ( pan - right.env_q [ e ] [ k ] ) & 1 ] );
				}

				if ( first > 1e20f )
					first = 1.0f;

				float factor = first / ( 1.0f + second );

				left.env [ e ] [ k ] = factor;
				right.env [ e ] [ k ] = factor * second;
			}

		for ( int32_t e = 1; e <= left.num_noise; e++ )
			for ( int32_t k = 0; k < sbr.n_q; k++ ) {
				float first = sbr_power_of_two ( 6 - left.noise_q [ e ] [ k ] + 1 );
				float second = sbr_power_of_two ( 12 - right.noise_q [ e ] [ k ] );
				float factor = first / ( 1.0f + second );

				left.noise [ e ] [ k ] = factor;
				right.noise [ e ] [ k ] = factor * second;
			}

		return;
	}

	for ( int32_t c = 0; c < ( element == 1 ? 2 : 1 ); c++ ) {
		sbr_channel& channel = sbr.data [ c ];

		for ( int32_t e = 1; e <= channel.num_env; e++ )
			for ( int32_t k = 0; k < sbr.n [ channel.freq_res [ e ] ]; k++ ) {
				if ( channel.amp_res )
					channel.env [ e ] [ k ] = sbr_power_of_two ( channel.env_q [ e ] [ k ] + 6 );
				else
					channel.env [ e ] [ k ] = static_cast < float > ( sbr_power_of_two ( ( channel.env_q [ e ] [ k ] >> 1 ) + 6 ) * root_two [ channel.env_q [ e ] [ k ] & 1 ] );

				if ( channel.env [ e ] [ k ] > 1e20f )
					channel.env [ e ] [ k ] = 1.0f;
			}

		for ( int32_t e = 1; e <= channel.num_noise; e++ )
			for ( int32_t k = 0; k < sbr.n_q; k++ )
				channel.noise [ e ] [ k ] = sbr_power_of_two ( 6 - channel.noise_q [ e ] [ k ] );
	}
}

void media::sbr_autocorrelate ( const float x [ 40 ] [ 2 ], float phi [ 3 ] [ 2 ] [ 2 ] ) {
	float real2 = x [ 0 ] [ 0 ] * x [ 2 ] [ 0 ] + x [ 0 ] [ 1 ] * x [ 2 ] [ 1 ];
	float imag2 = x [ 0 ] [ 0 ] * x [ 2 ] [ 1 ] - x [ 0 ] [ 1 ] * x [ 2 ] [ 0 ];
	float real1 = 0.0f;
	float imag1 = 0.0f;
	float real0 = 0.0f;

	for ( int32_t i = 1; i < 38; i++ ) {
		real0 += x [ i ] [ 0 ] * x [ i ] [ 0 ] + x [ i ] [ 1 ] * x [ i ] [ 1 ];
		real1 += x [ i ] [ 0 ] * x [ i + 1 ] [ 0 ] + x [ i ] [ 1 ] * x [ i + 1 ] [ 1 ];
		imag1 += x [ i ] [ 0 ] * x [ i + 1 ] [ 1 ] - x [ i ] [ 1 ] * x [ i + 1 ] [ 0 ];
		real2 += x [ i ] [ 0 ] * x [ i + 2 ] [ 0 ] + x [ i ] [ 1 ] * x [ i + 2 ] [ 1 ];
		imag2 += x [ i ] [ 0 ] * x [ i + 2 ] [ 1 ] - x [ i ] [ 1 ] * x [ i + 2 ] [ 0 ];
	}

	phi [ 0 ] [ 1 ] [ 0 ] = real2;
	phi [ 0 ] [ 1 ] [ 1 ] = imag2;
	phi [ 2 ] [ 1 ] [ 0 ] = real0 + x [ 0 ] [ 0 ] * x [ 0 ] [ 0 ] + x [ 0 ] [ 1 ] * x [ 0 ] [ 1 ];
	phi [ 1 ] [ 0 ] [ 0 ] = real0 + x [ 38 ] [ 0 ] * x [ 38 ] [ 0 ] + x [ 38 ] [ 1 ] * x [ 38 ] [ 1 ];
	phi [ 1 ] [ 1 ] [ 0 ] = real1 + x [ 0 ] [ 0 ] * x [ 1 ] [ 0 ] + x [ 0 ] [ 1 ] * x [ 1 ] [ 1 ];
	phi [ 1 ] [ 1 ] [ 1 ] = imag1 + x [ 0 ] [ 0 ] * x [ 1 ] [ 1 ] - x [ 0 ] [ 1 ] * x [ 1 ] [ 0 ];
	phi [ 0 ] [ 0 ] [ 0 ] = real1 + x [ 38 ] [ 0 ] * x [ 39 ] [ 0 ] + x [ 38 ] [ 1 ] * x [ 39 ] [ 1 ];
	phi [ 0 ] [ 0 ] [ 1 ] = imag1 + x [ 38 ] [ 0 ] * x [ 39 ] [ 1 ] - x [ 38 ] [ 1 ] * x [ 39 ] [ 0 ];
}

void media::sbr_inverse_filter ( sbr_state& sbr ) {
	for ( int32_t k = 0; k < sbr.k [ 0 ]; k++ ) {
		float phi [ 3 ] [ 2 ] [ 2 ] = { };
		float* a0 = sbr.alpha0 [ k ];
		float* a1 = sbr.alpha1 [ k ];

		sbr_autocorrelate ( sbr.x_low [ k ], phi );

		float dk = phi [ 2 ] [ 1 ] [ 0 ] * phi [ 1 ] [ 0 ] [ 0 ] - ( phi [ 1 ] [ 1 ] [ 0 ] * phi [ 1 ] [ 1 ] [ 0 ] + phi [ 1 ] [ 1 ] [ 1 ] * phi [ 1 ] [ 1 ] [ 1 ] ) / 1.000001f;

		if ( dk == 0.0f ) {
			a1 [ 0 ] = 0.0f;
			a1 [ 1 ] = 0.0f;
		}
		else {
			float real = phi [ 0 ] [ 0 ] [ 0 ] * phi [ 1 ] [ 1 ] [ 0 ] - phi [ 0 ] [ 0 ] [ 1 ] * phi [ 1 ] [ 1 ] [ 1 ] - phi [ 0 ] [ 1 ] [ 0 ] * phi [ 1 ] [ 0 ] [ 0 ];
			float imag = phi [ 0 ] [ 0 ] [ 0 ] * phi [ 1 ] [ 1 ] [ 1 ] + phi [ 0 ] [ 0 ] [ 1 ] * phi [ 1 ] [ 1 ] [ 0 ] - phi [ 0 ] [ 1 ] [ 1 ] * phi [ 1 ] [ 0 ] [ 0 ];

			a1 [ 0 ] = real / dk;
			a1 [ 1 ] = imag / dk;
		}

		if ( phi [ 1 ] [ 0 ] [ 0 ] == 0.0f ) {
			a0 [ 0 ] = 0.0f;
			a0 [ 1 ] = 0.0f;
		}
		else {
			float real = phi [ 0 ] [ 0 ] [ 0 ] + a1 [ 0 ] * phi [ 1 ] [ 1 ] [ 0 ] + a1 [ 1 ] * phi [ 1 ] [ 1 ] [ 1 ];
			float imag = phi [ 0 ] [ 0 ] [ 1 ] + a1 [ 1 ] * phi [ 1 ] [ 1 ] [ 0 ] - a1 [ 0 ] * phi [ 1 ] [ 1 ] [ 1 ];

			a0 [ 0 ] = -real / phi [ 1 ] [ 0 ] [ 0 ];
			a0 [ 1 ] = -imag / phi [ 1 ] [ 0 ] [ 0 ];
		}

		if ( a1 [ 0 ] * a1 [ 0 ] + a1 [ 1 ] * a1 [ 1 ] >= 16.0f || a0 [ 0 ] * a0 [ 0 ] + a0 [ 1 ] * a0 [ 1 ] >= 16.0f ) {
			a1 [ 0 ] = 0.0f;
			a1 [ 1 ] = 0.0f;
			a0 [ 0 ] = 0.0f;
			a0 [ 1 ] = 0.0f;
		}
	}
}

void media::sbr_chirp ( const sbr_state& sbr, sbr_channel& channel ) {
	const float table [ 4 ] = { 0.0f, 0.75f, 0.9f, 0.98f };

	for ( int32_t i = 0; i < sbr.n_q; i++ ) {
		float fresh = channel.invf_mode [ 0 ] [ i ] + channel.invf_mode [ 1 ] [ i ] == 1 ? 0.6f : table [ channel.invf_mode [ 0 ] [ i ] ];

		if ( fresh < channel.bw [ i ] )
			fresh = 0.75f * fresh + 0.25f * channel.bw [ i ];
		else
			fresh = 0.90625f * fresh + 0.09375f * channel.bw [ i ];

		channel.bw [ i ] = fresh < 0.015625f ? 0.0f : fresh;
	}
}

void media::sbr_low_generate ( sbr_state& sbr, const float w [ 2 ] [ 32 ] [ 32 ] [ 2 ], int32_t buffer ) {
	for ( int32_t k = 0; k < 32; k++ )
		for ( int32_t i = 0; i < 40; i++ ) {
			sbr.x_low [ k ] [ i ] [ 0 ] = 0.0f;
			sbr.x_low [ k ] [ i ] [ 1 ] = 0.0f;
		}

	for ( int32_t k = 0; k < sbr.kx [ 1 ]; k++ )
		for ( int32_t i = 8; i < 40; i++ ) {
			sbr.x_low [ k ] [ i ] [ 0 ] = w [ buffer ] [ i - 8 ] [ k ] [ 0 ];
			sbr.x_low [ k ] [ i ] [ 1 ] = w [ buffer ] [ i - 8 ] [ k ] [ 1 ];
		}

	buffer = 1 - buffer;

	for ( int32_t k = 0; k < sbr.kx [ 0 ]; k++ )
		for ( int32_t i = 0; i < 8; i++ ) {
			sbr.x_low [ k ] [ i ] [ 0 ] = w [ buffer ] [ i + 24 ] [ k ] [ 0 ];
			sbr.x_low [ k ] [ i ] [ 1 ] = w [ buffer ] [ i + 24 ] [ k ] [ 1 ];
		}
}

bool media::sbr_high_generate ( sbr_state& sbr, const sbr_channel& channel ) {
	int32_t g = 0;
	int32_t k = sbr.kx [ 1 ];

	for ( int32_t j = 0; j < sbr.num_patches; j++ )
		for ( int32_t x = 0; x < sbr.patch_count [ j ]; x++, k++ ) {
			int32_t p = sbr.patch_start [ j ] + x;

			while ( g <= sbr.n_q && k >= sbr.f_noise [ g ] )
				g++;

			g--;

			if ( g < 0 )
				return false;

			float bw = channel.bw [ g ];
			float alpha [ 4 ] = { sbr.alpha1 [ p ] [ 0 ] * bw * bw, sbr.alpha1 [ p ] [ 1 ] * bw * bw, sbr.alpha0 [ p ] [ 0 ] * bw, sbr.alpha0 [ p ] [ 1 ] * bw };
			float ( *high ) [ 2 ] = sbr.x_high [ k ] + 2;
			const float ( *low ) [ 2 ] = sbr.x_low [ p ] + 2;

			for ( int32_t i = 2 * channel.t_env [ 0 ]; i < 2 * channel.t_env [ channel.num_env ]; i++ ) {
				high [ i ] [ 0 ] = low [ i - 2 ] [ 0 ] * alpha [ 0 ] - low [ i - 2 ] [ 1 ] * alpha [ 1 ] + low [ i - 1 ] [ 0 ] * alpha [ 2 ] - low [ i - 1 ] [ 1 ] * alpha [ 3 ] + low [ i ] [ 0 ];
				high [ i ] [ 1 ] = low [ i - 2 ] [ 1 ] * alpha [ 0 ] + low [ i - 2 ] [ 0 ] * alpha [ 1 ] + low [ i - 1 ] [ 1 ] * alpha [ 2 ] + low [ i - 1 ] [ 0 ] * alpha [ 3 ] + low [ i ] [ 1 ];
			}
		}

	for ( ; k < sbr.m [ 1 ] + sbr.kx [ 1 ]; k++ )
		for ( int32_t i = 0; i < 40; i++ ) {
			sbr.x_high [ k ] [ i ] [ 0 ] = 0.0f;
			sbr.x_high [ k ] [ i ] [ 1 ] = 0.0f;
		}

	return true;
}

void media::sbr_build_x ( sbr_state& sbr, float x [ 2 ] [ 38 ] [ 64 ], const float y0 [ 38 ] [ 64 ] [ 2 ], const float y1 [ 38 ] [ 64 ] [ 2 ], int32_t index ) {
	int32_t temp = base::most ( 2 * sbr.data [ index ].t_env_old - 32, 0 );

	for ( int32_t p = 0; p < 2; p++ )
		for ( int32_t i = 0; i < 38; i++ )
			for ( int32_t k = 0; k < 64; k++ )
				x [ p ] [ i ] [ k ] = 0.0f;

	int32_t k = 0;

	for ( ; k < sbr.kx [ 0 ]; k++ )
		for ( int32_t i = 0; i < temp; i++ ) {
			x [ 0 ] [ i ] [ k ] = sbr.x_low [ k ] [ i + 2 ] [ 0 ];
			x [ 1 ] [ i ] [ k ] = sbr.x_low [ k ] [ i + 2 ] [ 1 ];
		}

	for ( ; k < sbr.kx [ 0 ] + sbr.m [ 0 ]; k++ )
		for ( int32_t i = 0; i < temp; i++ ) {
			x [ 0 ] [ i ] [ k ] = y0 [ i + 32 ] [ k ] [ 0 ];
			x [ 1 ] [ i ] [ k ] = y0 [ i + 32 ] [ k ] [ 1 ];
		}

	for ( k = 0; k < sbr.kx [ 1 ]; k++ )
		for ( int32_t i = temp; i < 38; i++ ) {
			x [ 0 ] [ i ] [ k ] = sbr.x_low [ k ] [ i + 2 ] [ 0 ];
			x [ 1 ] [ i ] [ k ] = sbr.x_low [ k ] [ i + 2 ] [ 1 ];
		}

	for ( ; k < sbr.kx [ 1 ] + sbr.m [ 1 ]; k++ )
		for ( int32_t i = temp; i < 32; i++ ) {
			x [ 0 ] [ i ] [ k ] = y1 [ i ] [ k ] [ 0 ];
			x [ 1 ] [ i ] [ k ] = y1 [ i ] [ k ] [ 1 ];
		}
}

bool media::sbr_mapping ( sbr_state& sbr, sbr_channel& channel ) {
	for ( int32_t e = 1; e < 8; e++ )
		for ( int32_t m = 0; m < 48; m++ )
			channel.s_indexmapped [ e ] [ m ] = 0;

	int32_t kx = sbr.kx [ 1 ];

	for ( int32_t e = 0; e < channel.num_env; e++ ) {
		int32_t resolution = channel.freq_res [ e + 1 ];
		int32_t limit = sbr.n [ resolution ];
		const uint16_t* table = resolution ? sbr.f_high : sbr.f_low;

		if ( kx != table [ 0 ] ) {
			sbr_turnoff ( sbr );

			return false;
		}

		for ( int32_t i = 0; i < limit; i++ )
			for ( int32_t m = table [ i ]; m < table [ i + 1 ]; m++ )
				sbr.e_origmapped [ e ] [ m - kx ] = channel.env [ e + 1 ] [ i ];

		int32_t k = ( channel.num_noise > 1 && channel.t_env [ e ] >= channel.t_q [ 1 ] ) ? 1 : 0;

		for ( int32_t i = 0; i < sbr.n_q; i++ )
			for ( int32_t m = sbr.f_noise [ i ]; m < sbr.f_noise [ i + 1 ]; m++ )
				sbr.q_mapped [ e ] [ m - kx ] = channel.noise [ k + 1 ] [ i ];

		for ( int32_t i = 0; i < sbr.n [ 1 ]; i++ )
			if ( channel.add_harmonic_flag ) {
				int32_t middle = ( sbr.f_high [ i ] + sbr.f_high [ i + 1 ] ) >> 1;
				bool active = e >= channel.e_a [ 1 ] || channel.s_indexmapped [ 0 ] [ middle - kx ] == 1;

				channel.s_indexmapped [ e + 1 ] [ middle - kx ] = static_cast < uint8_t > ( channel.add_harmonic [ i ] * ( active ? 1 : 0 ) );
			}

		for ( int32_t i = 0; i < limit; i++ ) {
			uint8_t present = 0;

			for ( int32_t m = table [ i ]; m < table [ i + 1 ]; m++ )
				if ( channel.s_indexmapped [ e + 1 ] [ m - kx ] ) {
					present = 1;
					break;
				}

			for ( int32_t m = table [ i ]; m < table [ i + 1 ]; m++ )
				sbr.s_mapped [ e ] [ m - kx ] = present;
		}
	}

	for ( int32_t m = 0; m < 48; m++ )
		channel.s_indexmapped [ 0 ] [ m ] = channel.s_indexmapped [ channel.num_env ] [ m ];

	return true;
}

void media::sbr_estimate ( sbr_state& sbr, const sbr_channel& channel ) {
	int32_t kx = sbr.kx [ 1 ];

	for ( int32_t e = 0; e < channel.num_env; e++ ) {
		int32_t low = channel.t_env [ e ] * 2 + 2;
		int32_t high = channel.t_env [ e + 1 ] * 2 + 2;

		if ( low >= 40 )
			return;

		if ( sbr.interpol_freq ) {
			float reciprocal = 0.5f / static_cast < float > ( channel.t_env [ e + 1 ] - channel.t_env [ e ] );

			for ( int32_t m = 0; m < sbr.m [ 1 ]; m++ ) {
				const float ( *row ) [ 2 ] = sbr.x_high [ m + kx ] + low;
				float sum0 = 0.0f;
				float sum1 = 0.0f;

				for ( int32_t i = 0; i < high - low; i += 2 ) {
					sum0 += row [ i ] [ 0 ] * row [ i ] [ 0 ];
					sum1 += row [ i ] [ 1 ] * row [ i ] [ 1 ];
					sum0 += row [ i + 1 ] [ 0 ] * row [ i + 1 ] [ 0 ];
					sum1 += row [ i + 1 ] [ 1 ] * row [ i + 1 ] [ 1 ];
				}

				sbr.e_curr [ e ] [ m ] = ( sum0 + sum1 ) * reciprocal;
			}
		}
		else {
			int32_t size = 2 * ( channel.t_env [ e + 1 ] - channel.t_env [ e ] );
			const uint16_t* table = channel.freq_res [ e + 1 ] ? sbr.f_high : sbr.f_low;

			for ( int32_t p = 0; p < sbr.n [ channel.freq_res [ e + 1 ] ]; p++ ) {
				float sum = 0.0f;
				int32_t den = size * ( table [ p + 1 ] - table [ p ] );

				for ( int32_t k = table [ p ]; k < table [ p + 1 ]; k++ ) {
					const float ( *row ) [ 2 ] = sbr.x_high [ k ] + low;
					float sum0 = 0.0f;
					float sum1 = 0.0f;

					for ( int32_t i = 0; i < high - low; i += 2 ) {
						sum0 += row [ i ] [ 0 ] * row [ i ] [ 0 ];
						sum1 += row [ i ] [ 1 ] * row [ i ] [ 1 ];
						sum0 += row [ i + 1 ] [ 0 ] * row [ i + 1 ] [ 0 ];
						sum1 += row [ i + 1 ] [ 1 ] * row [ i + 1 ] [ 1 ];
					}

					sum += sum0 + sum1;
				}

				sum /= static_cast < float > ( den );

				for ( int32_t k = table [ p ]; k < table [ p + 1 ]; k++ )
					sbr.e_curr [ e ] [ k - kx ] = sum;
			}
		}
	}
}

void media::sbr_gains ( sbr_state& sbr, const sbr_channel& channel ) {
	const float limits [ 4 ] = { 0.70795f, 1.0f, 1.41254f, 10000000000.0f };
	float epsilon = 1.1920928955078125e-07f;
	float smallest = 1.17549435e-38f;
	int32_t kx = sbr.kx [ 1 ];

	for ( int32_t e = 0; e < channel.num_env; e++ ) {
		bool delta = !( e == channel.e_a [ 1 ] || e == channel.e_a [ 0 ] );

		for ( int32_t k = 0; k < sbr.n_lim; k++ ) {
			int32_t first = sbr.f_lim [ k ] - kx;
			int32_t last = sbr.f_lim [ k + 1 ] - kx;
			float sum [ 2 ] = { 0.0f, 0.0f };

			for ( int32_t m = first; m < last; m++ ) {
				float temp = sbr.e_origmapped [ e ] [ m ] / ( 1.0f + sbr.q_mapped [ e ] [ m ] );

				sbr.q_m [ e ] [ m ] = base::root ( temp * sbr.q_mapped [ e ] [ m ] );
				sbr.s_m [ e ] [ m ] = base::root ( temp * static_cast < float > ( channel.s_indexmapped [ e + 1 ] [ m ] ) );

				if ( !sbr.s_mapped [ e ] [ m ] )
					sbr.gain [ e ] [ m ] = base::root ( sbr.e_origmapped [ e ] [ m ] / ( ( 1.0f + sbr.e_curr [ e ] [ m ] ) * ( 1.0f + sbr.q_mapped [ e ] [ m ] * ( delta ? 1.0f : 0.0f ) ) ) );
				else
					sbr.gain [ e ] [ m ] = base::root ( sbr.e_origmapped [ e ] [ m ] * sbr.q_mapped [ e ] [ m ] / ( ( 1.0f + sbr.e_curr [ e ] [ m ] ) * ( 1.0f + sbr.q_mapped [ e ] [ m ] ) ) );

				sbr.gain [ e ] [ m ] += smallest;
			}

			for ( int32_t m = first; m < last; m++ ) {
				sum [ 0 ] += sbr.e_origmapped [ e ] [ m ];
				sum [ 1 ] += sbr.e_curr [ e ] [ m ];
			}

			float gain_max = limits [ sbr.limiter_gains ] * base::root ( ( epsilon + sum [ 0 ] ) / ( epsilon + sum [ 1 ] ) );

			gain_max = base::least ( 100000.0f, gain_max );

			for ( int32_t m = first; m < last; m++ ) {
				float q_max = sbr.q_m [ e ] [ m ] * gain_max / sbr.gain [ e ] [ m ];

				sbr.q_m [ e ] [ m ] = base::least ( sbr.q_m [ e ] [ m ], q_max );
				sbr.gain [ e ] [ m ] = base::least ( sbr.gain [ e ] [ m ], gain_max );
			}

			sum [ 0 ] = 0.0f;
			sum [ 1 ] = 0.0f;

			for ( int32_t m = first; m < last; m++ ) {
				sum [ 0 ] += sbr.e_origmapped [ e ] [ m ];
				sum [ 1 ] += sbr.e_curr [ e ] [ m ] * sbr.gain [ e ] [ m ] * sbr.gain [ e ] [ m ] + sbr.s_m [ e ] [ m ] * sbr.s_m [ e ] [ m ] + ( ( delta && sbr.s_m [ e ] [ m ] == 0.0f ) ? 1.0f : 0.0f ) * sbr.q_m [ e ] [ m ] * sbr.q_m [ e ] [ m ];
			}

			float boost = base::root ( ( epsilon + sum [ 0 ] ) / ( epsilon + sum [ 1 ] ) );

			boost = base::least ( 1.584893192f, boost );

			for ( int32_t m = first; m < last; m++ ) {
				sbr.gain [ e ] [ m ] *= boost;
				sbr.q_m [ e ] [ m ] *= boost;
				sbr.s_m [ e ] [ m ] *= boost;
			}
		}
	}
}

void media::sbr_apply_noise ( float y [ 64 ] [ 2 ], const float* s_m, const float* q_filt, int32_t noise, float sign0, float sign1, int32_t m_max ) {
	for ( int32_t m = 0; m < m_max; m++ ) {
		float y0 = y [ m ] [ 0 ];
		float y1 = y [ m ] [ 1 ];

		noise = ( noise + 1 ) & 0x1ff;

		if ( s_m [ m ] != 0.0f ) {
			y0 += s_m [ m ] * sign0;
			y1 += s_m [ m ] * sign1;
		}
		else {
			y0 += q_filt [ m ] * sbr_noise [ noise * 2 ];
			y1 += q_filt [ m ] * sbr_noise [ noise * 2 + 1 ];
		}

		y [ m ] [ 0 ] = y0;
		y [ m ] [ 1 ] = y1;
		sign1 = -sign1;
	}
}

void media::sbr_assemble ( sbr_state& sbr, sbr_channel& channel, float y [ 38 ] [ 64 ] [ 2 ] ) {
	const float smooth [ 5 ] = { 0.33333333333333f, 0.30150283239582f, 0.21816949906249f, 0.11516383427084f, 0.03183050093751f };
	int32_t h_sl = sbr.smoothing_mode ? 0 : 4;
	int32_t kx = sbr.kx [ 1 ];
	int32_t m_max = sbr.m [ 1 ];
	uint32_t index_noise = channel.index_noise;
	uint32_t index_sine = channel.index_sine;

	if ( sbr.reset ) {
		for ( int32_t i = 0; i < h_sl; i++ )
			for ( int32_t m = 0; m < m_max; m++ ) {
				channel.g_temp [ i + 2 * channel.t_env [ 0 ] ] [ m ] = sbr.gain [ 0 ] [ m ];
				channel.q_temp [ i + 2 * channel.t_env [ 0 ] ] [ m ] = sbr.q_m [ 0 ] [ m ];
			}
	}
	else if ( h_sl ) {
		for ( int32_t i = 0; i < 4; i++ )
			for ( int32_t m = 0; m < 48; m++ ) {
				channel.g_temp [ i + 2 * channel.t_env [ 0 ] ] [ m ] = channel.g_temp [ i + 2 * channel.t_env_old ] [ m ];
				channel.q_temp [ i + 2 * channel.t_env [ 0 ] ] [ m ] = channel.q_temp [ i + 2 * channel.t_env_old ] [ m ];
			}
	}

	for ( int32_t e = 0; e < channel.num_env; e++ )
		for ( int32_t i = 2 * channel.t_env [ e ]; i < 2 * channel.t_env [ e + 1 ]; i++ )
			for ( int32_t m = 0; m < m_max; m++ ) {
				channel.g_temp [ h_sl + i ] [ m ] = sbr.gain [ e ] [ m ];
				channel.q_temp [ h_sl + i ] [ m ] = sbr.q_m [ e ] [ m ];
			}

	for ( int32_t e = 0; e < channel.num_env; e++ ) {
		bool edge = e == channel.e_a [ 0 ] || e == channel.e_a [ 1 ];

		for ( int32_t i = 2 * channel.t_env [ e ]; i < 2 * channel.t_env [ e + 1 ]; i++ ) {
			float g_table [ 48 ] = { };
			float q_table [ 48 ] = { };
			const float* g_filt = nullptr;
			const float* q_filt = nullptr;

			if ( h_sl && !edge ) {
				for ( int32_t m = 0; m < m_max; m++ ) {
					int32_t top = i + h_sl;

					for ( int32_t j = 0; j <= h_sl; j++ ) {
						g_table [ m ] += channel.g_temp [ top - j ] [ m ] * smooth [ j ];
						q_table [ m ] += channel.q_temp [ top - j ] [ m ] * smooth [ j ];
					}
				}

				g_filt = g_table;
				q_filt = q_table;
			}
			else {
				g_filt = channel.g_temp [ i + h_sl ];
				q_filt = channel.q_temp [ i ];
			}

			for ( int32_t m = 0; m < m_max; m++ ) {
				y [ i ] [ kx + m ] [ 0 ] = sbr.x_high [ kx + m ] [ i + 2 ] [ 0 ] * g_filt [ m ];
				y [ i ] [ kx + m ] [ 1 ] = sbr.x_high [ kx + m ] [ i + 2 ] [ 1 ] * g_filt [ m ];
			}

			float ( *row ) [ 2 ] = y [ i ] + kx;

			if ( !edge ) {
				float parity = static_cast < float > ( 1 - 2 * ( kx & 1 ) );

				switch ( index_sine ) {
					case 0:
						sbr_apply_noise ( row, sbr.s_m [ e ], q_filt, static_cast < int32_t > ( index_noise ), 1.0f, 0.0f, m_max );
						break;
					case 1:
						sbr_apply_noise ( row, sbr.s_m [ e ], q_filt, static_cast < int32_t > ( index_noise ), 0.0f, parity, m_max );
						break;
					case 2:
						sbr_apply_noise ( row, sbr.s_m [ e ], q_filt, static_cast < int32_t > ( index_noise ), -1.0f, 0.0f, m_max );
						break;
					default:
						sbr_apply_noise ( row, sbr.s_m [ e ], q_filt, static_cast < int32_t > ( index_noise ), 0.0f, -parity, m_max );
				}
			}
			else {
				int32_t index = static_cast < int32_t > ( index_sine & 1 );
				int32_t a = 1 - ( ( static_cast < int32_t > ( index_sine ) + ( kx & 1 ) ) & 2 );
				int32_t b = ( a ^ -index ) + index;
				float* out = &y [ i ] [ kx ] [ index ];
				const float* in = sbr.s_m [ e ];
				int32_t m = 0;

				for ( ; m + 1 < m_max; m += 2 ) {
					out [ 2 * m ] += in [ m ] * static_cast < float > ( a );
					out [ 2 * m + 2 ] += in [ m + 1 ] * static_cast < float > ( b );
				}

				if ( m_max & 1 )
					out [ 2 * m ] += in [ m ] * static_cast < float > ( a );
			}

			index_noise = ( index_noise + static_cast < uint32_t > ( m_max ) ) & 0x1ff;
			index_sine = ( index_sine + 1 ) & 3;
		}
	}

	channel.index_noise = index_noise;
	channel.index_sine = index_sine;
}