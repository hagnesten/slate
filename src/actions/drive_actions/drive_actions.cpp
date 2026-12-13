#include "actions/drive_actions/drive_actions.h"
#include "actions/property_actions/property_actions.h"
#include "actions/registry/registry.h"
#include "comp/mix/mix.h"
#include "comp/project/project.h"
#include "host/files/files.h"
#include "base/table/table.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void actions::drive_key ( comp::property& on, double time, float value, int32_t part ) {
	float values [ 4 ] = { };

	comp::property_at ( on, time, values );

	if ( part < 0 )
		for ( int32_t i = 0; i < on.size; i++ )
			values [ i ] = value;
	else
		values [ part ] = value;

	comp::keyframe& key = comp::property_set_key ( on, time, values );

	key.mode_in = comp::key_mode_from ( "linear" );
	key.mode_out = comp::key_mode_from ( "linear" );
}

bool actions::key_from_audio ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );

	if ( !on )
		return false;

	float low = static_cast < float > ( base::json_number ( args, "low", 0.0 ) );
	float high = static_cast < float > ( base::json_number ( args, "high", 100.0 ) );
	int32_t part = static_cast < int32_t > ( base::json_number ( args, "part", -1.0 ) );
	double from = base::json_number ( args, "from", 0.0 );
	double to = base::json_number ( args, "to", in->duration );

	if ( part < -1 || part >= on->size || from < 0.0 || to > in->duration + 1e-9 || to <= from ) {
		error.add ( "part must be -1 for every part or 0 to " ).number ( on->size - 1 ).add ( ", and from and to must lie within the composition" );

		return false;
	}

	if ( !comp::mix_heard ( *in ) ) {
		error.add ( "'" ).add ( in->name.get ( ) ).add ( "' has no sound to follow; add a layer with audio first" );

		return false;
	}

	media::sound mixed;
	base::list < float > levels;
	double step = 1.0 / in->rate;
	int32_t frames = static_cast < int32_t > ( ( to - from ) * in->rate + 0.5 ) + 1;
	float loudest = 0.0f;

	comp::mix_range ( *in, from, to + step, mixed );

	int32_t channels = base::most ( mixed.channels, 1 );
	int32_t per = base::most ( static_cast < int32_t > ( mixed.rate * step ), 1 );

	for ( int32_t f = 0; f < frames; f++ ) {
		double sum = 0.0;
		int32_t count = 0;

		for ( int32_t s = f * per; s < ( f + 1 ) * per && s * channels < mixed.samples.count ( ); s++ ) {
			for ( int32_t c = 0; c < channels; c++ ) {
				float value = mixed.samples [ s * channels + c ];

				sum += static_cast < double > ( value ) * value;
				count++;
			}
		}

		float level = count ? static_cast < float > ( base::root_wide ( sum / count ) ) : 0.0f;

		levels.push ( level );
		loudest = base::most ( loudest, level );
	}

	for ( int32_t f = 0; f < frames; f++ ) {
		float amount = loudest > 0.0f ? levels [ f ] / loudest : 0.0f;

		drive_key ( *on, base::least ( from + f * step, to ), low + ( high - low ) * amount, part );
	}

	comp::property_rove ( *on );
	base::json_put ( result, "keys", static_cast < double > ( on->keys.count ( ) ) );
	base::json_put ( result, "frames", static_cast < double > ( frames ) );
	base::json_put ( result, "loudest", static_cast < double > ( loudest ) );

	return true;
}

bool actions::key_from_data ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	comp::property* on = args_property ( args, error, in );
	base::list < uint8_t > bytes;
	base::table sheet;

	if ( !on )
		return false;

	const char* path = base::json_text ( args, "path", "" );
	const char* column = base::json_text ( args, "column", "2" );
	const char* timing = base::json_text ( args, "time", "" );
	int32_t part = static_cast < int32_t > ( base::json_number ( args, "part", -1.0 ) );
	double start = base::json_number ( args, "start", 0.0 );

	if ( !host::read_file ( path, bytes ) ) {
		error.add ( "could not read '" ).add ( path ).add ( "'" );

		return false;
	}

	base::table_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), sheet );

	int32_t value_at = base::table_column ( sheet, column );
	int32_t time_at = timing [ 0 ] ? base::table_column ( sheet, timing ) : -1;
	double probe = 0.0;
	int32_t first = !sheet.rows.empty ( ) && value_at >= 0 && value_at < sheet.rows [ 0 ].cells.count ( ) && !base::parse_number ( sheet.rows [ 0 ].cells [ value_at ].get ( ), probe ) ? 1 : 0;

	if ( value_at < 0 || ( timing [ 0 ] && time_at < 0 ) || part < -1 || part >= on->size ) {
		error.add ( "column and time must name a column by its heading or number, and part must be -1 or 0 to " ).number ( on->size - 1 );

		return false;
	}

	int32_t made = 0;

	for ( int32_t r = first; r < sheet.rows.count ( ); r++ ) {
		const base::table_row& row = sheet.rows [ r ];
		double value = 0.0;
		double when = start + static_cast < double > ( r - first ) / in->rate;

		if ( value_at >= row.cells.count ( ) || !base::parse_number ( base::skip_blank ( row.cells [ value_at ].get ( ) ), value ) )
			continue;

		if ( time_at >= 0 && ( time_at >= row.cells.count ( ) || !base::parse_number ( base::skip_blank ( row.cells [ time_at ].get ( ) ), when ) ) )
			continue;

		if ( when < 0.0 || when > in->duration )
			continue;

		drive_key ( *on, when, static_cast < float > ( value ), part );
		made++;
	}

	if ( made == 0 ) {
		error.add ( "no rows in '" ).add ( path ).add ( "' gave a number inside the composition's time" );

		return false;
	}

	comp::property_rove ( *on );
	base::json_put ( result, "keys", static_cast < double > ( on->keys.count ( ) ) );
	base::json_put ( result, "rows", static_cast < double > ( made ) );

	return true;
}

void actions::drive_actions_add ( ) {
	action& heard = registry_add ( "key_from_audio", "Keys from sound", "Animation", "Puts a keyframe on every frame of a property that follows how loud the composition's sound is: low when it is silent, high at its loudest.", key_from_audio, true );

	with_text ( heard, "comp", false, "Composition name; the open one when left out" );
	with_text ( heard, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( heard, "property", true, "Property to drive, for example scale or opacity" );
	with_number ( heard, "low", false, "Value at silence; 0 when left out" );
	with_number ( heard, "high", false, "Value at the loudest moment; 100 when left out" );
	with_number ( heard, "part", false, "Which part of a property with several, from 0; every part when left out" );
	with_number ( heard, "from", false, "Start time in seconds; 0 when left out" );
	with_number ( heard, "to", false, "End time in seconds; the end when left out" );

	action& data = registry_add ( "key_from_data", "Keys from data", "Animation", "Keys a property from a column of a CSV or tab-separated file: one row per frame, or at the times in a time column.", key_from_data, true );

	with_text ( data, "path", true, "The data file" );
	with_text ( data, "comp", false, "Composition name; the open one when left out" );
	with_text ( data, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( data, "property", true, "Property to drive" );
	with_text ( data, "column", false, "Column heading or number holding the values; 2 when left out" );
	with_text ( data, "time", false, "Column heading or number holding the times in seconds; one row per frame when left out" );
	with_number ( data, "part", false, "Which part of a property with several, from 0; every part when left out" );
	with_number ( data, "start", false, "Time of the first row when there is no time column; 0 when left out" );
}