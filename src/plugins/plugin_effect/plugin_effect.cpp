#include "plugins/plugin_effect/plugin_effect.h"
#include "plugins/plugin_guard/plugin_guard.h"
#include "plugins/plugin_menus/plugin_menus.h"
#include "actions/registry/registry.h"
#include "actions/effect_actions/effect_actions.h"
#include "draw/shader_tree/shader_tree.h"
#include "fx/shading/shading.h"
#include "base/strings/strings.h"
#include "base/math/math.h"
#include "base/memory/memory.h"

void plugins::plugin_effect_stub ( draw::canvas& picture, const float values [ fx::param_room ] [ 4 ], const fx::context& when ) {
	( void ) picture;
	( void ) values;
	( void ) when;
}

void plugins::plugin_render_call ( void* user ) {
	plugin_render* job = static_cast < plugin_render* > ( user );

	job->result = job->effect->render ( &plugins_now.host, job->frame );
}

void plugins::plugin_effect_add ( int32_t plugin, int32_t part ) {
	const slate_effect& one = plugins_now.loaded [ plugin ].table->effects [ part ];
	fx::kind* found = nullptr;

	for ( fx::kind& each : fx::catalog_now )
		if ( each.plugin == plugin && base::equal ( each.name, one.name ) )
			found = &each;

	if ( !found )
		found = &fx::catalog_add ( plugin_keep ( one.name ), "", "", "", plugin_effect_stub );

	fx::kind& made = *found;

	made.title = plugin_keep ( one.title ? one.title : one.name );
	made.group = plugin_keep ( one.group && one.group [ 0 ] ? one.group : "Plugins" );
	made.about = plugin_keep ( one.about ? one.about : "" );
	made.plugin = plugin;
	made.plugin_part = part;
	made.shade = one.shade && one.shade [ 0 ] ? plugin_keep ( one.shade ) : nullptr;
	made.param_count = 0;

	for ( fx::param& each : made.params )
		each = fx::param { };

	for ( int32_t i = 0; i < one.param_count; i++ ) {
		const slate_param& setting = one.params [ i ];
		const char* about = plugin_keep ( setting.about ? setting.about : "" );
		const char* name = plugin_keep ( setting.name ? setting.name : "" );

		if ( setting.kind == SLATE_COLOR ) {
			uint32_t rgb = 0;

			for ( int32_t c = 0; c < 3; c++ )
				rgb = ( rgb << 8 ) | static_cast < uint32_t > ( base::clamp ( setting.start [ c ], 0.0f, 1.0f ) * 255.0f + 0.5f );

			fx::with_color ( made, name, rgb, about );
		} else if ( setting.kind == SLATE_POINT ) {
			fx::with_point ( made, name, setting.start [ 0 ], setting.start [ 1 ], about );
		} else if ( setting.kind == SLATE_CHECKBOX ) {
			fx::with_number ( made, name, setting.start [ 0 ] != 0.0f ? 1.0f : 0.0f, 0.0f, 1.0f, about );
		} else {
			float least = setting.least < setting.most ? setting.least : -1.0e9f;
			float most = setting.least < setting.most ? setting.most : 1.0e9f;

			fx::with_number ( made, name, setting.start [ 0 ], least, most, about );
		}
	}

	base::writer action_name;

	action_name.add ( "fx_" ).add ( one.name );

	actions::action* added = menu_action ( action_name.get ( ) );

	if ( !added ) {
		added = &actions::registry_add ( plugin_keep ( action_name.get ( ) ), made.title, "Effect", made.about, actions::effect_add_named, true );
		added->from_plugin = true;
	}

	plugin_own ( plugin, added->name );
	added->title = made.title;
	added->about = made.about;
	added->group = made.group;
	added->arg_count = 0;
	actions::with_text ( *added, "comp", false, "Composition name; the open one when left out" );
	actions::with_text ( *added, "layer", false, "Layer name or its number from the top; the selected layer when left out" );

	for ( int32_t i = 0; i < made.param_count; i++ ) {
		if ( made.params [ i ].size == 1 )
			actions::with_number ( *added, made.params [ i ].name, false, made.params [ i ].about );
		else
			actions::with_text ( *added, made.params [ i ].name, false, made.params [ i ].about );
	}
}

bool plugins::plugin_shade_render ( const fx::kind& which, draw::canvas& picture, const float values [ fx::param_room ] [ 4 ], const fx::context& when ) {
	if ( which.plugin < 0 || which.plugin >= plugins_now.loaded.count ( ) || which.plugin_part < 0 || !plugins_now.loaded [ which.plugin ].enabled )
		return false;

	if ( !fx::shade_apply ( which, picture, values, when ) )
		return false;

	plugins_now.loaded [ which.plugin ].calls++;

	return true;
}

bool plugins::plugin_shade_check ( const char* source, base::writer& error ) {
	base::list < char > part;
	base::list < uint8_t > code;

	for ( const char* at = source; at && *at; ) {
		int32_t cut = base::find ( at, "---" );
		int32_t size = cut < 0 ? base::length ( at ) : cut;

		part.clear ( );

		for ( int32_t i = 0; i < size; i++ )
			part.push ( at [ i ] );

		part.push ( 0 );

		if ( !draw::shader_compile ( part.data ( ), code, error ) )
			return false;

		at += cut < 0 ? size : cut + 3;
	}

	return true;
}

void plugins::plugin_fail ( int32_t plugin, const char* what, const char* name, uint32_t signal ) {
	plugin_record& record = plugins_now.loaded [ plugin ];
	base::writer text;

	text.add ( what ).add ( " " ).add ( name ).add ( " crashed (" ).hex ( signal, 8 ).add ( "), so the plugin was turned off" );
	record.problem = base::text ( text.get ( ) );
	record.crashed = true;
	record.enabled = false;
	plugins_now.log.add ( record.name.get ( ) ).add ( ": " ).add ( text.get ( ) ).letter ( '\n' );
}

bool plugins::plugin_effect_render ( const fx::kind& which, draw::canvas& picture, const float values [ fx::param_room ] [ 4 ], const fx::context& when, float scale ) {
	if ( which.plugin < 0 || which.plugin >= plugins_now.loaded.count ( ) )
		return false;

	plugin_record& record = plugins_now.loaded [ which.plugin ];

	if ( !record.enabled || !record.table || which.plugin_part < 0 || which.plugin_part >= record.effects || picture.width <= 0 || picture.height <= 0 )
		return false;

	const slate_effect& effect = record.table->effects [ which.plugin_part ];
	draw::canvas kept = picture;
	slate_image source;
	slate_image target;
	slate_frame frame;
	plugin_render job;
	uint32_t signal = 0;

	source.pixels = kept.rgba.data ( );
	source.width = kept.width;
	source.height = kept.height;
	target.pixels = picture.rgba.data ( );
	target.width = picture.width;
	target.height = picture.height;
	frame.source = &source;
	frame.target = &target;
	frame.values = values;
	frame.value_count = which.param_count;
	frame.time = when.time;
	frame.rate = when.rate;
	frame.length = when.length;
	frame.frame = static_cast < int > ( base::floor_wide ( when.time * when.rate + 0.0001 ) );
	frame.scale = scale;
	frame.seed = when.seed;
	frame.host_data = const_cast < fx::context* > ( &when );
	job.effect = &effect;
	job.frame = &frame;
	plugins_now.pending_crash = 0;
	record.calls++;

	bool finished = guard_run ( plugin_render_call, &job, signal );

	if ( !finished || plugins_now.pending_crash ) {
		plugin_fail ( which.plugin, "effect", effect.name, finished ? plugins_now.pending_signal : signal );
		plugins_now.pending_crash = 0;
		picture = kept;

		return false;
	}

	if ( job.result == 0 ) {
		picture = kept;

		return false;
	}

	return true;
}