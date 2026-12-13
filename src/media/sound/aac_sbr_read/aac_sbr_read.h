#pragma once

#include "media/sound/aac/aac.h"

namespace media {
	constexpr int32_t sbr_t_env_15 = 0;

	constexpr int32_t sbr_f_env_15 = 1;

	constexpr int32_t sbr_t_bal_15 = 2;

	constexpr int32_t sbr_f_bal_15 = 3;

	constexpr int32_t sbr_t_env_30 = 4;

	constexpr int32_t sbr_f_env_30 = 5;

	constexpr int32_t sbr_t_bal_30 = 6;

	constexpr int32_t sbr_f_bal_30 = 7;

	constexpr int32_t sbr_t_noise_30 = 8;

	constexpr int32_t sbr_t_noise_bal_30 = 9;

	void sbr_books_build ( base::list < int32_t >* trees, base::list < int32_t >* values, const uint8_t* pairs, const uint8_t* counts, const int8_t* offsets, int32_t tables );

	void sbr_books_prepare ( sbr_books& books );

	int32_t sbr_symbol ( const sbr_books& books, int32_t table, aac_bits& from );

	int32_t sbr_ps_symbol ( const sbr_books& books, int32_t table, aac_bits& from );

	int32_t sbr_read_header ( sbr_state& sbr, aac_bits& from );

	bool sbr_read_grid ( sbr_state& sbr, aac_bits& from, sbr_channel& channel );

	void sbr_copy_grid ( sbr_channel& to, const sbr_channel& from );

	void sbr_read_dtdf ( aac_bits& from, sbr_channel& channel );

	void sbr_read_invf ( const sbr_state& sbr, aac_bits& from, sbr_channel& channel );

	bool sbr_read_envelope ( const sbr_books& books, sbr_state& sbr, aac_bits& from, sbr_channel& channel, int32_t index );

	bool sbr_read_noise ( const sbr_books& books, sbr_state& sbr, aac_bits& from, sbr_channel& channel, int32_t index );

	bool sbr_read_single ( const sbr_books& books, sbr_state& sbr, aac_bits& from );

	bool sbr_read_pair ( const sbr_books& books, sbr_state& sbr, aac_bits& from );

	void sbr_read_data ( const sbr_books& books, sbr_state& sbr, aac_bits& from, int32_t element );

	void sbr_decode_extension ( const sbr_books& books, sbr_state& sbr, aac_bits& from, bool crc, int32_t count, int32_t element, int32_t core_rate );
}