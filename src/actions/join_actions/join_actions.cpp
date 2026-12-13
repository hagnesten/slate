#include "actions/join_actions/join_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "fx/joins/joins.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void actions::join_fade ( comp::composition& in, comp::layer& on, double from, double to, bool rising ) {
	comp::property* volume = comp::layer_property ( on, "volume" );
	float level [ 4 ] = { };
	float quiet [ 4 ] = { -48.0f, 0.0f, 0.0f, 0.0f };

	if ( !volume )
		return;

	comp::property_at ( *volume, rising ? to : from, level );
	comp::property_set_key ( *volume, from, rising ? quiet : level );
	comp::property_set_key ( *volume, to, rising ? level : quiet );
}

bool actions::transition_join ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	const char* kind_name = base::json_text ( args, "kind", "dissolve" );
	int32_t kind = fx::join_find ( kind_name );
	double seconds = base::json_number ( args, "seconds", 1.0 );
	const fx::kind* known = fx::catalog_find ( "join" );

	if ( !in )
		return false;

	comp::layer* outgoing = comp::composition_find ( *in, base::json_text ( args, "from", "" ) );
	comp::layer* incoming = comp::composition_find ( *in, base::json_text ( args, "to", "" ) );

	if ( !incoming && !base::json_find ( args, "to" ) )
		incoming = comp::composition_layer ( *in, comp::project_now.selected );

	if ( !outgoing || !incoming || outgoing == incoming || kind < 0 || !known ) {
		error.add ( "transition_join needs two different clips, from the outgoing one to the incoming one, and kind dissolve, dip_black, dip_white, push_left, push_right, push_up, push_down, slide, wipe, iris, zoom or luma" );

		return false;
	}

	double frame = 1.0 / in->rate;
	double start = 0.0;
	double end = 0.0;

	if ( outgoing->out_point < incoming->in_point - frame * 0.5 || incoming->out_point <= outgoing->out_point ) {
		error.add ( "'" ).add ( outgoing->name.get ( ) ).add ( "' must end where '" ).add ( incoming->name.get ( ) ).add ( "' begins, or overlap its start" );

		return false;
	}

	if ( outgoing->out_point > incoming->in_point + frame * 0.5 ) {
		start = incoming->in_point;
		end = outgoing->out_point;
	} else {
		double cut = incoming->in_point;
		double half = base::clamp ( seconds, frame, 600.0 ) * 0.5;

		start = base::most ( cut - half, outgoing->in_point + frame );
		end = base::least ( cut + half, incoming->out_point - frame );
	}

	if ( end - start < frame * 0.5 ) {
		error.add ( "the clips are too short for a transition there" );

		return false;
	}

	outgoing->out_point = end;
	outgoing->picture_until = start;
	incoming->in_point = start;

	for ( int32_t i = incoming->effects.count ( ) - 1; i >= 0; i-- )
		if ( incoming->effects [ i ].kind.is ( "join" ) )
			incoming->effects.remove_at ( i );

	comp::effect made = comp::effect_make ( *known );
	float values [ 5 ] = { static_cast < float > ( kind ), static_cast < float > ( outgoing->id ), static_cast < float > ( start ), static_cast < float > ( end - start ), static_cast < float > ( base::clamp ( base::json_number ( args, "softness", 24.0 ), 0.0, 1000.0 ) ) };
	const char* const names [ 5 ] = { "kind", "partner", "start", "length", "softness" };

	for ( int32_t i = 0; i < 5; i++ ) {
		float value [ 4 ] = { values [ i ], 0.0f, 0.0f, 0.0f };

		comp::property_set ( *comp::effect_property ( made, names [ i ] ), value );
	}

	incoming->effects.push ( made );

	if ( base::json_flag ( args, "sound", true ) ) {
		join_fade ( *in, *outgoing, start, end, false );
		join_fade ( *in, *incoming, start, end, true );
	}

	base::json_put ( result, "from", outgoing->name.get ( ) );
	base::json_put ( result, "to", incoming->name.get ( ) );
	base::json_put ( result, "kind", fx::join_names [ kind ] );
	base::json_put ( result, "start", start );
	base::json_put ( result, "end", end );

	return true;
}

void actions::join_actions_add ( ) {
	action& join = registry_add ( "transition_join", "Join two clips", "Animation", "Puts a transition across the cut between two clips that touch or overlap: dissolve, dip to black or white, push, slide, wipe, iris, zoom or luma dissolve. The clips are lengthened into each other around the cut and their sound crossfades.", transition_join, true );

	with_text ( join, "comp", false, "Composition name; the open one when left out" );
	with_text ( join, "from", true, "The outgoing clip, which ends at the cut" );
	with_text ( join, "to", false, "The incoming clip, which starts at the cut; the selected layer when left out" );
	with_text ( join, "kind", false, "dissolve, dip_black, dip_white, push_left, push_right, push_up, push_down, slide, wipe, iris, zoom or luma; dissolve when left out" );
	with_number ( join, "seconds", false, "Length centered on the cut; 1 when left out" );
	with_number ( join, "softness", false, "Edge softness in pixels for wipe and iris, blend band in percent for luma" );
	with_flag ( join, "sound", false, "Crossfade the clips' sound too; on by default" );
}