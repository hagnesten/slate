#include "../../slate_plugin.h"

typedef struct quick_settings {
	int centered;
	float size;
	int added;
} quick_settings;

quick_settings quick_now = { 1, 96.0f, 0 };

void quick_add ( char* out, int room, int* used, const char* text ) {
	while ( *text && *used + 1 < room )
		out [ ( *used )++ ] = *text++;

	out [ *used ] = 0;
}

void quick_number ( char* out, int room, int* used, int value ) {
	char digits [ 12 ];
	int count = 0;

	do {
		digits [ count++ ] = ( char ) ( '0' + value % 10 );
		value /= 10;
	} while ( value > 0 && count < 11 );

	while ( count > 0 && *used + 1 < room )
		out [ ( *used )++ ] = digits [ --count ];

	out [ *used ] = 0;
}

void quick_place ( const slate_host* host, const char* layer ) {
	char call [ 256 ];
	char answer [ 512 ];
	int used = 0;

	if ( !quick_now.centered )
		return;

	quick_add ( call, 256, &used, "{\"layer\": \"" );
	quick_add ( call, 256, &used, layer );
	quick_add ( call, 256, &used, "\", \"property\": \"position\", \"value\": [960, 540]}" );
	host->call ( "property_set", call, answer, 512 );
}

void quick_title ( const slate_host* host ) {
	char call [ 256 ];
	char answer [ 512 ];
	int used = 0;

	quick_add ( call, 256, &used, "{\"name\": \"Quick title\", \"text\": \"Title\", \"color\": \"#ffffff\", \"size\": " );
	quick_number ( call, 256, &used, ( int ) ( quick_now.size + 0.5f ) );
	quick_add ( call, 256, &used, "}" );

	if ( host->call ( "layer_add_text", call, answer, 512 ) ) {
		quick_now.added++;
		quick_place ( host, "Quick title" );
	}
}

void quick_solid ( const slate_host* host ) {
	char answer [ 512 ];

	if ( host->call ( "layer_add_shape", "{\"name\": \"Quick box\", \"shape\": \"rectangle\", \"width\": 480, \"height\": 270, \"color\": \"#2f7d6d\"}", answer, 512 ) ) {
		quick_now.added++;
		quick_place ( host, "Quick box" );
	}
}

void quick_draw ( const slate_host* host, const slate_ui_calls* calls, slate_ui* ui ) {
	char line [ 64 ];
	int used = 0;

	calls->heading ( ui, "Add" );
	calls->columns ( ui, 2 );

	if ( calls->button ( ui, "Title" ) )
		quick_title ( host );

	if ( calls->button ( ui, "Box" ) )
		quick_solid ( host );

	calls->columns ( ui, 1 );
	calls->heading ( ui, "Options" );
	quick_now.centered = calls->toggle ( ui, "Center new layers", quick_now.centered );
	quick_now.size = calls->slider ( ui, "Title size", quick_now.size, 24.0f, 240.0f );
	quick_add ( line, 64, &used, "Added this session: " );
	quick_number ( line, 64, &used, quick_now.added );
	calls->text ( ui, line );
}

const slate_panel quick_panels [ 1 ] = {
	{ "quick_layers", "Quick layers", "Adds a title or a box to the open composition with one click.", quick_draw }
};

const slate_plugin quick_plugin = { SLATE_PLUGIN_VERSION, "Sample Quick Panel", "The plugin SDK's panel sample: a panel with buttons, a checkbox and a slider that build layers through Slate's actions.", 0, 0, 0, 0, 0, 0, quick_panels, 1 };

SLATE_EXPORT const slate_plugin* slate_plugin_main ( const slate_host* host ) {
	return host->version >= SLATE_PLUGIN_VERSION ? &quick_plugin : 0;
}