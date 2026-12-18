#include "comp/effect/effect.h"
#include "draw/working/working.h"
#include "fx/tools/tools.h"
#include "fx/looks/looks.h"
#include "fx/shading/shading.h"
#include "draw/gpu_compose/gpu_compose.h"
#include "comp/project/project.h"
#include "plugins/plugin_effect/plugin_effect.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

comp::effect comp::effect_make ( const fx::kind& from ) {
	effect made;

	made.kind = base::text ( from.name );

	for ( int32_t i = 0; i < from.param_count; i++ )
		made.properties.push ( property_make ( from.params [ i ].name, from.params [ i ].size, from.params [ i ].start [ 0 ], from.params [ i ].start [ 1 ], from.params [ i ].start [ 2 ], from.params [ i ].start [ 3 ] ) );

	return made;
}

comp::property* comp::effect_property ( effect& in, const char* name ) {
	for ( property& each : in.properties )
		if ( base::equal_loose ( each.name.get ( ), name ) )
			return &each;

	return nullptr;
}

void comp::effect_apply ( const effect& which, double time, uint32_t seed, draw::canvas& picture, const fx::context& start, float scale ) {
	fx::extent_enter ( );
	effect_run ( which, time, seed, picture, start, scale );
	fx::extent_leave ( );
}

void comp::effect_run ( const effect& which, double time, uint32_t seed, draw::canvas& picture, const fx::context& start, float scale ) {
	const fx::kind* known = fx::catalog_find ( which.kind.get ( ) );
	float values [ fx::param_room ] [ 4 ] = { };
	fx::context when = start;

	if ( !known || !which.on ) {
		fx::extent_tell ( 0, 0, 0, 0 );

		return;
	}

	for ( int32_t i = 0; i < known->param_count; i++ ) {
		const fx::param& wanted = known->params [ i ];

		for ( int32_t c = 0; c < 4; c++ )
			values [ i ] [ c ] = wanted.start [ c ];

		for ( const property& each : which.properties )
			if ( each.name.is ( wanted.name ) )
				property_at ( each, time, values [ i ] );

		if ( wanted.size == 1 )
			values [ i ] [ 0 ] = base::clamp ( values [ i ] [ 0 ], wanted.low, wanted.high );

		for ( int32_t c = 0; wanted.pixels && scale != 1.0f && c < wanted.size; c++ )
			values [ i ] [ c ] *= scale;

		if ( wanted.tint )
			draw::working_param ( values [ i ] );
	}

	when.time = time;
	when.seed = seed;
	fx::looks_source = project_look;
	fx::tones_ready ( );

	if ( known->plugin >= 0 ) {
		draw::gpu_settle ( picture );

		if ( fx::shading_now.device == fx::render_device::GPU && known->shade && plugins::plugin_shade_render ( *known, picture, values, when ) )
			return;

		plugins::plugin_effect_render ( *known, picture, values, when, scale );

		return;
	}

	if ( fx::shading_now.device == fx::render_device::GPU && known->shade && fx::shade_apply ( *known, picture, values, when ) )
		return;

	draw::gpu_settle ( picture );
	known->apply ( picture, values, when );
}

void comp::effect_write ( const effect& from, base::json& out ) {
	base::json_put ( out, "kind", from.kind.get ( ) );
	base::json_put ( out, "on", from.on );

	base::json& properties = base::json_set ( out, "properties" );

	properties.kind = base::json_kind::ARRAY;

	for ( const property& each : from.properties )
		property_write ( each, base::json_add ( properties ) );
}

bool comp::effect_read ( const base::json& from, effect& out ) {
	const base::json* properties = base::json_find ( from, "properties" );

	if ( !properties || properties->kind != base::json_kind::ARRAY )
		return false;

	out = effect { };
	out.kind = base::text ( base::json_text ( from, "kind", "" ) );
	out.on = base::json_flag ( from, "on", true );

	for ( const base::json& each : properties->items ) {
		property made;

		if ( !property_read ( each, made ) )
			return false;

		out.properties.push ( made );
	}

	return !out.kind.empty ( );
}