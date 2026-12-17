#include "workbench/views/scripts/scripts.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/tabs/tabs.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "host/files/files.h"
#include "host/file_pick/file_pick.h"
#include "host/window/window.h"
#include "host/clock/clock.h"
#include "draw/type/type.h"
#include "draw/icons/icons.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

workbench::scripts_state workbench::scripts_now;

const char* const workbench::scripts_language_names [ 3 ] = { "Slate Script", "Python", "JavaScript" };

const char* const workbench::scripts_starters [ 3 ] = {
	"let open = project()\n\nprint(\"compositions:\", len(open.compositions))\n\nfor (each in open.compositions) {\n\tprint(each.name, each.width, \"x\", each.height)\n}",
	"import slate\n\nopen = slate.project()\n\nprint(\"compositions:\", len(open[\"compositions\"]))\n\nfor each in open[\"compositions\"]:\n    print(each[\"name\"], each[\"width\"], \"x\", each[\"height\"])",
	"const items = app.project.numItems;\n\nconsole.log(\"compositions:\", items);\n\nfor (let i = 1; i <= items; i++) {\n  const comp = app.project.item(i);\n  console.log(comp.name, comp.width, \"x\", comp.height);\n}"
};

void workbench::scripts_start ( ) {
	if ( scripts_now.started )
		return;

	for ( int32_t i = 0; i < 3; i++ ) {
		studio::code_set ( scripts_now.texts [ i ], scripts_starters [ i ] );
		scripts_now.texts [ i ].language = i;
	}

	scripts_now.started = true;
}

int32_t workbench::scripts_error_line ( const char* error, const char* file ) {
	int32_t at = base::find ( error, file );

	if ( at < 0 )
		return 0;

	const char* rest = error + at + base::length ( file );

	if ( *rest != ':' )
		return 0;

	int32_t line = 0;

	for ( rest++; *rest >= '0' && *rest <= '9'; rest++ )
		line = line * 10 + ( *rest - '0' );

	return line;
}

const char* workbench::scripts_file ( int32_t which ) {
	const char* names [ 3 ] = { "script.ssc", "script.py", "script.js" };

	which = base::clamp ( which, 0, 2 );

	return scripts_now.paths [ which ].empty ( ) ? names [ which ] : scripts_now.paths [ which ].get ( );
}

void workbench::scripts_debug_sync ( ) {
	script::debug_session& d = script::debug_now;
	int32_t which = base::clamp ( scripts_now.language, 0, 2 );
	studio::code_text& text = scripts_now.texts [ which ];

	scripts_now.output.clear ( );
	scripts_now.output.add ( d.output.size ( ) ? d.output.get ( ) : "" );
	scripts_now.debugging = d.active && !d.finished;
	scripts_now.steps = d.paused ? d.m.steps : d.steps;

	for ( int32_t i = 0; i < 3; i++ )
		scripts_now.texts [ i ].paused = 0;

	if ( d.paused ) {
		text.paused = d.line;
		text.marked = 0;
		text.caret = studio::code_line_place ( text, d.line - 1 );
		text.anchor = text.caret;
		text.follow = true;

		return;
	}

	if ( !d.finished )
		return;

	if ( scripts_now.output.size ( ) && scripts_now.output.get ( ) [ scripts_now.output.size ( ) - 1 ] != '\n' )
		scripts_now.output.letter ( '\n' );

	if ( !d.ok )
		scripts_now.output.add ( d.error.size ( ) ? d.error.get ( ) : "the script failed" );
	else if ( d.last.size ( ) )
		scripts_now.output.add ( d.last.get ( ) );

	scripts_now.ran = true;
	scripts_now.failed = !d.ok;
	scripts_now.output_scroll = 1.0e9f;
	text.marked = d.ok ? 0 : scripts_error_line ( d.error.size ( ) ? d.error.get ( ) : "", scripts_file ( which ) );
}

bool workbench::scripts_debug ( script::debug_mode mode ) {
	script::debug_session& d = script::debug_now;

	scripts_start ( );

	if ( d.active && d.paused && !d.finished ) {
		script::debug_resume ( mode );
		scripts_debug_sync ( );

		return true;
	}

	int32_t which = base::clamp ( scripts_now.language, 0, 2 );
	studio::code_text& text = scripts_now.texts [ which ];
	base::writer error;

	if ( !script::debug_start ( static_cast < script::language > ( which ), studio::code_get ( text ), scripts_file ( which ), text.breaks, mode, error ) ) {
		script::debug_stop ( );
		scripts_now.output.clear ( );
		scripts_now.output.add ( error.size ( ) ? error.get ( ) : "the script could not start" );
		scripts_now.failed = true;
		scripts_now.ran = true;
		scripts_now.debugging = false;
		text.marked = scripts_error_line ( scripts_now.output.get ( ), scripts_file ( which ) );

		return false;
	}

	scripts_debug_sync ( );

	return true;
}

void workbench::scripts_debug_stop ( ) {
	if ( script::debug_now.active && !script::debug_now.finished ) {
		script::debug_now.output.add ( script::debug_now.output.size ( ) ? "\n" : "" ).add ( "Debugging stopped" );
		scripts_now.output.clear ( );
		scripts_now.output.add ( script::debug_now.output.get ( ) );
	}

	script::debug_stop ( );
	scripts_now.debugging = false;

	for ( int32_t i = 0; i < 3; i++ )
		scripts_now.texts [ i ].paused = 0;
}

bool workbench::scripts_console_run ( const char* line ) {
	script::debug_session& d = script::debug_now;
	base::writer shown;

	if ( !d.active || !line || !line [ 0 ] )
		return false;

	bool fine = script::debug_eval ( line, shown );

	if ( d.output.size ( ) && d.output.get ( ) [ d.output.size ( ) - 1 ] != '\n' )
		d.output.letter ( '\n' );

	d.output.add ( "> " ).add ( line ).add ( "\n" );

	if ( shown.size ( ) )
		d.output.add ( shown.get ( ) ).add ( "\n" );

	scripts_debug_sync ( );
	scripts_now.output_scroll = 1.0e9f;

	return fine;
}

void workbench::scripts_debug_bar ( draw::rect inside, uint64_t id ) {
	const char* titles [ 5 ] = { "Continue", "Over", "Into", "Out", "Stop" };
	float gap = studio::px ( studio::gap );
	float x = inside.x + inside.w;

	for ( int32_t i = 4; i >= 0; i-- ) {
		float wide = studio::button_width ( titles [ i ], i == 0 ? draw::icon::PLAY : draw::icon::NONE );
		draw::rect cell { x - wide, inside.y, wide, inside.h };

		x -= wide + gap;

		if ( !studio::button ( studio::stage_id ( titles [ i ], id ), cell, titles [ i ], i == 0 ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN, i == 0 ? draw::icon::PLAY : draw::icon::NONE ) )
			continue;

		if ( i == 4 )
			scripts_debug_stop ( );
		else
			scripts_debug ( i == 0 ? script::debug_mode::CONTINUE : i == 1 ? script::debug_mode::OVER : i == 2 ? script::debug_mode::INTO : script::debug_mode::OUT );
	}
}

void workbench::scripts_debug_side ( draw::rect area ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	float row = studio::px ( studio::code_row );
	float pad = studio::px ( 12.0f );
	base::list < script::debug_variable > variables;
	base::list < script::debug_call > calls;

	script::debug_variables ( variables );
	script::debug_calls ( calls );
	target.clip = draw::overlap ( kept, area );

	draw::rect stack_area = studio::cut_right ( area, base::round ( area.w * 0.38f ) );
	float y = area.y + studio::px ( 4.0f );
	float names_wide = base::least ( base::round ( area.w * 0.35f ), studio::px ( 140.0f ) );

	studio::divider_down ( stack_area.x, stack_area.y, stack_area.h );
	studio::label ( draw::rect { area.x + pad, y, area.w - pad * 2.0f, row }, "VARIABLES", draw::type_role::CAPTION, studio::ink ( studio::tone::INK_SOFT ) );
	y += row + studio::px ( 2.0f );

	for ( const script::debug_variable& each : variables ) {
		if ( y + row > area.y + area.h )
			break;

		studio::label ( draw::rect { area.x + pad, y, names_wide - pad, row }, each.name.get ( ), draw::type_role::CODE, studio::ink ( each.global ? studio::tone::INK_SOFT : studio::tone::INK ) );
		studio::label ( draw::rect { area.x + names_wide + pad, y, area.w - names_wide - pad * 2.0f, row }, each.shown.get ( ), draw::type_role::CODE, studio::ink ( studio::tone::ACCENT ) );
		y += row;
	}

	if ( variables.empty ( ) )
		studio::label ( draw::rect { area.x + pad, y, area.w - pad * 2.0f, row }, script::debug_now.paused ? "Nothing in scope yet" : "Shown while the script is paused", draw::type_role::BODY, studio::ink ( studio::tone::INK_FAINT ) );

	y = stack_area.y + studio::px ( 4.0f );
	studio::label ( draw::rect { stack_area.x + pad, y, stack_area.w - pad * 2.0f, row }, "CALL STACK", draw::type_role::CAPTION, studio::ink ( studio::tone::INK_SOFT ) );
	y += row + studio::px ( 2.0f );

	for ( const script::debug_call& each : calls ) {
		base::writer line;

		if ( y + row > stack_area.y + stack_area.h )
			break;

		line.add ( each.function.get ( ) );

		if ( each.own )
			line.add ( "  line " ).number ( each.line );

		studio::label ( draw::rect { stack_area.x + pad, y, stack_area.w - pad * 2.0f, row }, line.get ( ), draw::type_role::CODE, studio::ink ( each.own ? studio::tone::INK : studio::tone::INK_FAINT ) );
		y += row;
	}

	target.clip = kept;
}

bool workbench::scripts_run ( ) {
	scripts_start ( );

	if ( script::debug_now.active )
		scripts_debug_stop ( );

	int32_t which = base::clamp ( scripts_now.language, 0, 2 );
	studio::code_text& text = scripts_now.texts [ which ];
	const char* file = scripts_file ( which );
	script::run_report report;
	double started = host::seconds_now ( );
	bool ran = script::run_source ( static_cast < script::language > ( which ), studio::code_get ( text ), file, 0, report );

	scripts_now.output.clear ( );
	scripts_now.output.add ( report.output.size ( ) ? report.output.get ( ) : "" );

	if ( !ran ) {
		if ( scripts_now.output.size ( ) && scripts_now.output.get ( ) [ scripts_now.output.size ( ) - 1 ] != '\n' )
			scripts_now.output.letter ( '\n' );

		scripts_now.output.add ( report.error.size ( ) ? report.error.get ( ) : "the script failed" );
	} else if ( report.last.size ( ) ) {
		if ( scripts_now.output.size ( ) && scripts_now.output.get ( ) [ scripts_now.output.size ( ) - 1 ] != '\n' )
			scripts_now.output.letter ( '\n' );

		scripts_now.output.add ( report.last.get ( ) );
	}

	scripts_now.failed = !ran;
	scripts_now.ran = true;
	scripts_now.steps = report.steps;
	scripts_now.seconds = host::seconds_now ( ) - started;
	scripts_now.output_scroll = ran ? 0.0f : 1.0e9f;
	text.marked = ran ? 0 : scripts_error_line ( report.error.size ( ) ? report.error.get ( ) : "", file );

	if ( text.marked > 0 ) {
		text.caret = studio::code_line_place ( text, text.marked - 1 );
		text.anchor = text.caret;
		text.follow = true;
	}

	return ran;
}

bool workbench::scripts_open ( ) {
	base::list < base::text > chosen;
	base::list < uint8_t > bytes;
	script::language which = script::language::SSC;

	if ( !host::pick_available ( ) || !host::pick_files ( host::window_now.handle, chosen ) || chosen.empty ( ) )
		return false;

	if ( !script::language_of_file ( chosen [ 0 ].get ( ), which ) || !host::read_file ( chosen [ 0 ].get ( ), bytes ) ) {
		scripts_now.output.clear ( );
		scripts_now.output.add ( chosen [ 0 ].get ( ) ).add ( ": scripts end in .ssc, .py, .js or .jsx" );
		scripts_now.failed = true;

		return false;
	}

	bytes.push ( 0 );
	scripts_start ( );
	scripts_now.language = static_cast < int32_t > ( which );
	studio::code_set ( scripts_now.texts [ scripts_now.language ], reinterpret_cast < const char* > ( bytes.data ( ) ) );
	scripts_now.texts [ scripts_now.language ].language = scripts_now.language;
	scripts_now.paths [ scripts_now.language ] = chosen [ 0 ];

	return true;
}

bool workbench::scripts_save ( ) {
	int32_t which = base::clamp ( scripts_now.language, 0, 2 );
	studio::code_text& text = scripts_now.texts [ which ];

	if ( scripts_now.paths [ which ].empty ( ) )
		return false;

	const char* all = studio::code_get ( text );

	return host::write_file ( scripts_now.paths [ which ].get ( ), all, studio::code_size ( text ) );
}

void workbench::scripts_output ( draw::rect area ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	float row = studio::px ( studio::code_row );
	const char* all = scripts_now.output.size ( ) ? scripts_now.output.get ( ) : "";
	int32_t lines = 1;
	int32_t which = base::clamp ( scripts_now.language, 0, 2 );
	studio::code_text& text = scripts_now.texts [ which ];

	for ( int32_t i = 0; all [ i ]; i++ )
		if ( all [ i ] == '\n' && all [ i + 1 ] )
			lines++;

	if ( studio::stage_over ( area ) && studio::stage_now.mouse.wheel != 0.0f )
		scripts_now.output_scroll -= studio::stage_now.mouse.wheel * row * 3.0f;

	scripts_now.output_scroll = base::round ( base::clamp ( scripts_now.output_scroll, 0.0f, base::most ( static_cast < float > ( lines ) * row - area.h + studio::px ( 8.0f ), 0.0f ) ) );
	target.clip = draw::overlap ( kept, area );

	if ( !all [ 0 ] ) {
		studio::label ( draw::rect { area.x + studio::px ( 12.0f ), area.y, area.w - studio::px ( 24.0f ), row + studio::px ( 8.0f ) }, scripts_now.ran ? "The script printed nothing" : "Press Run or Ctrl+Enter to run the script", draw::type_role::BODY, studio::ink ( studio::tone::INK_FAINT ) );
		target.clip = kept;

		return;
	}

	int32_t line = 0;
	int32_t start = 0;
	bool error_part = false;

	for ( int32_t i = 0; ; i++ ) {
		if ( all [ i ] && all [ i ] != '\n' )
			continue;

		float y = area.y + studio::px ( 4.0f ) + static_cast < float > ( line ) * row - scripts_now.output_scroll;
		base::text piece ( all + start, i - start );
		int32_t points = scripts_error_line ( piece.get ( ), scripts_now.paths [ which ].empty ( ) ? ( which == 0 ? "script.ssc" : which == 1 ? "script.py" : "script.js" ) : scripts_now.paths [ which ].get ( ) );

		error_part = error_part || ( scripts_now.failed && points > 0 );

		if ( y + row >= area.y && y <= area.y + area.h ) {
			draw::rect strip { area.x, y, area.w, row };
			uint64_t id = studio::stage_id ( static_cast < int64_t > ( line ), studio::stage_id ( "scripts_output" ) );

			if ( points > 0 ) {
				draw::fill ( target, strip, studio::ink ( studio::tone::HOVER, studio::stage_glow ( id, strip ) * 0.8f ) );

				if ( studio::stage_pressed ( id, strip ) ) {
					text.marked = points;
					text.caret = studio::code_line_place ( text, points - 1 );
					text.anchor = text.caret;
					text.follow = true;
					studio::stage_now.focus = studio::stage_id ( "scripts_editor" );
				}
			}

			draw::type_draw ( target, piece.get ( ), draw::type_role::CODE, area.x + studio::px ( 12.0f ), y + row * 0.5f, studio::ink ( error_part ? studio::tone::RECORD : studio::tone::INK_SOFT ), studio::scale_now );
		}

		if ( !all [ i ] || !all [ i + 1 ] )
			break;

		start = i + 1;
		line++;
	}

	target.clip = kept;
}

void workbench::scripts_view ( draw::rect area ) {
	scripts_start ( );

	int32_t which = base::clamp ( scripts_now.language, 0, 2 );
	const char* note = scripts_now.paths [ which ].empty ( ) ? scripts_language_names [ which ] : scripts_now.paths [ which ].get ( );
	draw::rect body = studio::pane ( area, "Scripts", note, draw::icon::SCRIPT );
	uint64_t id = studio::stage_id ( "scripts" );
	float tall = studio::px ( studio::row_default );
	float gap = studio::px ( studio::gap );
	bool has_save = !scripts_now.paths [ which ].empty ( );
	bool debugging = scripts_now.debugging && script::debug_now.active && !script::debug_now.finished;
	float run_wide = studio::button_width ( "Run", draw::icon::PLAY );
	float debug_wide = studio::button_width ( "Debug" );
	float open_wide = studio::button_width ( "Open" );
	float save_wide = has_save ? studio::button_width ( "Save" ) : 0.0f;
	float tabs_wide = studio::tabs_width ( scripts_language_names, 3 );
	float buttons_wide = run_wide + gap + debug_wide + gap + open_wide + ( has_save ? save_wide + gap : 0.0f );
	float stepping_wide = studio::button_width ( "Continue", draw::icon::PLAY ) + studio::button_width ( "Over" ) + studio::button_width ( "Into" ) + studio::button_width ( "Out" ) + studio::button_width ( "Stop" ) + gap * 4.0f;
	bool stacked = tabs_wide + gap + ( debugging ? stepping_wide : buttons_wide ) > body.w - gap * 2.0f;
	draw::rect bar = studio::cut_top ( body, tall * ( stacked ? 2.0f : 1.0f ) + gap * ( stacked ? 3.0f : 2.0f ) );
	draw::rect tabs_row { bar.x + gap, bar.y + gap, bar.w - gap * 2.0f, tall };
	draw::rect inside { tabs_row.x, stacked ? tabs_row.y + tall + gap : tabs_row.y, tabs_row.w, tall };
	draw::rect run_area { inside.x + inside.w - run_wide, inside.y, run_wide, tall };
	draw::rect debug_area { run_area.x - gap - debug_wide, inside.y, debug_wide, tall };
	draw::rect save_area { debug_area.x - gap - save_wide, inside.y, save_wide, tall };
	draw::rect open_area { ( has_save ? save_area.x : debug_area.x ) - gap - open_wide, inside.y, open_wide, tall };
	bool wants_run = false;

	if ( tabs_wide <= tabs_row.w ) {
		int32_t picked = studio::tabs ( studio::stage_id ( "language", id ), draw::rect { tabs_row.x, tabs_row.y, tabs_wide, tall }, scripts_language_names, 3, which );

		if ( picked != which ) {
			scripts_now.language = picked;
			which = picked;
		}
	}

	if ( debugging ) {
		scripts_debug_bar ( inside, id );
	} else {
		if ( studio::button ( studio::stage_id ( "open", id ), open_area, "Open" ) )
			scripts_open ( );

		if ( has_save && studio::button ( studio::stage_id ( "save", id ), save_area, "Save" ) )
			scripts_save ( );

		if ( studio::button ( studio::stage_id ( "debug", id ), debug_area, "Debug" ) )
			scripts_debug ( script::debug_now.active && !script::debug_now.finished ? script::debug_mode::CONTINUE : scripts_now.texts [ which ].breaks.empty ( ) ? script::debug_mode::INTO : script::debug_mode::CONTINUE );

		if ( studio::button ( studio::stage_id ( "run", id ), run_area, "Run", studio::button_kind::PRIMARY, draw::icon::PLAY ) )
			wants_run = true;
	}

	studio::divider_across ( body.x, body.y, body.w );

	float output_tall = base::round ( base::clamp ( body.h * ( debugging ? 0.42f : 0.32f ), studio::px ( 72.0f ), studio::px ( debugging ? 360.0f : 280.0f ) ) );
	draw::rect lower = studio::cut_bottom ( body, output_tall );
	draw::rect editor { body.x + gap, body.y + gap, body.w - gap * 2.0f, body.h - gap * 2.0f };
	studio::code_text& text = scripts_now.texts [ which ];

	text.breakable = true;

	if ( editor.w > studio::px ( 40.0f ) && editor.h > studio::px ( 24.0f ) )
		studio::code_edit ( studio::stage_id ( "scripts_editor" ), editor, text );

	if ( text.toggled > 0 ) {
		if ( script::debug_now.active )
			script::debug_break ( text.toggled, studio::code_breaks_at ( text, text.toggled ) );

		text.toggled = 0;
	}

	if ( studio::stage_key ( host::key::ENTER, true ) && ( studio::stage_now.focus == studio::stage_id ( "scripts_editor" ) || studio::stage_over ( area ) ) )
		wants_run = true;

	studio::divider_across ( lower.x, lower.y, lower.w );

	draw::rect caption = studio::cut_top ( lower, tall );
	base::writer status;

	if ( debugging ) {
		status.add ( script::debug_now.paused ? "Paused at line " : "Running" );

		if ( script::debug_now.paused )
			status.number ( script::debug_now.line ).add ( " after " ).number ( scripts_now.steps ).add ( " steps" );
	} else if ( scripts_now.ran ) {
		status.add ( scripts_now.failed ? "Stopped with an error after " : "Ran " ).number ( scripts_now.steps ).add ( scripts_now.steps == 1 ? " step in " : " steps in " ).fixed ( scripts_now.seconds * 1000.0, 1 ).add ( " ms" );
	}

	studio::label ( draw::rect { caption.x + gap * 1.5f, caption.y, caption.w * 0.4f, caption.h }, debugging ? "OUTPUT AND CONSOLE" : "OUTPUT", draw::type_role::CAPTION, studio::ink ( studio::tone::INK_SOFT ) );
	studio::label ( draw::rect { caption.x, caption.y, caption.w - gap * 1.5f, caption.h }, status.size ( ) ? status.get ( ) : "", draw::type_role::NUMBERS, studio::ink ( debugging ? studio::tone::WARN : scripts_now.failed ? studio::tone::RECORD : studio::tone::INK_FAINT ), studio::align::RIGHT );

	if ( debugging ) {
		draw::rect side = studio::cut_right ( lower, base::round ( lower.w * 0.42f ) );
		draw::rect entry = studio::cut_bottom ( lower, tall + gap * 2.0f );
		uint64_t console_id = studio::stage_id ( "scripts_console" );

		studio::divider_down ( side.x, side.y, side.h );
		scripts_debug_side ( side );
		studio::stage_mark ( console_id, entry );
		studio::field ( console_id, draw::rect { entry.x + gap, entry.y + gap, entry.w - gap * 2.0f, tall }, scripts_now.console, "Evaluate in the paused script, such as total * 2", draw::icon::NONE );

		if ( studio::stage_now.focus == console_id && studio::stage_key ( host::key::ENTER ) ) {
			base::text line ( studio::field_get ( scripts_now.console ) );

			studio::field_set ( scripts_now.console, "" );
			scripts_console_run ( line.get ( ) );
		}
	}

	scripts_output ( lower );

	if ( wants_run )
		scripts_run ( );
}