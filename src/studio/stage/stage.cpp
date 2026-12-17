#include "studio/stage/stage.h"
#include "studio/veil/veil.h"
#include "base/memory/memory.h"
#include "base/math/math.h"

studio::stage studio::stage_now;

uint64_t studio::stage_id ( const char* name, uint64_t parent ) {
	uint64_t hash = 14695981039346656037ull ^ parent;

	for ( int32_t i = 0; name && name [ i ]; i++ )
		hash = ( hash ^ static_cast < uint8_t > ( name [ i ] ) ) * 1099511628211ull;

	return hash ? hash : 1;
}

uint64_t studio::stage_id ( int64_t index, uint64_t parent ) {
	uint64_t hash = ( parent ^ static_cast < uint64_t > ( index + 1 ) * 11400714819323198485ull ) * 1099511628211ull;

	return hash ? hash : 1;
}

studio::stage_slot& studio::stage_slot_at ( int32_t at ) {
	return stage_now.blocks [ at / stage_block ] [ at % stage_block ];
}

void studio::stage_index_put ( int32_t slot ) {
	int32_t room = stage_now.index.count ( );
	int32_t at = static_cast < int32_t > ( stage_slot_at ( slot ).id & static_cast < uint64_t > ( room - 1 ) );

	while ( stage_now.index [ at ] >= 0 )
		at = ( at + 1 ) & ( room - 1 );

	stage_now.index [ at ] = slot;
}

void studio::stage_index_build ( int32_t room ) {
	stage_now.index.resize ( room );

	for ( int32_t i = 0; i < room; i++ )
		stage_now.index [ i ] = -1;

	for ( int32_t i = 0; i < stage_now.slot_count; i++ )
		stage_index_put ( i );
}

studio::motion_value& studio::stage_motion ( uint64_t id, float start ) {
	int32_t room = stage_now.index.count ( );

	for ( int32_t at = static_cast < int32_t > ( id & static_cast < uint64_t > ( room - 1 ) ); room > 0 && stage_now.index [ at ] >= 0; at = ( at + 1 ) & ( room - 1 ) )
		if ( stage_slot_at ( stage_now.index [ at ] ).id == id )
			return stage_slot_at ( stage_now.index [ at ] ).value;

	if ( stage_now.slot_count % stage_block == 0 )
		stage_now.blocks.push ( static_cast < stage_slot* > ( base::allocate ( sizeof ( stage_slot ) * stage_block ) ) );

	stage_slot& made = stage_slot_at ( stage_now.slot_count );

	made = stage_slot { };
	made.id = id;
	motion_snap ( made.value, start );
	stage_now.slot_count++;

	if ( stage_now.slot_count * 2 > room )
		stage_index_build ( base::most ( room * 2, 512 ) );
	else
		stage_index_put ( stage_now.slot_count - 1 );

	return made.value;
}

bool studio::stage_over ( draw::rect area ) {
	if ( !stage_now.mouse.inside || !stage_now.target )
		return false;

	return draw::inside ( draw::overlap ( area, stage_now.target->clip ), stage_now.mouse.x, stage_now.mouse.y );
}

bool studio::stage_pressed ( uint64_t id, draw::rect area ) {
	bool over = stage_over ( area );

	stage_now.touched.push ( area );

	if ( over && stage_now.mouse.pressed && stage_now.held == 0 )
		stage_now.held = id;

	if ( stage_now.held != id || !stage_now.mouse.released )
		return false;

	return over;
}

void studio::stage_feed ( host::key code, uint32_t letter, bool ctrl, bool shift ) {
	host::window_key made;

	made.code = code;
	made.letter = letter;
	made.ctrl = ctrl;
	made.shift = shift;
	stage_now.keys.push ( made );
}

bool studio::stage_key ( host::key code, bool ctrl, bool shift ) {
	for ( host::window_key& each : stage_now.keys ) {
		if ( each.used || each.code != code || each.ctrl != ctrl || each.shift != shift || each.alt )
			continue;

		each.used = true;

		return true;
	}

	return false;
}

uint32_t studio::stage_letter ( ) {
	for ( host::window_key& each : stage_now.keys ) {
		if ( each.used || each.letter == 0 )
			continue;

		each.used = true;

		return each.letter;
	}

	return 0;
}

void studio::stage_mark ( uint64_t id, draw::rect area ) {
	stage_spot made;

	made.id = id;
	made.area = stage_now.target ? draw::overlap ( area, stage_now.target->clip ) : area;
	stage_now.spots.push ( made );
}

bool studio::stage_find ( uint64_t id, draw::rect& out ) {
	for ( const stage_spot& each : stage_now.spots ) {
		if ( each.id != id )
			continue;

		out = each.area;

		return true;
	}

	for ( const stage_spot& each : stage_now.spots_before ) {
		if ( each.id != id )
			continue;

		out = each.area;

		return true;
	}

	return false;
}

bool studio::stage_drag ( uint64_t id, draw::rect area ) {
	stage_now.touched.push ( area );

	if ( stage_over ( area ) && stage_now.mouse.pressed && stage_now.held == 0 )
		stage_now.held = id;

	return stage_now.held == id && stage_now.mouse.down;
}

float studio::stage_glow ( uint64_t id, draw::rect area ) {
	motion_value& value = stage_motion ( id, 0.0f );

	if ( stage_over ( area ) && ( stage_now.held == 0 || stage_now.held == id ) )
		motion_snap ( value, 1.0f );
	else
		motion_aim ( value, 0.0f, motion_quick );

	return motion_read ( value );
}

float studio::stage_fade ( uint64_t id, bool on, float seconds ) {
	motion_value& value = stage_motion ( id, on ? 1.0f : 0.0f );

	motion_aim ( value, on ? 1.0f : 0.0f, seconds );

	return motion_read ( value );
}

float studio::stage_arrive ( uint64_t id, float seconds ) {
	motion_value& value = stage_motion ( id, 0.0f );

	motion_aim ( value, 1.0f, seconds );

	return motion_read ( value );
}

void studio::stage_begin ( draw::surface& target, const pointer& mouse, double time ) {
	stage_now.target = &target;
	stage_now.mouse = mouse;
	stage_now.touched.clear ( );
	stage_now.spots_before = stage_now.spots;
	stage_now.spots.clear ( );
	target.clip = draw::rect { 0.0f, 0.0f, static_cast < float > ( target.width ), static_cast < float > ( target.height ) };
	motion_begin ( time );
}

void studio::stage_end ( ) {
	if ( stage_now.mouse.released || !stage_now.mouse.down )
		stage_now.held = 0;

	stage_now.mouse.pressed = false;
	stage_now.mouse.released = false;
	stage_now.mouse.wheel = 0.0f;
	stage_now.mouse.wheel_across = 0.0f;
	stage_now.keys.clear ( );
}

void studio::stage_forget ( ) {
	for ( stage_slot* block : stage_now.blocks )
		base::release ( block );

	stage_now.blocks.clear ( );
	stage_now.index.clear ( );
	stage_now.slot_count = 0;
	stage_now.spots.clear ( );
	stage_now.spots_before.clear ( );
	stage_now.keys.clear ( );
	stage_now.focus = 0;
	stage_now.held = 0;
	veil_now.seen.clear ( );
	veil_now.depth = 0;
}