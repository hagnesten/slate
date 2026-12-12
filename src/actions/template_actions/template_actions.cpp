#include "actions/template_actions/template_actions.h"
#include "actions/registry/registry.h"
#include "actions/script/script.h"
#include "actions/args/args.h"
#include "templates/library/library.h"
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
	}

	return true;
}

bool actions::template_apply ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "name", "" );
	const templates::design* found = templates::library_find ( name );
	templates::choices with;
	base::writer unique;
	base::writer script;
	base::writer out;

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
	made->time = made->duration * 0.5;
	base::json_put ( result, "template", found->name );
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
}