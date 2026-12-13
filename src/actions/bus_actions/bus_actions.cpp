#include "actions/bus_actions/bus_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

comp::bus* actions::bus_find ( comp::composition& in, const char* key ) {
	int64_t number = 0;

	if ( !key || !key [ 0 ] )
		return nullptr;

	if ( base::starts ( key, "id:" ) && base::parse_whole ( key + 3, number ) )
		return comp::composition_bus ( in, static_cast < uint64_t > ( number ) );

	for ( comp::bus& each : in.buses )
		if ( base::equal_loose ( each.name.get ( ), key ) )
			return &each;

	if ( base::parse_whole ( key, number ) && number >= 1 && number <= in.buses.count ( ) )
		return &in.buses [ static_cast < int32_t > ( number - 1 ) ];

	return nullptr;
}

void actions::bus_describe ( const comp::composition& in, const comp::bus& from, base::json& out ) {
	int32_t routed = 0;

	for ( const comp::layer& each : in.layers )
		if ( each.bus == from.id )
			routed++;

	base::json_put ( out, "id", static_cast < double > ( from.id ) );
	base::json_put ( out, "name", from.name.get ( ) );
	base::json_put ( out, "volume", static_cast < double > ( from.volume ) );
	base::json_put ( out, "pan", static_cast < double > ( from.pan ) );
	base::json_put ( out, "muted", from.muted );
	base::json_put ( out, "layers", static_cast < double > ( routed ) );
}

bool actions::bus_levels ( const base::json& args, comp::bus& into, base::writer& error ) {
	double volume = base::json_number ( args, "volume", into.volume );
	double pan = base::json_number ( args, "pan", into.pan );

	if ( volume < -96.0 || volume > 24.0 || pan < -100.0 || pan > 100.0 ) {
		error.add ( "volume must be between -96 and 24 dB and pan between -100 and 100" );

		return false;
	}

	into.volume = static_cast < float > ( volume );
	into.pan = static_cast < float > ( pan );
	into.muted = base::json_flag ( args, "muted", into.muted );

	return true;
}

bool actions::audio_bus_add ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::bus made;
	base::writer named;

	if ( !in )
		return false;

	if ( in->buses.count ( ) >= 32 ) {
		error.add ( "a composition holds up to 32 buses" );

		return false;
	}

	for ( const comp::bus& each : in->buses )
		made.id = base::most ( made.id, each.id );

	made.id++;
	named.add ( "Bus " ).number ( static_cast < int64_t > ( in->buses.count ( ) + 1 ) );
	made.name = base::text ( base::json_text ( args, "name", named.get ( ) ) );

	if ( bus_find ( *in, made.name.get ( ) ) || base::equal_loose ( made.name.get ( ), "master" ) || made.name.empty ( ) ) {
		error.add ( "a bus needs a name of its own other than master" );

		return false;
	}

	if ( !bus_levels ( args, made, error ) )
		return false;

	in->buses.push ( made );
	bus_describe ( *in, in->buses.back ( ), result );

	return true;
}

bool actions::audio_bus_set ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::bus* on = in ? bus_find ( *in, base::json_text ( args, "bus", "" ) ) : nullptr;
	const char* renamed = base::json_text ( args, "name", "" );

	if ( in && !on )
		error.add ( "no bus named '" ).add ( base::json_text ( args, "bus", "" ) ).add ( "'" );

	if ( !on )
		return false;

	if ( renamed [ 0 ] && ( base::equal_loose ( renamed, "master" ) || ( bus_find ( *in, renamed ) && bus_find ( *in, renamed ) != on ) ) ) {
		error.add ( "another bus is already named '" ).add ( renamed ).add ( "'" );

		return false;
	}

	comp::bus changed = *on;

	if ( !bus_levels ( args, changed, error ) )
		return false;

	if ( renamed [ 0 ] )
		changed.name = base::text ( renamed );

	*on = changed;
	bus_describe ( *in, *on, result );

	return true;
}

bool actions::audio_bus_remove ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::bus* on = in ? bus_find ( *in, base::json_text ( args, "bus", "" ) ) : nullptr;
	int32_t moved = 0;

	if ( in && !on )
		error.add ( "no bus named '" ).add ( base::json_text ( args, "bus", "" ) ).add ( "'" );

	if ( !on )
		return false;

	uint64_t gone = on->id;

	for ( comp::layer& each : in->layers ) {
		if ( each.bus != gone )
			continue;

		each.bus = 0;
		moved++;
	}

	for ( int32_t i = 0; i < in->buses.count ( ); i++ )
		if ( in->buses [ i ].id == gone )
			in->buses.remove_at ( i );

	base::json_put ( result, "removed", static_cast < double > ( gone ) );
	base::json_put ( result, "layers_to_master", static_cast < double > ( moved ) );
	base::json_put ( result, "buses", static_cast < double > ( in->buses.count ( ) ) );

	return true;
}

bool actions::audio_bus_route ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;
	const char* key = base::json_text ( args, "bus", "master" );
	comp::bus* to = in ? bus_find ( *in, key ) : nullptr;

	if ( !on )
		return false;

	if ( !to && !base::equal_loose ( key, "master" ) ) {
		error.add ( "no bus named '" ).add ( key ).add ( "'; use master or a bus from audio_buses" );

		return false;
	}

	on->bus = to ? to->id : 0;
	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "bus", to ? to->name.get ( ) : "Master" );

	return true;
}

bool actions::audio_master ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	double volume = base::json_number ( args, "volume", in->master );

	if ( volume < -96.0 || volume > 24.0 ) {
		error.add ( "volume must be between -96 and 24 dB" );

		return false;
	}

	in->master = static_cast < float > ( volume );
	base::json_put ( result, "comp", in->name.get ( ) );
	base::json_put ( result, "master", static_cast < double > ( in->master ) );

	return true;
}

bool actions::audio_buses ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	base::json& list = base::json_set ( result, "buses" );

	list.kind = base::json_kind::ARRAY;

	for ( const comp::bus& each : in->buses )
		bus_describe ( *in, each, base::json_add ( list ) );

	base::json_put ( result, "master", static_cast < double > ( in->master ) );

	return true;
}

void actions::bus_actions_add ( ) {
	action& add = registry_add ( "audio_bus_add", "Add audio bus", "Composition", "Adds a bus to the composition's mixer. Layers routed to it are summed, then the bus's own volume, pan and mute apply before the master.", audio_bus_add, true );

	with_text ( add, "name", false, "Bus name; Bus 1, Bus 2 and so on when left out" );
	with_number ( add, "volume", false, "Bus volume in dB, -96 to 24" );
	with_number ( add, "pan", false, "Bus pan, -100 left to 100 right" );

	action& set = registry_add ( "audio_bus_set", "Change audio bus", "Composition", "Renames a bus or changes its volume, pan or mute.", audio_bus_set, true );

	with_text ( set, "bus", true, "Bus name, its number or id:N" );
	with_text ( set, "name", false, "New name" );
	with_number ( set, "volume", false, "Bus volume in dB, -96 to 24" );
	with_number ( set, "pan", false, "Bus pan, -100 left to 100 right" );
	with_flag ( set, "muted", false, "true silences the bus" );
	with_text ( registry_add ( "audio_bus_remove", "Remove audio bus", "Composition", "Removes a bus; its layers go back to the master.", audio_bus_remove, true ), "bus", true, "Bus name, its number or id:N" );

	action& route = registry_add ( "audio_bus_route", "Route layer to bus", "Layer", "Sends a sound layer, movie or nested composition to a bus, or back to the master.", audio_bus_route, true );

	with_text ( route, "bus", true, "Bus name, or master" );
	with_text ( route, "layer", false, "Layer name, number or id:N; the selected layer when left out" );
	with_number ( registry_add ( "audio_master", "Master volume", "Composition", "Sets the composition's master volume in dB, applied after every bus.", audio_master, true ), "volume", true, "Master volume in dB, -96 to 24" );
	registry_add ( "audio_buses", "List audio buses", "Composition", "Lists the composition's buses with their volume, pan, mute and how many layers they carry, and the master volume.", audio_buses, false );
}