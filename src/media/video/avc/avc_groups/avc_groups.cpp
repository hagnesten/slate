#include "media/video/avc/avc_groups/avc_groups.h"
#include "base/math/math.h"

void media::avc_box_out ( uint8_t* map, int32_t width, int32_t height, int32_t count, bool direction ) {
	int32_t turn = direction ? 1 : 0;
	int32_t x = ( width - turn ) / 2;
	int32_t y = ( height - turn ) / 2;
	int32_t left = x;
	int32_t top = y;
	int32_t right = x;
	int32_t bottom = y;
	int32_t step_x = turn - 1;
	int32_t step_y = turn;
	int32_t guard = 0;

	for ( int32_t i = 0; i < width * height; i++ )
		map [ i ] = 1;

	for ( int32_t k = 0; k < count && guard < 8 * width * height + 16; guard++ ) {
		bool vacant = map [ y * width + x ] == 1;

		if ( vacant )
			map [ y * width + x ] = 0;

		if ( step_x == -1 && x == left ) {
			left = base::most ( left - 1, 0 );
			x = left;
			step_x = 0;
			step_y = 2 * turn - 1;
		} else if ( step_x == 1 && x == right ) {
			right = base::least ( right + 1, width - 1 );
			x = right;
			step_x = 0;
			step_y = 1 - 2 * turn;
		} else if ( step_y == -1 && y == top ) {
			top = base::most ( top - 1, 0 );
			y = top;
			step_x = 1 - 2 * turn;
			step_y = 0;
		} else if ( step_y == 1 && y == bottom ) {
			bottom = base::least ( bottom + 1, height - 1 );
			y = bottom;
			step_x = 2 * turn - 1;
			step_y = 0;
		} else {
			x += step_x;
			y += step_y;
		}

		k += vacant ? 1 : 0;
	}
}

void media::avc_unit_map ( const avc_decoder& decoder, uint8_t* map, int32_t units ) {
	const avc_picture_set& set = *decoder.set;
	int32_t width = decoder.sequence->width_mbs;
	int32_t height = units / base::most ( width, 1 );
	int32_t groups = set.groups;
	int32_t in_first = base::least ( decoder.head.group_cycle * set.group_rate, units );
	int32_t upper_left = set.group_direction ? units - in_first : in_first;
	uint8_t direction = set.group_direction ? 1 : 0;

	for ( int32_t i = 0; i < units; i++ )
		map [ i ] = 0;

	if ( groups <= 1 )
		return;

	if ( set.group_type == 0 ) {
		for ( int32_t i = 0; i < units; ) {
			for ( int32_t g = 0; g < groups && i < units; g++ ) {
				for ( int32_t j = 0; j < set.run_lengths [ g ] && i + j < units; j++ )
					map [ i + j ] = static_cast < uint8_t > ( g );

				i += set.run_lengths [ g ];
			}
		}
	} else if ( set.group_type == 1 ) {
		for ( int32_t i = 0; i < units; i++ )
			map [ i ] = static_cast < uint8_t > ( ( ( i % width ) + ( ( ( i / width ) * groups ) / 2 ) ) % groups );
	} else if ( set.group_type == 2 ) {
		for ( int32_t i = 0; i < units; i++ )
			map [ i ] = static_cast < uint8_t > ( groups - 1 );

		for ( int32_t g = groups - 2; g >= 0; g-- )
			for ( int32_t y = set.top_left [ g ] / width; y <= set.bottom_right [ g ] / width; y++ )
				for ( int32_t x = set.top_left [ g ] % width; x <= set.bottom_right [ g ] % width; x++ )
					if ( y * width + x < units )
						map [ y * width + x ] = static_cast < uint8_t > ( g );
	} else if ( set.group_type == 3 ) {
		avc_box_out ( map, width, height, in_first, set.group_direction );
	} else if ( set.group_type == 4 ) {
		for ( int32_t i = 0; i < units; i++ )
			map [ i ] = i < upper_left ? direction : static_cast < uint8_t > ( 1 - direction );
	} else if ( set.group_type == 5 ) {
		int32_t k = 0;

		for ( int32_t j = 0; j < width; j++ )
			for ( int32_t i = 0; i < height; i++ )
				map [ i * width + j ] = k++ < upper_left ? direction : static_cast < uint8_t > ( 1 - direction );
	} else {
		for ( int32_t i = 0; i < units && i < set.group_ids.count ( ); i++ )
			map [ i ] = set.group_ids [ i ];
	}
}

void media::avc_group_map ( avc_decoder& decoder ) {
	const avc_sequence& sequence = *decoder.sequence;
	int32_t width = sequence.width_mbs;
	int32_t units = width * sequence.map_height;
	int32_t total = decoder.width_mbs * decoder.height_mbs;
	base::list < uint8_t > map;

	decoder.groups.resize ( total );
	map.resize ( units );
	avc_unit_map ( decoder, map.data ( ), units );

	for ( int32_t i = 0; i < total; i++ ) {
		int32_t unit = i;

		if ( !sequence.frames_only && !decoder.field_picture )
			unit = decoder.mbaff ? i / 2 : ( i / ( 2 * width ) ) * width + ( i % width );

		decoder.groups [ i ] = unit < units ? map [ unit ] : 0;
	}
}

int32_t media::avc_next_address ( const avc_decoder& decoder, int32_t address ) {
	int32_t total = decoder.groups.count ( );
	int32_t i = address + 1;

	while ( i < total && decoder.groups [ i ] != decoder.groups [ address ] )
		i++;

	return i;
}