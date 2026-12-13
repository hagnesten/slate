#include "media/fonts/kerning/kerning.h"

int32_t media::kerning_coverage ( const font_face& face, uint32_t at, int32_t glyph ) {
	uint32_t format = font_u16 ( face, at );
	uint32_t count = font_u16 ( face, at + 2 );
	uint32_t low = 0;
	uint32_t high = count;
	uint32_t wanted = static_cast < uint32_t > ( glyph );

	while ( low < high ) {
		uint32_t middle = ( low + high ) / 2;

		if ( format == 1 ) {
			uint32_t here = font_u16 ( face, at + 4 + middle * 2 );

			if ( wanted < here )
				high = middle;
			else if ( wanted > here )
				low = middle + 1;
			else
				return static_cast < int32_t > ( middle );
		} else if ( format == 2 ) {
			uint32_t record = at + 4 + middle * 6;
			uint32_t first = font_u16 ( face, record );
			uint32_t last = font_u16 ( face, record + 2 );

			if ( wanted < first )
				high = middle;
			else if ( wanted > last )
				low = middle + 1;
			else
				return static_cast < int32_t > ( font_u16 ( face, record + 4 ) + wanted - first );
		} else {
			return -1;
		}
	}

	return -1;
}

int32_t media::kerning_class ( const font_face& face, uint32_t at, int32_t glyph ) {
	uint32_t format = font_u16 ( face, at );
	uint32_t wanted = static_cast < uint32_t > ( glyph );

	if ( format == 1 ) {
		uint32_t first = font_u16 ( face, at + 2 );
		uint32_t count = font_u16 ( face, at + 4 );

		return wanted >= first && wanted < first + count ? static_cast < int32_t > ( font_u16 ( face, at + 6 + ( wanted - first ) * 2 ) ) : 0;
	}

	if ( format != 2 )
		return 0;

	uint32_t low = 0;
	uint32_t high = font_u16 ( face, at + 2 );

	while ( low < high ) {
		uint32_t middle = ( low + high ) / 2;
		uint32_t record = at + 4 + middle * 6;

		if ( wanted < font_u16 ( face, record ) )
			high = middle;
		else if ( wanted > font_u16 ( face, record + 2 ) )
			low = middle + 1;
		else
			return static_cast < int32_t > ( font_u16 ( face, record + 4 ) );
	}

	return 0;
}

int32_t media::kerning_value_size ( uint32_t format ) {
	int32_t size = 0;

	for ( int32_t bit = 0; bit < 8; bit++ )
		size += ( format >> bit ) & 1 ? 2 : 0;

	return size;
}

int32_t media::kerning_advance ( const font_face& face, uint32_t record, uint32_t format ) {
	if ( !( format & 4 ) )
		return 0;

	return font_s16 ( face, record + static_cast < uint32_t > ( kerning_value_size ( format & 3 ) ) );
}

void media::kerning_add_lookup ( font_face& face, uint32_t lookup ) {
	uint32_t kind = font_u16 ( face, lookup );
	uint32_t count = font_u16 ( face, lookup + 4 );

	for ( uint32_t i = 0; i < count && face.pairs.count ( ) < kerning_tables; i++ ) {
		uint32_t table = lookup + font_u16 ( face, lookup + 6 + i * 2 );
		uint32_t real = kind;

		if ( kind == 9 ) {
			real = font_u16 ( face, table + 2 );
			table += font_u32 ( face, table + 4 );
		}

		uint32_t format = font_u16 ( face, table );

		if ( real == 2 && ( format == 1 || format == 2 ) )
			face.pairs.push ( table );
	}
}

void media::kerning_read ( font_face& face ) {
	uint32_t gpos = font_table ( face, "GPOS" );
	uint32_t kern = font_table ( face, "kern" );

	face.pairs.clear ( );
	face.kern_at = 0;
	face.kern_count = 0;

	if ( gpos ) {
		uint32_t features = gpos + font_u16 ( face, gpos + 6 );
		uint32_t lookups = gpos + font_u16 ( face, gpos + 8 );
		uint32_t feature_count = font_u16 ( face, features );
		uint32_t lookup_count = font_u16 ( face, lookups );
		base::list < uint32_t > seen;

		for ( uint32_t f = 0; f < feature_count; f++ ) {
			uint32_t record = features + 2 + f * 6;

			if ( font_u32 ( face, record ) != 0x6B65726Eu )
				continue;

			uint32_t feature = features + font_u16 ( face, record + 4 );
			uint32_t indices = font_u16 ( face, feature + 2 );

			for ( uint32_t k = 0; k < indices; k++ ) {
				uint32_t which = font_u16 ( face, feature + 4 + k * 2 );
				bool known = which >= lookup_count;

				for ( uint32_t done : seen )
					known = known || done == which;

				if ( known )
					continue;

				seen.push ( which );
				kerning_add_lookup ( face, lookups + font_u16 ( face, lookups + 2 + which * 2 ) );
			}
		}
	}

	if ( kern && font_u16 ( face, kern ) == 0 && font_u16 ( face, kern + 2 ) > 0 ) {
		uint32_t table = kern + 4;
		uint32_t coverage = font_u16 ( face, table + 4 );

		if ( ( coverage >> 8 ) == 0 && ( coverage & 1 ) ) {
			face.kern_at = table + 14;
			face.kern_count = font_u16 ( face, table + 6 );
		}
	}
}

bool media::kerning_pair ( const font_face& face, uint32_t table, int32_t left, int32_t right, float& out ) {
	uint32_t format = font_u16 ( face, table );
	int32_t covered = kerning_coverage ( face, table + font_u16 ( face, table + 2 ), left );
	uint32_t first_format = font_u16 ( face, table + 4 );
	uint32_t second_format = font_u16 ( face, table + 6 );
	uint32_t first_size = static_cast < uint32_t > ( kerning_value_size ( first_format ) );
	uint32_t second_size = static_cast < uint32_t > ( kerning_value_size ( second_format ) );

	if ( covered < 0 )
		return false;

	if ( format == 1 ) {
		if ( static_cast < uint32_t > ( covered ) >= font_u16 ( face, table + 8 ) )
			return false;

		uint32_t set = table + font_u16 ( face, table + 10 + static_cast < uint32_t > ( covered ) * 2 );
		uint32_t step = 2 + first_size + second_size;
		uint32_t low = 0;
		uint32_t high = font_u16 ( face, set );

		while ( low < high ) {
			uint32_t middle = ( low + high ) / 2;
			uint32_t record = set + 2 + middle * step;
			uint32_t second = font_u16 ( face, record );

			if ( static_cast < uint32_t > ( right ) < second )
				high = middle;
			else if ( static_cast < uint32_t > ( right ) > second )
				low = middle + 1;
			else {
				out = static_cast < float > ( kerning_advance ( face, record + 2, first_format ) );

				return true;
			}
		}

		return false;
	}

	uint32_t first_classes = font_u16 ( face, table + 12 );
	uint32_t second_classes = font_u16 ( face, table + 14 );
	uint32_t a = static_cast < uint32_t > ( kerning_class ( face, table + font_u16 ( face, table + 8 ), left ) );
	uint32_t b = static_cast < uint32_t > ( kerning_class ( face, table + font_u16 ( face, table + 10 ), right ) );

	if ( a >= first_classes || b >= second_classes )
		return false;

	uint32_t record = table + 16 + ( a * second_classes + b ) * ( first_size + second_size );

	out = static_cast < float > ( kerning_advance ( face, record, first_format ) );

	return true;
}

float media::font_kern ( const font_face& face, int32_t left, int32_t right ) {
	float found = 0.0f;

	if ( !face.ready || left <= 0 || right <= 0 )
		return 0.0f;

	for ( uint32_t table : face.pairs )
		if ( kerning_pair ( face, table, left, right, found ) && found != 0.0f )
			return found;

	if ( !face.kern_count )
		return 0.0f;

	uint32_t key = ( static_cast < uint32_t > ( left ) << 16 ) | static_cast < uint32_t > ( right );
	uint32_t low = 0;
	uint32_t high = face.kern_count;

	while ( low < high ) {
		uint32_t middle = ( low + high ) / 2;
		uint32_t record = face.kern_at + middle * 6;
		uint32_t here = font_u32 ( face, record );

		if ( key < here )
			high = middle;
		else if ( key > here )
			low = middle + 1;
		else
			return static_cast < float > ( font_s16 ( face, record + 4 ) );
	}

	return 0.0f;
}