#include "actions/fill_actions/fill_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool actions::fill_remove ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	comp::fill made;
	const char* box = base::json_text ( args, "box", "" );

	if ( !comp::fill_method_from ( base::json_text ( args, "method", "time" ), made.method ) ) {
		error.add ( "method must be time (borrows the background from other frames) or edge (blends in from the surrounding pixels)" );

		return false;
	}

	if ( box [ 0 ] ) {
		float values [ 4 ] = { };
		int32_t count = 0;

		if ( !args_values ( box, values, count ) || count != 4 || values [ 2 ] <= 0.0f || values [ 3 ] <= 0.0f ) {
			error.add ( "'box' takes x,y,width,height in the layer's own pixels" );

			return false;
		}

		float corners [ 8 ] = { values [ 0 ], values [ 1 ], values [ 0 ] + values [ 2 ], values [ 1 ], values [ 0 ] + values [ 2 ], values [ 1 ] + values [ 3 ], values [ 0 ], values [ 1 ] + values [ 3 ] };

		for ( int32_t i = 0; i < 8; i++ )
			made.region.push ( corners [ i ] );
	} else if ( !args_groups ( base::json_text ( args, "region", "" ), 2, 1000, made.region ) || made.region.count ( ) < 6 ) {
		error.add ( "give 'region' as at least three x,y corners in the layer's own pixels, or 'box' as x,y,width,height" );

		return false;
	}

	made.samples = static_cast < int32_t > ( base::json_number ( args, "samples", 9.0 ) );
	made.from = base::json_number ( args, "from", 0.0 );
	made.to = base::json_number ( args, "to", -1.0 );
	made.soften = static_cast < float > ( base::json_number ( args, "soften", 1.0 ) );

	if ( made.samples < 3 || made.samples > 31 || made.from < 0.0 || ( made.to >= 0.0 && made.to <= made.from ) || made.soften < 0.0f || made.soften > 100.0f ) {
		error.add ( "samples must be 3 to 31, 'to' after 'from', and soften 0 to 100" );

		return false;
	}

	on->fills.push ( made );
	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "method", comp::fill_method_names [ static_cast < int32_t > ( made.method ) ] );
	base::json_put ( result, "corners", static_cast < double > ( made.region.count ( ) / 2 ) );
	base::json_put ( result, "fills", static_cast < double > ( on->fills.count ( ) ) );

	return true;
}

bool actions::fill_list ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	base::json& list = base::json_set ( result, "fills" );

	list.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; i < on->fills.count ( ); i++ ) {
		base::json& made = base::json_add ( list );
		const comp::fill& each = on->fills [ i ];

		base::json_put ( made, "index", static_cast < double > ( i + 1 ) );
		base::json_put ( made, "method", comp::fill_method_names [ static_cast < int32_t > ( each.method ) ] );
		base::json_put ( made, "corners", static_cast < double > ( each.region.count ( ) / 2 ) );
		base::json_put ( made, "samples", static_cast < double > ( each.samples ) );
		base::json_put ( made, "from", each.from );

		if ( each.to >= 0.0 )
			base::json_put ( made, "to", each.to );
	}

	return true;
}

bool actions::fill_clear ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	base::json_put ( result, "removed", static_cast < double > ( on->fills.count ( ) ) );
	on->fills.clear ( );

	return true;
}

void actions::fill_actions_add ( ) {
	action& remove = registry_add ( "fill_remove", "Remove object", "Layer", "Fills a region of a layer so what was in it disappears: borrows the background from other frames, or blends it in from the surrounding pixels.", fill_remove, true );

	with_text ( remove, "comp", false, "Composition name; the open one when left out" );
	with_text ( remove, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( remove, "region", false, "Corners of the area to fill as x,y pairs in the layer's own pixels, separated by semicolons" );
	with_text ( remove, "box", false, "Or a rectangle as x,y,width,height in the layer's own pixels" );
	with_text ( remove, "method", false, "time (borrow from other frames) or edge (blend from around it); time when left out" );
	with_number ( remove, "samples", false, "How many frames the time method looks at, 3 to 31; 9 when left out" );
	with_number ( remove, "from", false, "Start of the stretch it works on and borrows from, in seconds" );
	with_number ( remove, "to", false, "End of that stretch; the composition's end when left out" );
	with_number ( remove, "soften", false, "Softness of the fill's edge in pixels; 1 when left out" );

	action& list = registry_add ( "fill_list", "List object removals", "Layer", "Lists the filled regions on a layer.", fill_list, false );

	with_text ( list, "comp", false, "Composition name; the open one when left out" );
	with_text ( list, "layer", false, "Layer name or its number from the top; the selected layer when left out" );

	action& clear = registry_add ( "fill_clear", "Clear object removals", "Layer", "Removes every filled region from a layer.", fill_clear, true );

	with_text ( clear, "comp", false, "Composition name; the open one when left out" );
	with_text ( clear, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
}