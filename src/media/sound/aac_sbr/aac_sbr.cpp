#include "media/sound/aac_sbr/aac_sbr.h"
#include "media/sound/aac_sbr_bands/aac_sbr_bands.h"
#include "media/sound/aac_sbr_adjust/aac_sbr_adjust.h"
#include "media/sound/aac_ps/aac_ps.h"

void media::sbr_prepare ( sbr_state& sbr ) {
	sbr.kx [ 0 ] = sbr.kx [ 1 ];
	sbr_turnoff ( sbr );
	sbr.data [ 0 ].synthesis_offset = sbr_synthesis_size - ( 1280 - 128 );
	sbr.data [ 1 ].synthesis_offset = sbr_synthesis_size - ( 1280 - 128 );
}

void media::sbr_apply ( const sbr_transform& with, sbr_state& sbr, int32_t element, float* left, float* right ) {
	int32_t channels = element == 1 ? 2 : 1;

	if ( element != sbr.element )
		sbr_turnoff ( sbr );

	if ( sbr.start && !sbr.ready )
		sbr_turnoff ( sbr );

	if ( !sbr.pushed ) {
		sbr.kx [ 0 ] = sbr.kx [ 1 ];
		sbr.m [ 0 ] = sbr.m [ 1 ];
	}
	else
		sbr.pushed = false;

	if ( sbr.start ) {
		sbr_dequant ( sbr, element );
		sbr.ready = false;
	}

	for ( int32_t c = 0; c < channels; c++ ) {
		sbr_channel& channel = sbr.data [ c ];

		sbr_analysis ( with, c ? right : left, channel.analysis, &sbr.scratch [ 0 ] [ 0 ], channel.w [ channel.y_pos ] );
		sbr_low_generate ( sbr, channel.w, channel.y_pos );
		channel.y_pos ^= 1;

		if ( sbr.start ) {
			sbr_inverse_filter ( sbr );
			sbr_chirp ( sbr, channel );
			sbr_high_generate ( sbr, channel );

			if ( sbr_mapping ( sbr, channel ) ) {
				sbr_estimate ( sbr, channel );
				sbr_gains ( sbr, channel );
				sbr_assemble ( sbr, channel, channel.y [ channel.y_pos ] );
			}
		}

		sbr_build_x ( sbr, sbr.x [ c ], channel.y [ 1 - channel.y_pos ], channel.y [ channel.y_pos ], c );
	}

	if ( sbr.parametric && right ) {
		if ( sbr.ps.start )
			ps_apply ( sbr.ps, sbr.x [ 0 ], sbr.x [ 1 ], sbr.kx [ 1 ] + sbr.m [ 1 ] );
		else
			for ( int32_t p = 0; p < 2; p++ )
				for ( int32_t i = 0; i < 38; i++ )
					for ( int32_t k = 0; k < 64; k++ )
						sbr.x [ 1 ] [ p ] [ i ] [ k ] = sbr.x [ 0 ] [ p ] [ i ] [ k ];

		channels = 2;
	}

	sbr_synthesis ( with, left, sbr.x [ 0 ], sbr.scratch, sbr.data [ 0 ].synthesis, sbr.data [ 0 ].synthesis_offset );

	if ( channels == 2 )
		sbr_synthesis ( with, right, sbr.x [ 1 ], sbr.scratch, sbr.data [ 1 ].synthesis, sbr.data [ 1 ].synthesis_offset );
}