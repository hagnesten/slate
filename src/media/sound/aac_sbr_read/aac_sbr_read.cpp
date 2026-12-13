#include "media/sound/aac_sbr_read/aac_sbr_read.h"
#include "media/sound/aac_sbr_bands/aac_sbr_bands.h"
#include "media/sound/aac_sbr_tables/aac_sbr_tables.h"
#include "media/sound/aac_ps_read/aac_ps_read.h"

void media::sbr_books_build ( base::list < int32_t >* trees, base::list < int32_t >* values, const uint8_t* pairs, const uint8_t* counts, const int8_t* offsets, int32_t tables ) {
	int32_t base_index = 0;

	for ( int32_t t = 0; t < tables; t++ ) {
		int32_t count = counts [ t ];
		uint32_t codes [ 128 ] = { };
		uint8_t lengths [ 128 ] = { };
		uint32_t code = 0;

		values [ t ].clear ( );

		for ( int32_t i = 0; i < count; i++ ) {
			int32_t length = pairs [ 2 * ( base_index + i ) + 1 ];

			lengths [ i ] = static_cast < uint8_t > ( length );
			codes [ i ] = code >> ( 32 - length );
			code += 1u << ( 32 - length );
			values [ t ].push ( pairs [ 2 * ( base_index + i ) ] + offsets [ t ] );
		}

		aac_tree_build ( trees [ t ], nullptr, codes, lengths, count );
		base_index += count;
	}
}

void media::sbr_books_prepare ( sbr_books& books ) {
	if ( books.ready )
		return;

	sbr_books_build ( books.sbr, books.sbr_values, sbr_huffman_pairs, sbr_huffman_counts, sbr_huffman_offsets, 10 );
	sbr_books_build ( books.ps, books.ps_values, ps_huffman_pairs, ps_huffman_counts, ps_huffman_offsets, 10 );
	books.ready = true;
}

int32_t media::sbr_symbol ( const sbr_books& books, int32_t table, aac_bits& from ) {
	int32_t index = aac_codeword ( books.sbr [ table ], from );

	return index < 0 ? 0 : books.sbr_values [ table ] [ index ];
}

int32_t media::sbr_ps_symbol ( const sbr_books& books, int32_t table, aac_bits& from ) {
	int32_t index = aac_codeword ( books.ps [ table ], from );

	return index < 0 ? 0 : books.ps_values [ table ] [ index ];
}

int32_t media::sbr_read_header ( sbr_state& sbr, aac_bits& from ) {
	int64_t begin = from.at;
	int32_t old_limiter = sbr.limiter_bands;
	sbr_spectrum old = sbr.spectrum;

	sbr.start = true;
	sbr.ready = false;
	sbr.amp_res_header = static_cast < int32_t > ( aac_take ( from, 1 ) );
	sbr.spectrum.start_freq = static_cast < int32_t > ( aac_take ( from, 4 ) );
	sbr.spectrum.stop_freq = static_cast < int32_t > ( aac_take ( from, 4 ) );
	sbr.spectrum.xover_band = static_cast < int32_t > ( aac_take ( from, 3 ) );
	aac_take ( from, 2 );

	bool extra1 = aac_take ( from, 1 ) != 0;
	bool extra2 = aac_take ( from, 1 ) != 0;

	if ( extra1 ) {
		sbr.spectrum.freq_scale = static_cast < int32_t > ( aac_take ( from, 2 ) );
		sbr.spectrum.alter_scale = static_cast < int32_t > ( aac_take ( from, 1 ) );
		sbr.spectrum.noise_bands = static_cast < int32_t > ( aac_take ( from, 2 ) );
	}
	else {
		sbr.spectrum.freq_scale = 2;
		sbr.spectrum.alter_scale = 1;
		sbr.spectrum.noise_bands = 2;
	}

	if ( old.start_freq != sbr.spectrum.start_freq || old.stop_freq != sbr.spectrum.stop_freq || old.xover_band != sbr.spectrum.xover_band || old.freq_scale != sbr.spectrum.freq_scale || old.alter_scale != sbr.spectrum.alter_scale || old.noise_bands != sbr.spectrum.noise_bands )
		sbr.reset = true;

	if ( extra2 ) {
		sbr.limiter_bands = static_cast < int32_t > ( aac_take ( from, 2 ) );
		sbr.limiter_gains = static_cast < int32_t > ( aac_take ( from, 2 ) );
		sbr.interpol_freq = static_cast < int32_t > ( aac_take ( from, 1 ) );
		sbr.smoothing_mode = static_cast < int32_t > ( aac_take ( from, 1 ) );
	}
	else {
		sbr.limiter_bands = 2;
		sbr.limiter_gains = 2;
		sbr.interpol_freq = 1;
		sbr.smoothing_mode = 1;
	}

	if ( sbr.limiter_bands != old_limiter && !sbr.reset )
		sbr_limiter_table ( sbr );

	return static_cast < int32_t > ( from.at - begin );
}

bool media::sbr_read_grid ( sbr_state& sbr, aac_bits& from, sbr_channel& channel ) {
	const int32_t ceil_log2 [ 6 ] = { 0, 1, 2, 2, 3, 3 };
	int32_t pointer = 0;
	int32_t trail = 16;
	int32_t num_env_old = channel.num_env;

	channel.freq_res [ 0 ] = channel.freq_res [ channel.num_env ];
	channel.amp_res = sbr.amp_res_header;
	channel.t_env_old = channel.t_env [ num_env_old ];

	int32_t frame_class = static_cast < int32_t > ( aac_take ( from, 2 ) );

	switch ( frame_class ) {
		case sbr_fixfix: {
			int32_t num_env = 1 << aac_take ( from, 2 );

			if ( num_env > 5 )
				return false;

			channel.num_env = num_env;

			int32_t lead = num_env - 1;

			if ( num_env == 1 )
				channel.amp_res = 0;

			channel.t_env [ 0 ] = 0;
			channel.t_env [ num_env ] = static_cast < uint8_t > ( trail );
			trail = ( trail + ( num_env >> 1 ) ) / num_env;

			for ( int32_t i = 0; i < lead; i++ )
				channel.t_env [ i + 1 ] = static_cast < uint8_t > ( channel.t_env [ i ] + trail );

			channel.freq_res [ 1 ] = static_cast < uint8_t > ( aac_take ( from, 1 ) );

			for ( int32_t i = 1; i < num_env; i++ )
				channel.freq_res [ i + 1 ] = channel.freq_res [ 1 ];

			break;
		}
		case sbr_fixvar: {
			trail += static_cast < int32_t > ( aac_take ( from, 2 ) );

			int32_t rel_trail = static_cast < int32_t > ( aac_take ( from, 2 ) );

			channel.num_env = rel_trail + 1;
			channel.t_env [ 0 ] = 0;
			channel.t_env [ channel.num_env ] = static_cast < uint8_t > ( trail );

			for ( int32_t i = 0; i < rel_trail; i++ )
				channel.t_env [ channel.num_env - 1 - i ] = static_cast < uint8_t > ( channel.t_env [ channel.num_env - i ] - 2 * static_cast < int32_t > ( aac_take ( from, 2 ) ) - 2 );

			pointer = static_cast < int32_t > ( aac_take ( from, ceil_log2 [ channel.num_env ] ) );

			for ( int32_t i = 0; i < channel.num_env; i++ )
				channel.freq_res [ channel.num_env - i ] = static_cast < uint8_t > ( aac_take ( from, 1 ) );

			break;
		}
		case sbr_varfix: {
			channel.t_env [ 0 ] = static_cast < uint8_t > ( aac_take ( from, 2 ) );

			int32_t lead = static_cast < int32_t > ( aac_take ( from, 2 ) );

			channel.num_env = lead + 1;
			channel.t_env [ channel.num_env ] = static_cast < uint8_t > ( trail );

			for ( int32_t i = 0; i < lead; i++ )
				channel.t_env [ i + 1 ] = static_cast < uint8_t > ( channel.t_env [ i ] + 2 * static_cast < int32_t > ( aac_take ( from, 2 ) ) + 2 );

			pointer = static_cast < int32_t > ( aac_take ( from, ceil_log2 [ channel.num_env ] ) );

			for ( int32_t i = 0; i < channel.num_env; i++ )
				channel.freq_res [ i + 1 ] = static_cast < uint8_t > ( aac_take ( from, 1 ) );

			break;
		}
		default: {
			channel.t_env [ 0 ] = static_cast < uint8_t > ( aac_take ( from, 2 ) );
			trail += static_cast < int32_t > ( aac_take ( from, 2 ) );

			int32_t lead = static_cast < int32_t > ( aac_take ( from, 2 ) );
			int32_t rel_trail = static_cast < int32_t > ( aac_take ( from, 2 ) );
			int32_t num_env = lead + rel_trail + 1;

			if ( num_env > 5 )
				return false;

			channel.num_env = num_env;
			channel.t_env [ num_env ] = static_cast < uint8_t > ( trail );

			for ( int32_t i = 0; i < lead; i++ )
				channel.t_env [ i + 1 ] = static_cast < uint8_t > ( channel.t_env [ i ] + 2 * static_cast < int32_t > ( aac_take ( from, 2 ) ) + 2 );

			for ( int32_t i = 0; i < rel_trail; i++ )
				channel.t_env [ num_env - 1 - i ] = static_cast < uint8_t > ( channel.t_env [ num_env - i ] - 2 * static_cast < int32_t > ( aac_take ( from, 2 ) ) - 2 );

			pointer = static_cast < int32_t > ( aac_take ( from, ceil_log2 [ num_env ] ) );

			for ( int32_t i = 0; i < num_env; i++ )
				channel.freq_res [ i + 1 ] = static_cast < uint8_t > ( aac_take ( from, 1 ) );
		}
	}

	channel.frame_class = frame_class;

	if ( pointer > channel.num_env + 1 )
		return false;

	for ( int32_t i = 1; i <= channel.num_env; i++ )
		if ( channel.t_env [ i - 1 ] >= channel.t_env [ i ] )
			return false;

	channel.num_noise = ( channel.num_env > 1 ? 1 : 0 ) + 1;
	channel.t_q [ 0 ] = channel.t_env [ 0 ];
	channel.t_q [ channel.num_noise ] = channel.t_env [ channel.num_env ];

	if ( channel.num_noise > 1 ) {
		int32_t index = 0;

		if ( frame_class == sbr_fixfix )
			index = channel.num_env >> 1;
		else if ( frame_class & 1 )
			index = channel.num_env - ( pointer - 1 > 1 ? pointer - 1 : 1 );
		else if ( !pointer )
			index = 1;
		else if ( pointer == 1 )
			index = channel.num_env - 1;
		else
			index = pointer - 1;

		channel.t_q [ 1 ] = channel.t_env [ index ];
	}

	channel.e_a [ 0 ] = -( channel.e_a [ 1 ] != num_env_old ? 1 : 0 );
	channel.e_a [ 1 ] = -1;

	if ( ( frame_class & 1 ) && pointer )
		channel.e_a [ 1 ] = channel.num_env + 1 - pointer;
	else if ( frame_class == sbr_varfix && pointer > 1 )
		channel.e_a [ 1 ] = pointer - 1;

	return true;
}

void media::sbr_copy_grid ( sbr_channel& to, const sbr_channel& from ) {
	to.freq_res [ 0 ] = to.freq_res [ to.num_env ];
	to.t_env_old = to.t_env [ to.num_env ];
	to.e_a [ 0 ] = -( to.e_a [ 1 ] != to.num_env ? 1 : 0 );

	for ( int32_t i = 1; i < 9; i++ )
		to.freq_res [ i ] = from.freq_res [ i ];

	for ( int32_t i = 0; i < 9; i++ )
		to.t_env [ i ] = from.t_env [ i ];

	for ( int32_t i = 0; i < 3; i++ )
		to.t_q [ i ] = from.t_q [ i ];

	to.num_env = from.num_env;
	to.amp_res = from.amp_res;
	to.num_noise = from.num_noise;
	to.frame_class = from.frame_class;
	to.e_a [ 1 ] = from.e_a [ 1 ];
}

void media::sbr_read_dtdf ( aac_bits& from, sbr_channel& channel ) {
	for ( int32_t i = 0; i < channel.num_env; i++ )
		channel.df_env [ i ] = static_cast < uint8_t > ( aac_take ( from, 1 ) );

	for ( int32_t i = 0; i < channel.num_noise; i++ )
		channel.df_noise [ i ] = static_cast < uint8_t > ( aac_take ( from, 1 ) );
}

void media::sbr_read_invf ( const sbr_state& sbr, aac_bits& from, sbr_channel& channel ) {
	for ( int32_t i = 0; i < 5; i++ )
		channel.invf_mode [ 1 ] [ i ] = channel.invf_mode [ 0 ] [ i ];

	for ( int32_t i = 0; i < sbr.n_q; i++ )
		channel.invf_mode [ 0 ] [ i ] = static_cast < uint8_t > ( aac_take ( from, 2 ) );
}

bool media::sbr_read_envelope ( const sbr_books& books, sbr_state& sbr, aac_bits& from, sbr_channel& channel, int32_t index ) {
	bool balance = sbr.coupling && index;
	int32_t delta = ( index == 1 && sbr.coupling == 1 ) ? 2 : 1;
	int32_t odd = sbr.n [ 1 ] & 1;
	int32_t bits = 0;
	int32_t t_table = 0;
	int32_t f_table = 0;

	if ( balance ) {
		bits = channel.amp_res ? 5 : 6;
		t_table = channel.amp_res ? sbr_t_bal_30 : sbr_t_bal_15;
		f_table = channel.amp_res ? sbr_f_bal_30 : sbr_f_bal_15;
	}
	else {
		bits = channel.amp_res ? 6 : 7;
		t_table = channel.amp_res ? sbr_t_env_30 : sbr_t_env_15;
		f_table = channel.amp_res ? sbr_f_env_30 : sbr_f_env_15;
	}

	for ( int32_t i = 0; i < channel.num_env; i++ ) {
		int32_t resolution = channel.freq_res [ i + 1 ];
		int32_t count = sbr.n [ resolution ];

		if ( channel.df_env [ i ] ) {
			for ( int32_t j = 0; j < count; j++ ) {
				int32_t k = j;

				if ( resolution != channel.freq_res [ i ] )
					k = resolution ? ( j + odd ) >> 1 : ( j ? 2 * j - odd : 0 );

				channel.env_q [ i + 1 ] [ j ] = static_cast < uint8_t > ( channel.env_q [ i ] [ k ] + delta * sbr_symbol ( books, t_table, from ) );

				if ( channel.env_q [ i + 1 ] [ j ] > 127 )
					return false;
			}
		}
		else {
			channel.env_q [ i + 1 ] [ 0 ] = static_cast < uint8_t > ( delta * static_cast < int32_t > ( aac_take ( from, bits ) ) );

			for ( int32_t j = 1; j < count; j++ ) {
				channel.env_q [ i + 1 ] [ j ] = static_cast < uint8_t > ( channel.env_q [ i + 1 ] [ j - 1 ] + delta * sbr_symbol ( books, f_table, from ) );

				if ( channel.env_q [ i + 1 ] [ j ] > 127 )
					return false;
			}
		}
	}

	for ( int32_t j = 0; j < 48; j++ )
		channel.env_q [ 0 ] [ j ] = channel.env_q [ channel.num_env ] [ j ];

	return true;
}

bool media::sbr_read_noise ( const sbr_books& books, sbr_state& sbr, aac_bits& from, sbr_channel& channel, int32_t index ) {
	bool balance = sbr.coupling && index;
	int32_t delta = ( index == 1 && sbr.coupling == 1 ) ? 2 : 1;
	int32_t t_table = balance ? sbr_t_noise_bal_30 : sbr_t_noise_30;
	int32_t f_table = balance ? sbr_f_bal_30 : sbr_f_env_30;

	for ( int32_t i = 0; i < channel.num_noise; i++ ) {
		if ( channel.df_noise [ i ] ) {
			for ( int32_t j = 0; j < sbr.n_q; j++ ) {
				channel.noise_q [ i + 1 ] [ j ] = static_cast < uint8_t > ( channel.noise_q [ i ] [ j ] + delta * sbr_symbol ( books, t_table, from ) );

				if ( channel.noise_q [ i + 1 ] [ j ] > 30 )
					return false;
			}
		}
		else {
			channel.noise_q [ i + 1 ] [ 0 ] = static_cast < uint8_t > ( delta * static_cast < int32_t > ( aac_take ( from, 5 ) ) );

			for ( int32_t j = 1; j < sbr.n_q; j++ ) {
				channel.noise_q [ i + 1 ] [ j ] = static_cast < uint8_t > ( channel.noise_q [ i + 1 ] [ j - 1 ] + delta * sbr_symbol ( books, f_table, from ) );

				if ( channel.noise_q [ i + 1 ] [ j ] > 30 )
					return false;
			}
		}
	}

	for ( int32_t j = 0; j < 5; j++ )
		channel.noise_q [ 0 ] [ j ] = channel.noise_q [ channel.num_noise ] [ j ];

	return true;
}

bool media::sbr_read_single ( const sbr_books& books, sbr_state& sbr, aac_bits& from ) {
	sbr_channel& channel = sbr.data [ 0 ];

	if ( aac_take ( from, 1 ) )
		aac_take ( from, 4 );

	if ( !sbr_read_grid ( sbr, from, channel ) )
		return false;

	sbr_read_dtdf ( from, channel );
	sbr_read_invf ( sbr, from, channel );

	if ( !sbr_read_envelope ( books, sbr, from, channel, 0 ) || !sbr_read_noise ( books, sbr, from, channel, 0 ) )
		return false;

	channel.add_harmonic_flag = static_cast < int32_t > ( aac_take ( from, 1 ) );

	if ( channel.add_harmonic_flag )
		for ( int32_t i = 0; i < sbr.n [ 1 ]; i++ )
			channel.add_harmonic [ i ] = static_cast < uint8_t > ( aac_take ( from, 1 ) );

	return true;
}

bool media::sbr_read_pair ( const sbr_books& books, sbr_state& sbr, aac_bits& from ) {
	sbr_channel& left = sbr.data [ 0 ];
	sbr_channel& right = sbr.data [ 1 ];

	if ( aac_take ( from, 1 ) )
		aac_take ( from, 8 );

	sbr.coupling = static_cast < int32_t > ( aac_take ( from, 1 ) );

	if ( sbr.coupling ) {
		if ( !sbr_read_grid ( sbr, from, left ) )
			return false;

		sbr_copy_grid ( right, left );
		sbr_read_dtdf ( from, left );
		sbr_read_dtdf ( from, right );
		sbr_read_invf ( sbr, from, left );

		for ( int32_t i = 0; i < 5; i++ ) {
			right.invf_mode [ 1 ] [ i ] = right.invf_mode [ 0 ] [ i ];
			right.invf_mode [ 0 ] [ i ] = left.invf_mode [ 0 ] [ i ];
		}

		if ( !sbr_read_envelope ( books, sbr, from, left, 0 ) || !sbr_read_noise ( books, sbr, from, left, 0 ) )
			return false;

		if ( !sbr_read_envelope ( books, sbr, from, right, 1 ) || !sbr_read_noise ( books, sbr, from, right, 1 ) )
			return false;
	}
	else {
		if ( !sbr_read_grid ( sbr, from, left ) || !sbr_read_grid ( sbr, from, right ) )
			return false;

		sbr_read_dtdf ( from, left );
		sbr_read_dtdf ( from, right );
		sbr_read_invf ( sbr, from, left );
		sbr_read_invf ( sbr, from, right );

		if ( !sbr_read_envelope ( books, sbr, from, left, 0 ) || !sbr_read_envelope ( books, sbr, from, right, 1 ) )
			return false;

		if ( !sbr_read_noise ( books, sbr, from, left, 0 ) || !sbr_read_noise ( books, sbr, from, right, 1 ) )
			return false;
	}

	for ( int32_t c = 0; c < 2; c++ ) {
		sbr_channel& channel = sbr.data [ c ];

		channel.add_harmonic_flag = static_cast < int32_t > ( aac_take ( from, 1 ) );

		if ( channel.add_harmonic_flag )
			for ( int32_t i = 0; i < sbr.n [ 1 ]; i++ )
				channel.add_harmonic [ i ] = static_cast < uint8_t > ( aac_take ( from, 1 ) );
	}

	return true;
}

void media::sbr_read_data ( const sbr_books& books, sbr_state& sbr, aac_bits& from, int32_t element ) {
	sbr.element = element;
	sbr.ready = true;

	bool fine = false;

	if ( element == 0 || element == 2 )
		fine = sbr_read_single ( books, sbr, from );
	else if ( element == 1 )
		fine = sbr_read_pair ( books, sbr, from );

	if ( !fine ) {
		sbr_turnoff ( sbr );

		return;
	}

	if ( !aac_take ( from, 1 ) )
		return;

	int32_t left = static_cast < int32_t > ( aac_take ( from, 4 ) );

	if ( left == 15 )
		left += static_cast < int32_t > ( aac_take ( from, 8 ) );

	left <<= 3;

	while ( left > 7 ) {
		left -= 2;

		int32_t id = static_cast < int32_t > ( aac_take ( from, 2 ) );

		if ( id == 2 && sbr.parametric )
			left -= ps_read ( books, sbr.ps, from, left );
		else {
			from.at += left;
			left = 0;
		}
	}

	if ( left > 0 )
		from.at += left;
}

void media::sbr_decode_extension ( const sbr_books& books, sbr_state& sbr, aac_bits& from, bool crc, int32_t count, int32_t element, int32_t core_rate ) {
	aac_bits reader = from;

	from.at += static_cast < int64_t > ( count ) * 8 - 4;
	sbr.reset = false;

	if ( !sbr.sample_rate )
		sbr.sample_rate = 2 * core_rate;

	if ( crc )
		aac_take ( reader, 10 );

	sbr.kx [ 0 ] = sbr.kx [ 1 ];
	sbr.m [ 0 ] = sbr.m [ 1 ];
	sbr.pushed = true;

	if ( aac_take ( reader, 1 ) )
		sbr_read_header ( sbr, reader );

	if ( sbr.reset )
		sbr_reset_tables ( sbr );

	if ( sbr.start )
		sbr_read_data ( books, sbr, reader, element );
}