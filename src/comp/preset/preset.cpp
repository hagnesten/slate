#include "comp/preset/preset.h"
#include "comp/property/property.h"

void comp::preset_write ( const effect_preset& from, base::json& out ) {
	base::json_put ( out, "name", from.name.get ( ) );
	base::json_put ( out, "about", from.about.empty ( ) ? "" : from.about.get ( ) );

	base::json& effects = base::json_set ( out, "effects" );

	effects.kind = base::json_kind::ARRAY;

	for ( const effect& each : from.effects )
		effect_write ( each, base::json_add ( effects ) );
}

bool comp::preset_read ( const base::json& from, effect_preset& out ) {
	const base::json* effects = base::json_find ( from, "effects" );

	if ( from.kind != base::json_kind::OBJECT || !effects || effects->kind != base::json_kind::ARRAY || effects->items.empty ( ) )
		return false;

	out = effect_preset { };
	out.name = base::text ( base::json_text ( from, "name", "" ) );
	out.about = base::text ( base::json_text ( from, "about", "" ) );

	for ( const base::json& each : effects->items ) {
		effect made;

		if ( !effect_read ( each, made ) )
			return false;

		out.effects.push ( made );
	}

	return !out.name.empty ( );
}

void comp::preset_shift ( effect_preset& which, double by ) {
	for ( effect& each : which.effects )
		for ( property& one : each.properties )
			for ( keyframe& key : one.keys )
				key.time += by;
}