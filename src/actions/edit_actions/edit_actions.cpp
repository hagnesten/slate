#include "actions/edit_actions/edit_actions.h"
#include "actions/arrange_actions/arrange_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void actions::edit_move ( comp::layer& which, double by ) {
	which.start += by;
	which.in_point += by;
	which.out_point += by;
	arrange_shift_keys ( which, by );
}

int32_t actions::edit_push ( comp::composition& in, uint64_t skip, double from, double by ) {
	int32_t moved = 0;

	for ( comp::layer& each : in.layers ) {
		if ( each.id == skip || each.in_point < from - 0.5 / in.rate )
			continue;

		edit_move ( each, by );
		moved++;
	}

	return moved;
}

comp::layer* actions::edit_neighbor ( comp::composition& in, const comp::layer& of, bool after ) {
	double edge = after ? of.out_point : of.in_point;

	for ( comp::layer& each : in.layers )
		if ( each.id != of.id && base::absolute ( static_cast < float > ( ( after ? each.in_point : each.out_point ) - edge ) ) < static_cast < float > ( 0.5 / in.rate ) )
			return &each;

	return nullptr;
}

bool actions::edit_ripple ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;
	const char* side = base::json_text ( args, "side", "out" );

	if ( !found )
		return false;

	bool head = base::equal ( side, "in" );
	double old = head ? found->in_point : found->out_point;
	double at = base::json_find ( args, "by" ) ? old + base::json_number ( args, "by", 0.0 ) : base::json_number ( args, "time", in->time );
	double ended = found->out_point;
	double change = at - old;

	if ( ( !head && !base::equal ( side, "out" ) ) || ( head && at >= found->out_point ) || ( !head && at <= found->in_point ) || at < 0.0 ) {
		error.add ( "side must be in or out, and the new edge must leave the layer some length" );

		return false;
	}

	if ( head ) {
		found->start -= change;
		found->out_point -= change;
		arrange_shift_keys ( *found, -change );
	} else {
		found->out_point = at;
	}

	int32_t moved = edit_push ( *in, found->id, ended, head ? -change : change );

	describe_layer ( *found, comp::composition_index ( *in, found->id ), result );
	base::json_put ( result, "rippled", static_cast < double > ( moved ) );
	base::json_put ( result, "by", head ? -change : change );

	return true;
}

bool actions::edit_roll ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	comp::layer* next = edit_neighbor ( *in, *found, true );
	double at = base::json_find ( args, "by" ) ? found->out_point + base::json_number ( args, "by", 0.0 ) : base::json_number ( args, "time", in->time );

	if ( !next ) {
		error.add ( "no layer starts where '" ).add ( found->name.get ( ) ).add ( "' ends, so there is no cut to roll" );

		return false;
	}

	if ( at <= found->in_point || at >= next->out_point ) {
		error.add ( "the cut must stay between the start of the first layer and the end of the second" );

		return false;
	}

	found->out_point = at;
	next->in_point = at;
	base::json_put ( result, "cut", at );
	base::json_put ( result, "before", found->name.get ( ) );
	base::json_put ( result, "after", next->name.get ( ) );

	return true;
}

bool actions::edit_slip ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	double by = base::json_number ( args, "by", 0.0 );

	found->start -= by;
	describe_layer ( *found, comp::composition_index ( *in, found->id ), result );
	base::json_put ( result, "slipped_by", by );
	base::json_put ( result, "source_at_in", found->in_point - found->start );

	return true;
}

bool actions::edit_slide ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	comp::layer* before = edit_neighbor ( *in, *found, false );
	comp::layer* after = edit_neighbor ( *in, *found, true );
	double by = base::json_number ( args, "by", 0.0 );

	if ( ( before && before->out_point + by <= before->in_point ) || ( after && after->in_point + by >= after->out_point ) || found->in_point + by < 0.0 ) {
		error.add ( "that would slide the layer past the start of the composition or swallow a neighbor whole" );

		return false;
	}

	if ( before )
		before->out_point += by;

	if ( after )
		after->in_point += by;

	edit_move ( *found, by );
	describe_layer ( *found, comp::composition_index ( *in, found->id ), result );
	base::json_put ( result, "moved_by", by );
	base::json_put ( result, "neighbors", static_cast < double > ( ( before ? 1 : 0 ) + ( after ? 1 : 0 ) ) );

	return true;
}

bool actions::edit_ripple_delete ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* found = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !found )
		return false;

	uint64_t gone = found->id;
	double ended = found->out_point;
	double length = found->out_point - found->in_point;
	base::writer name;

	name.add ( found->name.get ( ) );

	for ( comp::layer& each : in->layers ) {
		if ( each.parent == gone )
			each.parent = 0;

		if ( each.matte == gone )
			each.matte = 0;
	}

	in->layers.remove_at ( comp::composition_index ( *in, gone ) );

	if ( comp::project_now.selected == gone )
		comp::project_now.selected = 0;

	int32_t moved = edit_push ( *in, 0, ended, -length );

	base::json_put ( result, "removed", name.get ( ) );
	base::json_put ( result, "closed_seconds", length );
	base::json_put ( result, "rippled", static_cast < double > ( moved ) );

	return true;
}

bool actions::edit_gap ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );

	if ( !in )
		return false;

	double at = base::json_number ( args, "time", in->time );
	double seconds = base::json_number ( args, "seconds", 1.0 );

	if ( at < 0.0 || seconds == 0.0 ) {
		error.add ( "time must be 0 or later and seconds must not be 0; a negative number closes a gap" );

		return false;
	}

	for ( const comp::layer& each : in->layers ) {
		if ( seconds < 0.0 && each.in_point >= at - 0.5 / in->rate && each.in_point + seconds < at - 0.5 / in->rate ) {
			error.add ( "layer '" ).add ( each.name.get ( ) ).add ( "' would move back past the gap's start" );

			return false;
		}
	}

	int32_t moved = edit_push ( *in, 0, at, seconds );

	base::json_put ( result, "comp", in->name.get ( ) );
	base::json_put ( result, "moved", static_cast < double > ( moved ) );
	base::json_put ( result, "by", seconds );

	return true;
}

void actions::edit_actions_add ( ) {
	action& ripple = registry_add ( "edit_ripple", "Ripple trim", "Edit", "Trims the start or end of a layer and moves everything after it so no gap or overlap is left.", edit_ripple, true );

	with_text ( ripple, "comp", false, "Composition name; the open one when left out" );
	with_text ( ripple, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( ripple, "side", false, "in or out; out when left out" );
	with_number ( ripple, "time", false, "Where the edge goes, in seconds; the playhead when left out" );
	with_number ( ripple, "by", false, "Move the edge by this many seconds instead" );

	action& roll = registry_add ( "edit_roll", "Roll edit", "Edit", "Moves the cut between a layer and the one that follows it, so one gets longer as the other gets shorter.", edit_roll, true );

	with_text ( roll, "comp", false, "Composition name; the open one when left out" );
	with_text ( roll, "layer", false, "The layer before the cut; the selected layer when left out" );
	with_number ( roll, "time", false, "Where the cut goes, in seconds; the playhead when left out" );
	with_number ( roll, "by", false, "Move the cut by this many seconds instead" );

	action& slip = registry_add ( "edit_slip", "Slip edit", "Edit", "Changes which part of the source a layer shows without moving the layer in the timeline.", edit_slip, true );

	with_text ( slip, "comp", false, "Composition name; the open one when left out" );
	with_text ( slip, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_number ( slip, "by", true, "Seconds later in the source; negative for earlier" );

	action& slide = registry_add ( "edit_slide", "Slide edit", "Edit", "Moves a layer between its neighbors, which stretch and shrink to keep the cuts closed.", edit_slide, true );

	with_text ( slide, "comp", false, "Composition name; the open one when left out" );
	with_text ( slide, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_number ( slide, "by", true, "Seconds later; negative for earlier" );

	action& lift = registry_add ( "edit_ripple_delete", "Ripple delete", "Edit", "Removes a layer and moves everything after it earlier to close the gap.", edit_ripple_delete, true );

	with_text ( lift, "comp", false, "Composition name; the open one when left out" );
	with_text ( lift, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_keys ( lift, "Shift+Delete" );

	action& gap = registry_add ( "edit_gap", "Insert gap", "Edit", "Moves every layer that starts at or after a time later to open a gap, or earlier to close one.", edit_gap, true );

	with_text ( gap, "comp", false, "Composition name; the open one when left out" );
	with_number ( gap, "time", false, "Where the gap opens, in seconds; the playhead when left out" );
	with_number ( gap, "seconds", false, "Length of the gap; negative closes one; 1 when left out" );
}