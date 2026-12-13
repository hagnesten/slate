#include "actions/template_actions/template_actions.h"
#include "actions/registry/registry.h"
#include "actions/script/script.h"
#include "actions/args/args.h"
#include "actions/control_actions/control_actions.h"
#include "templates/library/library.h"
#include "templates/custom/custom.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"

bool actions::template_list ( const base::json& args, base::json& result, base::writer& error ) {
	const char* group = base::json_text ( args, "group", "" );
	base::json& list = base::json_set ( result, "templates" );

	list.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; i < templates::design_count; i++ ) {
		const templates::design& each = templates::designs [ i ];

		if ( group [ 0 ] && !base::equal_loose ( each.group, group ) )
			continue;

		base::json& made = base::json_add ( list );

		base::json_put ( made, "name", each.name );
		base::json_put ( made, "title", each.title );
		base::json_put ( made, "group", each.group );
		base::json_put ( made, "about", each.about );
		base::json_put ( made, "own", false );
	}

	for ( const templates::custom& each : templates::custom_now.items ) {
		if ( group [ 0 ] && !base::equal_loose ( each.group.get ( ), group ) )
			continue;

		base::json& made = base::json_add ( list );

		base::json_put ( made, "name", each.name.get ( ) );
		base::json_put ( made, "title", each.title.get ( ) );
		base::json_put ( made, "group", each.group.get ( ) );
		base::json_put ( made, "about", each.about.get ( ) );
		base::json_put ( made, "own", true );
	}

	return true;
}

bool actions::template_apply_own ( const templates::custom& from, const base::json& args, base::json& result, base::writer& error ) {
	base::json body;
	comp::composition made;
	base::writer unique;

	if ( !base::json_parse ( from.body.get ( ), base::length ( from.body.get ( ) ), body ) || !comp::composition_read ( body, made ) ) {
		error.add ( "the saved template '" ).add ( from.name.get ( ) ).add ( "' could not be read" );

		return false;
	}

	unique.add ( base::json_text ( args, "comp", from.title.get ( ) ) );

	for ( int32_t copy = 2; comp::project_find ( unique.get ( ) ); copy++ ) {
		unique.clear ( );
		unique.add ( base::json_text ( args, "comp", from.title.get ( ) ) ).add ( " " ).number ( copy );
	}

	made.id = comp::project_id ( );
	made.name = base::text ( unique.get ( ) );
	made.time = made.duration * 0.5;

	for ( comp::layer& each : made.layers ) {
		uint64_t old = each.id;

		each.id = comp::project_id ( );

		for ( comp::layer& other : made.layers ) {
			if ( other.parent == old )
				other.parent = each.id;

			if ( other.matte == old )
				other.matte = each.id;
		}

		for ( comp::exposed& control : made.controls )
			if ( control.layer == old )
				control.layer = each.id;

		if ( each.kind == comp::layer_kind::TEXT && each.name.is ( "Title" ) && base::json_find ( args, "title" ) )
			each.words = base::text ( base::json_text ( args, "title", "" ) );

		if ( each.kind == comp::layer_kind::TEXT && each.name.is ( "Subtitle" ) && base::json_find ( args, "subtitle" ) )
			each.words = base::text ( base::json_text ( args, "subtitle", "" ) );
	}

	comp::project_now.comps.push ( made );
	comp::project_now.active = made.id;
	comp::project_now.selected = 0;
	base::json_put ( result, "template", from.name.get ( ) );
	base::json_put ( result, "own", true );
	describe_comp ( comp::project_now.comps.back ( ), result );

	return true;
}

bool actions::template_save ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* from = args_comp ( args, error );
	const char* title = base::json_text ( args, "title", from ? from->name.get ( ) : "" );
	base::writer name;
	base::writer text;
	base::json body;

	if ( !from )
		return false;

	if ( !templates::custom_now.open ) {
		error.add ( "there is no folder to keep templates in on this run" );

		return false;
	}

	templates::custom_slug ( title, name );

	if ( !name.get ( ) [ 0 ] || templates::library_find ( name.get ( ) ) ) {
		error.add ( "give the template a title of its own; '" ).add ( title ).add ( "' is empty or already the name of a built-in template" );

		return false;
	}

	for ( const comp::layer& each : from->layers ) {
		if ( each.kind == comp::layer_kind::FOOTAGE || each.kind == comp::layer_kind::AUDIO || each.kind == comp::layer_kind::NESTED ) {
			error.add ( "layer '" ).add ( each.name.get ( ) ).add ( "' uses footage or another composition, which a template cannot carry yet; remove it or replace it with a solid first" );

			return false;
		}
	}

	body.kind = base::json_kind::OBJECT;
	comp::composition_write ( *from, body );
	base::json_write ( body, text );
	templates::custom_remove ( name.get ( ) );

	templates::custom& made = templates::custom_now.items.emplace ( );

	made.name = base::text ( name.get ( ) );
	made.title = base::text ( title );
	made.group = base::text ( base::json_text ( args, "group", "Mine" ) );
	made.about = base::text ( base::json_text ( args, "about", "" ) );
	made.body = base::text ( text.get ( ) );

	if ( !templates::custom_store ( ) ) {
		templates::custom_remove ( name.get ( ) );
		error.add ( "could not write the templates file in " ).add ( templates::custom_now.folder.get ( ) );

		return false;
	}

	base::json_put ( result, "name", made.name.get ( ) );
	base::json_put ( result, "title", made.title.get ( ) );
	base::json_put ( result, "group", made.group.get ( ) );
	base::json_put ( result, "layers", static_cast < double > ( from->layers.count ( ) ) );

	return true;
}

bool actions::template_remove ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "name", "" );

	if ( templates::library_find ( name ) ) {
		error.add ( "'" ).add ( name ).add ( "' is built in and cannot be removed" );

		return false;
	}

	if ( !templates::custom_remove ( name ) ) {
		error.add ( "no template of your own is named '" ).add ( name ).add ( "'; template_list marks yours with own" );

		return false;
	}

	templates::custom_store ( );
	base::json_put ( result, "removed", name );

	return true;
}

bool actions::template_apply ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "name", "" );
	const templates::design* found = templates::library_find ( name );
	templates::choices with;
	base::writer unique;
	base::writer script;
	base::writer out;
	const templates::custom* own = found ? nullptr : templates::custom_find ( name );

	if ( own )
		return template_apply_own ( *own, args, result, error );

	if ( !found ) {
		error.add ( "no template '" ).add ( name ).add ( "'; template_list names them all" );

		return false;
	}

	unique.add ( base::json_text ( args, "comp", found->title ) );

	for ( int32_t copy = 2; comp::project_find ( unique.get ( ) ); copy++ ) {
		unique.clear ( );
		unique.add ( base::json_text ( args, "comp", found->title ) ).add ( " " ).number ( copy );
	}

	with.comp = unique.get ( );
	with.title = base::json_text ( args, "title", "Your title" );
	with.subtitle = base::json_text ( args, "subtitle", "A second line" );
	with.color = base::json_text ( args, "color", "#e6c34a" );
	with.background = base::json_text ( args, "background", "#14181d" );

	const char* given [ 5 ] = { with.title, with.subtitle, with.color, with.background, with.comp };

	for ( const char* each : given )
		if ( base::find ( each, "\"" ) >= 0 || base::find ( each, "\n" ) >= 0 ) {
			error.add ( "template text cannot contain quote marks or line breaks" );

			return false;
		}

	templates::library_fill ( *found, with, script );

	int32_t failed = script_run ( script.get ( ), out );
	comp::composition* made = comp::project_find ( unique.get ( ) );

	if ( failed != 0 || !made ) {
		error.add ( "the template could not be built: " ).add ( out.get ( ) );

		return false;
	}

	comp::project_now.active = made->id;
	comp::project_now.selected = 0;
	made->time = made->duration * 0.5;
	control_template ( *made, with.title, with.subtitle, with.color, with.background );
	base::json_put ( result, "template", found->name );
	base::json_put ( result, "controls", static_cast < double > ( made->controls.count ( ) ) );
	describe_comp ( *made, result );

	return true;
}

void actions::template_actions_add ( ) {
	with_text ( registry_add ( "template_list", "List templates", "File", "Lists the built-in templates with their groups and what each one makes.", template_list, false ), "group", false, "Only this group, such as Titles or Backgrounds" );

	action& apply = registry_add ( "template_apply", "New from template", "File", "Builds a new composition from a built-in template, ready to edit like any other.", template_apply, false );

	with_text ( apply, "name", true, "Template name from template_list" );
	with_text ( apply, "comp", false, "Name for the new composition" );
	with_text ( apply, "title", false, "Main words" );
	with_text ( apply, "subtitle", false, "Second line of words" );
	with_text ( apply, "color", false, "Accent color, for example #e6c34a" );
	with_text ( apply, "background", false, "Background color, for example #14181d" );

	action& save = registry_add ( "template_save", "Save as template", "File", "Keeps the open composition as a template of your own, listed beside the built-in ones in every project.", template_save, false );

	with_text ( save, "comp", false, "Composition name; the open one when left out" );
	with_text ( save, "title", false, "Name for the template; the composition's name when left out" );
	with_text ( save, "group", false, "Group to list it under, such as Transitions or Titles; Mine when left out" );
	with_text ( save, "about", false, "One line on what it makes" );
	with_text ( registry_add ( "template_remove", "Remove template", "File", "Removes a template of your own. Built-in templates stay.", template_remove, false ), "name", true, "Name or title of your template" );
}