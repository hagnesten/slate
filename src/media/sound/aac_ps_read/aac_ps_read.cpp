#include "media/sound/aac_ps_read/aac_ps_read.h"

bool media::ps_read_parameters ( const sbr_books& books, aac_bits& from, ps_state& ps, int8_t ( *values ) [ ps_max_parameters ], int32_t table, int32_t envelope, bool time, int32_t count, int32_t mask, int32_t kind ) {
	if ( time ) {
		int32_t previous = envelope ? envelope - 1 : ps.num_env_old - 1;

		previous = previous > 0 ? previous : 0;

		for ( int32_t b = 0; b < count; b++ ) {
			int32_t value = values [ previous ] [ b ] + sbr_ps_symbol ( books, table, from );

			if ( mask )
				value &= mask;

			values [ envelope ] [ b ] = static_cast < int8_t > ( value );

			if ( kind == 0 && ( values [ envelope ] [ b ] < 0 ? -values [ envelope ] [ b ] : values [ envelope ] [ b ] ) > 7 + 8 * ps.iid_quant )
				return false;

			if ( kind == 1 && static_cast < uint32_t > ( static_cast < int32_t > ( values [ envelope ] [ b ] ) ) > 7u )
				return false;
		}

		return true;
	}

	int32_t value = 0;

	for ( int32_t b = 0; b < count; b++ ) {
		value += sbr_ps_symbol ( books, table, from );

		if ( mask )
			value &= mask;

		values [ envelope ] [ b ] = static_cast < int8_t > ( value );

		if ( kind == 0 && ( values [ envelope ] [ b ] < 0 ? -values [ envelope ] [ b ] : values [ envelope ] [ b ] ) > 7 + 8 * ps.iid_quant )
			return false;

		if ( kind == 1 && static_cast < uint32_t > ( static_cast < int32_t > ( values [ envelope ] [ b ] ) ) > 7u )
			return false;
	}

	return true;
}

int32_t media::ps_read_extension ( const sbr_books& books, aac_bits& from, ps_state& ps, int32_t id ) {
	int64_t begin = from.at;

	if ( id )
		return 0;

	ps.enable_phase = aac_take ( from, 1 ) != 0;

	if ( ps.enable_phase )
		for ( int32_t e = 0; e < ps.num_env; e++ ) {
			bool time = aac_take ( from, 1 ) != 0;

			ps_read_parameters ( books, from, ps, ps.ipd, time ? 7 : 6, e, time, ps.nr_phase, 7, 2 );
			time = aac_take ( from, 1 ) != 0;
			ps_read_parameters ( books, from, ps, ps.opd, time ? 9 : 8, e, time, ps.nr_phase, 7, 2 );
		}

	aac_take ( from, 1 );

	return static_cast < int32_t > ( from.at - begin );
}

void media::ps_clear ( ps_state& ps ) {
	for ( int32_t e = 0; e < ps_max_envelopes; e++ )
		for ( int32_t b = 0; b < ps_max_parameters; b++ ) {
			ps.iid [ e ] [ b ] = 0;
			ps.icc [ e ] [ b ] = 0;
			ps.ipd [ e ] [ b ] = 0;
			ps.opd [ e ] [ b ] = 0;
		}
}

int32_t media::ps_read ( const sbr_books& books, ps_state& ps, aac_bits& from, int32_t bits_left ) {
	const int8_t num_env_table [ 2 ] [ 4 ] = { { 0, 1, 2, 4 }, { 1, 2, 3, 4 } };
	const int8_t parameters [ 6 ] = { 10, 20, 34, 10, 20, 34 };
	const int8_t phases [ 6 ] = { 5, 11, 17, 5, 11, 17 };
	const int32_t iid_tables [ 4 ] = { 2, 0, 3, 1 };
	aac_bits reader = from;
	bool header = aac_take ( reader, 1 ) != 0;
	bool fine = true;

	if ( header ) {
		ps.enable_iid = aac_take ( reader, 1 ) != 0;

		if ( ps.enable_iid ) {
			int32_t mode = static_cast < int32_t > ( aac_take ( reader, 3 ) );

			if ( mode > 5 )
				fine = false;
			else {
				ps.nr_iid = parameters [ mode ];
				ps.iid_quant = mode > 2 ? 1 : 0;
				ps.nr_phase = phases [ mode ];
			}
		}

		ps.enable_icc = aac_take ( reader, 1 ) != 0;

		if ( fine && ps.enable_icc ) {
			ps.icc_mode = static_cast < int32_t > ( aac_take ( reader, 3 ) );

			if ( ps.icc_mode > 5 )
				fine = false;
			else
				ps.nr_icc = parameters [ ps.icc_mode ];
		}

		if ( fine )
			ps.enable_ext = aac_take ( reader, 1 ) != 0;
	}

	if ( fine ) {
		ps.frame_class = static_cast < int32_t > ( aac_take ( reader, 1 ) );
		ps.num_env_old = ps.num_env;
		ps.num_env = num_env_table [ ps.frame_class ] [ aac_take ( reader, 2 ) ];
		ps.border [ 0 ] = -1;

		if ( ps.frame_class ) {
			for ( int32_t e = 1; e <= ps.num_env && fine; e++ ) {
				ps.border [ e ] = static_cast < int32_t > ( aac_take ( reader, 5 ) );

				if ( ps.border [ e ] < ps.border [ e - 1 ] )
					fine = false;
			}
		}
		else {
			int32_t log2 = ps.num_env == 4 ? 2 : ps.num_env == 2 ? 1 : 0;

			for ( int32_t e = 1; e <= ps.num_env; e++ )
				ps.border [ e ] = ( ( e * ps_slots ) >> log2 ) - 1;
		}
	}

	if ( fine ) {
		if ( ps.enable_iid ) {
			for ( int32_t e = 0; e < ps.num_env && fine; e++ ) {
				bool time = aac_take ( reader, 1 ) != 0;

				fine = ps_read_parameters ( books, reader, ps, ps.iid, iid_tables [ 2 * ( time ? 1 : 0 ) + ps.iid_quant ], e, time, ps.nr_iid, 0, 0 );
			}
		}
		else
			for ( int32_t e = 0; e < ps_max_envelopes; e++ )
				for ( int32_t b = 0; b < ps_max_parameters; b++ )
					ps.iid [ e ] [ b ] = 0;
	}

	if ( fine ) {
		if ( ps.enable_icc ) {
			for ( int32_t e = 0; e < ps.num_env && fine; e++ ) {
				bool time = aac_take ( reader, 1 ) != 0;

				fine = ps_read_parameters ( books, reader, ps, ps.icc, time ? 5 : 4, e, time, ps.nr_icc, 0, 1 );
			}
		}
		else
			for ( int32_t e = 0; e < ps_max_envelopes; e++ )
				for ( int32_t b = 0; b < ps_max_parameters; b++ )
					ps.icc [ e ] [ b ] = 0;
	}

	if ( fine && ps.enable_ext ) {
		int32_t count = static_cast < int32_t > ( aac_take ( reader, 4 ) );

		if ( count == 15 )
			count += static_cast < int32_t > ( aac_take ( reader, 8 ) );

		count *= 8;

		while ( count > 7 ) {
			int32_t id = static_cast < int32_t > ( aac_take ( reader, 2 ) );

			count -= 2 + ps_read_extension ( books, reader, ps, id );
		}

		if ( count < 0 )
			fine = false;
		else
			reader.at += count;
	}

	if ( fine && ( !ps.num_env || ps.border [ ps.num_env ] < ps_slots - 1 ) ) {
		int32_t source = ps.num_env ? ps.num_env - 1 : ps.num_env_old - 1;

		if ( source >= 0 && source != ps.num_env )
			for ( int32_t b = 0; b < ps_max_parameters; b++ ) {
				if ( ps.enable_iid )
					ps.iid [ ps.num_env ] [ b ] = ps.iid [ source ] [ b ];

				if ( ps.enable_icc )
					ps.icc [ ps.num_env ] [ b ] = ps.icc [ source ] [ b ];

				if ( ps.enable_phase ) {
					ps.ipd [ ps.num_env ] [ b ] = ps.ipd [ source ] [ b ];
					ps.opd [ ps.num_env ] [ b ] = ps.opd [ source ] [ b ];
				}
			}

		if ( ps.enable_iid )
			for ( int32_t b = 0; b < ps.nr_iid; b++ ) {
				int32_t value = ps.iid [ ps.num_env ] [ b ];

				if ( ( value < 0 ? -value : value ) > 7 + 8 * ps.iid_quant )
					fine = false;
			}

		if ( ps.enable_icc )
			for ( int32_t b = 0; b < ps.nr_iid; b++ )
				if ( static_cast < uint32_t > ( static_cast < int32_t > ( ps.icc [ ps.num_env ] [ b ] ) ) > 7u )
					fine = false;

		ps.num_env++;
		ps.border [ ps.num_env ] = ps_slots - 1;
	}

	if ( fine ) {
		ps.is34_old = ps.is34;

		if ( ps.enable_iid || ps.enable_icc )
			ps.is34 = ( ps.enable_iid && ps.nr_iid == 34 ) || ( ps.enable_icc && ps.nr_icc == 34 );

		if ( !ps.enable_phase )
			for ( int32_t e = 0; e < ps_max_envelopes; e++ )
				for ( int32_t b = 0; b < ps_max_parameters; b++ ) {
					ps.ipd [ e ] [ b ] = 0;
					ps.opd [ e ] [ b ] = 0;
				}

		if ( header )
			ps.start = true;

		int32_t consumed = static_cast < int32_t > ( reader.at - from.at );

		if ( consumed <= bits_left ) {
			from.at += consumed;

			return consumed;
		}
	}

	ps.start = false;
	from.at += bits_left;
	ps_clear ( ps );

	return bits_left;
}