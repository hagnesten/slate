#include "actions/caption_actions/caption_actions.h"
#include "actions/layer_actions/layer_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/letters/letters.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

comp::layer& actions::caption_place ( comp::composition& in, const media::cue& from, float size, const float* fill ) {
	base::writer name;
	int32_t count = 1;

	for ( const comp::layer& each : in.layers )
		count += each.caption ? 1 : 0;

	name.add ( "Caption " ).number ( count );

	comp::layer made = comp::layer_make ( comp::layer_kind::TEXT, name.get ( ), 0.0f, 0.0f, in.duration );
	float edge [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	float wide = base::most ( size / 12.0f, 2.0f );
	float place [ 4 ] = { static_cast < float > ( in.width ) * 0.5f, static_cast < float > ( in.height ) * 0.9f, 0.0f, 0.0f };

	made.words = from.words;
	made.align = from.align.empty ( ) ? base::text ( "center" ) : from.align;
	made.caption = true;
	made.bold = from.bold;
	made.underline = from.underline;
	made.voice = from.voice;
	made.in_point = base::clamp ( from.from, 0.0, in.duration );
	made.out_point = base::clamp ( from.to, made.in_point + 1.0 / in.rate, in.duration );

	if ( from.italic ) {
		base::writer family;

		if ( comp::letters_system_family ( family ) ) {
			made.font = base::text ( family.get ( ) );
			made.font_style = base::text ( from.bold ? "Bold Italic" : "Italic" );
		}
	}

	if ( from.line >= 0.0f )
		place [ 1 ] = static_cast < float > ( in.height ) * from.line / 100.0f + size;

	if ( made.align.is ( "left" ) )
		place [ 0 ] = static_cast < float > ( in.width ) * 0.1f;
	else if ( made.align.is ( "right" ) )
		place [ 0 ] = static_cast < float > ( in.width ) * 0.9f;

	comp::property_set ( *comp::layer_property ( made, "fill" ), from.colored ? from.color : fill );
	comp::property_set ( *comp::layer_property ( made, "font_size" ), &size );
	comp::property_set ( *comp::layer_property ( made, "stroke" ), edge );
	comp::property_set ( *comp::layer_property ( made, "stroke_width" ), &wide );

	comp::layer& put = layer_put_top ( in, made );

	comp::property_set ( *comp::layer_property ( put, "position" ), place );

	return put;
}

bool actions::caption_import ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	const char* path = base::json_text ( args, "path", "" );
	base::list < uint8_t > file;
	base::list < media::cue > cues;
	float fill [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	int32_t count = 0;
	int32_t placed = 0;

	if ( !in )
		return false;

	if ( !host::read_file ( path, file ) || !media::captions_read ( file.data ( ), file.count ( ), cues ) ) {
		error.add ( "could not read captions from " ).add ( path ).add ( "; .srt and .vtt files work" );

		return false;
	}

	float size = static_cast < float > ( base::json_number ( args, "size", static_cast < double > ( in->height ) / 18.0 ) );

	if ( !args_values ( base::json_text ( args, "color", "#ffffff" ), fill, count ) || count < 3 || size < 1.0f || size > 4000.0f ) {
		error.add ( "color must look like #ffffff and size must be between 1 and 4000" );

		return false;
	}

	for ( const media::cue& each : cues ) {
		if ( each.from >= in->duration )
			continue;

		caption_place ( *in, each, size, fill );
		placed++;
	}

	base::json_put ( result, "captions", static_cast < double > ( placed ) );
	base::json_put ( result, "skipped", static_cast < double > ( cues.count ( ) - placed ) );
	base::json_put ( result, "comp", in->name.get ( ) );

	return true;
}

bool actions::caption_add ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	float fill [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	int32_t count = 0;
	media::cue made;

	if ( !in )
		return false;

	made.from = base::json_number ( args, "time", in->time );
	made.to = made.from + base::json_number ( args, "seconds", 2.0 );
	made.words = args_lines ( base::json_text ( args, "text", "" ) );

	float size = static_cast < float > ( base::json_number ( args, "size", static_cast < double > ( in->height ) / 18.0 ) );

	if ( made.words.empty ( ) || made.from < 0.0 || made.from >= in->duration || made.to <= made.from || !args_values ( base::json_text ( args, "color", "#ffffff" ), fill, count ) || count < 3 || size < 1.0f || size > 4000.0f ) {
		error.add ( "a caption needs text, a time inside the composition, a length above 0, a color such as #ffffff and a size from 1 to 4000" );

		return false;
	}

	describe_layer ( caption_place ( *in, made, size, fill ), 0, result );

	return true;
}

bool actions::caption_export ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	const char* path = base::json_text ( args, "path", "" );
	int32_t length = base::length ( path );
	bool web = length > 4 && base::equal_loose ( path + length - 4, ".vtt" );
	base::list < media::cue > cues;
	base::writer text;

	if ( !in )
		return false;

	if ( !web && !( length > 4 && base::equal_loose ( path + length - 4, ".srt" ) ) ) {
		error.add ( "path must end in .srt or .vtt" );

		return false;
	}

	for ( const comp::layer& each : in->layers ) {
		if ( !each.caption || !each.shown )
			continue;

		int32_t at = 0;

		while ( at < cues.count ( ) && cues [ at ].from <= each.in_point )
			at++;

		cues.emplace ( );

		for ( int32_t i = cues.count ( ) - 1; i > at; i-- )
			cues [ i ] = cues [ i - 1 ];

		media::cue& made = cues [ at ];
		const comp::property* tint = comp::layer_property ( each, "fill" );
		const comp::property* size = comp::layer_property ( each, "font_size" );
		const comp::property* spot = comp::layer_property ( each, "position" );
		float height [ 4 ] = { 72.0f, 0.0f, 0.0f, 0.0f };
		float where [ 4 ] = { };

		made = media::cue { };
		made.from = each.in_point;
		made.to = each.out_point;
		made.words = each.words;
		made.bold = each.bold;
		made.italic = base::find_loose ( each.font_style.get ( ), "italic" ) >= 0;
		made.underline = each.underline;
		made.voice = each.voice;
		made.align = each.align.is ( "center" ) ? base::text ( "" ) : each.align;

		if ( tint )
			comp::property_at ( *tint, each.in_point, made.color );

		made.colored = made.color [ 0 ] < 0.99f || made.color [ 1 ] < 0.99f || made.color [ 2 ] < 0.99f;

		if ( size )
			comp::property_at ( *size, each.in_point, height );

		if ( spot )
			comp::property_at ( *spot, each.in_point, where );

		if ( spot && base::absolute ( where [ 1 ] - static_cast < float > ( in->height ) * 0.9f ) > 1.0f )
			made.line = base::clamp ( ( where [ 1 ] - height [ 0 ] ) / static_cast < float > ( in->height ) * 100.0f, 0.0f, 100.0f );
	}

	if ( cues.empty ( ) ) {
		error.add ( "'" ).add ( in->name.get ( ) ).add ( "' has no captions; add some with caption_add or caption_import" );

		return false;
	}

	media::captions_write ( cues, web, text );

	if ( !host::write_file ( path, text.get ( ), text.size ( ) ) ) {
		error.add ( "could not write " ).add ( path );

		return false;
	}

	base::json_put ( result, "path", path );
	base::json_put ( result, "captions", static_cast < double > ( cues.count ( ) ) );

	return true;
}

bool actions::marker_add ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	double time = base::json_number ( args, "time", in->time );
	int32_t at = 0;

	if ( time < 0.0 || time > in->duration ) {
		error.add ( "time must be within the composition, 0 to " ).fixed ( in->duration, 3 ).add ( " seconds" );

		return false;
	}

	for ( int32_t i = in->markers.count ( ) - 1; i >= 0; i-- )
		if ( base::absolute ( static_cast < float > ( in->markers [ i ].time - time ) ) < 0.0005f )
			in->markers.remove_at ( i );

	while ( at < in->markers.count ( ) && in->markers [ at ].time < time )
		at++;

	in->markers.emplace ( );

	for ( int32_t i = in->markers.count ( ) - 1; i > at; i-- )
		in->markers [ i ] = in->markers [ i - 1 ];

	in->markers [ at ].time = time;
	in->markers [ at ].words = base::text ( base::json_text ( args, "text", "" ) );
	base::json_put ( result, "time", time );
	base::json_put ( result, "markers", static_cast < double > ( in->markers.count ( ) ) );

	return true;
}

bool actions::marker_remove ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	bool everything = base::json_flag ( args, "all", false );
	double time = base::json_number ( args, "time", in->time );
	int32_t removed = 0;

	for ( int32_t i = in->markers.count ( ) - 1; i >= 0; i-- )
		if ( everything || base::absolute ( static_cast < float > ( in->markers [ i ].time - time ) ) < 0.5f / static_cast < float > ( in->rate ) ) {
			in->markers.remove_at ( i );
			removed++;
		}

	if ( removed == 0 ) {
		error.add ( "no marker at " ).fixed ( time, 3 ).add ( " seconds" );

		return false;
	}

	base::json_put ( result, "removed", static_cast < double > ( removed ) );

	return true;
}

bool actions::marker_list ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	base::json& list = base::json_set ( result, "markers" );

	list.kind = base::json_kind::ARRAY;

	for ( const comp::marker& each : in->markers ) {
		base::json& made = base::json_add ( list );

		base::json_put ( made, "time", each.time );
		base::json_put ( made, "text", each.words.get ( ) );
	}

	return true;
}

bool actions::marker_go ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	const char* to = base::json_text ( args, "to", "next" );

	if ( !in )
		return false;

	bool forward = base::equal ( to, "next" );
	const comp::marker* found = nullptr;

	if ( !forward && !base::equal ( to, "previous" ) ) {
		error.add ( "to must be next or previous" );

		return false;
	}

	for ( const comp::marker& each : in->markers ) {
		if ( forward && each.time > in->time + 0.0005 && !found )
			found = &each;

		if ( !forward && each.time < in->time - 0.0005 )
			found = &each;
	}

	if ( !found ) {
		error.add ( forward ? "no marker after the playhead" : "no marker before the playhead" );

		return false;
	}

	in->time = found->time;
	base::json_put ( result, "time", found->time );
	base::json_put ( result, "text", found->words.get ( ) );

	return true;
}

void actions::caption_actions_add ( ) {
	action& bring = registry_add ( "caption_import", "Import captions", "File", "Reads an .srt or .vtt file and adds each caption as a text layer at its time.", caption_import, true );

	with_text ( bring, "comp", false, "Composition name; the open one when left out" );
	with_text ( bring, "path", true, "Caption file, .srt or .vtt" );
	with_number ( bring, "size", false, "Font size in pixels; a sensible size for the frame when left out" );
	with_text ( bring, "color", false, "Text color, for example #ffffff" );

	action& one = registry_add ( "caption_add", "New caption", "Layer", "Adds one caption at the bottom of the frame for a length of time.", caption_add, true );

	with_text ( one, "comp", false, "Composition name; the open one when left out" );
	with_text ( one, "text", true, "The words; use \\n for a second line" );
	with_number ( one, "time", false, "When it appears, in seconds; the playhead when left out" );
	with_number ( one, "seconds", false, "How long it stays; 2 when left out" );
	with_number ( one, "size", false, "Font size in pixels" );
	with_text ( one, "color", false, "Text color, for example #ffffff" );

	action& save = registry_add ( "caption_export", "Export captions", "File", "Writes the composition's captions as an .srt or .vtt file.", caption_export, false );

	with_text ( save, "comp", false, "Composition name; the open one when left out" );
	with_text ( save, "path", true, "File to write, ending in .srt or .vtt" );

	action& mark = registry_add ( "marker_add", "Add marker", "Composition", "Puts a marker on the composition's time ruler, with an optional note.", marker_add, true );

	with_text ( mark, "comp", false, "Composition name; the open one when left out" );
	with_number ( mark, "time", false, "Where, in seconds; the playhead when left out" );
	with_text ( mark, "text", false, "Note shown with the marker" );

	action& unmark = registry_add ( "marker_remove", "Remove marker", "Composition", "Removes the marker at a time, or every marker.", marker_remove, true );

	with_text ( unmark, "comp", false, "Composition name; the open one when left out" );
	with_number ( unmark, "time", false, "Time of the marker; the playhead when left out" );
	with_flag ( unmark, "all", false, "true removes every marker" );
	with_text ( registry_add ( "marker_list", "List markers", "Composition", "Lists the composition's markers with their times and notes.", marker_list, false ), "comp", false, "Composition name; the open one when left out" );

	action& jump = registry_add ( "marker_go", "Go to marker", "Composition", "Moves the playhead to the next or previous marker.", marker_go, false );

	with_text ( jump, "comp", false, "Composition name; the open one when left out" );
	with_text ( jump, "to", false, "next or previous; next when left out" );
}