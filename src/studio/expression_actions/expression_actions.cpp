#include "studio/expression_actions/expression_actions.h"
#include "workbench/views/inspector/inspector.h"
#include "workbench/views/viewer/viewer.h"
#include "anim/expressions/language/language.h"
#include "studio/widgets/popup/popup.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"

bool studio::expression_language_list ( const base::json& args, base::json& result, base::writer& error ) {
	const char* wanted = base::json_text ( args, "group", "" );
	int32_t count = 0;
	base::json& groups = base::json_set ( result, "groups" );

	groups.kind = base::json_kind::ARRAY;

	if ( wanted [ 0 ] && anim::language_group_find ( wanted ) < 0 ) {
		error.add ( "there is no group '" ).add ( wanted ).add ( "'; the groups are listed by expression_language without a group" );

		return false;
	}

	for ( int32_t g = 0; g < anim::language_group_count; g++ ) {
		if ( wanted [ 0 ] && !base::equal_loose ( wanted, anim::language_groups [ g ] ) )
			continue;

		base::json& group = base::json_add ( groups );
		base::json& items = base::json_set ( group, "items" );

		items.kind = base::json_kind::ARRAY;
		base::json_put ( group, "name", anim::language_groups [ g ] );

		for ( int32_t i = 0; i < anim::language_item_count; i++ ) {
			if ( !base::equal ( anim::language_items [ i ].group, anim::language_groups [ g ] ) )
				continue;

			base::json& item = base::json_add ( items );

			base::json_put ( item, "insert", anim::language_items [ i ].insert );
			base::json_put ( item, "example", anim::language_items [ i ].example );
			count++;
		}
	}

	base::json_put ( result, "count", static_cast < double > ( count ) );

	return true;
}

bool studio::expression_editor_open ( const base::json& args, base::writer& error ) {
	workbench::inspector_state& now = workbench::inspector_now;
	const char* path = base::json_text ( args, "property", "" );

	if ( !path [ 0 ] ) {
		if ( now.editing != 0 )
			return true;

		error.add ( "no expression is open; give a layer and property, or click a property's name in the inspector" );

		return false;
	}

	comp::composition* in = actions::args_comp ( args, error );
	comp::layer* on = in ? actions::args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	const comp::property* which = comp::layer_property ( *on, path );

	if ( !which ) {
		error.add ( "the layer has no property '" ).add ( path ).add ( "'" );

		return false;
	}

	uint64_t id = workbench::inspector_property_id ( *on, path );

	comp::project_now.active = in->id;
	comp::project_now.selected = on->id;

	if ( now.editing != id ) {
		now.editing = id;
		now.note = base::text ( );
		field_set ( now.draft, which->expression.get ( ) );
	}

	stage_now.focus = stage_id ( "expression", id );

	return true;
}

bool studio::expression_insert ( const base::json& args, base::json& result, base::writer& error ) {
	const char* text = base::json_text ( args, "text", "" );
	const char* item = base::json_text ( args, "item", "" );

	if ( !text [ 0 ] && !item [ 0 ] ) {
		error.add ( "give the text to insert, or an item from expression_language" );

		return false;
	}

	if ( item [ 0 ] ) {
		int32_t found = anim::language_item_find ( base::json_text ( args, "group", "" ), item );

		if ( found < 0 ) {
			error.add ( "the expression language has no item '" ).add ( item ).add ( "'" );

			return false;
		}

		text = anim::language_items [ found ].insert;
	}

	if ( !expression_editor_open ( args, error ) )
		return false;

	workbench::inspector_insert ( text );
	base::json_put ( result, "expression", field_get ( workbench::inspector_now.draft ) );

	return true;
}

bool studio::expression_language_menu ( const base::json& args, base::json& result, base::writer& error ) {
	const char* group = base::json_text ( args, "group", "" );
	int32_t chosen = group [ 0 ] ? anim::language_group_find ( group ) : -1;

	if ( group [ 0 ] && chosen < 0 ) {
		error.add ( "there is no group '" ).add ( group ).add ( "'" );

		return false;
	}

	if ( !expression_editor_open ( args, error ) )
		return false;

	workbench::inspector_state& now = workbench::inspector_now;
	uint64_t field = stage_id ( "expression", now.editing );
	draw::rect anchor = now.language_field == field ? now.language_anchor : draw::rect { px ( 400.0f ), px ( 200.0f ), px ( 24.0f ), px ( 24.0f ) };

	workbench::inspector_language_open ( field, anchor );

	if ( chosen >= 0 ) {
		popup_now.group = chosen;
		popup_now.group_y = anchor.y + anchor.h + px ( 8.0f ) + px ( 28.0f ) * static_cast < float > ( chosen );
	}

	base::json_put ( result, "groups", static_cast < double > ( popup_now.groups.count ( ) ) );
	base::json_put ( result, "items", static_cast < double > ( popup_now.items.count ( ) ) );

	return true;
}

bool studio::expression_error_show ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = actions::args_comp ( args, error );

	if ( !in )
		return false;

	const anim::expression_fault* first = nullptr;
	const comp::layer* owner = nullptr;
	int32_t count = workbench::viewer_fault_count ( *in, first, owner );
	int32_t index = static_cast < int32_t > ( base::json_number ( args, "index", static_cast < double > ( workbench::viewer_now.fault_index + 1 ) ) ) - 1;

	if ( count == 0 ) {
		error.add ( "the composition has no expression errors" );

		return false;
	}

	if ( index < 0 || index >= count ) {
		error.add ( "there are " ).number ( count ).add ( " expression errors; give an index from 1 to " ).number ( count );

		return false;
	}

	workbench::viewer_fault_reveal ( *in, index );

	const anim::expression_fault* shown = workbench::viewer_fault_at ( *in, index, owner );

	base::json_put ( result, "index", static_cast < double > ( index + 1 ) );
	base::json_put ( result, "count", static_cast < double > ( count ) );
	base::json_put ( result, "layer", owner ? owner->name.get ( ) : "" );
	base::json_put ( result, "property", shown ? shown->property.get ( ) : "" );
	base::json_put ( result, "error", shown ? shown->message.get ( ) : "" );

	return true;
}

void studio::expression_actions_add ( ) {
	actions::with_text ( actions::registry_add ( "expression_language", "Expression language", "Animation", "Lists the expression language menu: every group, such as Property or Text Style, with the text each item inserts and a working example.", expression_language_list, false ), "group", false, "Only this group, such as Interpolation or Path Property" );

	actions::action& insert = actions::registry_add ( "expression_insert", "Insert into expression", "Animation", "Inserts text, or an item from the expression language menu, at the cursor of the inspector's open expression editor; opens the editor on a property first when one is given.", expression_insert, false );

	actions::with_text ( insert, "text", false, "The text to insert" );
	actions::with_text ( insert, "item", false, "An item from expression_language, such as wiggle(freq, amp, octaves = 1, amp_mult = 0.5, t = time)" );
	actions::with_text ( insert, "group", false, "The item's group when the same text is in two groups" );
	actions::with_text ( insert, "comp", false, "Composition name; the open one when left out" );
	actions::with_text ( insert, "layer", false, "Layer name or number; the selected layer when left out" );
	actions::with_text ( insert, "property", false, "Property whose expression editor to open, such as opacity" );

	actions::action& menu = actions::registry_add ( "expression_language_menu", "Expression language menu", "Animation", "Opens the expression language menu beside the inspector's expression editor, with every group of functions and properties to insert.", expression_language_menu, false );

	actions::with_text ( menu, "group", false, "A group to open, such as Property" );
	actions::with_text ( menu, "comp", false, "Composition name; the open one when left out" );
	actions::with_text ( menu, "layer", false, "Layer name or number; the selected layer when left out" );
	actions::with_text ( menu, "property", false, "Property whose expression editor to open first" );

	actions::action& show = actions::registry_add ( "expression_error_show", "Show expression error", "Animation", "Goes to an expression error from the viewer's error bar: picks it in the bar, selects its layer and opens its expression in the inspector with the message under it.", expression_error_show, false );

	actions::with_text ( show, "comp", false, "Composition name; the open one when left out" );
	actions::with_number ( show, "index", false, "Which error, from 1; the one the error bar shows when left out" );
}