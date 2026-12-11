#include "comp/mask/mask.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const char* const comp::mask_modes [ mask_mode_count ] = { "add", "subtract", "intersect", "difference", "lighten", "darken", "none" };

bool comp::mask_mode_known ( const char* name ) {
	for ( int32_t i = 0; i < mask_mode_count; i++ )
		if ( base::equal ( name, mask_modes [ i ] ) )
			return true;

	return false;
}

comp::mask comp::mask_make ( const char* name, const char* form, float x, float y, float width, float height ) {
	mask made;

	made.name = base::text ( name );
	made.form = base::text ( form );
	made.mode = base::text ( "add" );
	made.properties.push ( property_make ( "position", 2, x, y ) );
	made.properties.push ( property_make ( "size", 2, width, height ) );
	made.properties.push ( property_make ( "roundness", 1, 0.0f ) );
	made.properties.push ( property_make ( "feather", 1, 0.0f ) );
	made.properties.push ( property_make ( "opacity", 1, 100.0f ) );
	made.properties.push ( property_make ( "expansion", 1, 0.0f ) );

	return made;
}

comp::property* comp::mask_property ( mask& in, const char* name ) {
	for ( property& each : in.properties )
		if ( base::equal_loose ( each.name.get ( ), name ) )
			return &each;

	return nullptr;
}

const comp::property* comp::mask_property ( const mask& in, const char* name ) {
	for ( const property& each : in.properties )
		if ( base::equal_loose ( each.name.get ( ), name ) )
			return &each;

	return nullptr;
}

float comp::mask_value ( const mask& in, const char* name, double time, int32_t part ) {
	const property* found = mask_property ( in, name );
	float value [ 4 ] = { };

	if ( found )
		property_at ( *found, time, value );

	return value [ part ];
}

void comp::mask_outline ( const mask& from, double time, draw::outline& out ) {
	float x = mask_value ( from, "position", time, 0 );
	float y = mask_value ( from, "position", time, 1 );
	float wide = mask_value ( from, "size", time, 0 );
	float tall = mask_value ( from, "size", time, 1 );

	if ( from.form.is ( "path" ) ) {
		draw::outline local;

		bezier_outline ( from.path, local );

		if ( !local.open.empty ( ) )
			local.open [ 0 ] = false;

		draw::outline_place ( local, draw::affine_move ( x, y ) );
		draw::outline_join ( out, local );

		return;
	}

	if ( wide <= 0.0f || tall <= 0.0f )
		return;

	if ( from.form.is ( "ellipse" ) )
		draw::outline_ellipse ( out, x, y, wide * 0.5f, tall * 0.5f );
	else
		draw::outline_rect ( out, x - wide * 0.5f, y - tall * 0.5f, wide, tall, mask_value ( from, "roundness", time ) );
}

float comp::mask_combine ( const char* mode, float before, float now ) {
	if ( base::equal ( mode, "subtract" ) )
		return before * ( 1.0f - now );

	if ( base::equal ( mode, "intersect" ) )
		return before * now;

	if ( base::equal ( mode, "difference" ) )
		return base::absolute ( before - now );

	if ( base::equal ( mode, "lighten" ) )
		return base::most ( before, now );

	if ( base::equal ( mode, "darken" ) )
		return base::least ( before, now );

	if ( base::equal ( mode, "none" ) )
		return before;

	return before + now - before * now;
}

void comp::mask_write ( const mask& from, base::json& out ) {
	base::json_put ( out, "name", from.name.get ( ) );
	base::json_put ( out, "form", from.form.get ( ) );
	base::json_put ( out, "mode", from.mode.get ( ) );
	base::json_put ( out, "inverted", from.inverted );

	if ( from.form.is ( "path" ) )
		bezier_write ( from.path, base::json_set ( out, "path" ) );

	base::json& properties = base::json_set ( out, "properties" );

	properties.kind = base::json_kind::ARRAY;

	for ( const property& each : from.properties )
		property_write ( each, base::json_add ( properties ) );
}

bool comp::mask_read ( const base::json& from, mask& out ) {
	const base::json* properties = base::json_find ( from, "properties" );
	const base::json* path = base::json_find ( from, "path" );

	if ( !properties || properties->kind != base::json_kind::ARRAY )
		return false;

	out = mask { };
	out.name = base::text ( base::json_text ( from, "name", "" ) );
	out.form = base::text ( base::json_text ( from, "form", "rectangle" ) );
	out.mode = base::text ( base::json_text ( from, "mode", "add" ) );
	out.inverted = base::json_flag ( from, "inverted", false );

	if ( path )
		bezier_read ( *path, out.path );

	for ( const base::json& each : properties->items ) {
		property made;

		if ( !property_read ( each, made ) )
			return false;

		out.properties.push ( made );
	}

	return mask_mode_known ( out.mode.get ( ) );
}