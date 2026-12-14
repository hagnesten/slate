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

const slate_exporter y4m_exporters [ 1 ] = {
	{ "y4m", "Uncompressed YUV4MPEG2 video, 8-bit 4:4:4 full range, which players and encoders such as ffmpeg read directly", ".y4m", y4m_begin, y4m_frame, y4m_finish }
};

const slate_plugin y4m_plugin = { SLATE_PLUGIN_VERSION, "Sample Y4M Export", "The plugin SDK's exporter sample: renders compositions to YUV4MPEG2 video files.", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, y4m_exporters, 1 };

SLATE_EXPORT const slate_plugin* slate_plugin_main ( const slate_host* host ) {
	return host->version >= SLATE_PLUGIN_VERSION ? &y4m_plugin : 0;
}