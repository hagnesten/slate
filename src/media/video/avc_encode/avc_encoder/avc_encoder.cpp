#include "media/video/avc_encode/avc_encoder/avc_encoder.h"
#include "media/video/avc_encode/avc_quant/avc_quant.h"
#include "media/video/avc_encode/avc_search/avc_search.h"
#include "media/video/avc_encode/avc_wave/avc_wave.h"
#include "media/video/avc/avc_build/avc_build.h"
#include "media/video/avc/avc_macroblock/avc_macroblock.h"
#include "media/video/avc/avc_motion/avc_motion.h"
#include "media/video/avc/avc_reference/avc_reference.h"
#include "media/video/avc/avc_decode/avc_decode.h"
#include "media/video/avc/avc_frames/avc_frames.h"
#include "media/video/avc/avc_constants/avc_constants.h"
#include "host/threads/threads.h"
#include "base/memory/memory.h"
#include "base/math/math.h"

void media::avc_put_ue ( base::bits_out& out, uint32_t value ) {
	uint32_t code = value + 1;
	int32_t length = 0;

	while ( ( code >> length ) > 1 )
		length++;

	base::bits_put ( out, 0, length );
	base::bits_put ( out, code, length + 1 );
}

void media::avc_put_se ( base::bits_out& out, int32_t value ) {
	avc_put_ue ( out, value <= 0 ? static_cast < uint32_t > ( -2 * value ) : static_cast < uint32_t > ( 2 * value - 1 ) );
}

void media::avc_trailing ( base::bits_out& out ) {
	base::bits_put ( out, 1, 1 );
	base::bits_align ( out );
}

void media::avc_escape ( const base::list < uint8_t >& rbsp, uint8_t head, base::list < uint8_t >& out ) {
	int32_t zeros = 0;

	out.push ( head );

	for ( uint8_t byte : rbsp ) {
		if ( zeros >= 2 && byte <= 3 ) {
			out.push ( 3 );
			zeros = 0;
		}

		out.push ( byte );
		zeros = byte == 0 ? zeros + 1 : 0;
	}
}

void media::avc_write_sequence ( const avc_encoder& encoder, base::list < uint8_t >& rbsp ) {
	base::bits_out bits;
	int32_t coded_width = encoder.width_mbs * 16;
	int32_t coded_height = encoder.height_mbs * 16;
	bool cropped = coded_width != encoder.width || coded_height != encoder.height;

	bits.out = &rbsp;
	base::bits_put ( bits, 100, 8 );
	base::bits_put ( bits, 0, 8 );
	base::bits_put ( bits, static_cast < uint32_t > ( encoder.level ), 8 );
	avc_put_ue ( bits, 0 );
	avc_put_ue ( bits, 1 );
	avc_put_ue ( bits, 0 );
	avc_put_ue ( bits, 0 );
	base::bits_put ( bits, 0, 1 );
	base::bits_put ( bits, 0, 1 );
	avc_put_ue ( bits, 12 );
	avc_put_ue ( bits, encoder.bframes ? 0 : 2 );

	if ( encoder.bframes )
		avc_put_ue ( bits, 12 );

	avc_put_ue ( bits, static_cast < uint32_t > ( encoder.references ) );
	base::bits_put ( bits, 0, 1 );
	avc_put_ue ( bits, static_cast < uint32_t > ( encoder.width_mbs - 1 ) );
	avc_put_ue ( bits, static_cast < uint32_t > ( encoder.height_mbs - 1 ) );
	base::bits_put ( bits, 1, 1 );
	base::bits_put ( bits, 1, 1 );
	base::bits_put ( bits, cropped ? 1 : 0, 1 );

	if ( cropped ) {
		avc_put_ue ( bits, 0 );
		avc_put_ue ( bits, static_cast < uint32_t > ( ( coded_width - encoder.width ) / 2 ) );
		avc_put_ue ( bits, 0 );
		avc_put_ue ( bits, static_cast < uint32_t > ( ( coded_height - encoder.height ) / 2 ) );
	}

	base::bits_put ( bits, 1, 1 );
	base::bits_put ( bits, 0, 1 );
	base::bits_put ( bits, 0, 1 );
	base::bits_put ( bits, 1, 1 );
	base::bits_put ( bits, 5, 3 );
	base::bits_put ( bits, 0, 1 );
	base::bits_put ( bits, 1, 1 );
	base::bits_put ( bits, 1, 8 );
	base::bits_put ( bits, 1, 8 );
	base::bits_put ( bits, 1, 8 );
	base::bits_put ( bits, 0, 1 );
	base::bits_put ( bits, 0, 1 );
	base::bits_put ( bits, 0, 1 );
	base::bits_put ( bits, 0, 1 );
	base::bits_put ( bits, 0, 1 );
	base::bits_put ( bits, 1, 1 );
	base::bits_put ( bits, 1, 1 );
	avc_put_ue ( bits, 2 );
	avc_put_ue ( bits, 1 );
	avc_put_ue ( bits, 16 );
	avc_put_ue ( bits, 16 );
	avc_put_ue ( bits, encoder.bframes ? 1 : 0 );
	avc_put_ue ( bits, static_cast < uint32_t > ( encoder.references + ( encoder.bframes ? 1 : 0 ) ) );
	avc_trailing ( bits );
}

void media::avc_write_set ( const avc_encoder& encoder, base::list < uint8_t >& rbsp ) {
	base::bits_out bits;

	bits.out = &rbsp;
	avc_put_ue ( bits, 0 );
	avc_put_ue ( bits, 0 );
	base::bits_put ( bits, 1, 1 );
	base::bits_put ( bits, 0, 1 );
	avc_put_ue ( bits, 0 );
	avc_put_ue ( bits, static_cast < uint32_t > ( encoder.references - 1 ) );
	avc_put_ue ( bits, 0 );
	base::bits_put ( bits, 0, 1 );
	base::bits_put ( bits, 0, 2 );
	avc_put_se ( bits, encoder.qp - 26 );
	avc_put_se ( bits, 0 );
	avc_put_se ( bits, 0 );
	base::bits_put ( bits, 0, 1 );
	base::bits_put ( bits, 0, 1 );
	base::bits_put ( bits, 0, 1 );
	base::bits_put ( bits, 1, 1 );
	base::bits_put ( bits, 0, 1 );
	avc_put_se ( bits, 0 );
	avc_trailing ( bits );
}

bool media::avc_prefers_wide ( const int32_t* source, const int32_t* prediction ) {
	int32_t small = 0;
	int32_t large = 0;

	for ( int32_t i8 = 0; i8 < 4; i8++ ) {
		int32_t difference [ 64 ];
		int32_t x8 = ( i8 & 1 ) * 8;
		int32_t y8 = ( i8 >> 1 ) * 8;

		for ( int32_t y = 0; y < 8; y++ )
			for ( int32_t x = 0; x < 8; x++ )
				difference [ y * 8 + x ] = source [ ( y8 + y ) * 16 + x8 + x ] - prediction [ ( y8 + y ) * 16 + x8 + x ];

		large += avc_sa8d ( difference );

		for ( int32_t q = 0; q < 4; q++ ) {
			int32_t piece [ 16 ];

			for ( int32_t y = 0; y < 4; y++ )
				for ( int32_t x = 0; x < 4; x++ )
					piece [ y * 4 + x ] = difference [ ( ( q >> 1 ) * 4 + y ) * 8 + ( q & 1 ) * 4 + x ];

			small += avc_satd4 ( piece );
		}
	}

	return large < small;
}

void media::avc_encode_begin ( avc_encoder& encoder, int32_t width, int32_t height, int32_t quality ) {
	avc_encode_open ( encoder, width, height, quality, false );
}

void media::avc_encode_open ( avc_encoder& encoder, int32_t width, int32_t height, int32_t quality, bool bframes ) {
	const int32_t sizes [ 8 ] [ 2 ] = { { 396, 21 }, { 1620, 30 }, { 3600, 31 }, { 5120, 32 }, { 8192, 41 }, { 22080, 51 }, { 36864, 52 }, { 139264, 61 } };

	encoder = avc_encoder { };
	encoder.bframes = bframes;
	encoder.width = base::most ( width + ( width & 1 ), 2 );
	encoder.height = base::most ( height + ( height & 1 ), 2 );
	encoder.width_mbs = ( encoder.width + 15 ) / 16;
	encoder.height_mbs = ( encoder.height + 15 ) / 16;
	encoder.quality = base::clamp ( quality, 1, 100 );
	encoder.qp = base::clamp ( 51 - ( encoder.quality * 41 + 50 ) / 100, 0, 51 );
	encoder.level = 62;

	for ( int32_t i = 7; i >= 0; i-- )
		if ( encoder.width_mbs * encoder.height_mbs <= sizes [ i ] [ 0 ] )
			encoder.level = sizes [ i ] [ 1 ];

	double lambda = 0.85;

	for ( int32_t i = 12; i < encoder.qp; i++ )
		lambda *= 1.122462;

	for ( int32_t i = encoder.qp; i < 12; i++ )
		lambda /= 1.122462;

	encoder.lambda = base::most ( static_cast < int32_t > ( lambda + 0.5 ), 1 );

	base::list < uint8_t > rbsp;

	avc_write_sequence ( encoder, rbsp );
	avc_escape ( rbsp, 0x67, encoder.sequence );
	rbsp.clear ( );
	avc_write_set ( encoder, rbsp );
	avc_escape ( rbsp, 0x68, encoder.set );

	avc_decoder& decoder = encoder.machine.emplace ( );

	avc_unit ( decoder, encoder.sequence.data ( ), encoder.sequence.count ( ) );
	avc_unit ( decoder, encoder.set.data ( ), encoder.set.count ( ) );
}

void media::avc_encode_setup ( const avc_encoder& encoder, base::list < uint8_t >& out ) {
	out.clear ( );
	out.push ( 1 );
	out.push ( encoder.sequence [ 1 ] );
	out.push ( encoder.sequence [ 2 ] );
	out.push ( encoder.sequence [ 3 ] );
	out.push ( 0xFF );
	out.push ( 0xE1 );
	out.push ( static_cast < uint8_t > ( encoder.sequence.count ( ) >> 8 ) );
	out.push ( static_cast < uint8_t > ( encoder.sequence.count ( ) ) );

	for ( uint8_t byte : encoder.sequence )
		out.push ( byte );

	out.push ( 1 );
	out.push ( static_cast < uint8_t > ( encoder.set.count ( ) >> 8 ) );
	out.push ( static_cast < uint8_t > ( encoder.set.count ( ) ) );

	for ( uint8_t byte : encoder.set )
		out.push ( byte );

	out.push ( 0xFD );
	out.push ( 0xF8 );
	out.push ( 0xF8 );
	out.push ( 0 );
}

void media::avc_load ( avc_encoder& encoder, const picture& from ) {
	int32_t width = encoder.width_mbs * 16;
	int32_t height = encoder.height_mbs * 16;
	int32_t last_x = base::most ( from.width - 1, 0 );
	int32_t last_y = base::most ( from.height - 1, 0 );

	encoder.planes [ 0 ].resize ( width * height );
	encoder.planes [ 1 ].resize ( width * height / 4 );
	encoder.planes [ 2 ].resize ( width * height / 4 );

	avc_load_job job;

	job.encoder = &encoder;
	job.from = &from;
	job.width = width;
	job.last_x = last_x;
	job.last_y = last_y;
	host::share_rows ( avc_load_rows, &job, height / 2, 4 );
}

void media::avc_load_rows ( void* context, int32_t first, int32_t last ) {
	avc_load_job& job = *static_cast < avc_load_job* > ( context );
	const picture& from = *job.from;
	int32_t width = job.width;
	int32_t half = width / 2;
	int32_t inside = base::least ( width, job.last_x + 1 );
	uint8_t* luma = job.encoder->planes [ 0 ].data ( );
	uint8_t* blue_plane = job.encoder->planes [ 1 ].data ( );
	uint8_t* red_plane = job.encoder->planes [ 2 ].data ( );

	for ( int32_t y = first * 2; y < last * 2; y++ ) {
		const uint8_t* row = from.rgba.data ( ) + static_cast < int64_t > ( base::least ( y, job.last_y ) ) * from.width * 4;
		uint8_t* out = luma + static_cast < int64_t > ( y ) * width;

		for ( int32_t x = 0; x < inside; x++ )
			out [ x ] = static_cast < uint8_t > ( 16 + ( ( 47 * row [ x * 4 ] + 157 * row [ x * 4 + 1 ] + 16 * row [ x * 4 + 2 ] + 128 ) >> 8 ) );

		for ( int32_t x = inside; x < width; x++ )
			out [ x ] = out [ job.last_x ];
	}

	for ( int32_t y = first; y < last; y++ ) {
		const uint8_t* rows [ 2 ] = { from.rgba.data ( ) + static_cast < int64_t > ( base::least ( 2 * y, job.last_y ) ) * from.width * 4, from.rgba.data ( ) + static_cast < int64_t > ( base::least ( 2 * y + 1, job.last_y ) ) * from.width * 4 };

		for ( int32_t x = 0; x < half; x++ ) {
			int32_t x0 = base::least ( 2 * x, job.last_x ) * 4;
			int32_t x1 = base::least ( 2 * x + 1, job.last_x ) * 4;
			int32_t sums [ 3 ];

			for ( int32_t c = 0; c < 3; c++ )
				sums [ c ] = rows [ 0 ] [ x0 + c ] + rows [ 0 ] [ x1 + c ] + rows [ 1 ] [ x0 + c ] + rows [ 1 ] [ x1 + c ];

			int32_t blue = ( -26 * sums [ 0 ] - 87 * sums [ 1 ] + 113 * sums [ 2 ] + 512 ) >> 10;
			int32_t red = ( 112 * sums [ 0 ] - 102 * sums [ 1 ] - 10 * sums [ 2 ] + 512 ) >> 10;

			blue_plane [ static_cast < int64_t > ( y ) * half + x ] = static_cast < uint8_t > ( base::clamp ( 128 + blue, 16, 240 ) );
			red_plane [ static_cast < int64_t > ( y ) * half + x ] = static_cast < uint8_t > ( base::clamp ( 128 + red, 16, 240 ) );
		}
	}
}

void media::avc_gather_source ( const avc_encoder& encoder, int32_t address, avc_source& source ) {
	int32_t width = encoder.width_mbs * 16;
	int32_t ox = ( address % encoder.width_mbs ) * 16;
	int32_t oy = ( address / encoder.width_mbs ) * 16;

	for ( int32_t y = 0; y < 16; y++ )
		for ( int32_t x = 0; x < 16; x++ )
			source.luma [ y * 16 + x ] = encoder.planes [ 0 ] [ ( oy + y ) * width + ox + x ];

	for ( int32_t c = 0; c < 2; c++ )
		for ( int32_t y = 0; y < 8; y++ )
			for ( int32_t x = 0; x < 8; x++ )
				source.chroma [ c ] [ y * 8 + x ] = encoder.planes [ 1 + c ] [ ( oy / 2 + y ) * ( width / 2 ) + ox / 2 + x ];
}

void media::avc_wipe ( avc_residual& work ) {
	base::fill ( work.dc, 0, sizeof ( work.dc ) );
	base::fill ( work.ac, 0, sizeof ( work.ac ) );
	base::fill ( work.wide, 0, sizeof ( work.wide ) );
	base::fill ( work.subs, 0, sizeof ( work.subs ) );
	base::fill ( work.refs, 0, sizeof ( work.refs ) );
	base::fill ( work.differences, 0, sizeof ( work.differences ) );
	work.mb_type = 0;
	work.i16_mode = 0;
	work.has_dc [ 0 ] = false;
	work.has_dc [ 1 ] = false;
	work.has_dc [ 2 ] = false;
	work.clean = true;
}

void media::avc_reset_block ( avc_decoder& decoder, int32_t address, avc_residual& work ) {
	avc_block& block = decoder.blocks [ address ];

	block = avc_block { };
	block.slice = decoder.slice_index;

	if ( !work.clean )
		avc_wipe ( work );

	for ( int32_t list = 0; list < 2; list++ )
		for ( int32_t i = 0; i < 4; i++ )
			block.refs [ list ] [ i ] = -1;

	for ( int32_t i = 0; i < 16; i++ )
		block.modes [ i ] = 2;

	avc_set_qp ( decoder, block );
}

int32_t media::avc_intra16_cost ( avc_decoder& decoder, int32_t address, const avc_source& source, int32_t lambda, int32_t& mode ) {
	avc_edges edges;
	int32_t prediction [ 256 ];
	int32_t best = 0x7FFFFFFF;

	avc_gather ( decoder, address, 0, 0, 0, 16, 16, false, edges );
	mode = 2;

	for ( int32_t m = 0; m < 4; m++ ) {
		if ( ( m == 0 && !edges.has_top ) || ( m == 1 && !edges.has_left ) || ( m == 3 && !( edges.has_top && edges.has_left && edges.has_corner ) ) )
			continue;

		avc_predict_large ( edges, m, 8, prediction );

		int32_t cost = avc_satd ( source.luma, prediction, 16, 16 ) + lambda * 4;

		if ( cost < best ) {
			best = cost;
			mode = m;
		}
	}

	return best;
}

int32_t media::avc_intra4_cost ( avc_decoder& decoder, int32_t address, const avc_source& source, int32_t qp, int32_t lambda, avc_plan& plan ) {
	avc_block& block = decoder.blocks [ address ];
	int32_t total = lambda * 8;

	block.intra = true;
	block.kind = 0;

	for ( int32_t blk = 0; blk < 16; blk++ ) {
		int32_t bx = avc_block_x [ blk ] * 4;
		int32_t by = avc_block_y [ blk ] * 4;
		int32_t tx = bx + 4;
		int32_t ty = by - 1;
		bool open = ty < 0 || ( tx < 16 && avc_luma_index ( tx / 4, ty / 4 ) < blk );
		int32_t predicted = avc_intra_prediction ( decoder, address, bx / 4, by / 4 );
		int32_t samples [ 16 ];
		int32_t prediction [ 16 ];
		int32_t chosen [ 16 ];
		int32_t best = 0x7FFFFFFF;
		int32_t best_mode = 2;
		avc_edges edges;

		for ( int32_t y = 0; y < 4; y++ )
			for ( int32_t x = 0; x < 4; x++ )
				samples [ y * 4 + x ] = source.luma [ ( by + y ) * 16 + bx + x ];

		avc_gather ( decoder, address, 0, bx, by, 4, 4, open, edges );

		for ( int32_t m = 0; m < 9; m++ ) {
			bool top = m == 0 || m == 3 || m == 7;
			bool left = m == 1 || m == 8;
			bool all = m == 4 || m == 5 || m == 6;

			if ( ( top && !edges.has_top ) || ( left && !edges.has_left ) || ( all && !( edges.has_top && edges.has_left && edges.has_corner ) ) )
				continue;

			avc_predict_square ( edges, 4, m, 8, prediction );

			int32_t cost = avc_satd ( samples, prediction, 4, 4 ) + lambda * ( m == predicted ? 1 : 4 );

			if ( cost < best ) {
				best = cost;
				best_mode = m;

				for ( int32_t i = 0; i < 16; i++ )
					chosen [ i ] = prediction [ i ];
			}
		}

		int32_t difference [ 16 ];
		int32_t coefficients [ 16 ];
		int32_t residual [ 16 ];

		for ( int32_t i = 0; i < 16; i++ )
			difference [ i ] = samples [ i ] - chosen [ i ];

		avc_core4 ( difference, coefficients );
		avc_quant4 ( coefficients, qp, true, 0, false, plan.levels [ blk ] );
		avc_scale4 ( decoder, 0, plan.levels [ blk ], 0, qp, false, residual );
		avc_transform4 ( residual );
		avc_store_block ( decoder, address, 0, bx, by, 4, 4, chosen, residual, 8 );
		block.modes [ blk ] = static_cast < int8_t > ( best_mode );
		plan.modes [ blk ] = best_mode;
		total += best;
	}

	return total;
}

int32_t media::avc_intra8_cost ( avc_decoder& decoder, int32_t address, const avc_source& source, int32_t qp, int32_t lambda, avc_plan& plan ) {
	avc_block& block = decoder.blocks [ address ];
	int32_t total = lambda * 9;

	block.intra = true;
	block.kind = 1;
	block.wide = true;

	for ( int32_t b8 = 0; b8 < 4; b8++ ) {
		int32_t bx = ( b8 & 1 ) * 8;
		int32_t by = ( b8 >> 1 ) * 8;
		int32_t tx = bx + 8;
		int32_t ty = by - 1;
		bool open = ty < 0 || ( tx < 16 && ( ty / 8 ) * 2 + tx / 8 < b8 );
		int32_t predicted = avc_intra_prediction ( decoder, address, bx / 4, by / 4 );
		int32_t samples [ 64 ];
		int32_t prediction [ 64 ];
		int32_t chosen [ 64 ];
		int32_t best = 0x7FFFFFFF;
		int32_t best_mode = 2;
		avc_edges edges;

		for ( int32_t y = 0; y < 8; y++ )
			for ( int32_t x = 0; x < 8; x++ )
				samples [ y * 8 + x ] = source.luma [ ( by + y ) * 16 + bx + x ];

		avc_gather ( decoder, address, 0, bx, by, 8, 8, open, edges );
		avc_filter_edges ( edges );

		for ( int32_t m = 0; m < 9; m++ ) {
			bool top = m == 0 || m == 3 || m == 7;
			bool left = m == 1 || m == 8;
			bool all = m == 4 || m == 5 || m == 6;

			if ( ( top && !edges.has_top ) || ( left && !edges.has_left ) || ( all && !( edges.has_top && edges.has_left && edges.has_corner ) ) )
				continue;

			int32_t difference [ 64 ];

			avc_predict_square ( edges, 8, m, 8, prediction );

			for ( int32_t i = 0; i < 64; i++ )
				difference [ i ] = samples [ i ] - prediction [ i ];

			int32_t cost = avc_sa8d ( difference ) + lambda * ( m == predicted ? 1 : 4 );

			if ( cost < best ) {
				best = cost;
				best_mode = m;

				for ( int32_t i = 0; i < 64; i++ )
					chosen [ i ] = prediction [ i ];
			}
		}

		int32_t difference [ 64 ];
		int32_t coefficients [ 64 ];
		int32_t residual [ 64 ];

		for ( int32_t i = 0; i < 64; i++ )
			difference [ i ] = samples [ i ] - chosen [ i ];

		avc_core8 ( difference, coefficients );
		avc_quant8 ( coefficients, qp, true, plan.wide_levels [ b8 ] );
		avc_scale8 ( decoder, 0, plan.wide_levels [ b8 ], 0, qp, residual );
		avc_transform8 ( residual );
		avc_store_block ( decoder, address, 0, bx, by, 8, 8, chosen, residual, 8 );

		for ( int32_t k = 0; k < 4; k++ )
			block.modes [ avc_luma_index ( bx / 4 + ( k & 1 ), by / 4 + ( k >> 1 ) ) ] = static_cast < int8_t > ( best_mode );

		plan.modes8 [ b8 ] = best_mode;
		total += best;
	}

	return total;
}

int32_t media::avc_chroma_choice ( avc_decoder& decoder, int32_t address, const avc_source& source ) {
	avc_edges edges [ 2 ];
	int32_t prediction [ 64 ];
	int32_t best = 0x7FFFFFFF;
	int32_t mode = 0;

	for ( int32_t c = 0; c < 2; c++ )
		avc_gather ( decoder, address, 1 + c, 0, 0, 8, 8, false, edges [ c ] );

	for ( int32_t m = 0; m < 4; m++ ) {
		if ( ( m == 1 && !edges [ 0 ].has_left ) || ( m == 2 && !edges [ 0 ].has_top ) || ( m == 3 && !( edges [ 0 ].has_top && edges [ 0 ].has_left && edges [ 0 ].has_corner ) ) )
			continue;

		int32_t cost = 0;

		for ( int32_t c = 0; c < 2; c++ ) {
			avc_predict_chroma ( edges [ c ], 8, 8, m, 8, 1, prediction );
			cost += avc_satd ( source.chroma [ c ], prediction, 8, 8 );
		}

		if ( cost < best ) {
			best = cost;
			mode = m;
		}
	}

	return mode;
}

void media::avc_luma_levels ( const int32_t* source, const int32_t* prediction, int32_t qp, bool intra, int32_t levels [ 16 ] [ 16 ] ) {
	for ( int32_t blk = 0; blk < 16; blk++ ) {
		int32_t bx = avc_block_x [ blk ] * 4;
		int32_t by = avc_block_y [ blk ] * 4;
		int32_t difference [ 16 ];
		int32_t coefficients [ 16 ];

		for ( int32_t y = 0; y < 4; y++ )
			for ( int32_t x = 0; x < 4; x++ )
				difference [ y * 4 + x ] = source [ ( by + y ) * 16 + bx + x ] - prediction [ ( by + y ) * 16 + bx + x ];

		avc_core4 ( difference, coefficients );
		avc_quant4 ( coefficients, qp, intra, 0, false, levels [ blk ] );
	}
}

int32_t media::avc_chroma_levels ( avc_decoder& decoder, int32_t address, const avc_source& source, const int32_t prediction [ 2 ] [ 64 ], bool intra, avc_residual& work ) {
	avc_block& block = decoder.blocks [ address ];
	bool any_dc = false;

	work.clean = false;
	bool any_ac = false;
	int32_t counts [ 2 ] [ 4 ] = { };

	for ( int32_t c = 0; c < 2; c++ ) {
		int32_t qp = block.chroma_qp [ c ];
		int32_t dc [ 4 ];

		for ( int32_t blk = 0; blk < 4; blk++ ) {
			int32_t bx = ( blk & 1 ) * 4;
			int32_t by = ( blk >> 1 ) * 4;
			int32_t difference [ 16 ];
			int32_t coefficients [ 16 ];

			for ( int32_t y = 0; y < 4; y++ )
				for ( int32_t x = 0; x < 4; x++ )
					difference [ y * 4 + x ] = source.chroma [ c ] [ ( by + y ) * 8 + bx + x ] - prediction [ c ] [ ( by + y ) * 8 + bx + x ];

			avc_core4 ( difference, coefficients );
			dc [ blk ] = coefficients [ 0 ];
			counts [ c ] [ blk ] = avc_quant4 ( coefficients, qp, intra, 0, true, work.ac [ 1 + c ] [ blk ] );
			any_ac = any_ac || counts [ c ] [ blk ] != 0;
		}

		avc_quant_chroma_dc ( dc, qp, intra, work.dc [ 1 + c ] );

		for ( int32_t k = 0; k < 4; k++ )
			any_dc = any_dc || work.dc [ 1 + c ] [ k ] != 0;
	}

	int32_t cbp = any_ac ? 2 : any_dc ? 1 : 0;

	for ( int32_t c = 0; c < 2; c++ ) {
		work.has_dc [ 1 + c ] = cbp != 0;

		for ( int32_t blk = 0; blk < 4; blk++ ) {
			block.counts [ 1 + c ] [ blk ] = static_cast < uint8_t > ( cbp == 2 ? counts [ c ] [ blk ] : 0 );

			for ( int32_t k = 0; cbp < 2 && k < 16; k++ )
				work.ac [ 1 + c ] [ blk ] [ k ] = 0;
		}

		for ( int32_t k = 0; cbp == 0 && k < 4; k++ )
			work.dc [ 1 + c ] [ k ] = 0;
	}

	return cbp;
}

bool media::avc_inter_whole ( avc_decoder& decoder, int32_t address, int32_t* luma, int32_t chroma [ 2 ] [ 64 ] ) {
	const avc_block& block = decoder.blocks [ address ];
	const avc_sequence& sequence = *decoder.sequence;
	int32_t px = ( address % decoder.width_mbs ) * 16;
	int32_t py = ( address / decoder.width_mbs ) * 16;
	int32_t made [ 2 ] [ 384 ];
	bool used [ 2 ] = { };

	if ( decoder.mbaff || decoder.field_picture || sequence.separate || sequence.chroma != 1 || sequence.depth != 8 || sequence.chroma_depth != 8 || decoder.set->weighted || decoder.set->bipred != 0 )
		return false;

	for ( int32_t list = 0; list < 2; list++ ) {
		for ( int32_t i = 1; i < 16; i++ )
			if ( block.vectors [ list ] [ i ] [ 0 ] != block.vectors [ list ] [ 0 ] [ 0 ] || block.vectors [ list ] [ i ] [ 1 ] != block.vectors [ list ] [ 0 ] [ 1 ] )
				return false;

		for ( int32_t i = 1; i < 4; i++ )
			if ( block.refs [ list ] [ i ] != block.refs [ list ] [ 0 ] )
				return false;
	}

	for ( int32_t list = 0; list < 2; list++ ) {
		int32_t slot = -1;
		int32_t parity = -1;

		if ( !avc_reference_of ( decoder, address, list, block.refs [ list ] [ 0 ], slot, parity ) )
			continue;

		if ( parity >= 0 )
			return false;

		const avc_frame& frame = decoder.store [ slot ];
		int32_t mx = block.vectors [ list ] [ 0 ] [ 0 ];
		int32_t my = block.vectors [ list ] [ 0 ] [ 1 ];
		int32_t wide = frame.chroma_width;
		int32_t tall = frame.chroma_height;
		int32_t ix = px / 2 + ( mx >> 3 );
		int32_t iy = py / 2 + ( my >> 3 );
		int32_t fx = mx & 7;
		int32_t fy = my & 7;

		used [ list ] = true;
		avc_luma_area ( frame, px + ( mx >> 2 ), py + ( my >> 2 ), 16, 16, mx & 3, my & 3, 8, made [ list ] );

		for ( int32_t c = 0; c < 2; c++ ) {
			const uint16_t* samples = frame.planes [ 1 + c ].data ( );
			int32_t around [ 81 ];

			if ( fx == 0 && fy == 0 && ix >= 0 && iy >= 0 && ix + 8 <= wide && iy + 8 <= tall ) {
				for ( int32_t y = 0; y < 8; y++ )
					for ( int32_t x = 0; x < 8; x++ )
						made [ list ] [ 256 + c * 64 + y * 8 + x ] = samples [ static_cast < int64_t > ( iy + y ) * wide + ix + x ];

				continue;
			}

			for ( int32_t k = 0; k < 81; k++ ) {
				int32_t sx = base::clamp ( ix + k % 9, 0, wide - 1 );
				int32_t sy = base::clamp ( iy + k / 9, 0, tall - 1 );

				around [ k ] = samples [ static_cast < int64_t > ( sy ) * wide + sx ];
			}

			for ( int32_t y = 0; y < 8; y++ ) {
				for ( int32_t x = 0; x < 8; x++ ) {
					const int32_t* corner = around + y * 9 + x;

					made [ list ] [ 256 + c * 64 + y * 8 + x ] = ( ( 8 - fx ) * ( 8 - fy ) * corner [ 0 ] + fx * ( 8 - fy ) * corner [ 1 ] + ( 8 - fx ) * fy * corner [ 9 ] + fx * fy * corner [ 10 ] + 32 ) >> 6;
				}
			}
		}
	}

	for ( int32_t i = 0; i < 384; i++ ) {
		int32_t value = used [ 0 ] && used [ 1 ] ? ( made [ 0 ] [ i ] + made [ 1 ] [ i ] + 1 ) >> 1 : used [ 0 ] ? made [ 0 ] [ i ] : used [ 1 ] ? made [ 1 ] [ i ] : 0;

		if ( i < 256 )
			luma [ i ] = value;
		else
			chroma [ ( i - 256 ) / 64 ] [ ( i - 256 ) % 64 ] = value;
	}

	return true;
}

void media::avc_inter_samples ( avc_decoder& decoder, int32_t address, int32_t* luma, int32_t chroma [ 2 ] [ 64 ] ) {
	if ( avc_inter_whole ( decoder, address, luma, chroma ) )
		return;

	for ( int32_t blk = 0; blk < 16; blk++ ) {
		int32_t x4 = avc_block_x [ blk ];
		int32_t y4 = avc_block_y [ blk ];
		int32_t piece [ 3 ] [ 16 ];

		avc_inter_block ( decoder, address, x4, y4, piece [ 0 ], piece [ 1 ], piece [ 2 ] );

		for ( int32_t y = 0; y < 4; y++ )
			for ( int32_t x = 0; x < 4; x++ )
				luma [ ( y4 * 4 + y ) * 16 + x4 * 4 + x ] = piece [ 0 ] [ y * 4 + x ];

		for ( int32_t c = 0; c < 2; c++ )
			for ( int32_t y = 0; y < 2; y++ )
				for ( int32_t x = 0; x < 2; x++ )
					chroma [ c ] [ ( y4 * 2 + y ) * 8 + x4 * 2 + x ] = piece [ 1 + c ] [ y * 2 + x ];
	}
}

bool media::avc_skip_fits ( avc_decoder& decoder, int32_t address, const avc_source& source, int32_t qp, avc_residual& work, int32_t* luma, int32_t chroma [ 2 ] [ 64 ] ) {
	avc_block& block = decoder.blocks [ address ];
	int32_t limits [ 3 ];

	avc_reset_block ( decoder, address, work );
	block.skip = true;

	if ( decoder.head.kind == 1 ) {
		block.kind = 5;
		block.direct16 = true;
		avc_direct_motion ( decoder, address, -1 );
	} else {
		block.kind = 4;
		avc_skip_motion ( decoder, address );
	}

	avc_inter_samples ( decoder, address, luma, chroma );
	avc_quiet_limits ( qp, false, limits );

	for ( int32_t blk = 0; blk < 16; blk++ ) {
		int32_t bx = avc_block_x [ blk ] * 4;
		int32_t by = avc_block_y [ blk ] * 4;
		int32_t difference [ 16 ];
		int32_t coefficients [ 16 ];

		for ( int32_t y = 0; y < 4; y++ )
			for ( int32_t x = 0; x < 4; x++ )
				difference [ y * 4 + x ] = source.luma [ ( by + y ) * 16 + bx + x ] - luma [ ( by + y ) * 16 + bx + x ];

		avc_core4 ( difference, coefficients );

		if ( !avc_quiet4 ( coefficients, limits ) )
			return false;
	}

	return avc_chroma_levels ( decoder, address, source, chroma, false, work ) == 0;
}

bool media::avc_emit_levels ( avc_arith& engine, avc_decoder& decoder, int32_t address, int32_t category, int32_t component, int32_t x, int32_t y, int32_t start, int32_t end, const int32_t* levels ) {
	avc_block& block = decoder.blocks [ address ];
	bool chroma = category == 3 || category == 4;
	bool dc = category == 0 || category == 3;
	int32_t index = chroma ? avc_chroma_index ( x / 4, y / 4 ) : avc_luma_index ( x / 4, y / 4 );
	int32_t increment = avc_flag_increment ( decoder, address, category, component, x, y, chroma );
	bool coded = avc_put_residual ( engine, category, increment, 1, start, end, levels );
	int32_t position = dc ? 16 + component : component == 0 ? index : component == 1 ? 19 + index : 35 + index;

	if ( coded )
		block.coded |= 1ull << position;

	return coded;
}

int32_t media::avc_try_shape ( const avc_encoder& encoder, avc_decoder& decoder, int32_t address, const avc_source& source, int32_t shape, avc_plan& plan, avc_residual& work ) {
	avc_block& block = decoder.blocks [ address ];
	const avc_frame& reference = decoder.store [ decoder.lists [ 0 ] [ 0 ] ];
	int32_t px = ( address % decoder.width_mbs ) * 16;
	int32_t py = ( address / decoder.width_mbs ) * 16;
	int32_t cost = encoder.lambda * avc_shape_bits [ shape ];

	avc_reset_block ( decoder, address, work );
	block.kind = 4;
	plan.shape = shape;
	plan.parts = avc_shape_parts [ shape ];

	for ( int32_t p = 0; p < plan.parts; p++ ) {
		const int32_t* part = avc_shape_areas [ shape ] [ p ];
		avc_area area;
		avc_motion_result motion;
		int32_t pmx = 0;
		int32_t pmy = 0;

		if ( shape == 3 ) {
			int32_t best = 0x7FFFFFFF;

			for ( int32_t sub = 0; sub < ( encoder.quality >= 95 ? 4 : 1 ); sub++ ) {
				avc_plan trial = plan;
				int32_t sub_cost = avc_try_sub ( encoder, decoder, address, source, p, sub, trial );

				sub_cost += sub == 0 ? 0 : sub_cost / 4;

				if ( sub_cost < best ) {
					best = sub_cost;
					plan.subs [ p ] = sub;

					for ( int32_t s = 0; s < 4; s++ ) {
						for ( int32_t c = 0; c < 2; c++ ) {
							plan.sub_mv [ p ] [ s ] [ c ] = trial.sub_mv [ p ] [ s ] [ c ];
							plan.sub_mvd [ p ] [ s ] [ c ] = trial.sub_mvd [ p ] [ s ] [ c ];
						}
					}
				}
			}

			avc_store_sub ( block, plan, p );
			cost += best;

			continue;
		}

		area.x = part [ 0 ] * 4;
		area.y = part [ 1 ] * 4;
		area.w = part [ 2 ] * 4;
		area.h = part [ 3 ] * 4;
		avc_predict_vector ( decoder, address, 0, 0, part [ 0 ], part [ 1 ], part [ 2 ], part [ 3 ], pmx, pmy );
		avc_search_area ( reference, source.luma, area, px, py, pmx, pmy, encoder.lambda, encoder.range, motion );
		avc_store_motion ( block, 0, part [ 0 ], part [ 1 ], part [ 2 ], part [ 3 ], 0, motion.mx, motion.my );
		plan.part_mv [ p ] [ 0 ] = motion.mx;
		plan.part_mv [ p ] [ 1 ] = motion.my;
		plan.part_mvd [ p ] [ 0 ] = motion.mx - pmx;
		plan.part_mvd [ p ] [ 1 ] = motion.my - pmy;
		cost += motion.cost;
	}

	return cost;
}

int32_t media::avc_try_b_type ( const avc_encoder& encoder, avc_decoder& decoder, int32_t address, const avc_source& source, int32_t type, const avc_plan& searched, avc_plan& plan, avc_residual& work ) {
	int32_t luma [ 256 ];
	int32_t chroma [ 2 ] [ 64 ];
	int32_t bits = type == 0 ? 1 : type == 3 ? 6 : 3;

	plan = searched;
	plan.b_type = type;
	avc_place_b_type ( decoder, address, plan, work );
	avc_inter_samples ( decoder, address, luma, chroma );

	for ( int32_t list = 0; list < 2; list++ ) {
		bool used = type == 3 || type == list + 1;

		if ( used )
			bits += avc_vector_bits ( plan.list_mvd [ list ] [ 0 ] ) + avc_vector_bits ( plan.list_mvd [ list ] [ 1 ] );
	}

	return avc_satd ( source.luma, luma, 16, 16 ) + encoder.lambda * bits;
}

void media::avc_place_b_type ( avc_decoder& decoder, int32_t address, const avc_plan& plan, avc_residual& work ) {
	avc_block& block = decoder.blocks [ address ];

	avc_reset_block ( decoder, address, work );
	block.kind = 5;

	if ( plan.b_type == 0 ) {
		block.direct16 = true;
		avc_direct_motion ( decoder, address, -1 );

		return;
	}

	for ( int32_t list = 0; list < 2; list++ ) {
		if ( !( plan.b_type == 3 || plan.b_type == list + 1 ) )
			continue;

		int32_t dx = plan.list_mvd [ list ] [ 0 ];
		int32_t dy = plan.list_mvd [ list ] [ 1 ];

		avc_store_motion ( block, list, 0, 0, 4, 4, 0, plan.list_mv [ list ] [ 0 ], plan.list_mv [ list ] [ 1 ] );

		for ( int32_t i = 0; i < 16; i++ ) {
			block.differences [ list ] [ i ] [ 0 ] = static_cast < uint8_t > ( base::least ( dx < 0 ? -dx : dx, 255 ) );
			block.differences [ list ] [ i ] [ 1 ] = static_cast < uint8_t > ( base::least ( dy < 0 ? -dy : dy, 255 ) );
		}
	}
}

int32_t media::avc_try_sub ( const avc_encoder& encoder, avc_decoder& decoder, int32_t address, const avc_source& source, int32_t part, int32_t sub, avc_plan& plan ) {
	avc_block& block = decoder.blocks [ address ];
	const avc_frame& reference = decoder.store [ decoder.lists [ 0 ] [ 0 ] ];
	const int32_t* corner = avc_shape_areas [ 3 ] [ part ];
	int32_t px = ( address % decoder.width_mbs ) * 16;
	int32_t py = ( address / decoder.width_mbs ) * 16;
	int32_t cost = encoder.lambda * avc_sub_bits [ sub ];

	for ( int32_t s = 0; s < avc_sub_parts [ sub ]; s++ ) {
		const int32_t* piece = avc_sub_areas [ sub ] [ s ];
		int32_t x4 = corner [ 0 ] + piece [ 0 ];
		int32_t y4 = corner [ 1 ] + piece [ 1 ];
		avc_area area;
		avc_motion_result motion;
		int32_t pmx = 0;
		int32_t pmy = 0;

		area.x = x4 * 4;
		area.y = y4 * 4;
		area.w = piece [ 2 ] * 4;
		area.h = piece [ 3 ] * 4;
		avc_predict_vector ( decoder, address, 0, 0, x4, y4, piece [ 2 ], piece [ 3 ], pmx, pmy );
		avc_search_area ( reference, source.luma, area, px, py, pmx, pmy, encoder.lambda, encoder.range, motion );
		avc_store_motion ( block, 0, x4, y4, piece [ 2 ], piece [ 3 ], 0, motion.mx, motion.my );
		plan.sub_mv [ part ] [ s ] [ 0 ] = motion.mx;
		plan.sub_mv [ part ] [ s ] [ 1 ] = motion.my;
		plan.sub_mvd [ part ] [ s ] [ 0 ] = motion.mx - pmx;
		plan.sub_mvd [ part ] [ s ] [ 1 ] = motion.my - pmy;
		cost += motion.cost;
	}

	plan.subs [ part ] = sub;

	return cost;
}

void media::avc_store_sub ( avc_block& block, const avc_plan& plan, int32_t part ) {
	const int32_t* corner = avc_shape_areas [ 3 ] [ part ];
	int32_t sub = plan.subs [ part ];

	for ( int32_t s = 0; s < avc_sub_parts [ sub ]; s++ ) {
		const int32_t* piece = avc_sub_areas [ sub ] [ s ];
		int32_t x4 = corner [ 0 ] + piece [ 0 ];
		int32_t y4 = corner [ 1 ] + piece [ 1 ];
		int32_t dx = plan.sub_mvd [ part ] [ s ] [ 0 ];
		int32_t dy = plan.sub_mvd [ part ] [ s ] [ 1 ];

		avc_store_motion ( block, 0, x4, y4, piece [ 2 ], piece [ 3 ], 0, plan.sub_mv [ part ] [ s ] [ 0 ], plan.sub_mv [ part ] [ s ] [ 1 ] );

		for ( int32_t y = y4; y < y4 + piece [ 3 ]; y++ ) {
			for ( int32_t x = x4; x < x4 + piece [ 2 ]; x++ ) {
				int32_t index = avc_luma_index ( x, y );

				block.differences [ 0 ] [ index ] [ 0 ] = static_cast < uint8_t > ( base::least ( dx < 0 ? -dx : dx, 255 ) );
				block.differences [ 0 ] [ index ] [ 1 ] = static_cast < uint8_t > ( base::least ( dy < 0 ? -dy : dy, 255 ) );
			}
		}
	}
}

void media::avc_place_shape ( avc_decoder& decoder, int32_t address, const avc_plan& plan ) {
	avc_block& block = decoder.blocks [ address ];

	block.kind = 4;

	for ( int32_t p = 0; plan.shape == 3 && p < 4; p++ )
		avc_store_sub ( block, plan, p );

	for ( int32_t p = 0; plan.shape != 3 && p < plan.parts; p++ ) {
		const int32_t* part = avc_shape_areas [ plan.shape ] [ p ];

		avc_store_motion ( block, 0, part [ 0 ], part [ 1 ], part [ 2 ], part [ 3 ], 0, plan.part_mv [ p ] [ 0 ], plan.part_mv [ p ] [ 1 ] );

		for ( int32_t y = part [ 1 ]; y < part [ 1 ] + part [ 3 ]; y++ ) {
			for ( int32_t x = part [ 0 ]; x < part [ 0 ] + part [ 2 ]; x++ ) {
				int32_t index = avc_luma_index ( x, y );
				int32_t dx = plan.part_mvd [ p ] [ 0 ];
				int32_t dy = plan.part_mvd [ p ] [ 1 ];

				block.differences [ 0 ] [ index ] [ 0 ] = static_cast < uint8_t > ( base::least ( dx < 0 ? -dx : dx, 255 ) );
				block.differences [ 0 ] [ index ] [ 1 ] = static_cast < uint8_t > ( base::least ( dy < 0 ? -dy : dy, 255 ) );
			}
		}
	}
}

void media::avc_emit_macroblock ( avc_arith& engine, avc_decoder& decoder, int32_t address, int32_t itype, const avc_plan& plan, const avc_residual& work ) {
	avc_block& block = decoder.blocks [ address ];
	int32_t kind = decoder.head.kind;
	int32_t ptype = plan.shape;

	if ( kind == 0 || kind == 1 ) {
		avc_put_decision ( engine, ( kind == 0 ? 11 : 24 ) + avc_skip_increment ( decoder, address ), block.skip ? 1 : 0 );

		if ( block.skip )
			return;
	}

	if ( kind == 2 )
		avc_put_intra_type ( engine, 3, avc_type_increment ( decoder, address ), itype );
	else if ( kind == 1 )
		avc_put_b_type ( engine, avc_type_increment ( decoder, address ), block.intra ? 23 + itype : plan.b_type );
	else
		avc_put_p_type ( engine, block.intra ? 5 + itype : ptype );

	if ( block.intra && block.kind <= 1 && decoder.set->transform8 ) {
		int32_t increment = 0;

		for ( int32_t side = 0; side < 2; side++ ) {
			int32_t nx = 0;
			int32_t ny = 0;
			int32_t neighbor = avc_locate ( decoder, address, side == 0 ? -1 : 0, side == 1 ? -1 : 0, 16, 16, nx, ny );

			if ( neighbor >= 0 && decoder.blocks [ neighbor ].wide )
				increment++;
		}

		avc_put_decision ( engine, 399 + increment, block.kind == 1 ? 1 : 0 );
	}

	if ( block.intra && block.kind == 1 ) {
		for ( int32_t b8 = 0; b8 < 4; b8++ ) {
			int32_t x4 = ( b8 & 1 ) * 2;
			int32_t y4 = ( b8 >> 1 ) * 2;
			int32_t predicted = avc_intra_prediction ( decoder, address, x4, y4 );
			int32_t mode = block.modes [ avc_luma_index ( x4, y4 ) ];

			avc_put_intra_mode ( engine, mode == predicted ? -1 : mode < predicted ? mode : mode - 1 );
		}
	}

	if ( block.intra && block.kind == 0 ) {
		for ( int32_t blk = 0; blk < 16; blk++ ) {
			int32_t predicted = avc_intra_prediction ( decoder, address, avc_block_x [ blk ], avc_block_y [ blk ] );
			int32_t mode = block.modes [ blk ];

			avc_put_intra_mode ( engine, mode == predicted ? -1 : mode < predicted ? mode : mode - 1 );
		}
	}

	if ( block.intra )
		avc_put_chroma_mode ( engine, avc_chroma_mode_increment ( decoder, address ), block.chroma_mode );

	if ( !block.intra && kind == 1 ) {
		for ( int32_t list = 0; list < 2; list++ ) {
			if ( !( plan.b_type == 3 || plan.b_type == list + 1 ) )
				continue;

			avc_put_difference ( engine, 40, avc_difference_sum ( decoder, address, list, 0, 0, 0 ), plan.list_mvd [ list ] [ 0 ] );
			avc_put_difference ( engine, 47, avc_difference_sum ( decoder, address, list, 0, 0, 1 ), plan.list_mvd [ list ] [ 1 ] );
		}
	}

	if ( !block.intra && kind == 0 ) {
		for ( int32_t p = 0; plan.shape == 3 && p < 4; p++ )
			avc_put_p_sub ( engine, plan.subs [ p ] );

		for ( int32_t p = 0; decoder.head.active [ 0 ] > 1 && p < plan.parts; p++ ) {
			const int32_t* part = avc_shape_areas [ plan.shape ] [ p ];

			avc_put_reference ( engine, avc_reference_increment ( decoder, address, 0, part [ 0 ], part [ 1 ] ), 0 );
		}

		for ( int32_t p = 0; plan.shape != 3 && p < plan.parts; p++ ) {
			const int32_t* part = avc_shape_areas [ plan.shape ] [ p ];

			avc_put_difference ( engine, 40, avc_difference_sum ( decoder, address, 0, part [ 0 ], part [ 1 ], 0 ), plan.part_mvd [ p ] [ 0 ] );
			avc_put_difference ( engine, 47, avc_difference_sum ( decoder, address, 0, part [ 0 ], part [ 1 ], 1 ), plan.part_mvd [ p ] [ 1 ] );
		}

		for ( int32_t p = 0; plan.shape == 3 && p < 4; p++ ) {
			const int32_t* corner = avc_shape_areas [ 3 ] [ p ];

			for ( int32_t s = 0; s < avc_sub_parts [ plan.subs [ p ] ]; s++ ) {
				const int32_t* piece = avc_sub_areas [ plan.subs [ p ] ] [ s ];
				int32_t x4 = corner [ 0 ] + piece [ 0 ];
				int32_t y4 = corner [ 1 ] + piece [ 1 ];

				avc_put_difference ( engine, 40, avc_difference_sum ( decoder, address, 0, x4, y4, 0 ), plan.sub_mvd [ p ] [ s ] [ 0 ] );
				avc_put_difference ( engine, 47, avc_difference_sum ( decoder, address, 0, x4, y4, 1 ), plan.sub_mvd [ p ] [ s ] [ 1 ] );
			}
		}
	}

	int32_t luma = block.cbp & 15;
	int32_t chroma = block.cbp >> 4;

	if ( block.kind != 2 ) {
		for ( int32_t b8 = 0; b8 < 4; b8++ )
			avc_put_decision ( engine, 73 + avc_cbp_increment ( decoder, address, b8, luma & ( ( 1 << b8 ) - 1 ) ), luma >> b8 & 1 );

		int32_t increments [ 2 ] = { };

		avc_cbp_chroma_increments ( decoder, address, increments );
		avc_put_decision ( engine, 77 + increments [ 0 ], chroma != 0 ? 1 : 0 );

		if ( chroma != 0 )
			avc_put_decision ( engine, 81 + increments [ 1 ], chroma == 2 ? 1 : 0 );

		bool small = !block.intra && kind == 0 && plan.shape == 3 && ( plan.subs [ 0 ] | plan.subs [ 1 ] | plan.subs [ 2 ] | plan.subs [ 3 ] ) != 0;

		if ( luma != 0 && decoder.set->transform8 && !block.intra && !small && ( !block.direct16 || decoder.sequence->direct8 ) ) {
			int32_t increment = 0;

			for ( int32_t side = 0; side < 2; side++ ) {
				int32_t nx = 0;
				int32_t ny = 0;
				int32_t neighbor = avc_locate ( decoder, address, side == 0 ? -1 : 0, side == 1 ? -1 : 0, 16, 16, nx, ny );

				if ( neighbor >= 0 && decoder.blocks [ neighbor ].wide )
					increment++;
			}

			avc_put_decision ( engine, 399 + increment, block.wide ? 1 : 0 );
		}
	}

	if ( block.cbp == 0 && block.kind != 2 ) {
		decoder.last_qp_delta = 0;

		return;
	}

	avc_put_qp_delta ( engine, avc_qp_increment ( decoder ), 0 );
	decoder.last_qp_delta = 0;

	if ( block.kind == 2 )
		avc_emit_levels ( engine, decoder, address, 0, 0, 0, 0, 0, 15, work.dc [ 0 ] );

	for ( int32_t i8 = 0; i8 < 4; i8++ ) {
		if ( ( luma >> i8 & 1 ) == 0 )
			continue;

		if ( block.wide ) {
			if ( avc_put_residual ( engine, 5, -1, 1, 0, 63, work.wide [ 0 ] [ i8 ] ) )
				block.coded |= 15ull << ( i8 * 4 );

			continue;
		}

		for ( int32_t i4 = 0; i4 < 4; i4++ ) {
			int32_t index = i8 * 4 + i4;
			int32_t x = avc_block_x [ index ] * 4;
			int32_t y = avc_block_y [ index ] * 4;

			if ( block.kind == 2 )
				avc_emit_levels ( engine, decoder, address, 1, 0, x, y, 0, 14, work.ac [ 0 ] [ index ] );
			else
				avc_emit_levels ( engine, decoder, address, 2, 0, x, y, 0, 15, work.ac [ 0 ] [ index ] );
		}
	}

	for ( int32_t c = 1; c < 3 && chroma != 0; c++ )
		avc_emit_levels ( engine, decoder, address, 3, c, 0, 0, 0, 3, work.dc [ c ] );

	for ( int32_t c = 1; c < 3 && chroma == 2; c++ )
		for ( int32_t i4 = 0; i4 < 4; i4++ )
			avc_emit_levels ( engine, decoder, address, 4, c, ( i4 & 1 ) * 4, ( i4 >> 1 ) * 4, 0, 14, work.ac [ c ] [ i4 ] );
}

int32_t media::avc_decide_macroblock ( const avc_encoder& encoder, avc_decoder& decoder, int32_t address, avc_residual& work, avc_plan& shaped ) {
	avc_block& block = decoder.blocks [ address ];
	bool predictive = decoder.head.kind == 0;
	bool bipredictive = decoder.head.kind == 1;
	int32_t qp = encoder.qp;
	int32_t lambda = encoder.lambda;
	avc_source source;
	avc_lane lane;
	int32_t luma [ 256 ];
	int32_t chroma [ 2 ] [ 64 ];

	lane.work = &work;
	lane.scan = 0;
	avc_gather_source ( encoder, address, source );

	if ( ( predictive || bipredictive ) && avc_skip_fits ( decoder, address, source, qp, work, luma, chroma ) ) {
		avc_store_block ( decoder, address, 0, 0, 0, 16, 16, luma, nullptr, 8 );
		avc_store_block ( decoder, address, 1, 0, 0, 8, 8, chroma [ 0 ], nullptr, 8 );
		avc_store_block ( decoder, address, 2, 0, 0, 8, 8, chroma [ 1 ], nullptr, 8 );
		avc_keep_motion ( decoder, address );

		return 0;
	}

	int32_t best_kind = 2;
	int32_t best_cost = 0x7FFFFFFF;
	avc_plan plan;

	for ( int32_t shape = 0; predictive && shape < 4; shape++ ) {
		avc_plan trial;

		if ( shape == 3 && shaped.shape == 0 )
			break;

		int32_t cost = avc_try_shape ( encoder, decoder, address, source, shape, trial, work );

		if ( cost < best_cost ) {
			best_cost = cost;
			best_kind = 4;
			shaped = trial;
		}
	}

	if ( bipredictive ) {
		avc_plan searched;
		int32_t px = ( address % decoder.width_mbs ) * 16;
		int32_t py = ( address / decoder.width_mbs ) * 16;

		for ( int32_t list = 0; list < 2; list++ ) {
			avc_motion_result motion;
			int32_t pmx = 0;
			int32_t pmy = 0;

			avc_reset_block ( decoder, address, work );
			block.kind = 5;
			avc_predict_vector ( decoder, address, list, 0, 0, 0, 4, 4, pmx, pmy );
			avc_search16 ( decoder.store [ decoder.lists [ list ] [ 0 ] ], source.luma, px, py, pmx, pmy, lambda, encoder.range, motion );
			searched.list_mv [ list ] [ 0 ] = motion.mx;
			searched.list_mv [ list ] [ 1 ] = motion.my;
			searched.list_mvd [ list ] [ 0 ] = motion.mx - pmx;
			searched.list_mvd [ list ] [ 1 ] = motion.my - pmy;
		}

		for ( int32_t type = 0; type < 4; type++ ) {
			avc_plan trial;
			int32_t cost = avc_try_b_type ( encoder, decoder, address, source, type, searched, trial, work );

			if ( cost < best_cost ) {
				best_cost = cost;
				best_kind = 4;
				shaped = trial;
			}
		}
	}

	avc_reset_block ( decoder, address, work );

	int32_t i16_mode = 2;
	int32_t i16_cost = avc_intra16_cost ( decoder, address, source, lambda, i16_mode ) + lambda * 2;

	if ( i16_cost < best_cost ) {
		best_cost = i16_cost;
		best_kind = 2;
	}

	avc_plan eight;

	if ( ( !predictive && !bipredictive ) || i16_cost < best_cost + lambda * 16 ) {
		int32_t i4_cost = avc_intra4_cost ( decoder, address, source, qp, lambda, plan );

		if ( i4_cost < best_cost ) {
			best_cost = i4_cost;
			best_kind = 0;
		}

		if ( decoder.set->transform8 ) {
			int32_t i8_cost = avc_intra8_cost ( decoder, address, source, qp, lambda, eight );

			if ( i8_cost < best_cost ) {
				best_cost = i8_cost;
				best_kind = 1;
			}
		}
	}

	avc_reset_block ( decoder, address, work );
	work.clean = false;

	int32_t itype = 0;

	if ( best_kind == 4 ) {
		int32_t levels [ 16 ] [ 16 ];

		if ( bipredictive )
			avc_place_b_type ( decoder, address, shaped, work );
		else
			avc_place_shape ( decoder, address, shaped );

		avc_inter_samples ( decoder, address, luma, chroma );

		int32_t cbp = 0;
		bool small = shaped.shape == 3 && ( shaped.subs [ 0 ] | shaped.subs [ 1 ] | shaped.subs [ 2 ] | shaped.subs [ 3 ] ) != 0;
		bool wide = !small && avc_prefers_wide ( source.luma, luma );

		if ( wide ) {
			for ( int32_t i8 = 0; i8 < 4; i8++ ) {
				int32_t difference [ 64 ];
				int32_t coefficients [ 64 ];
				int32_t x8 = ( i8 & 1 ) * 8;
				int32_t y8 = ( i8 >> 1 ) * 8;

				for ( int32_t y = 0; y < 8; y++ )
					for ( int32_t x = 0; x < 8; x++ )
						difference [ y * 8 + x ] = source.luma [ ( y8 + y ) * 16 + x8 + x ] - luma [ ( y8 + y ) * 16 + x8 + x ];

				avc_core8 ( difference, coefficients );

				int32_t count = avc_quant8 ( coefficients, qp, false, work.wide [ 0 ] [ i8 ] );

				for ( int32_t k = 0; k < 4; k++ )
					block.counts [ 0 ] [ i8 * 4 + k ] = static_cast < uint8_t > ( count );

				cbp |= count != 0 ? 1 << i8 : 0;
			}

			block.wide = cbp != 0;

			if ( !block.wide )
				for ( int32_t i8 = 0; i8 < 4; i8++ )
					for ( int32_t k = 0; k < 64; k++ )
						work.wide [ 0 ] [ i8 ] [ k ] = 0;
		} else {
			avc_luma_levels ( source.luma, luma, qp, false, levels );

			for ( int32_t blk = 0; blk < 16; blk++ ) {
				int32_t count = 0;

				for ( int32_t k = 0; k < 16; k++ ) {
					work.ac [ 0 ] [ blk ] [ k ] = levels [ blk ] [ k ];
					count += levels [ blk ] [ k ] != 0 ? 1 : 0;
				}

				block.counts [ 0 ] [ blk ] = static_cast < uint8_t > ( count );
				cbp |= count != 0 ? 1 << ( blk / 4 ) : 0;
			}
		}

		block.cbp = cbp | avc_chroma_levels ( decoder, address, source, chroma, false, work ) << 4;

		int32_t residual [ 256 ];

		avc_residual_plane ( decoder, address, 0, residual, lane );
		avc_store_block ( decoder, address, 0, 0, 0, 16, 16, luma, residual, 8 );
		avc_build_chroma ( decoder, address, chroma [ 0 ], chroma [ 1 ], lane );
		avc_keep_motion ( decoder, address );

		return 0;
	} else {
		block.intra = true;
		block.kind = best_kind;
		block.chroma_mode = avc_chroma_choice ( decoder, address, source );

		for ( int32_t c = 0; c < 2; c++ ) {
			avc_edges edges;

			avc_gather ( decoder, address, 1 + c, 0, 0, 8, 8, false, edges );
			avc_predict_chroma ( edges, 8, 8, block.chroma_mode, 8, 1, chroma [ c ] );
		}

		if ( best_kind == 1 ) {
			int32_t cbp = 0;

			block.wide = true;

			for ( int32_t b8 = 0; b8 < 4; b8++ ) {
				int32_t count = 0;

				for ( int32_t k = 0; k < 64; k++ ) {
					work.wide [ 0 ] [ b8 ] [ k ] = eight.wide_levels [ b8 ] [ k ];
					count += eight.wide_levels [ b8 ] [ k ] != 0 ? 1 : 0;
				}

				for ( int32_t k = 0; k < 4; k++ ) {
					block.counts [ 0 ] [ b8 * 4 + k ] = static_cast < uint8_t > ( count );
					block.modes [ avc_luma_index ( ( b8 & 1 ) * 2 + ( k & 1 ), ( b8 >> 1 ) * 2 + ( k >> 1 ) ) ] = static_cast < int8_t > ( eight.modes8 [ b8 ] );
				}

				cbp |= count != 0 ? 1 << b8 : 0;
			}

			block.cbp = cbp | avc_chroma_levels ( decoder, address, source, chroma, true, work ) << 4;
		} else if ( best_kind == 0 ) {
			int32_t cbp = 0;

			for ( int32_t blk = 0; blk < 16; blk++ ) {
				int32_t count = 0;

				block.modes [ blk ] = static_cast < int8_t > ( plan.modes [ blk ] );

				for ( int32_t k = 0; k < 16; k++ ) {
					work.ac [ 0 ] [ blk ] [ k ] = plan.levels [ blk ] [ k ];
					count += plan.levels [ blk ] [ k ] != 0 ? 1 : 0;
				}

				block.counts [ 0 ] [ blk ] = static_cast < uint8_t > ( count );
				cbp |= count != 0 ? 1 << ( blk / 4 ) : 0;
			}

			block.cbp = cbp | avc_chroma_levels ( decoder, address, source, chroma, true, work ) << 4;
		} else {
			avc_edges edges;
			int32_t prediction [ 256 ];
			int32_t dc [ 16 ];
			int32_t counts [ 16 ];
			bool any = false;

			avc_gather ( decoder, address, 0, 0, 0, 16, 16, false, edges );
			avc_predict_large ( edges, i16_mode, 8, prediction );
			work.i16_mode = i16_mode;

			for ( int32_t blk = 0; blk < 16; blk++ ) {
				int32_t bx = avc_block_x [ blk ];
				int32_t by = avc_block_y [ blk ];
				int32_t difference [ 16 ];
				int32_t coefficients [ 16 ];

				for ( int32_t y = 0; y < 4; y++ )
					for ( int32_t x = 0; x < 4; x++ )
						difference [ y * 4 + x ] = source.luma [ ( by * 4 + y ) * 16 + bx * 4 + x ] - prediction [ ( by * 4 + y ) * 16 + bx * 4 + x ];

				avc_core4 ( difference, coefficients );
				dc [ by * 4 + bx ] = coefficients [ 0 ];
				counts [ blk ] = avc_quant4 ( coefficients, qp, true, 0, true, work.ac [ 0 ] [ blk ] );
				any = any || counts [ blk ] != 0;
			}

			avc_quant_luma_dc ( dc, qp, 0, work.dc [ 0 ] );
			work.has_dc [ 0 ] = true;

			for ( int32_t blk = 0; blk < 16; blk++ ) {
				block.counts [ 0 ] [ blk ] = static_cast < uint8_t > ( any ? counts [ blk ] : 0 );

				for ( int32_t k = 0; !any && k < 16; k++ )
					work.ac [ 0 ] [ blk ] [ k ] = 0;
			}

			int32_t chroma_cbp = avc_chroma_levels ( decoder, address, source, chroma, true, work );

			block.cbp = ( any ? 15 : 0 ) | chroma_cbp << 4;
			itype = 1 + i16_mode + 4 * chroma_cbp + 12 * ( any ? 1 : 0 );
		}
	}

	avc_build_lane ( decoder, address, lane );

	return itype;
}

void media::avc_encode_picture ( avc_encoder& encoder, const picture& from, int32_t kind, int32_t display, base::list < uint8_t >& out ) {
	avc_decoder& decoder = encoder.machine [ 0 ];
	bool key = kind == 2;
	bool bipredictive = kind == 1;
	avc_header head;
	base::list < uint8_t > rbsp;
	base::list < uint8_t > unit;
	base::bits_out bits;
	avc_arith engine;

	out.clear ( );
	avc_load ( encoder, from );

	if ( key ) {
		encoder.since_key = 0;
		encoder.frame_num = 0;
		encoder.idr_id = ( encoder.idr_id + 1 ) & 1;
		encoder.key_display = display;
	}

	int32_t order = ( ( display - encoder.key_display ) * 2 ) & 0xFFFF;
	int32_t base_qp = encoder.qp;
	int32_t base_lambda = encoder.lambda;
	int32_t qp_step = bipredictive ? base::least ( 2, 51 - base_qp ) : 0;

	encoder.qp = base_qp + qp_step;
	encoder.lambda = qp_step == 2 ? ( base_lambda * 5 + 2 ) / 4 : base_lambda;
	head.unit = key ? 5 : 1;
	head.reference = bipredictive ? 0 : 3;
	head.idr = key;
	head.kind = kind;
	head.set = 0;
	head.frame_num = encoder.frame_num;
	head.idr_id = encoder.idr_id;
	head.order_lsb = order;
	head.spatial = bipredictive;
	head.active [ 0 ] = key ? 0 : bipredictive ? 1 : base::clamp ( encoder.since_key, 1, encoder.references );
	head.active [ 1 ] = bipredictive ? 1 : 0;
	head.qp = encoder.qp;
	avc_begin_slice ( decoder, head );

	bits.out = &rbsp;
	avc_put_ue ( bits, 0 );
	avc_put_ue ( bits, key ? 7 : bipredictive ? 6 : 5 );
	avc_put_ue ( bits, 0 );
	base::bits_put ( bits, static_cast < uint32_t > ( encoder.frame_num ), 16 );

	if ( key )
		avc_put_ue ( bits, static_cast < uint32_t > ( encoder.idr_id ) );

	if ( encoder.bframes )
		base::bits_put ( bits, static_cast < uint32_t > ( order ), 16 );

	if ( bipredictive )
		base::bits_put ( bits, 1, 1 );

	if ( !key ) {
		bool override = bipredictive || head.active [ 0 ] != encoder.references;

		base::bits_put ( bits, override ? 1 : 0, 1 );

		if ( override )
			avc_put_ue ( bits, static_cast < uint32_t > ( head.active [ 0 ] - 1 ) );

		if ( override && bipredictive )
			avc_put_ue ( bits, static_cast < uint32_t > ( head.active [ 1 ] - 1 ) );

		base::bits_put ( bits, 0, 1 );

		if ( bipredictive )
			base::bits_put ( bits, 0, 1 );
	}

	if ( key ) {
		base::bits_put ( bits, 0, 1 );
		base::bits_put ( bits, 0, 1 );
	} else {
		if ( !bipredictive )
			base::bits_put ( bits, 0, 1 );

		avc_put_ue ( bits, 0 );
	}

	avc_put_se ( bits, qp_step );

	while ( ( bits.count & 7 ) != 0 )
		base::bits_put ( bits, 1, 1 );

	avc_arith_start ( engine, bits, head.kind, 0, encoder.qp );

	decoder.scan = 0;
	avc_wave_run ( encoder, decoder, engine );
	base::bits_align ( bits );
	avc_escape ( rbsp, key ? 0x65 : bipredictive ? 0x01 : 0x61, unit );
	out.push ( static_cast < uint8_t > ( unit.count ( ) >> 24 ) );
	out.push ( static_cast < uint8_t > ( unit.count ( ) >> 16 ) );
	out.push ( static_cast < uint8_t > ( unit.count ( ) >> 8 ) );
	out.push ( static_cast < uint8_t > ( unit.count ( ) ) );

	for ( uint8_t byte : unit )
		out.push ( byte );

	avc_finish ( decoder );
	avc_release ( decoder );

	if ( !bipredictive ) {
		encoder.frame_num = ( encoder.frame_num + 1 ) & 0xFFFF;
		encoder.since_key++;
	}

	encoder.qp = base_qp;
	encoder.lambda = base_lambda;
	encoder.made++;
	encoder.last_key = key;
}

void media::avc_encode_frame ( avc_encoder& encoder, const picture& from, base::list < uint8_t >& out ) {
	bool key = encoder.made == 0 || encoder.since_key >= encoder.key_interval;

	avc_encode_picture ( encoder, from, key ? 2 : 0, encoder.made, out );
}

void media::avc_hold ( avc_encoder& encoder, const picture& from ) {
	encoder.held.width = from.width;
	encoder.held.height = from.height;
	encoder.held.rgba.resize ( from.rgba.count ( ) );
	host::share_copy ( encoder.held.rgba.data ( ), from.rgba.data ( ), static_cast < size_t > ( from.rgba.count ( ) ) );
	encoder.holding = true;
}

void media::avc_encode_push ( avc_encoder& encoder, const picture& from, base::list < avc_access >& units ) {
	int32_t display = encoder.pushed++;

	if ( !encoder.bframes ) {
		avc_access& made = units.emplace ( );

		avc_encode_frame ( encoder, from, made.bytes );
		made.display = display;
		made.key = encoder.last_key;

		return;
	}

	bool key = display == 0 || display - encoder.key_display >= encoder.key_interval;

	if ( key ) {
		if ( encoder.holding ) {
			avc_access& late = units.emplace ( );

			avc_encode_picture ( encoder, encoder.held, 0, display - 1, late.bytes );
			late.display = display - 1;
			encoder.holding = false;
		}

		avc_access& made = units.emplace ( );

		avc_encode_picture ( encoder, from, 2, display, made.bytes );
		made.display = display;
		made.key = true;

		return;
	}

	if ( !encoder.holding ) {
		avc_hold ( encoder, from );

		return;
	}

	avc_access& next = units.emplace ( );

	avc_encode_picture ( encoder, from, 0, display, next.bytes );
	next.display = display;

	avc_access& between = units.emplace ( );

	avc_encode_picture ( encoder, encoder.held, 1, display - 1, between.bytes );
	between.display = display - 1;
	encoder.holding = false;
}

void media::avc_encode_flush ( avc_encoder& encoder, base::list < avc_access >& units ) {
	if ( !encoder.holding )
		return;

	avc_access& late = units.emplace ( );

	avc_encode_picture ( encoder, encoder.held, 0, encoder.pushed - 1, late.bytes );
	late.display = encoder.pushed - 1;
	encoder.holding = false;
}