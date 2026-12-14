#include "../../slate_plugin.h"

typedef struct star_text {
	char* at;
	int room;
	int used;
} star_text;

void star_add ( star_text* out, const char* text ) {
	while ( *text && out->used + 1 < out->room )
		out->at [ out->used++ ] = *text++;

	out->at [ out->used ] = 0;
}

void star_number ( star_text* out, long long value ) {
	char digits [ 24 ];
	int count = 0;

	if ( value < 0 ) {
		star_add ( out, "-" );
		value = -value;
	}

	do {
		digits [ count++ ] = ( char ) ( '0' + value % 10 );
		value /= 10;
	} while ( value > 0 && count < 23 );

	while ( count > 0 && out->used + 1 < out->room )
		out->at [ out->used++ ] = digits [ --count ];

	out->at [ out->used ] = 0;
}

long long star_read ( const char* json, const char* key, long long otherwise ) {
	for ( const char* at = json; *at; at++ ) {
		const char* name = key;
		const char* look = at;

		if ( *look != '"' )
			continue;

		look++;

		while ( *name && *look == *name ) {
			look++;
			name++;
		}

		if ( *name || *look != '"' )
			continue;

		look++;

		while ( *look == ' ' || *look == ':' || *look == '"' )
			look++;

		long long made = 0;
		int any = 0;

		while ( *look >= '0' && *look <= '9' ) {
			made = made * 10 + ( *look - '0' );
			look++;
			any = 1;
		}

		return any ? made : otherwise;
	}

	return otherwise;
}

int star_run ( const slate_host* host, const char* arguments, char* result, int room ) {
	long long count = star_read ( arguments, "count", 12 );
	long long seed = star_read ( arguments, "seed", 7 );
	unsigned int state = ( unsigned int ) seed * 2654435761u + 1u;
	char call [ 512 ];
	char answer [ 1024 ];
	star_text out = { result, room, 0 };
	int added = 0;

	if ( count < 1 || count > 500 ) {
		star_add ( &out, "count must be from 1 to 500" );

		return 0;
	}

	if ( !host->call ( "comp_list", "{}", answer, 1024 ) ) {
		star_add ( &out, answer );

		return 0;
	}

	for ( long long i = 0; i < count; i++ ) {
		star_text line = { call, 512, 0 };
		unsigned int x;
		unsigned int y;
		unsigned int size;

		state = state * 1664525u + 1013904223u;
		x = state % 1920u;
		state = state * 1664525u + 1013904223u;
		y = state % 1080u;
		state = state * 1664525u + 1013904223u;
		size = 6u + state % 18u;

		star_add ( &line, "{\"name\": \"Star " );
		star_number ( &line, i + 1 );
		star_add ( &line, "\", \"shape\": \"star\", \"points\": 5, \"width\": " );
		star_number ( &line, size );
		star_add ( &line, ", \"color\": \"#fff4c8\"}" );

		if ( !host->call ( "layer_add_shape", call, answer, 1024 ) ) {
			star_add ( &out, answer );

			return 0;
		}

		line.used = 0;
		star_add ( &line, "{\"layer\": \"Star " );
		star_number ( &line, i + 1 );
		star_add ( &line, "\", \"property\": \"position\", \"value\": [" );
		star_number ( &line, x );
		star_add ( &line, ", " );
		star_number ( &line, y );
		star_add ( &line, "]}" );

		if ( !host->call ( "property_set", call, answer, 1024 ) ) {
			star_add ( &out, answer );

			return 0;
		}

		added++;
	}

	host->log ( "star field added its stars" );
	star_add ( &out, "{\"added\": " );
	star_number ( &out, added );
	star_add ( &out, "}" );

	return 1;
}

const slate_argument star_arguments [ 2 ] = {
	{ "count", "How many stars to add, 12 when left out", 0 },
	{ "seed", "Changes where the stars go", 0 }
};

const slate_action star_actions [ 1 ] = {
	{ "sample_star_field", "Add a star field", "Adds small star shapes at scattered places in the open composition, from the plugin SDK's MCP action sample. Over MCP it is slate_sample_star_field.", star_arguments, 2, 1, star_run }
};

const slate_menu_item star_menu [ 2 ] = {
	{ "sample_star_field_few", "Layer", "Star field", "A few stars", "sample_star_field", "{\"count\": 12}" },
	{ "sample_star_field_many", "Layer", "Star field", "Many stars", "sample_star_field", "{\"count\": 80, \"seed\": 9}" }
};

const slate_plugin star_plugin = { SLATE_PLUGIN_VERSION, "Sample Star Field", "The plugin SDK's MCP action sample: an action that builds layers by calling Slate's own actions, with Layer menu items that run it.", 0, 0, star_actions, 1, 0, 0, 0, 0, star_menu, 2 };

SLATE_EXPORT const slate_plugin* slate_plugin_main ( const slate_host* host ) {
	return host->version >= SLATE_PLUGIN_VERSION ? &star_plugin : 0;
}