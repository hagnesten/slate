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

bool workbench::scripts_run ( ) {
	scripts_start ( );

	int32_t which = base::clamp ( scripts_now.language, 0, 2 );
	studio::code_text& text = scripts_now.texts [ which ];
	const char* names [ 3 ] = { "script.ssc", "script.py", "script.js" };
	const char* file = scripts_now.paths [ which ].empty ( ) ? names [ which ] : scripts_now.paths [ which ].get ( );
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
	float run_wide = studio::button_width ( "Run", draw::icon::PLAY );
	float open_wide = studio::button_width ( "Open" );
	float save_wide = has_save ? studio::button_width ( "Save" ) : 0.0f;
	float tabs_wide = studio::tabs_width ( scripts_language_names, 3 );
	float buttons_wide = run_wide + gap + open_wide + ( has_save ? save_wide + gap : 0.0f );
	bool stacked = tabs_wide + gap + buttons_wide > body.w - gap * 2.0f;
	draw::rect bar = studio::cut_top ( body, tall * ( stacked ? 2.0f : 1.0f ) + gap * ( stacked ? 3.0f : 2.0f ) );
	draw::rect tabs_row { bar.x + gap, bar.y + gap, bar.w - gap * 2.0f, tall };
	draw::rect inside { tabs_row.x, stacked ? tabs_row.y + tall + gap : tabs_row.y, tabs_row.w, tall };
	draw::rect run_area { inside.x + inside.w - run_wide, inside.y, run_wide, tall };
	draw::rect save_area { run_area.x - gap - save_wide, inside.y, save_wide, tall };
	draw::rect open_area { ( has_save ? save_area.x : run_area.x ) - gap - open_wide, inside.y, open_wide, tall };
	bool wants_run = false;

	if ( tabs_wide <= tabs_row.w ) {
		int32_t picked = studio::tabs ( studio::stage_id ( "language", id ), draw::rect { tabs_row.x, tabs_row.y, tabs_wide, tall }, scripts_language_names, 3, which );

		if ( picked != which ) {
			scripts_now.language = picked;
			which = picked;
		}
	}

	if ( studio::button ( studio::stage_id ( "open", id ), open_area, "Open" ) )
		scripts_open ( );

	if ( has_save && studio::button ( studio::stage_id ( "save", id ), save_area, "Save" ) )
		scripts_save ( );

	if ( studio::button ( studio::stage_id ( "run", id ), run_area, "Run", studio::button_kind::PRIMARY, draw::icon::PLAY ) )
		wants_run = true;

	studio::divider_across ( body.x, body.y, body.w );

	float output_tall = base::round ( base::clamp ( body.h * 0.32f, studio::px ( 72.0f ), studio::px ( 280.0f ) ) );
	draw::rect lower = studio::cut_bottom ( body, output_tall );
	draw::rect editor { body.x + gap, body.y + gap, body.w - gap * 2.0f, body.h - gap * 2.0f };

	if ( editor.w > studio::px ( 40.0f ) && editor.h > studio::px ( 24.0f ) )
		studio::code_edit ( studio::stage_id ( "scripts_editor" ), editor, scripts_now.texts [ which ] );

	if ( studio::stage_key ( host::key::ENTER, true ) && ( studio::stage_now.focus == studio::stage_id ( "scripts_editor" ) || studio::stage_over ( area ) ) )
		wants_run = true;

	studio::divider_across ( lower.x, lower.y, lower.w );

	draw::rect caption = studio::cut_top ( lower, tall );
	base::writer status;

	if ( scripts_now.ran ) {
		status.add ( scripts_now.failed ? "Stopped with an error after " : "Ran " ).number ( scripts_now.steps ).add ( scripts_now.steps == 1 ? " step in " : " steps in " ).fixed ( scripts_now.seconds * 1000.0, 1 ).add ( " ms" );
	}

	studio::label ( draw::rect { caption.x + gap * 1.5f, caption.y, caption.w * 0.4f, caption.h }, "OUTPUT", draw::type_role::CAPTION, studio::ink ( studio::tone::INK_SOFT ) );
	studio::label ( draw::rect { caption.x, caption.y, caption.w - gap * 1.5f, caption.h }, status.size ( ) ? status.get ( ) : "", draw::type_role::NUMBERS, studio::ink ( scripts_now.failed ? studio::tone::RECORD : studio::tone::INK_FAINT ), studio::align::RIGHT );
	scripts_output ( lower );

	if ( wants_run )
		scripts_run ( );
}