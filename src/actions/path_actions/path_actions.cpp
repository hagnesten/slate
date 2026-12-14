#include "actions/path_actions/path_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void actions::path_smooth ( comp::property& on, int32_t index ) {
	int32_t count = on.keys.count ( );
	comp::keyframe& key = on.keys [ index ];
	const comp::keyframe& before = on.keys [ index > 0 ? index - 1 : index ];
	const comp::keyframe& after = on.keys [ index + 1 < count ? index + 1 : index ];

	for ( int32_t i = 0; i < on.size && i < 3; i++ ) {
		float reach = ( after.value [ i ] - before.value [ i ] ) / 6.0f;

		key.path_out [ i ] = index + 1 < count ? reach : 0.0f;
		key.path_in [ i ] = index > 0 ? -reach : 0.0f;
	}
}

void actions::describe_path_key ( const comp::keyframe& key, int32_t size, base::json& out ) {
	base::json_put ( out, "time", key.time );
	args_put_values ( out, "value", key.value, size );
	args_put_values ( out, "path_in", key.path_in, base::least ( size, 3 ) );
	args_put_values ( out, "path_out", key.path_out, base::least ( size, 3 ) );
}

bool actions::key_path ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	const char* name = base::json_text ( args, "property", "position" );
	comp::property* on = comp::layer_property ( *found, name );

	if ( !on || on->size < 2 ) {
		error.add ( "property must be one with two or three numbers that moves through space, such as position or anchor" );

		return false;
	}

	if ( on->keys.count ( ) < 2 ) {
		error.add ( "the property needs at least two keyframes to have a path" );

		return false;
	}

	int32_t index = -1;

	if ( base::json_find ( args, "key" ) ) {
		double wanted = base::json_number ( args, "key", 0.0 );

		if ( wanted < 1.0 || wanted > static_cast < double > ( on->keys.count ( ) ) ) {
			error.add ( "key must be from 1 to " ).number ( on->keys.count ( ) );

			return false;
		}

		index = static_cast < int32_t > ( wanted ) - 1;
	} else {
		index = comp::property_key_at ( *on, base::json_number ( args, "time", in->time ) );

		if ( index < 0 ) {
			error.add ( "no keyframe at that time; give key, a number from 1" );

			return false;
		}
	}

	comp::keyframe& key = on->keys [ index ];
	int32_t parts = base::least ( on->size, 3 );

	if ( base::json_flag ( args, "smooth", false ) ) {
		path_smooth ( *on, index );
	} else if ( base::json_flag ( args, "straight", false ) ) {
		for ( int32_t i = 0; i < 3; i++ ) {
			key.path_in [ i ] = 0.0f;
			key.path_out [ i ] = 0.0f;
		}
	} else {
		const char* axes [ 3 ] = { "x", "y", "z" };
		bool linked = base::json_flag ( args, "linked", false );
		bool any = false;

		for ( int32_t i = 0; i < parts; i++ ) {
			base::writer in_name;
			base::writer out_name;

			in_name.add ( "in_" ).add ( axes [ i ] );
			out_name.add ( "out_" ).add ( axes [ i ] );

			if ( base::json_find ( args, in_name.get ( ) ) ) {
				key.path_in [ i ] = static_cast < float > ( base::json_number ( args, in_name.get ( ), 0.0 ) );
				any = true;

				if ( linked )
					key.path_out [ i ] = -key.path_in [ i ];
			}

			if ( base::json_find ( args, out_name.get ( ) ) ) {
				key.path_out [ i ] = static_cast < float > ( base::json_number ( args, out_name.get ( ), 0.0 ) );
				any = true;

				if ( linked )
					key.path_in [ i ] = -key.path_out [ i ];
			}
		}

		if ( !any ) {
			error.add ( "give in_x, in_y, out_x or out_y, or smooth=true, or straight=true" );

			return false;
		}
	}

	base::json_put ( result, "layer", found->name.get ( ) );
	base::json_put ( result, "key", static_cast < double > ( index + 1 ) );
	describe_path_key ( key, on->size, result );

	return true;
}

void actions::path_actions_add ( ) {
	action& path = registry_add ( "key_path", "Motion path handles", "Animation", "Shapes the path a layer travels between keyframes: sets a key's incoming and outgoing path handles, makes it smooth from its neighbors, or makes it a straight corner. The layer still keeps its timing; it moves along the curve at the speed its keyframes give.", key_path, true );

	with_text ( path, "comp", false, "Composition name; the open one when left out" );
	with_text ( path, "layer", false, "Layer name or number; the selected layer when left out" );
	with_text ( path, "property", false, "position or anchor; position when left out" );
	with_number ( path, "key", false, "Which keyframe, counting from 1; the one at the playhead when left out" );
	with_number ( path, "time", false, "Or the keyframe at this time, in seconds" );
	with_number ( path, "in_x", false, "Incoming handle, across, relative to the key's value" );
	with_number ( path, "in_y", false, "Incoming handle, down" );
	with_number ( path, "in_z", false, "Incoming handle, depth, for 3D layers" );
	with_number ( path, "out_x", false, "Outgoing handle, across, relative to the key's value" );
	with_number ( path, "out_y", false, "Outgoing handle, down" );
	with_number ( path, "out_z", false, "Outgoing handle, depth" );
	with_flag ( path, "linked", false, "Mirror the handle you give onto the other side, as a smooth point" );
	with_flag ( path, "smooth", false, "Work out smooth handles from the keys before and after" );
	with_flag ( path, "straight", false, "Remove both handles so the path has a corner here" );
}