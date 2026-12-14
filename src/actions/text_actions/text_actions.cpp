#include "actions/text_actions/text_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/letters/letters.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

comp::property& actions::text_property ( comp::layer& on, const char* name, int32_t size, float first, float second ) {
	float value [ 4 ] = { first, second, 0.0f, 0.0f };

	for ( int32_t i = on.properties.count ( ) - 1; i >= 0; i-- )
		if ( on.properties [ i ].name.is ( name ) )
			on.properties.remove_at ( i );

	on.properties.push ( comp::property_make ( name, size, first, second ) );
	comp::property_set ( on.properties.back ( ), value );

	return on.properties.back ( );
}

bool actions::text_animate ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	const char* preset = base::json_text ( args, "preset", "type" );
	const char* side = base::json_text ( args, "at", "in" );
	const char* const names [ 8 ] = { "range_start", "range_end", "range_soft", "char_offset", "char_scale", "char_rotation", "char_opacity", "char_fill" };

	if ( !on )
		return false;

	if ( on->kind != comp::layer_kind::TEXT ) {
		error.add ( "'" ).add ( on->name.get ( ) ).add ( "' is not a text layer" );

		return false;
	}

	if ( base::equal ( preset, "none" ) ) {
		for ( const char* name : names )
			for ( int32_t i = on->properties.count ( ) - 1; i >= 0; i-- )
				if ( on->properties [ i ].name.is ( name ) )
					on->properties.remove_at ( i );

		base::json_put ( result, "layer", on->name.get ( ) );
		base::json_put ( result, "animated", false );

		return true;
	}

	bool typed = base::equal ( preset, "type" );
	bool popped = base::equal ( preset, "pop" );
	bool risen = base::equal ( preset, "rise" );
	bool spun = base::equal ( preset, "spin" );
	bool faded = base::equal ( preset, "fade" );
	bool entering = base::equal ( side, "in" );
	double seconds = base::json_number ( args, "seconds", 1.0 );

	if ( ( !typed && !popped && !risen && !spun && !faded ) || ( !entering && !base::equal ( side, "out" ) ) || seconds <= 0.0 || seconds > on->out_point - on->in_point ) {
		error.add ( "preset must be type, pop, rise, spin, fade or none; 'at' in or out; and 'seconds' above 0 and no longer than the layer" );

		return false;
	}

	float soft = typed ? 0.0f : popped ? 30.0f : faded ? 50.0f : 40.0f;

	if ( faded )
		text_property ( *on, "char_opacity", 1, 0.0f, 0.0f );
	float hidden [ 4 ] = { -soft, 0.0f, 0.0f, 0.0f };
	float shown [ 4 ] = { 100.0f + soft, 0.0f, 0.0f, 0.0f };
	double from = entering ? on->in_point : on->out_point - seconds;

	text_property ( *on, "range_end", 1, 100.0f + soft * 2.0f, 0.0f );
	text_property ( *on, "range_soft", 1, soft, 0.0f );
	text_property ( *on, "char_offset", 2, 0.0f, risen ? 60.0f : 0.0f );
	text_property ( *on, "char_scale", 1, faded ? 100.0f : 0.0f, 0.0f );
	text_property ( *on, "char_rotation", 1, spun ? -180.0f : 0.0f, 0.0f );

	comp::property& start = text_property ( *on, "range_start", 1, entering ? hidden [ 0 ] : shown [ 0 ], 0.0f );

	comp::property_set_key ( start, from, entering ? hidden : shown );
	comp::property_set_key ( start, from + seconds, entering ? shown : hidden );
	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "animated", true );
	base::json_put ( result, "preset", preset );
	base::json_put ( result, "from", from );
	base::json_put ( result, "to", from + seconds );

	return true;
}

comp::property& actions::text_keep ( comp::layer& on, const char* name, int32_t size, const float* start ) {
	comp::property* found = comp::layer_property ( on, name );

	if ( found )
		return *found;

	on.properties.push ( comp::property_make ( name, size, start [ 0 ], start [ 1 ], start [ 2 ], start [ 3 ] ) );

	return on.properties.back ( );
}

bool actions::text_range ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	const char* unit = base::json_text ( args, "unit", "" );
	const char* const numbers [ 6 ] = { "start", "end", "soft", "opacity", "scale", "rotation" };
	const char* const names [ 6 ] = { "range_start", "range_end", "range_soft", "char_opacity", "char_scale", "char_rotation" };
	const float rests [ 6 ] = { 0.0f, 100.0f, 0.0f, 100.0f, 100.0f, 0.0f };
	float color [ 4 ] = { };
	float offset [ 4 ] = { };
	int32_t count = 0;

	if ( !on )
		return false;

	if ( on->kind != comp::layer_kind::TEXT ) {
		error.add ( "'" ).add ( on->name.get ( ) ).add ( "' is not a text layer" );

		return false;
	}

	if ( unit [ 0 ] && !base::equal ( unit, "letters" ) && !base::equal ( unit, "words" ) && !base::equal ( unit, "lines" ) ) {
		error.add ( "unit must be letters, words or lines" );

		return false;
	}

	if ( base::json_find ( args, "color" ) && ( !args_values ( base::json_text ( args, "color", "" ), color, count ) || count < 3 ) ) {
		error.add ( "color must look like #e6c34a" );

		return false;
	}

	if ( base::json_find ( args, "offset" ) && ( !args_values ( base::json_text ( args, "offset", "" ), offset, count ) || count != 2 ) ) {
		error.add ( "offset is two numbers, such as 0,40" );

		return false;
	}

	for ( int32_t i = 0; i < 3; i++ ) {
		float rest [ 4 ] = { rests [ i ], 0.0f, 0.0f, 0.0f };

		text_keep ( *on, names [ i ], 1, rest );
	}

	for ( int32_t i = 0; i < 6; i++ ) {
		if ( !base::json_find ( args, numbers [ i ] ) )
			continue;

		float rest [ 4 ] = { rests [ i ], 0.0f, 0.0f, 0.0f };
		float value [ 4 ] = { static_cast < float > ( base::json_number ( args, numbers [ i ], rests [ i ] ) ), 0.0f, 0.0f, 0.0f };
		comp::property& found = text_keep ( *on, names [ i ], 1, rest );

		if ( found.keys.empty ( ) )
			comp::property_set ( found, value );
		else
			comp::property_set_key ( found, in->time, value );
	}

	if ( base::json_find ( args, "color" ) ) {
		const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		comp::property& found = text_keep ( *on, "char_fill", 4, white );

		color [ 3 ] = 1.0f;

		if ( found.keys.empty ( ) )
			comp::property_set ( found, color );
		else
			comp::property_set_key ( found, in->time, color );
	}

	if ( base::json_find ( args, "offset" ) ) {
		const float none [ 4 ] = { };
		comp::property& found = text_keep ( *on, "char_offset", 2, none );

		if ( found.keys.empty ( ) )
			comp::property_set ( found, offset );
		else
			comp::property_set_key ( found, in->time, offset );
	}

	if ( unit [ 0 ] )
		on->range_unit = base::text ( unit );

	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "unit", on->range_unit.empty ( ) ? "letters" : on->range_unit.get ( ) );

	return true;
}

bool actions::text_box ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	double width = base::json_number ( args, "width", 0.0 );
	double height = base::json_number ( args, "height", 0.0 );

	if ( !on )
		return false;

	if ( on->kind != comp::layer_kind::TEXT || width < 0.0 || height < 0.0 || width > 30000.0 || height > 30000.0 ) {
		error.add ( "text_box works on text layers, with a width and height from 0 to 30000; width 0 goes back to point text" );

		return false;
	}

	on->box_width = static_cast < float > ( width );
	on->box_height = static_cast < float > ( width > 0.0 ? height : 0.0 );
	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "width", static_cast < double > ( on->box_width ) );
	base::json_put ( result, "height", static_cast < double > ( on->box_height ) );

	return true;
}

bool actions::text_paragraph ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	const char* const names [ 5 ] = { "indent_left", "indent_right", "indent_first", "space_before", "space_after" };
	const char* align = base::json_text ( args, "align", "" );
	float values [ 5 ] = { };

	if ( !on )
		return false;

	if ( on->kind != comp::layer_kind::TEXT ) {
		error.add ( "text_paragraph works on text layers" );

		return false;
	}

	if ( align [ 0 ] && comp::letters_align_find ( align ) < 0 ) {
		error.add ( "align must be left, center, right, justify_left, justify_center, justify_right or justify_all" );

		return false;
	}

	for ( int32_t i = 0; i < 5; i++ ) {
		values [ i ] = static_cast < float > ( base::json_number ( args, names [ i ], static_cast < double > ( on->paragraph [ i ] ) ) );

		if ( values [ i ] < -5000.0f || values [ i ] > 5000.0f ) {
			error.add ( names [ i ] ).add ( " must be from -5000 to 5000 pixels" );

			return false;
		}
	}

	if ( align [ 0 ] )
		on->align = base::text ( align );

	for ( int32_t i = 0; i < 5; i++ )
		on->paragraph [ i ] = values [ i ];

	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "align", on->align.empty ( ) ? "center" : on->align.get ( ) );

	for ( int32_t i = 0; i < 5; i++ )
		base::json_put ( result, names [ i ], static_cast < double > ( on->paragraph [ i ] ) );

	base::json_put ( result, "boxed", on->box_width > 0.0f );

	return true;
}

void actions::text_actions_add ( ) {
	action& paragraph = registry_add ( "text_paragraph", "Paragraph settings", "Text", "Sets a text layer's paragraph alignment, indents and spacing. Justified alignments stretch every line of paragraph text to the box width except the last, which goes left, center or right (justify_all stretches it too). Indents push lines in from the box edges, with indent_first adding to the first line of each paragraph; spacing adds room before and after each paragraph.", text_paragraph, true );

	with_text ( paragraph, "comp", false, "Composition name; the open one when left out" );
	with_text ( paragraph, "layer", false, "Text layer; the selected layer when left out" );
	with_text ( paragraph, "align", false, "left, center, right, justify_left, justify_center, justify_right or justify_all" );
	with_number ( paragraph, "indent_left", false, "Indent from the left edge, in pixels" );
	with_number ( paragraph, "indent_right", false, "Indent from the right edge, in pixels" );
	with_number ( paragraph, "indent_first", false, "Extra indent for the first line of each paragraph, in pixels; negative hangs it out" );
	with_number ( paragraph, "space_before", false, "Room before each paragraph after the first, in pixels" );
	with_number ( paragraph, "space_after", false, "Room after each paragraph, in pixels" );

	action& range = registry_add ( "text_range", "Text selector", "Animation", "Sets a text layer's range selector, by letters, words or lines, and what it does to the selected part: opacity, color, offset, scale and rotation. Every value keyframes.", text_range, true );

	with_text ( range, "comp", false, "Composition name; the open one when left out" );
	with_text ( range, "layer", false, "Text layer; the selected layer when left out" );
	with_text ( range, "unit", false, "letters, words or lines" );
	with_number ( range, "start", false, "Start of the range in percent" );
	with_number ( range, "end", false, "End of the range in percent" );
	with_number ( range, "soft", false, "Softness of the range edges in percent" );
	with_number ( range, "opacity", false, "Opacity of the selected part in percent" );
	with_text ( range, "color", false, "Fill color of the selected part, such as #e6c34a" );
	with_text ( range, "offset", false, "Move of the selected part, as x,y" );
	with_number ( range, "scale", false, "Size of the selected part in percent" );
	with_number ( range, "rotation", false, "Turn of the selected part in degrees" );

	action& box = registry_add ( "text_box", "Paragraph box", "Text", "Turns a text layer into paragraph text that wraps inside a box, or back to point text with width 0. The box's top left corner sits at the layer's position.", text_box, true );

	with_text ( box, "comp", false, "Composition name; the open one when left out" );
	with_text ( box, "layer", false, "Text layer; the selected layer when left out" );
	with_number ( box, "width", true, "Box width in pixels; 0 for point text" );
	with_number ( box, "height", false, "Box height in pixels; lines below it are left out; 0 for no limit" );

	action& lively = registry_add ( "text_animate", "Animate text by letter", "Animation", "Brings a text layer in or out one letter at a time: typed, popped, risen or spun. The range and per-letter values it adds can be keyframed by hand afterward.", text_animate, true );

	with_text ( lively, "comp", false, "Composition name; the open one when left out" );
	with_text ( lively, "layer", false, "Text layer; the selected layer when left out" );
	with_text ( lively, "preset", false, "type, pop, rise, spin or fade; none removes the animation; type when left out" );
	with_text ( lively, "at", false, "in for the layer's start, out for its end; in when left out" );
	with_number ( lively, "seconds", false, "Length of the animation; 1 when left out" );
}