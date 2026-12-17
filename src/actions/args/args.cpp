#include "actions/args/args.h"
#include "draw/blend/blend.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

comp::composition* actions::args_comp ( const base::json& args, base::writer& error ) {
	const char* key = base::json_text ( args, "comp", "" );
	comp::composition* found = comp::project_find ( key );

	if ( !found )
		error.add ( key [ 0 ] ? "no composition named '" : "no composition is open" ).add ( key ).add ( key [ 0 ] ? "'" : "" );

	return found;
}

comp::layer* actions::args_layer ( comp::composition& in, const base::json& args, base::writer& error ) {
	const char* key = base::json_text ( args, "layer", "" );
	comp::layer* found = key [ 0 ] ? comp::composition_find ( in, key ) : comp::composition_layer ( in, comp::project_now.selected );

	if ( !found && !key [ 0 ] )
		error.add ( "no layer is selected; select one or pass 'layer'" );
	else if ( !found )
		error.add ( "no layer '" ).add ( key ).add ( "' in " ).add ( in.name.get ( ) );

	return found;
}

bool actions::args_values ( const char* text, float* out, int32_t& count ) {
	count = 0;

	if ( !text )
		return false;

	text = base::skip_blank ( text );

	if ( text [ 0 ] == '#' ) {
		int32_t digits = base::length ( text + 1 );

		if ( digits != 6 && digits != 8 )
			return false;

		for ( int32_t i = 0; i < digits; i += 2 ) {
			int32_t byte = 0;

			for ( int32_t k = 0; k < 2; k++ ) {
				char c = base::lower ( text [ 1 + i + k ] );
				int32_t digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;

				if ( digit < 0 )
					return false;

				byte = byte * 16 + digit;
			}

			out [ count++ ] = static_cast < float > ( byte ) / 255.0f;
		}

		return true;
	}

	while ( *text && count < 4 ) {
		char part [ 48 ];
		int32_t n = 0;
		double number = 0.0;

		while ( *text && *text != ',' && n < 47 )
			part [ n++ ] = *text++;

		part [ n ] = 0;

		if ( !base::parse_number ( base::skip_blank ( part ), number ) )
			return false;

		out [ count++ ] = static_cast < float > ( number );

		if ( *text == ',' )
			text++;
	}

	return count > 0 && *text == 0;
}

bool actions::args_groups ( const char* text, int32_t per, int32_t most, base::list < float >& out ) {
	out.clear ( );

	while ( text && text [ 0 ] ) {
		char piece [ 96 ] = { };
		int32_t length = 0;
		float numbers [ 4 ] = { };
		int32_t count = 0;

		while ( text [ 0 ] && text [ 0 ] != ';' ) {
			if ( length < 95 )
				piece [ length++ ] = text [ 0 ];

			text++;
		}

		if ( text [ 0 ] == ';' )
			text++;

		if ( !base::skip_blank ( piece ) [ 0 ] )
			continue;

		if ( !args_values ( piece, numbers, count ) || count != per || out.count ( ) >= most * per )
			return false;

		for ( int32_t i = 0; i < per; i++ )
			out.push ( numbers [ i ] );
	}

	return !out.empty ( );
}

void actions::args_put_values ( base::json& into, const char* key, const float* values, int32_t count ) {
	base::json& list = base::json_set ( into, key );

	list = base::json { };
	list.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; i < count; i++ ) {
		base::json& part = base::json_add ( list );

		part.kind = base::json_kind::NUMBER;
		part.number = values [ i ];
	}
}

base::text actions::args_lines ( const char* text ) {
	base::list < char > made;

	for ( int32_t i = 0; text && text [ i ]; i++ ) {
		if ( text [ i ] == '\\' && text [ i + 1 ] == 'n' ) {
			made.push ( '\n' );
			i++;
		} else {
			made.push ( text [ i ] );
		}
	}

	return base::text ( made.data ( ), made.count ( ) );
}

void actions::describe_comp ( const comp::composition& from, base::json& out ) {
	base::json_put ( out, "id", static_cast < double > ( from.id ) );
	base::json_put ( out, "name", from.name.get ( ) );
	base::json_put ( out, "width", static_cast < double > ( from.width ) );
	base::json_put ( out, "height", static_cast < double > ( from.height ) );
	base::json_put ( out, "rate", from.rate );
	base::json_put ( out, "duration", from.duration );
	base::json_put ( out, "time", from.time );
	base::json_put ( out, "hide_shy", from.hide_shy );
	base::json_put ( out, "motion_blur", from.blur_on );
	base::json_put ( out, "frame_blend", from.blend_on );
	base::json_put ( out, "layers", static_cast < double > ( from.layers.count ( ) ) );
	base::json_put ( out, "open", from.id == comp::project_now.active );
	base::json_put ( out, "work_from", comp::composition_work_start ( from ) );
	base::json_put ( out, "work_to", comp::composition_work_end ( from ) );
	args_put_values ( out, "background", from.background, 3 );
}

void actions::describe_layer ( const comp::layer& from, int32_t index, base::json& out ) {
	base::json_put ( out, "index", static_cast < double > ( index + 1 ) );
	base::json_put ( out, "id", static_cast < double > ( from.id ) );
	base::json_put ( out, "name", from.name.get ( ) );
	base::json_put ( out, "kind", comp::layer_kind_names [ static_cast < int32_t > ( from.kind ) ] );
	base::json_put ( out, "in", from.in_point );
	base::json_put ( out, "out", from.out_point );

	if ( from.start != 0.0 )
		base::json_put ( out, "start", from.start );

	if ( from.blurred )
		base::json_put ( out, "motion_blur", true );

	if ( from.blended )
		base::json_put ( out, "frame_blend", true );

	base::json_put ( out, "shown", from.shown );
	base::json_put ( out, "solo", from.solo );
	base::json_put ( out, "locked", from.locked );

	if ( from.guide )
		base::json_put ( out, "guide", true );

	if ( from.muted )
		base::json_put ( out, "muted", true );

	base::json_put ( out, "shy", from.shy );
	base::json_put ( out, "collapse", from.collapsed );
	base::json_put ( out, "quality", from.draft ? "draft" : "best" );
	base::json_put ( out, "effects", !from.effects_off );
	base::json_put ( out, "preserve_transparency", from.preserve );
	base::json_put ( out, "three_d", from.deep );
	base::json_put ( out, "label", static_cast < double > ( from.label ) );
	base::json_put ( out, "parent", static_cast < double > ( from.parent ) );
	base::json_put ( out, "blend", draw::blend_names [ base::clamp ( from.blend, 0, draw::blend_count - 1 ) ] );

	if ( from.kind == comp::layer_kind::TEXT ) {
		base::json_put ( out, "text", from.words.get ( ) );
		base::json_put ( out, "align", from.align.empty ( ) ? "center" : from.align.get ( ) );
		base::json_put ( out, "bold", from.bold );
		base::json_put ( out, "underline", from.underline );

		if ( !from.font.empty ( ) )
			base::json_put ( out, "font", from.font.get ( ) );

		if ( from.box_width > 0.0f ) {
			base::json_put ( out, "box_width", static_cast < double > ( from.box_width ) );
			base::json_put ( out, "box_height", static_cast < double > ( from.box_height ) );
		}
	}

	if ( from.kind == comp::layer_kind::FOOTAGE || from.kind == comp::layer_kind::AUDIO || from.kind == comp::layer_kind::NESTED )
		base::json_put ( out, "source", static_cast < double > ( from.source ) );

	if ( from.kind == comp::layer_kind::SHAPE )
		base::json_put ( out, "shape", from.form.get ( ) );
}