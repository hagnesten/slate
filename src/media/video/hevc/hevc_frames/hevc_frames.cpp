#include "media/video/hevc/hevc_frames/hevc_frames.h"
#include "media/video/hevc/hevc_slice/hevc_slice.h"
#include "base/math/math.h"

bool media::hevc_picture_free ( const hevc_picture& picture ) {
	return !picture.decoding && !picture.output_needed && !picture.short_term && !picture.long_term && !picture.held;
}

void media::hevc_picture_shape ( hevc_picture& picture, const hevc_sps& sps ) {
	picture.width = sps.width;
	picture.height = sps.height;
	picture.chroma_format = sps.chroma_format;
	picture.chroma_width = sps.chroma_format == 0 ? 0 : sps.width >> sps.sub_x;
	picture.chroma_height = sps.chroma_format == 0 ? 0 : sps.height >> sps.sub_y;
	picture.depth = sps.depth;
	picture.chroma_depth = sps.chroma_depth;
	picture.crop_left = sps.crop_left;
	picture.crop_right = sps.crop_right;
	picture.crop_top = sps.crop_top;
	picture.crop_bottom = sps.crop_bottom;
	picture.matrix = sps.matrix;
	picture.full_range = sps.full_range;
	picture.stride [ 0 ] = sps.width;
	picture.stride [ 1 ] = picture.chroma_width;
	picture.stride [ 2 ] = picture.chroma_width;
	picture.planes [ 0 ].resize ( sps.width * sps.height );
	picture.planes [ 1 ].resize ( picture.chroma_width * picture.chroma_height );
	picture.planes [ 2 ].resize ( picture.chroma_width * picture.chroma_height );
	picture.motion_stride = ( sps.width + 3 ) >> 2;
	picture.motion.resize ( picture.motion_stride * ( ( sps.height + 3 ) >> 2 ) );
	picture.missing = false;
}

int32_t media::hevc_allocate ( hevc_decoder& decoder ) {
	for ( int32_t i = 0; i < hevc_pool_size; i++ ) {
		if ( hevc_picture_free ( decoder.pool [ i ] ) ) {
			hevc_picture_shape ( decoder.pool [ i ], *decoder.sps );

			return i;
		}
	}

	return -1;
}

int32_t media::hevc_output_count ( const hevc_decoder& decoder ) {
	int32_t count = 0;

	for ( int32_t i = 0; i < hevc_pool_size; i++ )
		if ( decoder.pool [ i ].output_needed )
			count++;

	return count;
}

void media::hevc_bump ( hevc_decoder& decoder ) {
	int32_t best = -1;

	for ( int32_t i = 0; i < hevc_pool_size; i++ ) {
		const hevc_picture& picture = decoder.pool [ i ];

		if ( !picture.output_needed )
			continue;

		if ( best < 0 || picture.sequence < decoder.pool [ best ].sequence || ( picture.sequence == decoder.pool [ best ].sequence && picture.poc < decoder.pool [ best ].poc ) )
			best = i;
	}

	if ( best < 0 )
		return;

	decoder.pool [ best ].output_needed = false;
	decoder.pool [ best ].held = true;

	if ( decoder.current >= 0 && decoder.pool [ decoder.current ].decoding )
		decoder.deferred.push ( best );
	else
		decoder.ready.push ( best );
}

void media::hevc_flush ( hevc_decoder& decoder ) {
	while ( hevc_output_count ( decoder ) > 0 )
		hevc_bump ( decoder );
}

void media::hevc_compute_poc ( hevc_decoder& decoder, int32_t& poc ) {
	const hevc_sps& sps = *decoder.sps;
	int32_t lsb_max = 1 << sps.poc_bits;
	int32_t lsb = decoder.slice.poc_lsb;
	int32_t msb = 0;
	bool irap = decoder.nal_type >= 16 && decoder.nal_type <= 23;

	if ( !( irap && decoder.no_rasl_output ) ) {
		int32_t prev_lsb = decoder.prev_tid0_poc & ( lsb_max - 1 );
		int32_t prev_msb = decoder.prev_tid0_poc - prev_lsb;

		if ( lsb < prev_lsb && prev_lsb - lsb >= lsb_max / 2 )
			msb = prev_msb + lsb_max;
		else if ( lsb > prev_lsb && lsb - prev_lsb > lsb_max / 2 )
			msb = prev_msb - lsb_max;
		else
			msb = prev_msb;
	}

	if ( decoder.nal_type >= 16 && decoder.nal_type <= 18 )
		msb = 0;

	poc = msb + lsb;
}

int32_t media::hevc_find_poc ( const hevc_decoder& decoder, int32_t poc, bool full, int32_t mask ) {
	for ( int32_t i = 0; i < hevc_pool_size; i++ ) {
		const hevc_picture& picture = decoder.pool [ i ];

		if ( i == decoder.current || picture.sequence != decoder.sequence || ( !picture.short_term && !picture.long_term && !picture.output_needed ) )
			continue;

		if ( full ? picture.poc == poc : ( picture.poc & mask ) == poc && picture.poc != decoder.poc )
			return i;
	}

	return -1;
}

int32_t media::hevc_missing ( hevc_decoder& decoder, int32_t poc, bool long_term ) {
	int32_t index = hevc_allocate ( decoder );

	if ( index < 0 )
		return -1;

	hevc_picture& picture = decoder.pool [ index ];

	for ( int32_t c = 0; c < 3; c++ ) {
		uint16_t gray = static_cast < uint16_t > ( 1 << ( ( c == 0 ? picture.depth : picture.chroma_depth ) - 1 ) );

		for ( uint16_t& sample : picture.planes [ c ] )
			sample = gray;
	}

	for ( hevc_motion& motion : picture.motion )
		motion = hevc_motion ( );

	picture.poc = poc;
	picture.sequence = decoder.sequence;
	picture.short_term = !long_term;
	picture.long_term = long_term;
	picture.output_needed = false;
	picture.missing = true;

	return index;
}

bool media::hevc_apply_rps ( hevc_decoder& decoder ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_slice& slice = decoder.slice;
	int32_t lsb_max = 1 << sps.poc_bits;
	bool idr = decoder.nal_type == 19 || decoder.nal_type == 20;

	decoder.before_count = 0;
	decoder.after_count = 0;
	decoder.long_count = 0;

	if ( idr ) {
		for ( int32_t i = 0; i < hevc_pool_size; i++ ) {
			if ( i == decoder.current )
				continue;

			decoder.pool [ i ].short_term = false;
			decoder.pool [ i ].long_term = false;
		}

		return true;
	}

	bool keep [ hevc_pool_size ] = { };
	bool keep_long [ hevc_pool_size ] = { };
	int32_t long_pocs [ 33 ] = { };
	bool long_full [ 33 ] = { };
	int32_t long_found [ 33 ] = { };

	for ( int32_t i = 0; i < slice.lt_count; i++ ) {
		int32_t poc = slice.lt_poc [ i ];

		if ( slice.lt_msb [ i ] )
			poc += decoder.poc - slice.lt_cycle [ i ] * lsb_max - ( decoder.poc & ( lsb_max - 1 ) );

		long_pocs [ i ] = poc;
		long_full [ i ] = slice.lt_msb [ i ];
		long_found [ i ] = hevc_find_poc ( decoder, poc, slice.lt_msb [ i ], lsb_max - 1 );

		if ( long_found [ i ] >= 0 ) {
			keep [ long_found [ i ] ] = true;
			keep_long [ long_found [ i ] ] = true;
		}
	}

	int32_t short_found [ 32 ] = { };
	int32_t total = slice.rps.negatives + slice.rps.positives;

	for ( int32_t i = 0; i < total; i++ ) {
		int32_t poc = decoder.poc + slice.rps.deltas [ i ];
		int32_t found = -1;

		for ( int32_t k = 0; k < hevc_pool_size; k++ ) {
			const hevc_picture& picture = decoder.pool [ k ];

			if ( k != decoder.current && picture.sequence == decoder.sequence && ( picture.short_term || picture.long_term || picture.output_needed ) && !keep_long [ k ] && picture.poc == poc ) {
				found = k;

				break;
			}
		}

		short_found [ i ] = found;

		if ( found >= 0 )
			keep [ found ] = true;
	}

	bool irap = decoder.nal_type >= 16 && decoder.nal_type <= 23;
	int32_t failing = -1;

	for ( int32_t i = 0; i < total && !irap && failing < 0; i++ )
		if ( short_found [ i ] < 0 || decoder.pool [ short_found [ i ] ].missing )
			failing = i;

	for ( int32_t i = 0; i < slice.lt_count && !irap && failing < 0; i++ )
		if ( long_found [ i ] < 0 || decoder.pool [ long_found [ i ] ].missing )
			failing = total + i;

	if ( failing >= 0 ) {
		for ( int32_t i = 0; i < hevc_pool_size; i++ ) {
			decoder.pool [ i ].short_term = false;
			decoder.pool [ i ].long_term = false;
		}

		for ( int32_t i = 0; i < total && i < failing; i++ )
			if ( short_found [ i ] >= 0 )
				decoder.pool [ short_found [ i ] ].short_term = true;

		for ( int32_t i = 0; i < slice.lt_count && total + i < failing; i++ ) {
			if ( long_found [ i ] >= 0 ) {
				decoder.pool [ long_found [ i ] ].short_term = false;
				decoder.pool [ long_found [ i ] ].long_term = true;
			}
		}

		return false;
	}

	for ( int32_t i = 0; i < hevc_pool_size; i++ ) {
		if ( i == decoder.current )
			continue;

		hevc_picture& picture = decoder.pool [ i ];

		if ( keep_long [ i ] ) {
			picture.long_term = true;
			picture.short_term = false;
		} else if ( !keep [ i ] ) {
			picture.short_term = false;
			picture.long_term = false;
		}
	}

	for ( int32_t i = 0; i < total; i++ ) {
		if ( !slice.rps.used [ i ] )
			continue;

		int32_t found = short_found [ i ];

		if ( found < 0 )
			found = hevc_missing ( decoder, decoder.poc + slice.rps.deltas [ i ], false );

		if ( found < 0 )
			return false;

		if ( i < slice.rps.negatives )
			decoder.st_before [ decoder.before_count++ ] = found;
		else
			decoder.st_after [ decoder.after_count++ ] = found;
	}

	for ( int32_t i = 0; i < slice.lt_count; i++ ) {
		if ( !slice.lt_used [ i ] )
			continue;

		int32_t found = long_found [ i ];

		if ( found < 0 )
			found = hevc_missing ( decoder, long_pocs [ i ], true );

		if ( found < 0 )
			return false;

		decoder.lt_current [ decoder.long_count++ ] = found;
	}

	return true;
}

bool media::hevc_build_lists ( hevc_decoder& decoder ) {
	hevc_slice& slice = decoder.slice;
	int32_t total = decoder.before_count + decoder.after_count + decoder.long_count;

	if ( slice.type == hevc_slice_i )
		return true;

	if ( total == 0 )
		return false;

	for ( int32_t list = 0; list < ( slice.type == hevc_slice_b ? 2 : 1 ); list++ ) {
		int32_t temp [ 32 ] = { };
		bool temp_long [ 32 ] = { };
		int32_t count = base::most ( slice.refs [ list ], total );
		int32_t made = 0;

		while ( made < count ) {
			const int32_t* first = list == 0 ? decoder.st_before : decoder.st_after;
			const int32_t* second = list == 0 ? decoder.st_after : decoder.st_before;
			int32_t first_count = list == 0 ? decoder.before_count : decoder.after_count;
			int32_t second_count = list == 0 ? decoder.after_count : decoder.before_count;

			for ( int32_t i = 0; i < first_count && made < count; i++ ) {
				temp_long [ made ] = false;
				temp [ made++ ] = first [ i ];
			}

			for ( int32_t i = 0; i < second_count && made < count; i++ ) {
				temp_long [ made ] = false;
				temp [ made++ ] = second [ i ];
			}

			for ( int32_t i = 0; i < decoder.long_count && made < count; i++ ) {
				temp_long [ made ] = true;
				temp [ made++ ] = decoder.lt_current [ i ];
			}
		}

		for ( int32_t i = 0; i < slice.refs [ list ]; i++ ) {
			int32_t pick = slice.modify [ list ] ? slice.list_entry [ list ] [ i ] : i;

			if ( pick >= made )
				return false;

			slice.list [ list ] [ i ] = temp [ pick ];
			slice.list_long [ list ] [ i ] = temp_long [ pick ];
			slice.list_poc [ list ] [ i ] = decoder.pool [ temp [ pick ] ].poc;
		}
	}

	return true;
}

void media::hevc_new_sequence ( hevc_decoder& decoder, bool discard ) {
	if ( discard ) {
		for ( int32_t i = 0; i < hevc_pool_size; i++ )
			decoder.pool [ i ].output_needed = false;
	} else {
		hevc_flush ( decoder );
	}
}

void media::hevc_bump_ready ( hevc_decoder& decoder ) {
	const hevc_sps& sps = *decoder.sps;
	int32_t top = sps.max_sub_layers - 1;

	for ( ;; ) {
		int32_t outputs = hevc_output_count ( decoder );
		int32_t stored = 0;

		for ( int32_t i = 0; i < hevc_pool_size; i++ ) {
			const hevc_picture& picture = decoder.pool [ i ];

			if ( picture.output_needed || picture.short_term || picture.long_term || i == decoder.current )
				stored++;
		}

		if ( outputs > sps.reorder [ top ] || ( outputs > 0 && stored > sps.max_dec [ top ] ) )
			hevc_bump ( decoder );
		else
			break;
	}
}