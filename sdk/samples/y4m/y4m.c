#include "../../slate_plugin.h"

typedef struct y4m_line {
	char text [ 128 ];
	int used;
} y4m_line;

void y4m_add ( y4m_line* line, const char* text ) {
	while ( *text && line->used + 1 < 128 )
		line->text [ line->used++ ] = *text++;

	line->text [ line->used ] = 0;
}

void y4m_number ( y4m_line* line, long long value ) {
	char digits [ 24 ];
	int count = 0;

	do {
		digits [ count++ ] = ( char ) ( '0' + value % 10 );
		value /= 10;
	} while ( value > 0 && count < 23 );

	while ( count > 0 && line->used + 1 < 128 )
		line->text [ line->used++ ] = digits [ --count ];

	line->text [ line->used ] = 0;
}

unsigned char y4m_byte ( float value ) {
	float scaled = value * 255.0f + 0.5f;

	return ( unsigned char ) ( scaled < 0.0f ? 0.0f : scaled > 255.0f ? 255.0f : scaled );
}

int y4m_begin ( const slate_host* host, slate_export* out ) {
	y4m_line line = { { 0 }, 0 };
	long long rate = ( long long ) ( out->rate * 1000.0 + 0.5 );

	out->user = host->memory ( ( unsigned long long ) out->width * out->height * 3 );

	if ( !out->user )
		return 0;

	y4m_add ( &line, "YUV4MPEG2 W" );
	y4m_number ( &line, out->width );
	y4m_add ( &line, " H" );
	y4m_number ( &line, out->height );
	y4m_add ( &line, " F" );
	y4m_number ( &line, rate );
	y4m_add ( &line, ":1000 Ip A1:1 C444 XCOLORRANGE=FULL\n" );

	return out->write ( out->sink, line.text, line.used );
}

int y4m_frame ( const slate_host* host, slate_export* out, const slate_image* picture, int index ) {
	unsigned char* planes = ( unsigned char* ) out->user;
	long long area = ( long long ) picture->width * picture->height;

	( void ) host;
	( void ) index;

	for ( long long i = 0; i < area; i++ ) {
		const float* pixel = picture->pixels + i * 4;
		float alpha = pixel [ 3 ];
		float r = pixel [ 0 ] * alpha;
		float g = pixel [ 1 ] * alpha;
		float b = pixel [ 2 ] * alpha;
		float y = 0.2126f * r + 0.7152f * g + 0.0722f * b;

		planes [ i ] = y4m_byte ( y );
		planes [ area + i ] = y4m_byte ( ( b - y ) / 1.8556f + 0.5f );
		planes [ area * 2 + i ] = y4m_byte ( ( r - y ) / 1.5748f + 0.5f );
	}

	return out->write ( out->sink, "FRAME\n", 6 ) && out->write ( out->sink, planes, area * 3 );
}

int y4m_finish ( const slate_host* host, slate_export* out ) {
	host->release ( out->user );
	out->user = 0;

	return 1;
}

typedef struct y4m_shape {
	int width;
	int height;
	long long rate_top;
	long long rate_bottom;
	int half;
	int full;
	long long head;
	long long frame_head;
	long long frames;
} y4m_shape;

int y4m_word ( const unsigned char* at, const char* word ) {
	while ( *word )
		if ( *at++ != ( unsigned char ) *word++ )
			return 0;

	return 1;
}

long long y4m_read_number ( const unsigned char* data, long long size, long long* at ) {
	long long made = 0;

	while ( *at < size && data [ *at ] >= '0' && data [ *at ] <= '9' ) {
		made = made * 10 + ( data [ *at ] - '0' );
		( *at )++;

		if ( made > 1000000000ll )
			return -1;
	}

	return made;
}

int y4m_shape_read ( const unsigned char* data, long long size, y4m_shape* shape ) {
	long long at = 10;

	shape->width = 0;
	shape->height = 0;
	shape->rate_top = 25;
	shape->rate_bottom = 1;
	shape->half = 1;
	shape->full = 0;

	if ( size < 16 || !y4m_word ( data, "YUV4MPEG2 " ) )
		return 0;

	while ( at < size && data [ at ] != '\n' ) {
		unsigned char tag = data [ at++ ];

		if ( tag == 'W' )
			shape->width = ( int ) y4m_read_number ( data, size, &at );
		else if ( tag == 'H' )
			shape->height = ( int ) y4m_read_number ( data, size, &at );
		else if ( tag == 'F' ) {
			shape->rate_top = y4m_read_number ( data, size, &at );

			if ( at < size && data [ at ] == ':' ) {
				at++;
				shape->rate_bottom = y4m_read_number ( data, size, &at );
			}
		} else if ( tag == 'C' ) {
			shape->half = !( at + 3 <= size && y4m_word ( data + at, "444" ) );

			if ( !( at + 3 <= size && ( y4m_word ( data + at, "444" ) || y4m_word ( data + at, "420" ) ) ) )
				return 0;
		} else if ( tag == 'X' && at + 15 <= size && y4m_word ( data + at, "COLORRANGE=FULL" ) )
			shape->full = 1;

		while ( at < size && data [ at ] != ' ' && data [ at ] != '\n' )
			at++;

		while ( at < size && data [ at ] == ' ' )
			at++;
	}

	if ( at >= size || shape->width < 2 || shape->height < 2 || shape->width > 16384 || shape->height > 16384 || shape->rate_top <= 0 || shape->rate_bottom <= 0 || ( shape->half && ( shape->width % 2 || shape->height % 2 ) ) )
		return 0;

	shape->head = at + 1;

	long long frame_end = shape->head;

	while ( frame_end < size && data [ frame_end ] != '\n' && frame_end - shape->head < 256 )
		frame_end++;

	if ( frame_end >= size || !y4m_word ( data + shape->head, "FRAME" ) )
		return 0;

	long long area = ( long long ) shape->width * shape->height;
	long long planes = shape->half ? area + area / 2 : area * 3;

	shape->frame_head = frame_end + 1 - shape->head;
	shape->frames = ( size - shape->head ) / ( shape->frame_head + planes );

	return shape->frames > 0;
}

int y4m_probe ( const slate_host* host, const unsigned char* data, long long size ) {
	( void ) host;

	return size >= 10 && y4m_word ( data, "YUV4MPEG2 " );
}

int y4m_measure ( const slate_host* host, const unsigned char* data, long long size, int* width, int* height, double* rate, int* frames ) {
	y4m_shape shape;

	( void ) host;

	if ( !y4m_shape_read ( data, size, &shape ) )
		return 0;

	*width = shape.width;
	*height = shape.height;
	*rate = ( double ) shape.rate_top / ( double ) shape.rate_bottom;
	*frames = shape.frames > 1000000 ? 1000000 : ( int ) shape.frames;

	return 1;
}

int y4m_decode ( const slate_host* host, const unsigned char* data, long long size, int index, slate_image* target ) {
	y4m_shape shape;

	( void ) host;

	if ( !y4m_shape_read ( data, size, &shape ) || index < 0 || index >= shape.frames || target->width != shape.width || target->height != shape.height )
		return 0;

	long long area = ( long long ) shape.width * shape.height;
	long long planes = shape.half ? area + area / 2 : area * 3;
	const unsigned char* frame = data + shape.head + ( long long ) index * ( shape.frame_head + planes ) + shape.frame_head;
	const unsigned char* luma = frame;
	const unsigned char* blue = frame + area;
	const unsigned char* red = blue + ( shape.half ? area / 4 : area );
	int chroma_wide = shape.half ? shape.width / 2 : shape.width;

	if ( !y4m_word ( frame - shape.frame_head, "FRAME" ) )
		return 0;

	for ( int y = 0; y < shape.height; y++ ) {
		for ( int x = 0; x < shape.width; x++ ) {
			long long c = shape.half ? ( long long ) ( y / 2 ) * chroma_wide + x / 2 : ( long long ) y * shape.width + x;
			float lum = shape.full ? luma [ ( long long ) y * shape.width + x ] / 255.0f : ( luma [ ( long long ) y * shape.width + x ] - 16.0f ) / 219.0f;
			float cb = shape.full ? blue [ c ] / 255.0f - 0.5f : ( blue [ c ] - 128.0f ) / 224.0f;
			float cr = shape.full ? red [ c ] / 255.0f - 0.5f : ( red [ c ] - 128.0f ) / 224.0f;
			float* pixel = target->pixels + ( ( long long ) y * shape.width + x ) * 4;

			pixel [ 0 ] = lum + 1.5748f * cr;
			pixel [ 1 ] = lum - 0.1873f * cb - 0.4681f * cr;
			pixel [ 2 ] = lum + 1.8556f * cb;
			pixel [ 3 ] = 1.0f;
		}
	}

	return 1;
}

const slate_movie_importer y4m_importers [ 1 ] = {
	{ "y4m", "YUV4MPEG2 video, 8-bit 4:4:4 or 4:2:0, full or limited range", ".y4m", y4m_probe, y4m_measure, y4m_decode }
};

const slate_exporter y4m_exporters [ 1 ] = {
	{ "y4m", "Uncompressed YUV4MPEG2 video, 8-bit 4:4:4 full range, which players and encoders such as ffmpeg read directly", ".y4m", y4m_begin, y4m_frame, y4m_finish }
};

const slate_plugin y4m_plugin = { SLATE_PLUGIN_VERSION, "Sample Y4M", "The plugin SDK's movie importer and exporter sample: reads and writes YUV4MPEG2 video files.", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, y4m_exporters, 1, y4m_importers, 1 };

SLATE_EXPORT const slate_plugin* slate_plugin_main ( const slate_host* host ) {
	return host->version >= SLATE_PLUGIN_VERSION ? &y4m_plugin : 0;
}