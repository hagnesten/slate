#include "actions/beat_actions/beat_actions.h"
#include "actions/listen_actions/listen_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/mix/mix.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool actions::beat_listen ( comp::composition& in, media::sound& mixed, base::writer& error ) {
	if ( !comp::mix_heard ( in ) ) {
		error.add ( "'" ).add ( in.name.get ( ) ).add ( "' has no sound to listen to; add a layer with audio first" );

		return false;
	}

	comp::mix_range ( in, 0.0, in.duration, mixed );

	return true;
}

bool actions::beat_ready ( const comp::composition& in, base::writer& error ) {
	if ( in.grid.tempo > 0.0 )
		return true;

	error.add ( "'" ).add ( in.name.get ( ) ).add ( "' has no beat grid yet; run beat_grid first" );

	return false;
}

double actions::beat_length ( const comp::composition& in ) {
	return in.grid.tempo > 0.0 ? 60.0 / in.grid.tempo : 0.0;
}

double actions::beat_at ( const comp::composition& in, int32_t index ) {
	return in.grid.first + static_cast < double > ( index ) * beat_length ( in );
}

bool actions::beat_grid ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	media::sound mixed;
	media::beat_grid grid;
	const char* marks = base::json_text ( args, "markers", "none" );
	bool beats = base::equal ( marks, "beats" );
	bool bars = base::equal ( marks, "bars" );

	if ( !in )
		return false;

	if ( !beats && !bars && !base::equal ( marks, "none" ) ) {
		error.add ( "markers must be none, beats or bars" );

		return false;
	}

	if ( !beat_listen ( *in, mixed, error ) )
		return false;

	if ( !media::beat_grid_find ( mixed, grid ) ) {
		error.add ( "no steady beat was found in the sound of '" ).add ( in->name.get ( ) ).add ( "'" );

		return false;
	}

	in->grid.tempo = grid.tempo;
	in->grid.first = grid.first;
	in->grid.bar = grid.bar;
	in->grid.downbeat = grid.downbeat;

	if ( base::json_flag ( args, "clear", false ) )
		in->markers.clear ( );

	base::json& bar_list = base::json_set ( result, "bars" );

	bar_list.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; i < grid.beats.count ( ); i++ ) {
		bool down = ( i - grid.downbeat ) % grid.bar == 0 && i >= grid.downbeat;

		if ( down ) {
			base::json& one = base::json_add ( bar_list );

			one.kind = base::json_kind::NUMBER;
			one.number = grid.beats [ i ];
		}

		if ( ( beats || ( bars && down ) ) && grid.beats [ i ] <= in->duration )
			listen_mark ( *in, grid.beats [ i ], down ? "Bar" : "Beat" );
	}

	base::json_put ( result, "comp", in->name.get ( ) );
	base::json_put ( result, "tempo", grid.tempo );
	base::json_put ( result, "beat", grid.beat );
	base::json_put ( result, "first", grid.first );
	base::json_put ( result, "bar", static_cast < double > ( grid.bar ) );
	base::json_put ( result, "downbeat", static_cast < double > ( grid.downbeat ) );
	base::json_put ( result, "beats", static_cast < double > ( grid.beats.count ( ) ) );
	base::json_put ( result, "confidence", static_cast < double > ( grid.confidence ) );

	return true;
}

bool actions::beat_snap ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	const char* edge = base::json_text ( args, "edge", "both" );
	int32_t division = static_cast < int32_t > ( base::json_number ( args, "division", 1.0 ) );

	if ( !found || !beat_ready ( *in, error ) )
		return false;

	bool start = base::equal ( edge, "in" ) || base::equal ( edge, "both" );
	bool end = base::equal ( edge, "out" ) || base::equal ( edge, "both" );

	if ( !start && !end ) {
		error.add ( "edge must be in, out or both" );

		return false;
	}

	if ( division != 1 && division != 2 && division != 4 ) {
		error.add ( "division must be 1 (beats), 2 (eighths) or 4 (sixteenths)" );

		return false;
	}

	media::beat_grid grid;

	grid.beat = beat_length ( *in );
	grid.first = in->grid.first;

	double from = start ? base::clamp ( media::beat_grid_snap ( grid, found->in_point, division ), 0.0, in->duration ) : found->in_point;
	double to = end ? base::clamp ( media::beat_grid_snap ( grid, found->out_point, division ), 0.0, in->duration ) : found->out_point;

	if ( to <= from ) {
		error.add ( "snapping would leave the layer with no length" );

		return false;
	}

	found->in_point = from;
	found->out_point = to;
	describe_layer ( *found, comp::composition_index ( *in, found->id ), result );

	return true;
}

bool actions::beat_cut ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	int32_t every = static_cast < int32_t > ( base::json_number ( args, "every", 2.0 ) );
	int32_t pieces = 1;

	if ( !found || !beat_ready ( *in, error ) )
		return false;

	if ( every < 1 || every > 64 ) {
		error.add ( "every must be 1 to 64 beats" );

		return false;
	}

	uint64_t current = found->id;
	base::text root = found->name;
	base::json& cuts = base::json_set ( result, "cuts" );

	cuts.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; beat_at ( *in, i ) < in->duration; i++ ) {
		double at = beat_at ( *in, i );
		int32_t from_down = i - in->grid.downbeat;

		if ( ( ( from_down % every ) + every ) % every != 0 )
			continue;

		comp::layer* piece = comp::composition_layer ( *in, current );

		if ( !piece || at <= piece->in_point + 0.0005 || at >= piece->out_point - 0.0005 )
			continue;

		int32_t index = comp::composition_index ( *in, current );
		comp::layer later = *piece;
		base::writer name;

		pieces++;
		name.add ( root.get ( ) ).add ( " " ).number ( pieces );
		later.name = base::text ( name.get ( ) );
		later.id = comp::project_id ( );
		later.in_point = at;
		piece->out_point = at;
		in->layers.emplace ( );

		for ( int32_t k = in->layers.count ( ) - 1; k > index; k-- )
			in->layers [ k ] = in->layers [ k - 1 ];

		in->layers [ index ] = later;
		current = later.id;

		base::json& one = base::json_add ( cuts );

		one.kind = base::json_kind::NUMBER;
		one.number = at;
	}

	base::json_put ( result, "comp", in->name.get ( ) );
	base::json_put ( result, "pieces", static_cast < double > ( pieces ) );

	return true;
}

bool actions::beat_accents ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	int32_t count = static_cast < int32_t > ( base::json_number ( args, "count", 8.0 ) );
	media::sound mixed;
	media::beat_grid grid;
	base::list < media::beat_accent > found;

	if ( !in || !beat_ready ( *in, error ) )
		return false;

	if ( count < 1 || count > 256 ) {
		error.add ( "count must be 1 to 256" );

		return false;
	}

	if ( !beat_listen ( *in, mixed, error ) )
		return false;

	grid.beat = beat_length ( *in );
	grid.first = in->grid.first;
	grid.tempo = in->grid.tempo;
	media::beat_grid_accents ( mixed, grid, count, found );

	bool marking = base::json_flag ( args, "markers", false );
	base::json& list = base::json_set ( result, "accents" );

	list.kind = base::json_kind::ARRAY;

	for ( const media::beat_accent& each : found ) {
		base::json& one = base::json_add ( list );

		one.kind = base::json_kind::OBJECT;
		base::json_put ( one, "time", each.time );
		base::json_put ( one, "beat", static_cast < double > ( each.beat ) );
		base::json_put ( one, "sixteenth", static_cast < double > ( each.sixteenth ) );
		base::json_put ( one, "strength", static_cast < double > ( each.accent ) );

		if ( marking )
			listen_mark ( *in, each.time, "Hit" );
	}

	base::json_put ( result, "comp", in->name.get ( ) );

	return true;
}

void actions::beat_actions_add ( ) {
	action& grid = registry_add ( "beat_grid", "Find the beat grid", "Composition", "Listens to the composition's sound and finds its tempo, where each beat and bar falls and how strong each beat is, then keeps that grid on the composition for snapping, cutting and the timeline's beat lines.", beat_grid, true );

	with_text ( grid, "comp", false, "Composition name; the open one when left out" );
	with_text ( grid, "markers", false, "none (the default), beats or bars: also put a marker on every beat or every bar" );
	with_flag ( grid, "clear", false, "true removes the markers that were there first" );

	action& snap = registry_add ( "beat_snap", "Snap layer to the beat", "Layer", "Moves a layer's in and out points to the nearest beat of the composition's beat grid.", beat_snap, true );

	with_text ( snap, "comp", false, "Composition name; the open one when left out" );
	with_text ( snap, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( snap, "edge", false, "in, out or both (the default)" );
	with_number ( snap, "division", false, "1 snaps to beats (the default), 2 to eighths, 4 to sixteenths" );

	action& cut = registry_add ( "beat_cut", "Cut on the beat", "Layer", "Splits a layer on the beat grid every so many beats, counted from the first bar line, so each piece starts on a beat.", beat_cut, true );

	with_text ( cut, "comp", false, "Composition name; the open one when left out" );
	with_text ( cut, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_number ( cut, "every", false, "Beats between cuts, 1 to 64; 2 when left out (4 cuts on every bar)" );

	action& accents = registry_add ( "beat_accents", "Find the big hits", "Composition", "Lists the strongest hits in the sound on the sixteenth-note grid, such as drops and heavy kicks, where flashes and big changes land best.", beat_accents, true );

	with_text ( accents, "comp", false, "Composition name; the open one when left out" );
	with_number ( accents, "count", false, "How many hits to list, 1 to 256; 8 when left out" );
	with_flag ( accents, "markers", false, "true also puts a marker on each hit" );
}