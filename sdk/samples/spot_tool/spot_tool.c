#include "../../slate_plugin.h"

typedef struct spot_settings {
	int made;
} spot_settings;

spot_settings spot_now = { 0 };

void spot_add ( char* out, int room, int* used, const char* text ) {
	while ( *text && *used + 1 < room )
		out [ ( *used )++ ] = *text++;

	out [ *used ] = 0;
}

void spot_number ( char* out, int room, int* used, int value ) {
	char digits [ 12 ];
	int count = 0;

	if ( value < 0 ) {
		spot_add ( out, room, used, "-" );
		value = -value;
	}

	do {
		digits [ count++ ] = ( char ) ( '0' + value % 10 );
		value /= 10;
	} while ( value > 0 && count < 11 );

	while ( count > 0 && *used + 1 < room )
		out [ ( *used )++ ] = digits [ --count ];

	out [ *used ] = 0;
}

float spot_root ( float value ) {
	float guess = value > 1.0f ? value * 0.5f : 1.0f;

	for ( int i = 0; i < 24; i++ )
		guess = 0.5f * ( guess + value / guess );

	return guess;
}

int spot_use ( const slate_host* host, const slate_tool_event* event ) {
	char call [ 256 ];
	char answer [ 512 ];
	char name [ 32 ];
	int used = 0;
	int named = 0;
	float dx = event->x - event->start_x;
	float dy = event->y - event->start_y;
	int size = ( int ) ( 2.0f * spot_root ( dx * dx + dy * dy ) + 0.5f );

	if ( event->step != SLATE_TOOL_RELEASE )
		return 1;

	if ( size < 24 )
		size = 24;

	spot_now.made++;
	spot_add ( name, 32, &named, "Spot " );
	spot_number ( name, 32, &named, spot_now.made );
	spot_add ( call, 256, &used, "{\"name\": \"" );
	spot_add ( call, 256, &used, name );
	spot_add ( call, 256, &used, "\", \"shape\": \"ellipse\", \"width\": " );
	spot_number ( call, 256, &used, size );
	spot_add ( call, 256, &used, ", \"height\": " );
	spot_number ( call, 256, &used, size );
	spot_add ( call, 256, &used, event->shift ? ", \"color\": \"#ff8a3d\"}" : ", \"color\": \"#fff4c8\"}" );

	if ( !host->call ( "layer_add_shape", call, answer, 512 ) )
		return 0;

	used = 0;
	spot_add ( call, 256, &used, "{\"layer\": \"" );
	spot_add ( call, 256, &used, name );
	spot_add ( call, 256, &used, "\", \"property\": \"position\", \"value\": [" );
	spot_number ( call, 256, &used, ( int ) event->start_x );
	spot_add ( call, 256, &used, ", " );
	spot_number ( call, 256, &used, ( int ) event->start_y );
	spot_add ( call, 256, &used, "]}" );

	return host->call ( "property_set", call, answer, 512 );
}

const slate_tool spot_tools [ 1 ] = {
	{ "sample_spot", "Spot", "Drag out from a center to draw a round spot as big as the drag; Shift makes it orange.", spot_use }
};

const slate_plugin spot_plugin = { SLATE_PLUGIN_VERSION, "Sample Spot Tool", "The plugin SDK's tool sample: a viewer tool that draws a round spot where you drag.", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, spot_tools, 1 };

SLATE_EXPORT const slate_plugin* slate_plugin_main ( const slate_host* host ) {
	return host->version >= SLATE_PLUGIN_VERSION ? &spot_plugin : 0;
}