#include "actions/multicam_actions/multicam_actions.h"
#include "actions/layer_actions/layer_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "media/sound/listen/listen.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool actions::multicam_offset ( const base::json& args, base::json& result, base::writer& error ) {
	const comp::footage* first = comp::project_find_footage ( base::json_text ( args, "main", "" ) );
	const comp::footage* second = comp::project_find_footage ( base::json_text ( args, "other", "" ) );
	float trust = 0.0f;

	if ( !first || !second || first->audio.samples.empty ( ) || second->audio.samples.empty ( ) ) {
		error.add ( "'main' and 'other' must both be imported footage with sound" );

		return false;
	}

	double offset = media::sound_offset ( first->audio, second->audio, base::clamp ( base::json_number ( args, "reach", 30.0 ), 1.0, 120.0 ), trust );

	base::json_put ( result, "offset", offset );
	base::json_put ( result, "trust", static_cast < double > ( trust ) );

	if ( trust < 0.3f )
		base::json_put ( result, "note", "the two sounds barely match; check the result by ear" );

	return true;
}

bool actions::multicam_create ( const base::json& args, base::json& result, base::writer& error ) {
	const char* key = base::json_text ( args, "main", "" );
	const char* name = base::json_text ( args, "name", "Multicam" );
	const comp::footage* main = comp::project_find_footage ( key );
	const comp::footage* heard = comp::project_find_footage ( base::json_text ( args, "audio", key ) );

	if ( !main || main->pixels.width < 1 || !heard ) {
		error.add ( "no picture footage '" ).add ( key ).add ( "', or the 'audio' footage is missing; import them first with footage_import" );

		return false;
	}

	if ( comp::project_find ( name ) ) {
		error.add ( "a composition named '" ).add ( name ).add ( "' already exists" );

		return false;
	}

	double length = comp::footage_length ( *main ) > 0.0 ? comp::footage_length ( *main ) : 10.0;
	double rate = base::clamp ( main->film.rate > 0.0 ? main->film.rate : 24.0, 1.0, 999.0 );
	comp::layer view = comp::layer_make ( comp::layer_kind::FOOTAGE, main->name.get ( ), static_cast < float > ( main->pixels.width ), static_cast < float > ( main->pixels.height ), length );
	comp::layer voice = comp::layer_make ( comp::layer_kind::AUDIO, "Program audio", 0.0f, 0.0f, length );
	bool sound = !heard->audio.samples.empty ( );

	view.source = main->id;
	view.in_point = 0.0;
	view.out_point = length;
	view.muted = true;
	voice.source = heard->id;
	voice.in_point = 0.0;
	voice.out_point = base::least ( length, base::most ( comp::footage_length ( *heard ), 1.0 / rate ) );

	comp::composition& made = comp::project_add ( name, main->pixels.width, main->pixels.height, rate, length );
	comp::angle& first = made.angles.emplace ( );

	first.source = main->id;
	layer_put_top ( made, view );

	if ( sound )
		layer_put_top ( made, voice );

	describe_comp ( made, result );

	return true;
}

bool actions::multicam_switch ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	const char* key = base::json_text ( args, "footage", "" );

	if ( !in )
		return false;

	const comp::footage* source = comp::project_find_footage ( key );

	if ( !source || source->pixels.width < 1 ) {
		error.add ( "no picture footage '" ).add ( key ).add ( "'; import it first with footage_import" );

		return false;
	}

	double at = base::json_number ( args, "time", in->time );
	double tiny = 0.5 / in->rate;
	double start = base::json_number ( args, "offset", 0.0 );
	comp::layer* live = nullptr;

	for ( comp::layer& each : in->layers ) {
		if ( !live && each.kind == comp::layer_kind::FOOTAGE && each.in_point <= at + tiny && at < each.out_point - tiny )
			live = &each;

		if ( !base::json_find ( args, "offset" ) && each.source == source->id )
			start = each.start;
	}

	for ( const comp::angle& each : in->angles )
		if ( !base::json_find ( args, "offset" ) && each.source == source->id )
			start = each.offset;

	if ( !live ) {
		error.add ( "no picture layer is showing at that time, so there is nothing to cut away from" );

		return false;
	}

	if ( at - live->in_point < tiny ) {
		live->source = source->id;
		live->start = start;
		live->name = source->name;
		live->width = static_cast < float > ( source->pixels.width );
		live->height = static_cast < float > ( source->pixels.height );
		describe_layer ( *live, comp::composition_index ( *in, live->id ), result );
		base::json_put ( result, "replaced", true );

		return true;
	}

	comp::layer made = comp::layer_make ( comp::layer_kind::FOOTAGE, source->name.get ( ), static_cast < float > ( source->pixels.width ), static_cast < float > ( source->pixels.height ), in->duration );

	made.source = source->id;
	made.start = start;
	made.in_point = at;
	made.out_point = live->out_point;
	made.muted = true;
	live->out_point = at;
	describe_layer ( layer_put_top ( *in, made ), 0, result );

	return true;
}

bool actions::multicam_angle ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	const comp::footage* source = comp::project_find_footage ( base::json_text ( args, "footage", "" ) );
	const comp::footage* main = in && !in->angles.empty ( ) ? comp::project_footage ( in->angles [ 0 ].source ) : nullptr;
	double offset = base::json_number ( args, "offset", 0.0 );
	float trust = 1.0f;

	if ( !in )
		return false;

	if ( !source || source->pixels.width < 1 || !main ) {
		error.add ( "the composition must come from multicam_create, and 'footage' must be imported picture footage" );

		return false;
	}

	if ( !base::json_find ( args, "offset" ) && source != main && !source->audio.samples.empty ( ) && !main->audio.samples.empty ( ) )
		offset = media::sound_offset ( main->audio, source->audio, 30.0, trust );

	comp::angle* found = nullptr;

	for ( comp::angle& each : in->angles )
		if ( each.source == source->id )
			found = &each;

	if ( !found ) {
		if ( in->angles.count ( ) >= 16 ) {
			error.add ( "a multicam composition holds up to 16 cameras" );

			return false;
		}

		found = &in->angles.emplace ( );
		found->source = source->id;
	}

	found->offset = offset;
	base::json_put ( result, "footage", source->name.get ( ) );
	base::json_put ( result, "offset", offset );
	base::json_put ( result, "angles", static_cast < double > ( in->angles.count ( ) ) );

	return true;
}

void actions::multicam_actions_add ( ) {
	action& angle = registry_add ( "multicam_angle", "Add camera angle", "Edit", "Adds a camera to a multicam composition's angle viewer, lined up to the first camera by sound unless an offset is given.", multicam_angle, true );

	with_text ( angle, "comp", false, "Composition name; the open one when left out" );
	with_text ( angle, "footage", true, "Footage of the camera" );
	with_number ( angle, "offset", false, "Seconds this camera started after the first; found from the sound when left out" );

	action& offset = registry_add ( "multicam_offset", "Find camera offset", "Edit", "Lines two recordings of the same moment up by their sound and reports how many seconds the second one starts after the first.", multicam_offset, false );

	with_text ( offset, "main", true, "Footage the others are lined up to" );
	with_text ( offset, "other", true, "Footage to line up" );
	with_number ( offset, "reach", false, "Largest offset to look for, in seconds; 30 when left out, 120 at most" );

	action& create = registry_add ( "multicam_create", "New multicam composition", "Edit", "Makes a composition the size and length of one camera's footage, with that camera showing throughout and one sound track under it.", multicam_create, true );

	with_text ( create, "main", true, "Footage of the first camera" );
	with_text ( create, "audio", false, "Footage whose sound plays throughout; the first camera's when left out" );
	with_text ( create, "name", false, "Composition name; Multicam when left out" );

	action& change = registry_add ( "multicam_switch", "Cut to camera", "Edit", "Cuts to another camera at a time and keeps it in step: the layer showing there ends, and the other camera's footage carries on from the same moment.", multicam_switch, true );

	with_text ( change, "comp", false, "Composition name; the open one when left out" );
	with_text ( change, "footage", true, "Footage of the camera to cut to" );
	with_number ( change, "time", false, "Where to cut, in seconds; the playhead when left out" );
	with_number ( change, "offset", false, "Seconds this camera started after the first, as multicam_offset reports; the one used last for this camera when left out" );
}