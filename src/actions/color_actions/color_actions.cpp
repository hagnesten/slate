#include "actions/color_actions/color_actions.h"
#include "actions/registry/registry.h"
#include "media/color/spaces/spaces.h"
#include "draw/working/working.h"
#include "base/strings/strings.h"

void actions::color_reload ( ) {
	comp::footage_cache_now.clear ( );

	for ( comp::footage& each : comp::project_now.media ) {
		comp::footage fresh;

		fresh.id = each.id;
		fresh.name = each.name;
		fresh.space = each.space;

		if ( media::lut_ready ( each.look ) || each.film.stills || !comp::footage_load ( fresh, each.path.get ( ) ) )
			continue;

		each = static_cast < comp::footage&& > ( fresh );
	}

	comp::project_stamp++;
}

bool actions::color_spaces ( const base::json& args, base::json& result, base::writer& error ) {
	base::json& list = base::json_set ( result, "spaces" );

	list.kind = base::json_kind::ARRAY;

	for ( const media::space_info& each : media::spaces ) {
		base::json& made = base::json_add ( list );

		base::json_put ( made, "name", each.name );
		base::json_put ( made, "title", each.title );
		base::json_put ( made, "working", each.working );
	}

	base::json_put ( result, "working", media::spaces [ comp::project_now.working ].name );

	return true;
}

bool actions::color_working ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "space", "" );
	int32_t space = name [ 0 ] ? media::space_find ( name ) : comp::project_now.working;

	if ( space < 0 || !media::spaces [ space ].working ) {
		error.add ( "the working space must be srgb_linear, rec2020_linear, p3_linear, acescg or aces" );

		return false;
	}

	if ( space != comp::project_now.working ) {
		comp::project_now.working = space;
		draw::working_set ( space );
		color_reload ( );
	}

	base::json_put ( result, "working", media::spaces [ space ].name );
	base::json_put ( result, "title", media::spaces [ space ].title );

	return true;
}

bool actions::footage_interpret ( const base::json& args, base::json& result, base::writer& error ) {
	const char* key = base::json_text ( args, "footage", "" );
	const char* name = base::json_text ( args, "space", "auto" );
	comp::footage* found = comp::project_find_footage ( key );
	int32_t space = base::equal_loose ( name, "auto" ) ? -1 : media::space_find ( name );

	if ( !found ) {
		error.add ( "no footage '" ).add ( key ).add ( "'; footage_list names it" );

		return false;
	}

	if ( space < 0 && !base::equal_loose ( name, "auto" ) ) {
		error.add ( "space must be auto or a name from color_spaces, such as slog3, logc3, vlog, acescct or rec709" );

		return false;
	}

	if ( found->space != space ) {
		comp::footage fresh;

		fresh.id = found->id;
		fresh.name = found->name;
		fresh.space = space;

		if ( !comp::footage_load ( fresh, found->path.get ( ) ) ) {
			error.add ( "could not read '" ).add ( found->path.get ( ) ).add ( "' again" );

			return false;
		}

		*found = static_cast < comp::footage&& > ( fresh );
		comp::footage_cache_now.clear ( );
		comp::project_stamp++;
	}

	base::json_put ( result, "footage", found->name.get ( ) );
	base::json_put ( result, "space", space >= 0 ? media::spaces [ space ].name : "auto" );

	return true;
}

void actions::color_actions_add ( ) {
	registry_add ( "color_spaces", "List color spaces", "Composition", "Lists the color spaces Slate converts between, which ones can be the working space, and the project's working space.", color_spaces, false );

	with_text ( registry_add ( "color_working", "Working color space", "Composition", "Sets the linear space the project blends and grades in: srgb_linear, rec2020_linear, p3_linear, acescg or aces. Colors you type stay sRGB; footage and renders are converted.", color_working, true ), "space", false, "Working space name; reports the current one when left out" );

	action& interpret = registry_add ( "footage_interpret", "Interpret footage", "File", "Says which color space a picture or movie was recorded in, such as a camera log curve, so it is converted into the working space correctly.", footage_interpret, true );

	with_text ( interpret, "footage", true, "Footage name from footage_list" );
	with_text ( interpret, "space", true, "auto, or a space from color_spaces such as slog3, logc3, vlog, acescct, rec709, rec2020 or p3" );
}