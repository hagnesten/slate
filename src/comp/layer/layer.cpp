#include "comp/layer/layer.h"
#include "base/strings/strings.h"

const char* const comp::layer_kind_names [ static_cast < int32_t > ( layer_kind::COUNT ) ] = { "solid", "null", "adjustment", "footage", "text", "shape", "camera", "light", "audio", "nested" };

bool comp::layer_guides_now = true;

comp::layer_kind comp::layer_kind_from ( const char* name ) {
	for ( int32_t i = 0; i < static_cast < int32_t > ( layer_kind::COUNT ); i++ )
		if ( base::equal_loose ( name, layer_kind_names [ i ] ) )
			return static_cast < layer_kind > ( i );

	return layer_kind::SOLID;
}

comp::layer comp::layer_make ( layer_kind kind, const char* name, float width, float height, double duration ) {
	layer made;

	made.kind = kind;
	made.name = base::text ( name );
	made.width = width;
	made.height = height;
	made.out_point = duration;
	bool centered = kind == layer_kind::SHAPE || kind == layer_kind::TEXT;

	made.properties.push ( property_make ( "anchor", 3, centered ? 0.0f : width * 0.5f, centered ? 0.0f : height * 0.5f, 0.0f ) );
	made.properties.push ( property_make ( "position", 3, 0.0f, 0.0f, 0.0f ) );
	made.properties.push ( property_make ( "scale", 3, 100.0f, 100.0f, 100.0f ) );
	made.properties.push ( property_make ( "rotation", 1, 0.0f ) );
	made.properties.push ( property_make ( "opacity", 1, 100.0f ) );

	if ( kind == layer_kind::SHAPE ) {
		made.form = base::text ( "rectangle" );
		made.properties.push ( property_make ( "size", 2, width, height ) );
		made.properties.push ( property_make ( "roundness", 1, 0.0f ) );
		made.properties.push ( property_make ( "points", 1, 5.0f ) );
		made.properties.push ( property_make ( "inner", 1, 50.0f ) );
	}

	if ( kind == layer_kind::TEXT ) {
		made.align = base::text ( "center" );
		made.properties.push ( property_make ( "font_size", 1, 72.0f ) );
		made.properties.push ( property_make ( "tracking", 1, 0.0f ) );
		made.properties.push ( property_make ( "leading", 1, 120.0f ) );
	}

	if ( kind == layer_kind::AUDIO ) {
		made.properties.push ( property_make ( "volume", 1, 0.0f ) );
		made.properties.push ( property_make ( "pan", 1, 0.0f ) );
	}

	if ( centered ) {
		made.properties.push ( property_make ( "fill", 4, 1.0f, 1.0f, 1.0f, 1.0f ) );
		made.properties.push ( property_make ( "stroke", 4, 0.0f, 0.0f, 0.0f, 1.0f ) );
		made.properties.push ( property_make ( "stroke_width", 1, 0.0f ) );
	}

	return made;
}

comp::property* comp::layer_property ( layer& in, const char* name ) {
	bool masked = name && base::starts ( name, "mask" );
	bool affected = name && base::starts ( name, "fx" );

	if ( masked || affected ) {
		int32_t skip = masked ? 4 : 2;
		int32_t dot = base::find ( name, "." );
		int64_t number = 0;
		char digits [ 16 ] = { };

		for ( int32_t i = skip; i < dot && i < skip + 15; i++ )
			digits [ i - skip ] = name [ i ];

		if ( dot <= skip || !base::parse_whole ( digits, number ) || number < 1 )
			return nullptr;

		if ( masked && number <= in.masks.count ( ) )
			return mask_property ( in.masks [ static_cast < int32_t > ( number - 1 ) ], name + dot + 1 );

		if ( affected && number <= in.effects.count ( ) )
			return effect_property ( in.effects [ static_cast < int32_t > ( number - 1 ) ], name + dot + 1 );

		return nullptr;
	}

	for ( property& each : in.properties )
		if ( base::equal_loose ( each.name.get ( ), name ) )
			return &each;

	return nullptr;
}

const comp::property* comp::layer_property ( const layer& in, const char* name ) {
	return layer_property ( const_cast < layer& > ( in ), name );
}

bool comp::layer_live ( const layer& in, double time ) {
	return in.shown && time + layer_time_slack >= in.in_point && time + layer_time_slack < in.out_point;
}

bool comp::layer_shows ( const layer& in, const char* property ) {
	if ( base::equal ( property, "roundness" ) )
		return in.form.is ( "rectangle" );

	if ( base::equal ( property, "points" ) )
		return in.form.is ( "star" ) || in.form.is ( "polygon" );

	if ( base::equal ( property, "inner" ) )
		return in.form.is ( "star" );

	return true;
}

void comp::layer_write ( const layer& from, base::json& out ) {
	base::json_put ( out, "id", static_cast < double > ( from.id ) );
	base::json_put ( out, "name", from.name.get ( ) );
	base::json_put ( out, "kind", layer_kind_names [ static_cast < int32_t > ( from.kind ) ] );
	base::json_put ( out, "parent", static_cast < double > ( from.parent ) );
	base::json_put ( out, "source", static_cast < double > ( from.source ) );
	base::json_put ( out, "start", from.start );

	if ( from.stretch != 100.0 )
		base::json_put ( out, "stretch", from.stretch );

	if ( from.reversed )
		base::json_put ( out, "reversed", true );

	if ( from.blurred )
		base::json_put ( out, "motion_blur", true );

	if ( from.blended )
		base::json_put ( out, "frame_blend", true );

	if ( from.flowed )
		base::json_put ( out, "pixel_motion", true );

	if ( from.oriented )
		base::json_put ( out, "auto_orient", true );

	if ( from.caption )
		base::json_put ( out, "caption", true );

	base::json_put ( out, "in", from.in_point );
	base::json_put ( out, "out", from.out_point );

	if ( from.picture_until >= 0.0 )
		base::json_put ( out, "picture_until", from.picture_until );
	base::json_put ( out, "shown", from.shown );
	base::json_put ( out, "solo", from.solo );
	base::json_put ( out, "locked", from.locked );

	if ( from.guide )
		base::json_put ( out, "guide", true );

	if ( from.muted )
		base::json_put ( out, "muted", true );

	if ( from.shy )
		base::json_put ( out, "shy", true );

	if ( from.collapsed )
		base::json_put ( out, "collapse", true );

	if ( from.draft )
		base::json_put ( out, "quality", "draft" );

	if ( from.effects_off )
		base::json_put ( out, "effects", false );

	if ( from.preserve )
		base::json_put ( out, "preserve_transparency", true );

	if ( from.bus != 0 )
		base::json_put ( out, "bus", static_cast < double > ( from.bus ) );

	base::json_put ( out, "deep", from.deep );

	if ( from.casts_shadows )
		base::json_put ( out, "casts_shadows", true );

	if ( !from.accepts_shadows )
		base::json_put ( out, "accepts_shadows", false );

	if ( !from.accepts_lights )
		base::json_put ( out, "accepts_lights", false );

	if ( from.light_kind != 0 )
		base::json_put ( out, "light_kind", static_cast < double > ( from.light_kind ) );

	if ( from.light_shadows )
		base::json_put ( out, "light_shadows", true );

	if ( from.focus_blur )
		base::json_put ( out, "focus_blur", true );

	base::json_put ( out, "blend", static_cast < double > ( from.blend ) );
	base::json_put ( out, "label", static_cast < double > ( from.label ) );
	base::json_put ( out, "width", static_cast < double > ( from.width ) );
	base::json_put ( out, "height", static_cast < double > ( from.height ) );

	if ( !from.form.empty ( ) )
		base::json_put ( out, "form", from.form.get ( ) );

	if ( from.matte ) {
		base::json_put ( out, "matte", static_cast < double > ( from.matte ) );
		base::json_put ( out, "matte_mode", from.matte_mode.get ( ) );
	}

	if ( bezier_count ( from.path ) > 0 )
		bezier_write ( from.path, base::json_set ( out, "path" ) );

	if ( !from.path_keys.empty ( ) )
		path_keys_write ( from.path_keys, base::json_set ( out, "path_keys" ) );

	for ( const shape_part& each : from.parts )
		part_write ( each, base::json_add ( base::json_set ( out, "parts" ) ) );

	for ( const mask& each : from.masks )
		mask_write ( each, base::json_add ( base::json_set ( out, "masks" ) ) );

	for ( const effect& each : from.effects )
		effect_write ( each, base::json_add ( base::json_set ( out, "effects" ) ) );

	for ( const stroke& each : from.strokes )
		stroke_write ( each, base::json_add ( base::json_set ( out, "strokes" ) ) );

	if ( !from.pins.empty ( ) )
		puppet_write ( from.pins, base::json_set ( out, "pins" ) );

	if ( !from.cutout.keep.empty ( ) )
		roto_write ( from.cutout, base::json_set ( out, "roto" ) );

	for ( const fill& each : from.fills )
		fill_write ( each, base::json_add ( base::json_set ( out, "fills" ) ) );

	if ( from.kind == layer_kind::TEXT ) {
		base::json_put ( out, "words", from.words.get ( ) );
		base::json_put ( out, "align", from.align.get ( ) );
		base::json_put ( out, "bold", from.bold );

		if ( from.underline )
			base::json_put ( out, "underline", true );

		if ( !from.voice.empty ( ) )
			base::json_put ( out, "voice", from.voice.get ( ) );

		if ( !from.words_expression.empty ( ) )
			base::json_put ( out, "words_expression", from.words_expression.get ( ) );

		if ( !from.range_unit.empty ( ) )
			base::json_put ( out, "range_unit", from.range_unit.get ( ) );

		if ( from.box_width > 0.0f ) {
			base::json_put ( out, "box_width", static_cast < double > ( from.box_width ) );
			base::json_put ( out, "box_height", static_cast < double > ( from.box_height ) );
		}

		bool spaced = false;

		for ( float each : from.paragraph )
			spaced = spaced || each != 0.0f;

		for ( int32_t i = 0; spaced && i < 5; i++ ) {
			base::json& part = base::json_add ( base::json_set ( out, "paragraph" ) );

			part.kind = base::json_kind::NUMBER;
			part.number = static_cast < double > ( from.paragraph [ i ] );
		}

		if ( !from.font.empty ( ) ) {
			base::json_put ( out, "font", from.font.get ( ) );
			base::json_put ( out, "font_style", from.font_style.get ( ) );
		}
	}

	for ( int32_t i = 0; i < 4; i++ ) {
		base::json& part = base::json_add ( base::json_set ( out, "color" ) );

		part.kind = base::json_kind::NUMBER;
		part.number = from.color [ i ];
	}

	base::json& properties = base::json_set ( out, "properties" );

	properties.kind = base::json_kind::ARRAY;

	for ( const property& each : from.properties )
		property_write ( each, base::json_add ( properties ) );
}

bool comp::layer_read ( const base::json& from, layer& out ) {
	const base::json* color = base::json_find ( from, "color" );
	const base::json* properties = base::json_find ( from, "properties" );

	if ( !properties || properties->kind != base::json_kind::ARRAY )
		return false;

	out = layer { };
	out.id = static_cast < uint64_t > ( base::json_number ( from, "id", 0.0 ) );
	out.name = base::text ( base::json_text ( from, "name", "" ) );
	out.kind = layer_kind_from ( base::json_text ( from, "kind", "solid" ) );
	out.parent = static_cast < uint64_t > ( base::json_number ( from, "parent", 0.0 ) );
	out.source = static_cast < uint64_t > ( base::json_number ( from, "source", 0.0 ) );
	out.start = base::json_number ( from, "start", 0.0 );
	out.stretch = base::json_number ( from, "stretch", 100.0 );
	out.reversed = base::json_flag ( from, "reversed", false );
	out.blurred = base::json_flag ( from, "motion_blur", false );
	out.blended = base::json_flag ( from, "frame_blend", false );
	out.flowed = base::json_flag ( from, "pixel_motion", false );
	out.oriented = base::json_flag ( from, "auto_orient", false );
	out.caption = base::json_flag ( from, "caption", false );
	out.in_point = base::json_number ( from, "in", 0.0 );
	out.out_point = base::json_number ( from, "out", 0.0 );
	out.picture_until = base::json_number ( from, "picture_until", -1.0 );
	out.shown = base::json_flag ( from, "shown", true );
	out.solo = base::json_flag ( from, "solo", false );
	out.locked = base::json_flag ( from, "locked", false );
	out.guide = base::json_flag ( from, "guide", false );
	out.muted = base::json_flag ( from, "muted", false );
	out.shy = base::json_flag ( from, "shy", false );
	out.collapsed = base::json_flag ( from, "collapse", false );
	out.draft = base::equal ( base::json_text ( from, "quality", "best" ), "draft" );
	out.effects_off = !base::json_flag ( from, "effects", true );
	out.preserve = base::json_flag ( from, "preserve_transparency", false );
	out.bus =static_cast < uint64_t > ( base::json_number ( from, "bus", 0.0 ) );
	out.deep = base::json_flag ( from, "deep", false );
	out.casts_shadows = base::json_flag ( from, "casts_shadows", false );
	out.accepts_shadows = base::json_flag ( from, "accepts_shadows", true );
	out.accepts_lights = base::json_flag ( from, "accepts_lights", true );
	out.light_kind = static_cast < int32_t > ( base::json_number ( from, "light_kind", 0.0 ) );
	out.light_shadows = base::json_flag ( from, "light_shadows", false );
	out.focus_blur = base::json_flag ( from, "focus_blur", false );
	out.blend =static_cast < int32_t > ( base::json_number ( from, "blend", 0.0 ) );
	out.label = static_cast < int32_t > ( base::json_number ( from, "label", 0.0 ) );
	out.width = static_cast < float > ( base::json_number ( from, "width", 0.0 ) );
	out.height = static_cast < float > ( base::json_number ( from, "height", 0.0 ) );
	out.form = base::text ( base::json_text ( from, "form", "" ) );
	out.words = base::text ( base::json_text ( from, "words", "" ) );
	out.align = base::text ( base::json_text ( from, "align", "" ) );
	out.bold = base::json_flag ( from, "bold", false );
	out.underline = base::json_flag ( from, "underline", false );
	out.voice = base::text ( base::json_text ( from, "voice", "" ) );
	out.range_unit = base::text ( base::json_text ( from, "range_unit", "" ) );
	out.words_expression = base::text ( base::json_text ( from, "words_expression", "" ) );
	out.box_width = static_cast < float > ( base::json_number ( from, "box_width", 0.0 ) );
	out.box_height = static_cast < float > ( base::json_number ( from, "box_height", 0.0 ) );

	const base::json* paragraph = base::json_find ( from, "paragraph" );

	for ( int32_t i = 0; paragraph && paragraph->kind == base::json_kind::ARRAY && i < 5 && i < paragraph->items.count ( ); i++ )
		out.paragraph [ i ] = static_cast < float > ( paragraph->items [ i ].number );
	out.font = base::text ( base::json_text ( from, "font", "" ) );
	out.font_style = base::text ( base::json_text ( from, "font_style", "" ) );
	out.matte = static_cast < uint64_t > ( base::json_number ( from, "matte", 0.0 ) );
	out.matte_mode = base::text ( base::json_text ( from, "matte_mode", "" ) );

	const base::json* path = base::json_find ( from, "path" );
	const base::json* masks = base::json_find ( from, "masks" );

	if ( path )
		bezier_read ( *path, out.path );

	path_keys_read ( base::json_find ( from, "path_keys" ), out.path_keys );

	const base::json* parts = base::json_find ( from, "parts" );

	for ( int32_t i = 0; parts && i < parts->items.count ( ); i++ )
		part_read ( parts->items [ i ], out.parts.emplace ( ) );

	for ( int32_t i = 0; masks && i < masks->items.count ( ); i++ ) {
		mask made;

		if ( !mask_read ( masks->items [ i ], made ) )
			return false;

		out.masks.push ( made );
	}

	const base::json* effects = base::json_find ( from, "effects" );

	for ( int32_t i = 0; effects && i < effects->items.count ( ); i++ ) {
		effect made;

		if ( !effect_read ( effects->items [ i ], made ) )
			return false;

		out.effects.push ( made );
	}

	const base::json* strokes = base::json_find ( from, "strokes" );

	for ( int32_t i = 0; strokes && i < strokes->items.count ( ); i++ ) {
		stroke made;

		if ( !stroke_read ( strokes->items [ i ], made ) )
			return false;

		out.strokes.push ( made );
	}

	const base::json* pins = base::json_find ( from, "pins" );

	if ( pins && !puppet_read ( *pins, out.pins ) )
		return false;

	const base::json* cutout = base::json_find ( from, "roto" );

	if ( cutout && !roto_read ( *cutout, out.cutout ) )
		return false;

	const base::json* fills = base::json_find ( from, "fills" );

	for ( int32_t i = 0; fills && i < fills->items.count ( ); i++ ) {
		fill made;

		if ( !fill_read ( fills->items [ i ], made ) )
			return false;

		out.fills.push ( made );
	}

	for ( int32_t i = 0; color && i < 4 && i < color->items.count ( ); i++ )
		out.color [ i ] = static_cast < float > ( color->items [ i ].number );

	for ( const base::json& each : properties->items ) {
		property made;

		if ( !property_read ( each, made ) )
			return false;

		out.properties.push ( made );
	}

	return out.id != 0;
}