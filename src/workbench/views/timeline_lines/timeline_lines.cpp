#include "workbench/views/timeline_lines/timeline_lines.h"
#include "workbench/views/timeline/timeline.h"
#include "workbench/views/timeline_columns/timeline_columns.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "studio/widgets/tool/tool.h"
#include "studio/widgets/label/label.h"
#include "actions/registry/registry.h"
#include "comp/property/property.h"
#include "comp/project/project.h"
#include "anim/expressions/run/run.h"
#include "anim/expressions/faults/faults.h"
#include "fx/catalog/catalog.h"
#include "draw/strokes/strokes.h"
#include "draw/icons/icons.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/json/json.h"
#include "base/math/math.h"

uint64_t workbench::timeline_line_key ( const comp::layer& on, int32_t group, int32_t item ) {
	return studio::stage_id ( static_cast < int64_t > ( item + 1 ), studio::stage_id ( static_cast < int64_t > ( group + 1 ), studio::stage_id ( static_cast < int64_t > ( on.id ), studio::stage_id ( "timeline_twirl" ) ) ) );
}

bool workbench::timeline_twirled ( uint64_t key ) {
	for ( uint64_t each : timeline_now.open )
		if ( each == key )
			return true;

	return false;
}

void workbench::timeline_twirl ( uint64_t key, bool open ) {
	for ( int32_t i = 0; i < timeline_now.open.count ( ); i++ ) {
		if ( timeline_now.open [ i ] == key ) {
			if ( !open )
				timeline_now.open.remove_at ( i );

			return;
		}
	}

	if ( open )
		timeline_now.open.push ( key );
}

int32_t workbench::timeline_property_group ( const comp::layer& on, const comp::property& which ) {
	const char* transform [ 7 ] = { "anchor", "position", "scale", "rotation", "opacity", "rotation_x", "rotation_y" };

	for ( const char* name : transform )
		if ( which.name.is ( name ) )
			return timeline_group_transform;

	if ( which.name.is ( "volume" ) || which.name.is ( "pan" ) )
		return timeline_group_audio;

	return timeline_group_contents;
}

const char* workbench::timeline_group_title ( const comp::layer& on, int32_t group, int32_t item ) {
	if ( group == timeline_group_transform )
		return "Transform";

	if ( group == timeline_group_audio )
		return "Audio";

	if ( group == timeline_group_masks )
		return "Masks";

	if ( group == timeline_group_effects )
		return "Effects";

	if ( group == timeline_group_mask )
		return item >= 0 && item < on.masks.count ( ) ? on.masks [ item ].name.get ( ) : "Mask";

	if ( group == timeline_group_effect ) {
		const fx::kind* known = item >= 0 && item < on.effects.count ( ) ? fx::catalog_find ( on.effects [ item ].kind.get ( ) ) : nullptr;

		return known ? known->title : "Effect";
	}

	if ( on.kind == comp::layer_kind::TEXT )
		return "Text";

	if ( on.kind == comp::layer_kind::SHAPE )
		return "Contents";

	return "Settings";
}

const comp::property* workbench::timeline_line_property ( const comp::layer& on, const timeline_line& line ) {
	if ( line.property < 0 )
		return nullptr;

	if ( line.group == timeline_group_mask ) {
		if ( line.item < 0 || line.item >= on.masks.count ( ) || line.property >= on.masks [ line.item ].properties.count ( ) )
			return nullptr;

		return &on.masks [ line.item ].properties [ line.property ];
	}

	if ( line.group == timeline_group_effect ) {
		if ( line.item < 0 || line.item >= on.effects.count ( ) || line.property >= on.effects [ line.item ].properties.count ( ) )
			return nullptr;

		return &on.effects [ line.item ].properties [ line.property ];
	}

	return line.property < on.properties.count ( ) ? &on.properties [ line.property ] : nullptr;
}

void workbench::timeline_lines_build ( const comp::composition& in, base::list < timeline_line >& out ) {
	out.clear ( );

	for ( int32_t i = 0; i < in.layers.count ( ); i++ ) {
		const comp::layer& on = in.layers [ i ];
		timeline_line row;

		if ( in.hide_shy && on.shy )
			continue;

		row.layer = i;
		out.push ( row );

		if ( !timeline_twirled ( timeline_line_key ( on, -1, -1 ) ) )
			continue;

		if ( !timeline_now.only.empty ( ) ) {
			timeline_lines_only ( on, i, out );

			continue;
		}

		bool has [ 5 ] = { true, false, false, !on.masks.empty ( ), !on.effects.empty ( ) };

		for ( const comp::property& each : on.properties )
			has [ timeline_property_group ( on, each ) ] = true;

		for ( int32_t group = 0; group < 5; group++ ) {
			if ( !has [ group ] )
				continue;

			timeline_line head;

			head.kind = timeline_line_kind::GROUP;
			head.layer = i;
			head.group = group;
			head.depth = 1;
			out.push ( head );

			if ( !timeline_twirled ( timeline_line_key ( on, group, -1 ) ) )
				continue;

			if ( group <= timeline_group_audio ) {
				for ( int32_t p = 0; p < on.properties.count ( ); p++ ) {
					if ( timeline_property_group ( on, on.properties [ p ] ) != group )
						continue;

					timeline_line one;

					one.kind = timeline_line_kind::PROPERTY;
					one.layer = i;
					one.group = group;
					one.property = p;
					one.depth = 2;
					out.push ( one );
				}

				continue;
			}

			int32_t items = group == timeline_group_masks ? on.masks.count ( ) : on.effects.count ( );
			int32_t inner = group == timeline_group_masks ? timeline_group_mask : timeline_group_effect;

			for ( int32_t item = 0; item < items; item++ ) {
				timeline_line sub;

				sub.kind = timeline_line_kind::GROUP;
				sub.layer = i;
				sub.group = inner;
				sub.item = item;
				sub.depth = 2;
				out.push ( sub );

				if ( !timeline_twirled ( timeline_line_key ( on, inner, item ) ) )
					continue;

				int32_t settings = inner == timeline_group_mask ? on.masks [ item ].properties.count ( ) : on.effects [ item ].properties.count ( );

				for ( int32_t p = 0; p < settings; p++ ) {
					timeline_line one;

					one.kind = timeline_line_kind::PROPERTY;
					one.layer = i;
					one.group = inner;
					one.item = item;
					one.property = p;
					one.depth = 3;
					out.push ( one );
				}
			}
		}
	}
}

void workbench::timeline_lines_only ( const comp::layer& on, int32_t index, base::list < timeline_line >& out ) {
	const base::text& only = timeline_now.only;
	bool keyed = only.is ( "keyed" );

	if ( only.is ( "effects" ) || only.is ( "masks" ) ) {
		bool effects = only.is ( "effects" );
		int32_t items = effects ? on.effects.count ( ) : on.masks.count ( );

		for ( int32_t item = 0; item < items; item++ ) {
			timeline_line sub;
			int32_t settings = effects ? on.effects [ item ].properties.count ( ) : on.masks [ item ].properties.count ( );

			sub.kind = timeline_line_kind::GROUP;
			sub.layer = index;
			sub.group = effects ? timeline_group_effect : timeline_group_mask;
			sub.item = item;
			sub.depth = 1;
			out.push ( sub );

			for ( int32_t p = 0; p < settings && timeline_twirled ( timeline_line_key ( on, sub.group, item ) ); p++ ) {
				timeline_line one = sub;

				one.kind = timeline_line_kind::PROPERTY;
				one.property = p;
				one.depth = 2;
				out.push ( one );
			}
		}

		return;
	}

	for ( int32_t p = 0; p < on.properties.count ( ); p++ ) {
		const comp::property& each = on.properties [ p ];

		if ( keyed ? each.keys.empty ( ) : !each.name.is ( only.get ( ) ) )
			continue;

		timeline_line one;

		one.kind = timeline_line_kind::PROPERTY;
		one.layer = index;
		one.group = timeline_property_group ( on, each );
		one.property = p;
		one.depth = 1;
		out.push ( one );
	}

	for ( int32_t item = 0; keyed && item < on.effects.count ( ); item++ ) {
		for ( int32_t p = 0; p < on.effects [ item ].properties.count ( ); p++ ) {
			if ( on.effects [ item ].properties [ p ].keys.empty ( ) )
				continue;

			timeline_line one;

			one.kind = timeline_line_kind::PROPERTY;
			one.layer = index;
			one.group = timeline_group_effect;
			one.item = item;
			one.property = p;
			one.depth = 1;
			out.push ( one );
		}
	}

	for ( int32_t item = 0; keyed && item < on.masks.count ( ); item++ ) {
		for ( int32_t p = 0; p < on.masks [ item ].properties.count ( ); p++ ) {
			if ( on.masks [ item ].properties [ p ].keys.empty ( ) )
				continue;

			timeline_line one;

			one.kind = timeline_line_kind::PROPERTY;
			one.layer = index;
			one.group = timeline_group_mask;
			one.item = item;
			one.property = p;
			one.depth = 1;
			out.push ( one );
		}
	}
}

bool workbench::timeline_reveal ( comp::composition& in, const char* what, base::writer& error ) {
	const char* known [ 10 ] = { "position", "scale", "rotation", "opacity", "anchor", "keyed", "effects", "masks", "all", "none" };
	bool found = false;

	for ( const char* each : known )
		found = found || base::equal ( what, each );

	if ( !found ) {
		error.add ( "show must be position, scale, rotation, opacity, anchor, keyed, effects, masks, all or none" );

		return false;
	}

	bool any_selected = false;

	for ( const comp::layer& each : in.layers )
		any_selected = any_selected || each.id == comp::project_now.selected;

	timeline_now.only = base::text ( base::equal ( what, "all" ) || base::equal ( what, "none" ) ? "" : what );

	for ( const comp::layer& each : in.layers ) {
		if ( any_selected && each.id != comp::project_now.selected )
			continue;

		bool open = !base::equal ( what, "none" );

		timeline_twirl ( timeline_line_key ( each, -1, -1 ), open );

		if ( base::equal ( what, "all" ) ) {
			for ( int32_t group = 0; group < 5; group++ )
				timeline_twirl ( timeline_line_key ( each, group, -1 ), true );

			for ( int32_t item = 0; item < each.effects.count ( ); item++ )
				timeline_twirl ( timeline_line_key ( each, timeline_group_effect, item ), true );

			for ( int32_t item = 0; item < each.masks.count ( ); item++ )
				timeline_twirl ( timeline_line_key ( each, timeline_group_mask, item ), true );
		}

		if ( base::equal ( what, "effects" ) )
			for ( int32_t item = 0; item < each.effects.count ( ); item++ )
				timeline_twirl ( timeline_line_key ( each, timeline_group_effect, item ), true );
	}

	return true;
}

void workbench::timeline_line_args ( const comp::layer& on, const timeline_line& line, base::json& args ) {
	base::writer key;
	base::writer item;
	const comp::property* which = timeline_line_property ( on, line );

	key.add ( "id:" ).number ( static_cast < int64_t > ( on.id ) );
	item.number ( line.item + 1 );
	base::json_put ( args, "layer", key.get ( ) );

	if ( which )
		base::json_put ( args, "property", which->name.get ( ) );

	if ( line.group == timeline_group_mask )
		base::json_put ( args, "mask", item.get ( ) );

	if ( line.group == timeline_group_effect )
		base::json_put ( args, "effect", item.get ( ) );
}

void workbench::timeline_property_title ( const char* name, base::writer& out ) {
	for ( int32_t c = 0; name [ c ]; c++ )
		out.letter ( c == 0 ? base::upper ( name [ c ] ) : name [ c ] == '_' ? ' ' : name [ c ] );
}

void workbench::timeline_value_text ( const comp::composition& in, const comp::layer& on, const comp::property& which, double time, int32_t part, base::writer& out ) {
	float value [ 4 ] = { };

	if ( which.expression.empty ( ) )
		comp::property_at ( which, time, value );
	else
		anim::property_value ( in, on, which, time, value );

	float shown = value [ base::clamp ( part, 0, 3 ) ];

	if ( base::absolute ( shown - base::round ( shown ) ) < 0.005f )
		out.number ( static_cast < int64_t > ( base::round ( shown ) ) );
	else
		out.fixed ( shown, 1 );
}

void workbench::timeline_group_row ( comp::composition& in, const timeline_line& line, draw::rect names, draw::rect lane ) {
	comp::layer& on = in.layers [ line.layer ];
	uint64_t key = timeline_line_key ( on, line.group, line.item );
	bool open = timeline_twirled ( key );
	draw::rect cells = names;

	studio::cut_left ( cells, studio::px ( 22.0f + timeline_indent * static_cast < float > ( line.depth ) ) );

	draw::rect arrow = studio::cut_left ( cells, studio::px ( 16.0f ) );

	if ( studio::tool ( studio::stage_id ( "twirl", key ), arrow, open ? draw::icon::TWIRL_OPEN : draw::icon::TWIRL_SHUT, studio::ink ( studio::tone::INK_SOFT ) ) ) {
		timeline_twirl ( key, !open );
		timeline_now.only = base::text ( "" );
	}

	if ( line.group == timeline_group_effect && line.item >= 0 && line.item < on.effects.count ( ) ) {
		draw::rect toggle = studio::cut_right ( cells, studio::px ( 24.0f ) );
		comp::effect& which = on.effects [ line.item ];

		if ( studio::tool ( studio::stage_id ( "effect_on", key ), toggle, draw::icon::FX, studio::ink ( which.on ? studio::tone::INK_SOFT : studio::tone::INK_FAINT ), which.on ? "Turn the effect off" : "Turn the effect on" ) ) {
			base::json args;
			base::json result;
			base::writer error;
			base::writer item;
			base::writer layer;

			layer.add ( "id:" ).number ( static_cast < int64_t > ( on.id ) );
			item.number ( line.item + 1 );
			base::json_put ( args, "layer", layer.get ( ) );
			base::json_put ( args, "effect", item.get ( ) );
			base::json_put ( args, "on", !which.on );
			actions::registry_call ( "effect_set", args, result, error );

			return;
		}
	}

	studio::label ( draw::rect { cells.x + studio::px ( 4.0f ), cells.y, cells.w - studio::px ( 8.0f ), cells.h }, timeline_group_title ( on, line.group, line.item ), draw::type_role::BODY, studio::ink ( line.depth > 1 ? studio::tone::INK_SOFT : studio::tone::INK ) );
}

void workbench::timeline_stopwatch ( comp::composition& in, const timeline_line& line, const comp::property& which ) {
	comp::layer& on = in.layers [ line.layer ];
	base::json args;
	base::json result;
	base::writer error;

	timeline_line_args ( on, line, args );
	actions::registry_call ( which.keys.empty ( ) ? "key_add" : "key_clear", args, result, error );
}

void workbench::timeline_key_step ( comp::composition& in, const comp::property& which, int32_t way ) {
	double best = way < 0 ? -1.0e30 : 1.0e30;
	bool found = false;

	for ( const comp::keyframe& key : which.keys ) {
		bool ahead = way > 0 ? key.time > in.time + 0.0005 : key.time < in.time - 0.0005;
		bool nearer = way > 0 ? key.time < best : key.time > best;

		if ( ahead && nearer ) {
			best = key.time;
			found = true;
		}
	}

	if ( found )
		in.time = best;
}

void workbench::timeline_key_toggle ( comp::composition& in, const timeline_line& line, const comp::property& which ) {
	comp::layer& on = in.layers [ line.layer ];
	bool here = false;
	base::json args;
	base::json result;
	base::writer error;

	for ( const comp::keyframe& key : which.keys )
		here = here || base::absolute ( key.time - in.time ) < 0.5 / in.rate;

	timeline_line_args ( on, line, args );
	actions::registry_call ( here ? "key_remove" : "key_add", args, result, error );
}

void workbench::timeline_value_scrub ( comp::composition& in, const timeline_line& line, const comp::property& which, int32_t part, float moved ) {
	comp::layer& on = in.layers [ line.layer ];
	float value [ 4 ] = { };
	float step = 1.0f;
	base::json args;
	base::json result;
	base::writer error;
	base::writer text;

	comp::property_at ( which, in.time, value );
	value [ part ] += moved * step;

	for ( int32_t i = 0; i < which.size; i++ ) {
		if ( i > 0 )
			text.add ( "," );

		text.fixed ( value [ i ], 3 );
	}

	timeline_line_args ( on, line, args );
	base::json_put ( args, "value", text.get ( ) );
	actions::registry_call ( "property_set", args, result, error );
}

void workbench::timeline_express_path ( const timeline_line& line, const comp::property& which, base::writer& out ) {
	if ( line.group == timeline_group_effect )
		out.add ( "fx" ).number ( line.item + 1 ).add ( "." );
	else if ( line.group == timeline_group_mask )
		out.add ( "mask" ).number ( line.item + 1 ).add ( "." );

	out.add ( which.name.get ( ) );
}

void workbench::timeline_express_reference ( const comp::layer& on, const timeline_line& line, const comp::property& which, base::writer& out ) {
	if ( line.group == timeline_group_effect || line.group == timeline_group_mask )
		return;

	out.add ( "thisComp.layer(\"" ).add ( on.name.get ( ) ).add ( "\")." );

	if ( line.group == timeline_group_transform )
		out.add ( "transform." );

	out.add ( which.name.get ( ) );
}

bool workbench::timeline_express_link ( comp::composition& in, uint64_t layer, const char* property, const char* reference ) {
	base::json args;
	base::json result;
	base::writer error;
	base::writer name;

	name.add ( "id:" ).number ( static_cast < int64_t > ( layer ) );
	base::json_put ( args, "comp", in.name.get ( ) );
	base::json_put ( args, "layer", name.get ( ) );
	base::json_put ( args, "property", property );
	base::json_put ( args, "expression", reference );

	return actions::registry_call ( "expression_set", args, result, error );
}

void workbench::timeline_express_finish ( comp::composition& in ) {
	if ( !timeline_now.express_from || !studio::stage_now.mouse.released )
		return;

	uint64_t from = timeline_now.express_from;
	base::text property = timeline_now.express_property;

	timeline_now.express_from = 0;

	for ( const timeline_property_spot& spot : timeline_now.properties_before ) {
		if ( spot.reference.empty ( ) || ( spot.layer == from && spot.property.is ( property.get ( ) ) ) || !draw::inside ( spot.area, studio::stage_now.mouse.x, studio::stage_now.mouse.y ) )
			continue;

		timeline_express_link ( in, from, property.get ( ), spot.reference.get ( ) );

		return;
	}
}

void workbench::timeline_property_row ( comp::composition& in, const timeline_line& line, draw::rect names, draw::rect lane, float pixels_per_second ) {
	draw::surface& target = *studio::stage_now.target;
	comp::layer& on = in.layers [ line.layer ];
	const comp::property* which = timeline_line_property ( on, line );

	if ( !which )
		return;

	uint64_t id = studio::stage_id ( static_cast < int64_t > ( line.property ), timeline_line_key ( on, line.group, line.item ) );
	bool keyed = !which->keys.empty ( );
	bool here = false;
	draw::rect cells = names;

	for ( const comp::keyframe& key : which->keys )
		here = here || base::absolute ( key.time - in.time ) < 0.5 / in.rate;

	studio::cut_left ( cells, studio::px ( 22.0f + timeline_indent * static_cast < float > ( line.depth ) ) );

	draw::rect watch = studio::cut_left ( cells, studio::px ( 20.0f ) );

	if ( studio::tool ( studio::stage_id ( "watch", id ), watch, draw::icon::STOPWATCH, studio::ink ( keyed ? studio::tone::ACCENT : studio::tone::INK_FAINT ), keyed ? "Stop animating" : "Animate" ) ) {
		timeline_stopwatch ( in, line, *which );

		return;
	}

	timeline_property_spot& spot = timeline_now.properties.emplace ( );
	base::writer path;
	base::writer reference;

	timeline_express_path ( line, *which, path );
	timeline_express_reference ( on, line, *which, reference );
	spot.layer = on.id;
	spot.property = base::text ( path.get ( ) );
	spot.reference = base::text ( reference.get ( ) );
	spot.area = names;

	if ( !which->expression.empty ( ) ) {
		draw::rect whip = studio::cut_left ( cells, studio::px ( 20.0f ) );
		uint64_t whip_id = studio::stage_id ( "express_whip", id );
		float icon = studio::px ( 14.0f );

		draw::icon_draw ( target, draw::icon::WHIP, whip.x + base::floor ( ( whip.w - icon ) * 0.5f ), whip.y + base::floor ( ( whip.h - icon ) * 0.5f ), icon, studio::ink ( studio::stage_now.held == whip_id ? studio::tone::ACCENT : studio::tone::INK_SOFT ) );

		if ( studio::stage_drag ( whip_id, whip ) ) {
			timeline_now.express_from = on.id;
			timeline_now.express_property = base::text ( path.get ( ) );
			draw::line ( target, whip.x + whip.w * 0.5f, whip.y + whip.h * 0.5f, studio::stage_now.mouse.x, studio::stage_now.mouse.y, studio::px ( 1.5f ), studio::ink ( studio::tone::ACCENT ) );
		}
	}

	int32_t parts = which->size == 4 ? 0 : which->size;

	if ( parts == 3 && !on.deep && line.group == timeline_group_transform )
		parts = 2;
	draw::rect values = studio::cut_right ( cells, studio::px ( timeline_value_width ) * static_cast < float > ( parts > 0 ? parts : 1 ) );

	if ( keyed ) {
		draw::rect navigator = studio::cut_right ( cells, studio::px ( 54.0f ) );
		draw::rect back = studio::cut_left ( navigator, studio::px ( 18.0f ) );
		draw::rect mark = studio::cut_left ( navigator, studio::px ( 18.0f ) );

		if ( studio::tool ( studio::stage_id ( "key_back", id ), back, draw::icon::KEY_PREV, studio::ink ( studio::tone::INK_SOFT ), "Previous keyframe" ) )
			timeline_key_step ( in, *which, -1 );

		if ( studio::tool ( studio::stage_id ( "key_here", id ), mark, draw::icon::KEY, studio::ink ( here ? studio::tone::ACCENT : studio::tone::INK_FAINT ), here ? "Remove keyframe" : "Add keyframe" ) ) {
			timeline_key_toggle ( in, line, *which );

			return;
		}

		if ( studio::tool ( studio::stage_id ( "key_ahead", id ), navigator, draw::icon::KEY_NEXT, studio::ink ( studio::tone::INK_SOFT ), "Next keyframe" ) )
			timeline_key_step ( in, *which, 1 );
	}

	base::writer title;

	bool broken = !which->expression.empty ( ) && anim::fault_find ( on.id, path.get ( ) ) != nullptr;

	if ( broken )
		title.add ( "! " );

	timeline_property_title ( which->name.get ( ), title );
	studio::label ( draw::rect { cells.x + studio::px ( 2.0f ), cells.y, cells.w - studio::px ( 4.0f ), cells.h }, title.get ( ), draw::type_role::BODY, studio::ink ( broken ? studio::tone::WARN : studio::tone::INK_SOFT ) );

	if ( parts == 0 ) {
		float value [ 4 ] = { };
		draw::rect swatch { values.x + studio::px ( 8.0f ), values.y + studio::px ( 6.0f ), values.w - studio::px ( 16.0f ), values.h - studio::px ( 12.0f ) };
		draw::color shown;

		comp::property_at ( *which, in.time, value );
		shown.r = base::clamp ( value [ 0 ], 0.0f, 1.0f );
		shown.g = base::clamp ( value [ 1 ], 0.0f, 1.0f );
		shown.b = base::clamp ( value [ 2 ], 0.0f, 1.0f );
		shown.a = 1.0f;
		draw::fill_round ( target, swatch, studio::px ( studio::radius_control ), shown );
		draw::outline_round ( target, swatch, studio::px ( studio::radius_control ), 1.0f, studio::ink ( studio::tone::LINE ) );
	}

	for ( int32_t part = 0; part < parts; part++ ) {
		draw::rect cell { values.x + studio::px ( timeline_value_width ) * static_cast < float > ( part ), values.y, studio::px ( timeline_value_width ), values.h };
		uint64_t scrub = studio::stage_id ( static_cast < int64_t > ( part ), studio::stage_id ( "value", id ) );
		base::writer text;
		bool held = studio::stage_now.held == scrub;

		timeline_value_text ( in, on, *which, in.time, part, text );

		if ( studio::stage_drag ( scrub, cell ) ) {
			float moved = studio::stage_now.mouse.x - timeline_now.scrub_x;

			if ( held && moved != 0.0f )
				timeline_value_scrub ( in, line, *which, part, moved );

			timeline_now.scrub_x = studio::stage_now.mouse.x;
		}

		studio::label ( draw::rect { cell.x, cell.y, cell.w - studio::px ( 6.0f ), cell.h }, text.get ( ), draw::type_role::NUMBERS, studio::ink ( held ? studio::tone::ACCENT : studio::tone::INK ), studio::align::RIGHT );
	}

	draw::rect kept = target.clip;

	float lanes_from = names.x + names.w + studio::px ( timeline_parent_width );

	target.clip = draw::overlap ( kept, draw::rect { lanes_from, lane.y, base::most ( lane.x + lane.w - lanes_from, 0.0f ), lane.h } );

	for ( const comp::keyframe& key : which->keys ) {
		float x = base::round ( lane.x + static_cast < float > ( key.time ) * pixels_per_second ) + 0.5f;
		float y = lane.y + lane.h * 0.5f;
		float r = studio::px ( 4.5f );
		bool now = base::absolute ( key.time - in.time ) < 0.5 / in.rate;
		draw::color tint = studio::ink ( now ? studio::tone::ACCENT : studio::tone::INK );

		draw::triangle ( target, x - r, y, x + r, y, x, y - r, tint );
		draw::triangle ( target, x - r, y, x + r, y, x, y + r, tint );
	}

	target.clip = kept;
}