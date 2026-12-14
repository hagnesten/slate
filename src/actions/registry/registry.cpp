#include "actions/registry/registry.h"
#include "actions/project_actions/project_actions.h"
#include "actions/comp_actions/comp_actions.h"
#include "actions/layer_actions/layer_actions.h"
#include "actions/property_actions/property_actions.h"
#include "actions/render_actions/render_actions.h"
#include "actions/mask_actions/mask_actions.h"
#include "actions/footage_actions/footage_actions.h"
#include "actions/effect_actions/effect_actions.h"
#include "actions/preset_actions/preset_actions.h"
#include "actions/audio_actions/audio_actions.h"
#include "actions/time_actions/time_actions.h"
#include "actions/template_actions/template_actions.h"
#include "actions/arrange_actions/arrange_actions.h"
#include "actions/look_actions/look_actions.h"
#include "actions/caption_actions/caption_actions.h"
#include "actions/listen_actions/listen_actions.h"
#include "actions/beat_actions/beat_actions.h"
#include "actions/script_actions/script_actions.h"
#include "actions/multicam_actions/multicam_actions.h"
#include "actions/edit_actions/edit_actions.h"
#include "actions/tidy_actions/tidy_actions.h"
#include "actions/assist_actions/assist_actions.h"
#include "actions/paint_actions/paint_actions.h"
#include "actions/puppet_actions/puppet_actions.h"
#include "actions/roto_actions/roto_actions.h"
#include "actions/fill_actions/fill_actions.h"
#include "actions/solve_actions/solve_actions.h"
#include "actions/reframe_actions/reframe_actions.h"
#include "actions/plane_actions/plane_actions.h"
#include "actions/track_actions/track_actions.h"
#include "actions/depth_actions/depth_actions.h"
#include "actions/text_actions/text_actions.h"
#include "actions/control_actions/control_actions.h"
#include "actions/font_actions/font_actions.h"
#include "actions/color_actions/color_actions.h"
#include "actions/curve_actions/curve_actions.h"
#include "actions/join_actions/join_actions.h"
#include "actions/shape_actions/shape_actions.h"
#include "actions/bus_actions/bus_actions.h"
#include "actions/scene_actions/scene_actions.h"
#include "actions/shot_actions/shot_actions.h"
#include "actions/psd_actions/psd_actions.h"
#include "actions/drive_actions/drive_actions.h"
#include "actions/record_actions/record_actions.h"
#include "actions/sketch_actions/sketch_actions.h"
#include "actions/handle_actions/handle_actions.h"
#include "actions/mask_point_actions/mask_point_actions.h"
#include "actions/path_actions/path_actions.h"
#include "plugins/plugin_actions/plugin_actions.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"

base::list < actions::action > actions::registry_now;

void ( *actions::registry_more ) ( ) = nullptr;

const actions::action* actions::registry_running = nullptr;

actions::action& actions::registry_add ( const char* name, const char* title, const char* menu, const char* about, run_type run, bool changes ) {
	action& made = registry_now.emplace ( );

	made.name = name;
	made.title = title;
	made.menu = menu;
	made.about = about;
	made.run = run;
	made.changes = changes;

	return made;
}

actions::action& actions::with_text ( action& on, const char* name, bool required, const char* about ) {
	if ( on.arg_count < arg_room )
		on.args [ on.arg_count++ ] = arg { name, arg_kind::TEXT, required, about };

	return on;
}

actions::action& actions::with_number ( action& on, const char* name, bool required, const char* about ) {
	if ( on.arg_count < arg_room )
		on.args [ on.arg_count++ ] = arg { name, arg_kind::NUMBER, required, about };

	return on;
}

actions::action& actions::with_flag ( action& on, const char* name, bool required, const char* about ) {
	if ( on.arg_count < arg_room )
		on.args [ on.arg_count++ ] = arg { name, arg_kind::FLAG, required, about };

	return on;
}

actions::action& actions::with_keys ( action& on, const char* keys ) {
	on.keys = keys;

	return on;
}

void actions::registry_fill ( ) {
	if ( !registry_now.empty ( ) )
		return;

	project_actions_add ( );
	comp_actions_add ( );
	layer_actions_add ( );
	property_actions_add ( );
	render_actions_add ( );
	mask_actions_add ( );
	footage_actions_add ( );
	effect_actions_add ( );
	preset_actions_add ( );
	audio_actions_add ( );
	time_actions_add ( );
	template_actions_add ( );
	arrange_actions_add ( );
	look_actions_add ( );
	caption_actions_add ( );
	listen_actions_add ( );
	beat_actions_add ( );
	script_actions_add ( );
	multicam_actions_add ( );
	edit_actions_add ( );
	tidy_actions_add ( );
	assist_actions_add ( );
	paint_actions_add ( );
	puppet_actions_add ( );
	roto_actions_add ( );
	fill_actions_add ( );
	solve_actions_add ( );
	reframe_actions_add ( );
	plane_actions_add ( );
	track_actions_add ( );
	depth_actions_add ( );
	text_actions_add ( );
	control_actions_add ( );
	font_actions_add ( );
	color_actions_add ( );
	curve_actions_add ( );
	join_actions_add ( );
	shape_actions_add ( );
	bus_actions_add ( );
	scene_actions_add ( );
	shot_actions_add ( );
	psd_actions_add ( );
	drive_actions_add ( );
	record_actions_add ( );
	sketch_actions_add ( );
	handle_actions_add ( );
	mask_point_actions_add ( );
	path_actions_add ( );
	plugins::plugin_actions_add ( );

	if ( registry_more )
		registry_more ( );
}

const actions::action* actions::registry_find ( const char* name ) {
	registry_fill ( );

	if ( name && base::starts ( name, "slate_" ) )
		name += 6;

	for ( const action& each : registry_now )
		if ( base::equal ( each.name, name ) )
			return &each;

	return nullptr;
}

bool actions::registry_fit ( const action& on, base::json& args, base::writer& error ) {
	if ( args.kind != base::json_kind::OBJECT ) {
		args = base::json { };
		args.kind = base::json_kind::OBJECT;
	}

	for ( int32_t k = 0; k < args.keys.count ( ); k++ ) {
		bool known = false;

		for ( int32_t i = 0; i < on.arg_count; i++ )
			if ( args.keys [ k ].is ( on.args [ i ].name ) )
				known = true;

		if ( !known && !on.open ) {
			error.add ( "unknown argument '" ).add ( args.keys [ k ].get ( ) ).add ( "' for " ).add ( on.name );

			return false;
		}
	}

	for ( int32_t i = 0; i < on.arg_count; i++ ) {
		const arg& wanted = on.args [ i ];
		base::json* given = nullptr;

		for ( int32_t k = 0; k < args.keys.count ( ); k++ )
			if ( args.keys [ k ].is ( wanted.name ) )
				given = &args.items [ k ];

		if ( !given || given->kind == base::json_kind::NOTHING ) {
			if ( wanted.required ) {
				error.add ( "missing argument '" ).add ( wanted.name ).add ( "' for " ).add ( on.name );

				return false;
			}

			continue;
		}

		if ( wanted.kind == arg_kind::NUMBER && given->kind == base::json_kind::STRING ) {
			double number = 0.0;

			if ( base::parse_number ( given->string.get ( ), number ) ) {
				*given = base::json { };
				given->kind = base::json_kind::NUMBER;
				given->number = number;
			}
		}

		if ( wanted.kind == arg_kind::TEXT && given->kind == base::json_kind::ARRAY ) {
			base::writer text;

			for ( int32_t k = 0; k < given->items.count ( ); k++ ) {
				const base::json& part = given->items [ k ];

				if ( k > 0 )
					text.add ( "," );

				if ( part.kind == base::json_kind::STRING )
					text.add ( part.string.get ( ) );
				else
					base::json_write ( part, text );
			}

			*given = base::json { };
			given->kind = base::json_kind::STRING;
			given->string = base::text ( text.size ( ) ? text.get ( ) : "" );
		}

		if ( wanted.kind == arg_kind::TEXT && given->kind == base::json_kind::NUMBER ) {
			base::writer text;

			base::json_write ( *given, text );
			*given = base::json { };
			given->kind = base::json_kind::STRING;
			given->string = base::text ( text.get ( ) );
		}

		if ( wanted.kind == arg_kind::FLAG && given->kind == base::json_kind::STRING ) {
			bool flag = given->string.is ( "true" ) || given->string.is ( "yes" ) || given->string.is ( "on" ) || given->string.is ( "1" );

			*given = base::json { };
			given->kind = base::json_kind::FLAG;
			given->flag = flag;
		}

		if ( wanted.kind == arg_kind::FLAG && given->kind == base::json_kind::NUMBER ) {
			given->kind = base::json_kind::FLAG;
			given->flag = given->number != 0.0;
		}

		base::json_kind needed = wanted.kind == arg_kind::NUMBER ? base::json_kind::NUMBER : wanted.kind == arg_kind::FLAG ? base::json_kind::FLAG : base::json_kind::STRING;

		if ( given->kind != needed ) {
			error.add ( "argument '" ).add ( wanted.name ).add ( "' of " ).add ( on.name ).add ( wanted.kind == arg_kind::NUMBER ? " must be a number" : wanted.kind == arg_kind::FLAG ? " must be true or false" : " must be text" );

			return false;
		}
	}

	return true;
}

bool actions::registry_call ( const char* name, const base::json& args, base::json& result, base::writer& error ) {
	const action* found = registry_find ( name );
	base::json fitted = args;

	result = base::json { };
	result.kind = base::json_kind::OBJECT;

	if ( !found ) {
		error.add ( "no action named '" ).add ( name ? name : "" ).add ( "'" );

		return false;
	}

	if ( !registry_fit ( *found, fitted, error ) )
		return false;

	bool held = comp::history_now.holding > 0;

	if ( found->changes && !held )
		comp::history_mark ( found->title );

	if ( found->changes && held ) {
		comp::project_now.changes++;
		comp::project_stamp++;
	}

	registry_running = found;

	if ( found->run ( fitted, result, error ) )
		return true;

	if ( held )
		return false;

	if ( found->changes )
		comp::history_undo ( );

	if ( found->changes && !comp::history_now.future.empty ( ) ) {
		comp::history_now.future.pop ( );
		comp::history_now.future_labels.pop ( );
	}

	return false;
}