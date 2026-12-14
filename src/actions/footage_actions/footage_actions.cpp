#include "actions/footage_actions/footage_actions.h"
#include "actions/layer_actions/layer_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "base/strings/strings.h"
#include "base/math/math.h"
#include "host/file_pick/file_pick.h"
#include "host/window/window.h"

bool actions::footage_browse ( const base::json& args, base::json& result, base::writer& error ) {
	base::list < base::text > chosen;
	base::json& brought = base::json_set ( result, "imported" );
	int32_t failed = 0;

	brought.kind = base::json_kind::ARRAY;

	if ( !host::window_now.handle ) {
		error.add ( "import with a file dialog needs the Slate window; use footage_import path= instead" );

		return false;
	}

	if ( !host::pick_available ( ) ) {
		error.add ( "this system has no file dialog; type footage_import path= in the finder and pick files from the list it shows" );

		return false;
	}

	if ( !host::pick_files ( host::window_now.handle, chosen ) ) {
		error.add ( "no files were chosen" );

		return false;
	}

	for ( const base::text& each : chosen ) {
		base::json one;
		base::json made;
		base::writer why;

		base::json_put ( one, "path", each.get ( ) );

		if ( !footage_import ( one, made, why ) ) {
			failed++;

			if ( error.size ( ) > 0 )
				error.add ( "; " );

			error.add ( each.get ( ) ).add ( ": " ).add ( why.get ( ) );

			continue;
		}

		base::json_add ( brought ) = made;
	}

	return failed < chosen.count ( );
}

bool actions::footage_import ( const base::json& args, base::json& result, base::writer& error ) {
	const char* path = base::json_text ( args, "path", "" );
	comp::footage* known = comp::project_find_footage ( path );
	comp::footage made;

	if ( !known && !comp::footage_load ( made, path ) ) {
		error.add ( "could not read " ).add ( path ).add ( "; PNG, JPEG, TIFF, OpenEXR, PSD, GIF, WAV, FLAC, Motion-JPEG AVI or QuickTime, MP4 rendered by Slate and .cube files work so far, and a numbered sequence is given as shot_####.png starting at 0 or 1" );

		return false;
	}

	if ( !known ) {
		if ( made.film.stills )
			made.film.rate = base::clamp ( base::json_number ( args, "rate", comp::footage_still_rate ), 1.0, 240.0 );

		made.id = comp::project_id ( );
		comp::footage_name ( path, made.name );
		comp::project_now.media.push ( made );
		known = &comp::project_now.media.back ( );
	}

	base::json_put ( result, "id", static_cast < double > ( known->id ) );
	base::json_put ( result, "name", known->name.get ( ) );
	describe_footage ( *known, result );

	return true;
}

void actions::describe_footage ( const comp::footage& from, base::json& out ) {
	if ( media::lut_ready ( from.look ) ) {
		base::json_put ( out, "kind", "lut" );
		base::json_put ( out, "size", static_cast < double > ( from.look.size ) );

		if ( from.look.line >= 2 )
			base::json_put ( out, "curve", static_cast < double > ( from.look.line ) );

		return;
	}

	if ( !from.model.points.empty ( ) ) {
		base::json_put ( out, "kind", "model" );
		base::json_put ( out, "triangles", static_cast < double > ( from.model.points.count ( ) / 9 ) );

		float span [ 3 ] = { from.model.high [ 0 ] - from.model.low [ 0 ], from.model.high [ 1 ] - from.model.low [ 1 ], from.model.high [ 2 ] - from.model.low [ 2 ] };

		args_put_values ( out, "size", span, 3 );

		return;
	}

	if ( !from.film.frames.empty ( ) ) {
		base::json_put ( out, "kind", "video" );
		base::json_put ( out, "width", static_cast < double > ( from.film.width ) );
		base::json_put ( out, "height", static_cast < double > ( from.film.height ) );
		base::json_put ( out, "rate", from.film.rate );
		base::json_put ( out, "frames", static_cast < double > ( from.film.frames.count ( ) ) );
		base::json_put ( out, "seconds", comp::footage_length ( from ) );
		base::json_put ( out, "sound", !from.audio.samples.empty ( ) );

		return;
	}

	if ( from.audio.samples.empty ( ) ) {
		base::json_put ( out, "kind", "picture" );
		base::json_put ( out, "width", static_cast < double > ( from.pixels.width ) );
		base::json_put ( out, "height", static_cast < double > ( from.pixels.height ) );

		return;
	}

	base::json_put ( out, "kind", "sound" );
	base::json_put ( out, "seconds", media::sound_length ( from.audio ) );
	base::json_put ( out, "rate", static_cast < double > ( from.heard_rate ) );
	base::json_put ( out, "channels", static_cast < double > ( from.heard_channels ) );
}

bool actions::footage_list ( const base::json& args, base::json& result, base::writer& error ) {
	base::json& list = base::json_set ( result, "footage" );

	list.kind = base::json_kind::ARRAY;

	for ( const comp::footage& each : comp::project_now.media ) {
		base::json& made = base::json_add ( list );

		base::json_put ( made, "id", static_cast < double > ( each.id ) );
		base::json_put ( made, "name", each.name.get ( ) );
		base::json_put ( made, "path", each.path.get ( ) );
		describe_footage ( each, made );
		base::json_put ( made, "missing", each.missing );
	}

	return true;
}

bool actions::layer_add_footage ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	const char* key = base::json_text ( args, "footage", "" );

	if ( !in )
		return false;

	comp::footage* source = comp::project_find_footage ( key );

	if ( !source ) {
		error.add ( "no footage '" ).add ( key ).add ( "'; import it first with footage_import" );

		return false;
	}

	if ( media::lut_ready ( source->look ) ) {
		error.add ( "'" ).add ( key ).add ( "' is a lookup table, not a picture; put it on a layer with lut_apply" );

		return false;
	}

	bool heard = !source->audio.samples.empty ( ) && source->pixels.width < 1;
	double start = base::json_number ( args, "start", 0.0 );
	comp::layer made = comp::layer_make ( heard ? comp::layer_kind::AUDIO : comp::layer_kind::FOOTAGE, base::json_text ( args, "name", source->name.get ( ) ), static_cast < float > ( source->pixels.width ), static_cast < float > ( source->pixels.height ), in->duration );

	made.source = source->id;
	made.start = start;

	if ( !source->model.points.empty ( ) ) {
		const media::mesh_model& model = source->model;
		float largest = base::most ( model.high [ 0 ] - model.low [ 0 ], base::most ( model.high [ 1 ] - model.low [ 1 ], model.high [ 2 ] - model.low [ 2 ] ) );
		float fit = largest > 0.0f ? static_cast < float > ( in->height ) * 0.5f / largest : 100.0f;
		comp::property* size = comp::layer_property ( made, "scale" );
		float values [ 4 ] = { fit, fit, fit, 0.0f };

		made.deep = true;
		made.properties.push ( comp::property_make ( "rotation_x", 1, 0.0f ) );
		made.properties.push ( comp::property_make ( "rotation_y", 1, 0.0f ) );

		if ( size )
			comp::property_set ( *size, values );
	}

	if ( heard || !source->film.frames.empty ( ) ) {
		made.in_point = base::clamp ( start, 0.0, in->duration );
		made.out_point = base::clamp ( start + comp::footage_length ( *source ), made.in_point + 1.0 / in->rate, in->duration );
	}

	if ( !heard && !source->audio.samples.empty ( ) ) {
		made.properties.push ( comp::property_make ( "volume", 1, 0.0f ) );
		made.properties.push ( comp::property_make ( "pan", 1, 0.0f ) );
	}

	describe_layer ( layer_put_top ( *in, made ), 0, result );

	return true;
}

bool actions::layer_add_comp ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	const char* key = base::json_text ( args, "source", "" );

	if ( !in )
		return false;

	comp::composition* source = comp::project_find ( key );

	if ( !source || !key [ 0 ] ) {
		error.add ( "no composition '" ).add ( key ).add ( "' to nest" );

		return false;
	}

	if ( source == in ) {
		error.add ( "a composition cannot contain itself" );

		return false;
	}

	for ( const comp::layer& each : source->layers ) {
		if ( each.kind == comp::layer_kind::NESTED && each.source == in->id ) {
			error.add ( "'" ).add ( source->name.get ( ) ).add ( "' already contains '" ).add ( in->name.get ( ) ).add ( "'; that would loop" );

			return false;
		}
	}

	comp::layer made = comp::layer_make ( comp::layer_kind::NESTED, base::json_text ( args, "name", source->name.get ( ) ), static_cast < float > ( source->width ), static_cast < float > ( source->height ), base::least ( in->duration, source->duration ) );
	uint64_t source_id = source->id;
	uint64_t in_id = in->id;

	made.source = source_id;
	describe_layer ( layer_put_top ( *in, made ), 0, result );
	comp::project_now.active = in_id;

	return true;
}

bool actions::layer_add_path ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	base::writer made_name;
	float fill [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	float stroke [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	float none [ 3 ] = { 0.0f, 0.0f, 0.0f };
	int32_t count = 0;
	comp::bezier path;

	if ( !in )
		return false;

	const char* name = base::json_text ( args, "name", "" );
	bool closed = base::json_flag ( args, "closed", true );
	bool filled = base::json_find ( args, "color" ) != nullptr || ( closed && !base::json_find ( args, "stroke" ) );
	float line = static_cast < float > ( base::json_number ( args, "stroke_width", base::json_find ( args, "stroke" ) || !filled ? 4.0 : 0.0 ) );

	if ( !comp::bezier_parse ( base::json_text ( args, "points", "" ), path ) ) {
		error.add ( "'points' needs at least two points such as \"100,100 400,120 300,380\"; each is x,y or x,y,in_x,in_y,out_x,out_y in composition pixels" );

		return false;
	}

	if ( !args_values ( base::json_text ( args, "color", "#ffffff" ), fill, count ) || count < 3 || !args_values ( base::json_text ( args, "stroke", "#ffffff" ), stroke, count ) || count < 3 || line < 0.0f ) {
		error.add ( "color and stroke must look like #e6c34a, and stroke_width cannot be negative" );

		return false;
	}

	if ( !name [ 0 ] ) {
		made_name.add ( "Path " ).number ( in->layers.count ( ) + 1 );
		name = made_name.get ( );
	}

	comp::layer made = comp::layer_make ( comp::layer_kind::SHAPE, name, static_cast < float > ( in->width ), static_cast < float > ( in->height ), in->duration );

	if ( !filled )
		fill [ 3 ] = 0.0f;

	path.closed = closed;
	made.form = base::text ( "path" );
	made.path = path;
	comp::property_set ( *comp::layer_property ( made, "fill" ), fill );
	comp::property_set ( *comp::layer_property ( made, "stroke" ), stroke );
	comp::property_set ( *comp::layer_property ( made, "stroke_width" ), &line );

	comp::layer& placed = layer_put_top ( *in, made );

	comp::property_set ( *comp::layer_property ( placed, "position" ), none );
	describe_layer ( placed, 0, result );
	base::json_put ( result, "points", static_cast < double > ( comp::bezier_count ( placed.path ) ) );

	return true;
}

bool actions::draw_stroke ( const base::json& args, base::json& result, base::writer& error ) {
	base::json forwarded = args;

	base::json_put ( forwarded, "closed", false );

	if ( !base::json_find ( args, "stroke" ) )
		base::json_put ( forwarded, "stroke", base::json_text ( args, "color", "#ffffff" ) );

	for ( int32_t i = 0; i < forwarded.keys.count ( ); i++ ) {
		if ( forwarded.keys [ i ].is ( "color" ) ) {
			forwarded.keys.remove_at ( i );
			forwarded.items.remove_at ( i );

			break;
		}
	}

	for ( int32_t i = 0; i < forwarded.keys.count ( ); i++ ) {
		if ( forwarded.keys [ i ].is ( "width" ) ) {
			forwarded.keys [ i ] = base::text ( "stroke_width" );

			break;
		}
	}

	return layer_add_path ( forwarded, result, error );
}

bool actions::footage_reload ( const base::json& args, base::json& result, base::writer& error ) {
	base::json_put ( result, "reloaded", static_cast < double > ( comp::footage_refresh ( ) ) );

	return true;
}

void actions::footage_actions_add ( ) {
	registry_add ( "footage_reload", "Reload changed models", "File", "Reads again every model whose file changed on disk, such as a scene re-exported from Kiln. The open window does this on its own every half second.", footage_reload, true );

	action& bring = registry_add ( "footage_import", "Import", "File", "Brings a picture, a numbered picture sequence, sound, movie, model or lookup table into the project: MP4, MOV, MKV, WebM, AVI and MXF movies in H.264, HEVC, VP9, AV1, VP8, ProRes, DNxHR or Motion-JPEG; WAV, FLAC, MP3, AAC and Opus sound; PNG, JPEG, TIFF, OpenEXR, PSD, WebP, SVG and GIF pictures; .cube tables.", footage_import, true );

	with_text ( bring, "path", true, "File to import; shot_####.png brings the numbered pictures in as one movie" );
	with_keys ( registry_add ( "footage_browse", "Import files", "File", "Opens the system file dialog and imports every file chosen in it, several at once if you like. Needs the Slate window; scripts and tools use footage_import with a path.", footage_browse, true ), "Ctrl+I" );
	with_number ( bring, "rate", false, "Frames per second for a picture sequence; 24 when left out" );
	registry_add ( "footage_list", "List footage", "File", "Lists the imported files with their sizes.", footage_list, false );

	action& footage = registry_add ( "layer_add_footage", "New footage layer", "Layer", "Adds an imported file to the composition as a layer: a picture centered at its own size, or a sound with volume and pan.", layer_add_footage, true );

	with_text ( footage, "comp", false, "Composition name; the open one when left out" );
	with_text ( footage, "footage", true, "Footage name, path or id:<number>" );
	with_text ( footage, "name", false, "Layer name" );
	with_number ( footage, "start", false, "For sound, where it begins in the composition, in seconds" );

	action& nest = registry_add ( "layer_add_comp", "Nest composition", "Layer", "Adds another composition as a layer.", layer_add_comp, true );

	with_text ( nest, "comp", false, "Composition to add to; the open one when left out" );
	with_text ( nest, "source", true, "Composition to nest" );
	with_text ( nest, "name", false, "Layer name" );

	action& path = registry_add ( "layer_add_path", "New path", "Layer", "Adds a shape layer drawn through the points you give, straight or curved, closed or open.", layer_add_path, true );

	with_text ( path, "comp", false, "Composition name; the open one when left out" );
	with_text ( path, "name", false, "Layer name" );
	with_text ( path, "points", true, "\"x,y x,y ...\" in composition pixels; x,y,in_x,in_y,out_x,out_y makes a curved point" );
	with_flag ( path, "closed", false, "Join the last point to the first; on by default" );
	with_text ( path, "color", false, "Fill color" );
	with_text ( path, "stroke", false, "Stroke color" );
	with_number ( path, "stroke_width", false, "Stroke width in pixels" );

	action& stroke = registry_add ( "draw_stroke", "Draw stroke", "Layer", "Draws a freehand stroke through the points you give, as its own layer. The simplest way to sketch or annotate.", draw_stroke, true );

	with_text ( stroke, "comp", false, "Composition name; the open one when left out" );
	with_text ( stroke, "name", false, "Layer name" );
	with_text ( stroke, "points", true, "\"x,y x,y ...\" in composition pixels" );
	with_text ( stroke, "color", false, "Stroke color, for example #e6c34a" );
	with_number ( stroke, "width", false, "Stroke width in pixels" );
}