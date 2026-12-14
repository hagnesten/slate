#include "../../slate_plugin.h"

typedef struct ppm_reader {
	const unsigned char* data;
	long long size;
	long long at;
} ppm_reader;

int ppm_space ( unsigned char one ) {
	return one == ' ' || one == '\t' || one == '\r' || one == '\n';
}

void ppm_skip ( ppm_reader* from ) {
	while ( from->at < from->size ) {
		if ( ppm_space ( from->data [ from->at ] ) ) {
			from->at++;
		} else if ( from->data [ from->at ] == '#' ) {
			while ( from->at < from->size && from->data [ from->at ] != '\n' )
				from->at++;
		} else {
			return;
		}
	}
}

int ppm_number ( ppm_reader* from, int* out ) {
	int made = 0;
	int any = 0;

	ppm_skip ( from );

	while ( from->at < from->size && from->data [ from->at ] >= '0' && from->data [ from->at ] <= '9' ) {
		if ( made > 100000000 )
			return 0;

		made = made * 10 + ( from->data [ from->at ] - '0' );
		from->at++;
		any = 1;
	}

	*out = made;

	return any;
}

int ppm_header ( const unsigned char* data, long long size, int* kind, int* width, int* height, int* most, long long* body ) {
	ppm_reader from = { data, size, 2 };

	if ( size < 3 || data [ 0 ] != 'P' || ( data [ 1 ] != '3' && data [ 1 ] != '6' && data [ 1 ] != '2' && data [ 1 ] != '5' ) )
		return 0;

	*kind = data [ 1 ] - '0';

	if ( !ppm_number ( &from, width ) || !ppm_number ( &from, height ) || !ppm_number ( &from, most ) )
		return 0;

	if ( *width < 1 || *height < 1 || *most < 1 || *most > 65535 )
		return 0;

	*body = from.at + 1;

	return 1;
}

int ppm_probe ( const slate_host* host, const unsigned char* data, long long size ) {
	int kind = 0;
	int width = 0;
	int height = 0;
	int most = 0;
	long long body = 0;

	return ppm_header ( data, size, &kind, &width, &height, &most, &body );
}

int ppm_measure ( const slate_host* host, const unsigned char* data, long long size, int* width, int* height ) {
	int kind = 0;
	int most = 0;
	long long body = 0;

	return ppm_header ( data, size, &kind, width, height, &most, &body );
}

int ppm_decode ( const slate_host* host, const unsigned char* data, long long size, slate_image* target ) {
	int kind = 0;
	int width = 0;
	int height = 0;
	int most = 0;
	long long body = 0;

	if ( !ppm_header ( data, size, &kind, &width, &height, &most, &body ) || width != target->width || height != target->height )
		return 0;

	int channels = kind == 3 || kind == 6 ? 3 : 1;
	int wide = most > 255 ? 2 : 1;
	ppm_reader from = { data, size, body };
	float scale = 1.0f / ( float ) most;

	for ( long long i = 0; i < ( long long ) width * height; i++ ) {
		float* pixel = target->pixels + i * 4;

		for ( int c = 0; c < channels; c++ ) {
			int value = 0;

			if ( kind == 3 || kind == 2 ) {
				if ( !ppm_number ( &from, &value ) )
					return 0;
			} else {
				if ( from.at + wide > size )
					return 0;

				value = wide == 2 ? data [ from.at ] * 256 + data [ from.at + 1 ] : data [ from.at ];
				from.at += wide;
			}

			pixel [ c ] = ( float ) value * scale;
		}

		if ( channels == 1 ) {
			pixel [ 1 ] = pixel [ 0 ];
			pixel [ 2 ] = pixel [ 0 ];
		}

		pixel [ 3 ] = 1.0f;
	}

	return 1;
}

const slate_importer ppm_importers [ 1 ] = {
	{ "Portable pixmap", "Reads .ppm and .pgm pictures, text or binary, 8 or 16 bits.", ".ppm;.pgm;.pnm", ppm_probe, ppm_measure, ppm_decode }
};

const slate_plugin ppm_plugin = { SLATE_PLUGIN_VERSION, "Sample PPM Importer", "The plugin SDK's importer sample.", 0, 0, 0, 0, ppm_importers, 1 };

SLATE_EXPORT const slate_plugin* slate_plugin_main ( const slate_host* host ) {
	return host->version >= SLATE_PLUGIN_VERSION ? &ppm_plugin : 0;
}