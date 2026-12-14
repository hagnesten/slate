#include "proof/scripts_proof/scripts_proof.h"
#include "workbench/views/scripts/scripts.h"
#include "actions/script/script.h"
#include "comp/project/project.h"
#include "studio/stage/stage.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool proof::code_is ( studio::code_text& text, const char* expected, const char* step ) {
	bool same = base::equal ( studio::code_get ( text ), expected );

	if ( !same ) {
		base::writer said;

		said.add ( "code editor, " ).add ( step ).add ( ": expected\n" ).add ( expected ).add ( "\ngot\n" ).add ( studio::code_get ( text ) ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	return same;
}

bool proof::code_editor_edits_text ( ) {
	studio::code_text text;
	bool ok = true;

	studio::stage_now.keys.clear ( );
	studio::code_set ( text, "fn f() {" );
	text.caret = studio::code_size ( text );
	text.anchor = text.caret;
	studio::stage_feed ( host::key::ENTER, 0 );
	studio::stage_feed ( host::key::NONE, 'x' );
	studio::code_type ( text, 10 );
	ok = code_is ( text, "fn f() {\n\tx", "Enter after a brace indents" ) && ok;

	studio::stage_now.keys.clear ( );
	studio::stage_feed ( host::key::ENTER, 0 );
	studio::stage_feed ( host::key::NONE, 'y' );
	studio::code_type ( text, 10 );
	ok = code_is ( text, "fn f() {\n\tx\n\ty", "Enter keeps the indent" ) && ok;

	studio::stage_now.keys.clear ( );
	studio::stage_feed ( host::key::Z, 0, true );
	studio::stage_feed ( host::key::Z, 0, true );
	studio::code_type ( text, 10 );
	ok = code_is ( text, "fn f() {\n\tx", "Ctrl+Z undoes typing" ) && ok;

	studio::stage_now.keys.clear ( );
	studio::stage_feed ( host::key::Y, 0, true );
	studio::code_type ( text, 10 );
	ok = code_is ( text, "fn f() {\n\tx\n\t", "Ctrl+Y redoes" ) && ok;

	studio::code_set ( text, "a\nb\nc" );
	text.anchor = 0;
	text.caret = studio::code_size ( text );
	studio::stage_now.keys.clear ( );
	studio::stage_feed ( host::key::TAB, 0 );
	studio::code_type ( text, 10 );
	ok = code_is ( text, "\ta\n\tb\n\tc", "Tab indents every chosen line" ) && ok;

	studio::stage_now.keys.clear ( );
	studio::stage_feed ( host::key::TAB, 0, false, true );
	studio::code_type ( text, 10 );
	ok = code_is ( text, "a\nb\nc", "Shift+Tab takes the indent back out" ) && ok;

	studio::code_set ( text, "one two\nthree" );
	text.caret = 0;
	text.anchor = 0;
	text.language = 1;
	studio::stage_now.keys.clear ( );
	studio::stage_feed ( host::key::END, 0 );
	studio::stage_feed ( host::key::DOWN, 0 );
	studio::stage_feed ( host::key::LEFT, 0, true, true );
	studio::code_type ( text, 10 );
	ok = ok && text.caret == 8 && text.anchor == 13;
	studio::stage_now.keys.clear ( );
	studio::stage_feed ( host::key::BACKSPACE, 0 );
	studio::stage_feed ( host::key::UP, 0 );
	studio::stage_feed ( host::key::HOME, 0 );
	studio::stage_feed ( host::key::REMOVE, 0, true );
	studio::code_type ( text, 10 );
	ok = code_is ( text, "two\n", "word moves and deletes" ) && ok;

	studio::code_set ( text, "xéy" );
	text.caret = 3;
	text.anchor = 3;
	studio::stage_now.keys.clear ( );
	studio::stage_feed ( host::key::BACKSPACE, 0 );
	studio::code_type ( text, 10 );
	ok = code_is ( text, "xy", "Backspace removes a whole letter" ) && ok;

	base::list < studio::code_paint > paints;
	bool open_note = false;
	const char* line = "if x == 3: print('hi', 4.5) # note";

	studio::code_paint_line ( line, base::length ( line ), 1, open_note, paints );
	ok = ok && paints [ 0 ] == studio::code_paint::WORD && paints [ 3 ] == studio::code_paint::PLAIN && paints [ 8 ] == studio::code_paint::NUMBER && paints [ 17 ] == studio::code_paint::TEXT && paints [ 23 ] == studio::code_paint::NUMBER && paints [ 29 ] == studio::code_paint::NOTE && paints [ 11 ] == studio::code_paint::PLAIN;

	const char* opened = "let a = 1 /* starts";
	const char* closed = "ends */ let b";

	open_note = false;
	studio::code_paint_line ( opened, base::length ( opened ), 2, open_note, paints );
	ok = ok && open_note && paints [ 0 ] == studio::code_paint::WORD && paints [ 12 ] == studio::code_paint::NOTE;
	studio::code_paint_line ( closed, base::length ( closed ), 2, open_note, paints );
	ok = ok && !open_note && paints [ 0 ] == studio::code_paint::NOTE && paints [ 8 ] == studio::code_paint::WORD;
	studio::stage_now.keys.clear ( );

	return ok;
}

bool proof::scripts_panel_runs_scripts ( ) {
	base::writer out;
	bool ok = true;

	comp::project_reset ( );
	workbench::scripts_now = workbench::scripts_state ( );

	ok = actions::script_run ( "scripts_set language=ssc text=print(6*7)", out ) == 0 && ok;
	ok = actions::script_run ( "scripts_run", out ) == 0 && ok;
	ok = ok && !workbench::scripts_now.failed && base::equal ( workbench::scripts_now.output.get ( ), "42\n" );

	int32_t steps_before = comp::history_now.past.count ( );

	studio::code_set ( workbench::scripts_now.texts [ 2 ], "const comp = app.project.items.addComp('Panel', 320, 180, 1, 2, 10);\ncomp.layers.addSolid([1, 0, 0], 'Red');\nnull.x;" );
	ok = actions::script_run ( "scripts_run language=javascript", out ) == 0 && ok;
	ok = ok && workbench::scripts_now.failed && workbench::scripts_now.texts [ 2 ].marked == 3 && base::find ( workbench::scripts_now.output.get ( ), "script.js:3:6: TypeError" ) >= 0;
	ok = ok && comp::project_find ( "Panel" ) && comp::history_now.past.count ( ) == steps_before + 1;

	base::list < uint8_t > probe;

	if ( host::read_file ( "docs/scripting/examples/titles.py", probe ) ) {
		ok = actions::script_run ( "scripts_set path=docs/scripting/examples/titles.py", out ) == 0 && ok;
		ok = ok && workbench::scripts_now.language == 1 && workbench::scripts_now.paths [ 1 ].is ( "docs/scripting/examples/titles.py" );
		ok = actions::script_run ( "scripts_run", out ) == 0 && ok;
		ok = ok && !workbench::scripts_now.failed && base::equal ( workbench::scripts_now.output.get ( ), "made 3 titles\n" );
	}

	ok = actions::script_run ( "scripts_set language=cobol", out ) == 1 && ok;
	ok = ok && workbench::scripts_error_line ( "a.py:12:3: NameError", "a.py" ) == 12 && workbench::scripts_error_line ( "b.py:1:1: x", "a.py" ) == 0;

	workbench::scripts_now = workbench::scripts_state ( );
	comp::project_reset ( );

	if ( !ok )
		host::print ( out.size ( ) ? out.get ( ) : "scripts panel failed\n" );

	return ok;
}