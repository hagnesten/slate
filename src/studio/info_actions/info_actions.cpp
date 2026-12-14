#include "studio/info_actions/info_actions.h"
#include "workbench/views/info_view/info_view.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "base/writer/writer.h"

bool studio::info_read_action ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = actions::args_comp ( args, error );

	if ( !in )
		return false;

	bool given = base::json_find ( args, "x" ) || base::json_find ( args, "y" );
	float x = static_cast < float > ( base::json_number ( args, "x", workbench::info_now.over ? workbench::info_now.x : workbench::info_now.pin_x ) );
	float y = static_cast < float > ( base::json_number ( args, "y", workbench::info_now.over ? workbench::info_now.y : workbench::info_now.pin_y ) );
	workbench::info_reading reading;

	if ( !given && !workbench::info_now.over && !workbench::info_now.pinned ) {
		error.add ( "the pointer is not over the viewer; give x and y in composition pixels" );

		return false;
	}

	if ( !workbench::info_read ( *in, x, y, reading ) ) {
		error.add ( "the point is outside the composition" );

		return false;
	}

	if ( given && base::json_flag ( args, "pin", true ) ) {
		workbench::info_now.pinned = true;
		workbench::info_now.pin_x = x;
		workbench::info_now.pin_y = y;
	}

	base::writer hex;
	base::json& bytes = base::json_set ( result, "rgba" );
	base::json& linear = base::json_set ( result, "linear" );

	hex.add ( "#" ).hex ( reading.pixel & 0xFFFFFFu, 6 );
	base::json_put ( result, "x", static_cast < double > ( static_cast < int32_t > ( x ) ) );
	base::json_put ( result, "y", static_cast < double > ( static_cast < int32_t > ( y ) ) );
	base::json_put ( result, "color", hex.get ( ) );
	bytes.kind = base::json_kind::ARRAY;
	linear.kind = base::json_kind::ARRAY;

	const uint32_t shifts [ 4 ] = { 16, 8, 0, 24 };

	for ( int32_t c = 0; c < 4; c++ ) {
		base::json& one = base::json_add ( bytes );
		base::json& two = base::json_add ( linear );

		one.kind = base::json_kind::NUMBER;
		one.number = static_cast < double > ( ( reading.pixel >> shifts [ c ] ) & 0xFFu );
		two.kind = base::json_kind::NUMBER;
		two.number = static_cast < double > ( reading.linear [ c ] );
	}

	base::json_put ( result, "layer", reading.layer.empty ( ) ? "" : reading.layer.get ( ) );
	base::json_put ( result, "time", in->time );
	base::json_put ( result, "frame", static_cast < double > ( static_cast < int32_t > ( in->time * in->rate + 0.0001 ) ) );
	base::json_put ( result, "pinned", workbench::info_now.pinned );

	return true;
}

void studio::info_actions_add ( ) {
	actions::action& read = actions::registry_add ( "info_read", "Read the Info panel", "View", "Reports what the Info panel shows for a composition point: the color in 8-bit display values and in linear light, the top layer there, the time and frame. With x and y it also pins the Info panel to that point while the pointer is away from the viewer; without them it reads the point under the pointer.", info_read_action, false );

	actions::with_text ( read, "comp", false, "Composition name; the open one when left out" );
	actions::with_number ( read, "x", false, "Composition pixels from the left; the pointer's point when left out" );
	actions::with_number ( read, "y", false, "Composition pixels from the top" );
	actions::with_flag ( read, "pin", false, "false reads the point without pinning the panel to it; true when x and y are given" );
}