#include "workbench/views/character/character.h"
#include "workbench/views/inspector/inspector.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "studio/finder/finder.h"
#include "studio/command/command.h"
#include "studio/widgets/scroller/scroller.h"
#include "studio/audit/audit.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void workbench::character_set ( const comp::layer& on, const char* key, const char* text, bool flag, bool as_flag ) {
	base::json args;
	base::json result;
	base::writer error;
	base::writer layer_key;

	layer_key.add ( "id:" ).number ( static_cast < int64_t > ( on.id ) );
	base::json_put ( args, "layer", layer_key.get ( ) );

	if ( as_flag )
		base::json_put ( args, key, flag );
	else
		base::json_put ( args, key, text );

	actions::registry_call ( "layer_set", args, result, error );
}

workbench::character_state workbench::character_now;

void workbench::character_paragraph ( const comp::layer& on, const char* key, double value, const char* text ) {
	base::json args;
	base::writer layer_key;

	layer_key.add ( "id:" ).number ( static_cast < int64_t > ( on.id ) );
	args.kind = base::json_kind::OBJECT;
	base::json_put ( args, "layer", layer_key.get ( ) );

	if ( text )
		base::json_put ( args, key, text );
	else
		base::json_put ( args, key, value );

	studio::command_run ( "text_paragraph", args );
}

void workbench::character_view ( draw::rect area ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	comp::layer* chosen = open ? comp::composition_layer ( *open, comp::project_now.selected ) : nullptr;
	draw::rect body = studio::pane ( area, "Character", chosen && chosen->kind == comp::layer_kind::TEXT ? chosen->name.get ( ) : nullptr, draw::icon::CHARACTER );

	if ( !chosen || chosen->kind != comp::layer_kind::TEXT ) {
		studio::pane_hint ( body, "Character", open ? "Select a text layer" : "Opens with a composition" );

		return;
	}

	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	float room = studio::px ( 2000.0f );

	if ( studio::stage_over ( body ) && studio::stage_now.mouse.wheel != 0.0f )
		character_now.scroll -= studio::stage_now.mouse.wheel * studio::px ( 28.0f ) * 3.0f;

	character_now.scroll = base::round ( base::clamp ( character_now.scroll, 0.0f, base::most ( character_now.used - body.h, 0.0f ) ) );
	target.clip = draw::overlap ( kept, body );

	draw::rect inner { body.x, body.y - character_now.scroll, body.w, room };

	studio::audit_now.loose = character_now.used > body.h;
	character_body ( *open, *chosen, inner );
	studio::audit_now.loose = false;
	character_now.used = room - inner.h;
	target.clip = kept;
	studio::scroll_bar ( studio::stage_id ( "character_scroll" ), body, character_now.used, character_now.scroll, studio::scroll_way::DOWN );
}

void workbench::character_body ( comp::composition& open_comp, comp::layer& chosen_layer, draw::rect& body ) {
	comp::composition* open = &open_comp;
	comp::layer* chosen = &chosen_layer;
	float tall = studio::px ( 28.0f );
	const char* const sides [ 3 ] = { "left", "center", "right" };
	const char* const side_titles [ 3 ] = { "Left", "Center", "Right" };
	const char* const settings [ 6 ] = { "font_size", "tracking", "leading", "fill", "stroke", "stroke_width" };
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( chosen->id ), studio::stage_id ( "character" ) );
	base::writer words;

	for ( int32_t i = 0; chosen->words.get ( ) [ i ] && i < 20; i++ )
		words.letter ( chosen->words.get ( ) [ i ] == '\n' ? ' ' : chosen->words.get ( ) [ i ] );

	inspector_caption ( studio::cut_top ( body, tall ), "Words" );
	inspector_choice ( studio::stage_id ( "words", id ), studio::cut_top ( body, tall ), words.get ( ), "Edit", "layer_set text=" );
	studio::cut_top ( body, studio::px ( 8.0f ) );
	studio::divider_across ( body.x, body.y, body.w );
	inspector_caption ( studio::cut_top ( body, tall ), "Type" );

	base::writer face;

	face.add ( chosen->font.empty ( ) ? "System" : chosen->font.get ( ) );

	if ( !chosen->font_style.empty ( ) )
		face.add ( " " ).add ( chosen->font_style.get ( ) );

	inspector_choice ( studio::stage_id ( "font", id ), studio::cut_top ( body, tall ), "Font", face.get ( ), "text_font family=" );

	for ( const char* name : settings ) {
		comp::property* found = comp::layer_property ( *chosen, name );

		if ( found && body.h >= tall )
			inspector_property ( *open, *chosen, *found, name, studio::cut_top ( body, tall ) );
	}

	float gap = studio::px ( 4.0f );
	float wide = base::floor ( ( body.w - studio::px ( 24.0f ) - gap * 2.0f ) / 3.0f );

	studio::cut_top ( body, studio::px ( 4.0f ) );

	draw::rect weight = studio::cut_top ( body, tall );
	float half = base::floor ( ( body.w - studio::px ( 24.0f ) - gap ) / 2.0f );
	draw::rect bold { weight.x + studio::px ( 12.0f ), weight.y + studio::px ( 2.0f ), half, weight.h - studio::px ( 4.0f ) };
	draw::rect under { weight.x + weight.w - studio::px ( 12.0f ) - half, bold.y, half, bold.h };

	studio::stage_mark ( studio::stage_id ( "bold", id ), bold );
	studio::stage_mark ( studio::stage_id ( "underline", id ), under );

	if ( studio::button ( studio::stage_id ( "bold", id ), bold, "Bold", chosen->bold ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) ) {
		character_set ( *chosen, "bold", "", !chosen->bold, true );

		return;
	}

	if ( studio::button ( studio::stage_id ( "underline", id ), under, "Underline", chosen->underline ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) ) {
		character_set ( *chosen, "underline", "", !chosen->underline, true );

		return;
	}

	studio::cut_top ( body, studio::px ( 8.0f ) );
	studio::divider_across ( body.x, body.y, body.w );
	inspector_caption ( studio::cut_top ( body, tall ), "Paragraph" );

	draw::rect row = studio::cut_top ( body, tall );

	for ( int32_t i = 0; i < 3; i++ ) {
		draw::rect box { row.x + studio::px ( 12.0f ) + ( wide + gap ) * static_cast < float > ( i ), row.y + studio::px ( 2.0f ), wide, row.h - studio::px ( 4.0f ) };

		studio::stage_mark ( studio::stage_id ( sides [ i ], id ), box );

		if ( studio::button ( studio::stage_id ( sides [ i ], id ), box, side_titles [ i ], chosen->align.is ( sides [ i ] ) ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) ) {
			character_set ( *chosen, "align", sides [ i ], false, false );

			return;
		}
	}

	studio::cut_top ( body, studio::px ( 4.0f ) );

	const char* const justify [ 4 ] = { "justify_left", "justify_center", "justify_right", "justify_all" };
	const char* const justify_titles [ 4 ] = { "Justify L", "Justify C", "Justify R", "Justify all" };
	draw::rect spread = studio::cut_top ( body, tall );
	float quarter = base::floor ( ( spread.w - studio::px ( 24.0f ) - gap * 3.0f ) / 4.0f );

	for ( int32_t i = 0; i < 4; i++ ) {
		draw::rect box { spread.x + studio::px ( 12.0f ) + ( quarter + gap ) * static_cast < float > ( i ), spread.y + studio::px ( 2.0f ), quarter, spread.h - studio::px ( 4.0f ) };
		uint64_t button_id = studio::stage_id ( justify [ i ], id );

		studio::stage_mark ( button_id, box );

		if ( studio::button ( button_id, box, justify_titles [ i ], chosen->align.is ( justify [ i ] ) ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) ) {
			character_paragraph ( *chosen, "align", 0.0, justify [ i ] );

			return;
		}
	}

	studio::cut_top ( body, studio::px ( 4.0f ) );

	const char* const spacing [ 5 ] = { "indent_left", "indent_right", "indent_first", "space_before", "space_after" };
	const char* const spacing_titles [ 5 ] = { "Indent left", "Indent right", "First line", "Space before", "Space after" };

	for ( int32_t i = 0; i < 5 && body.h >= tall * 3.0f; i++ ) {
		draw::rect line = studio::cut_top ( body, tall );
		float button_wide = studio::px ( 28.0f );
		draw::rect plus { line.x + line.w - studio::px ( 12.0f ) - button_wide, line.y + studio::px ( 2.0f ), button_wide, tall - studio::px ( 4.0f ) };
		draw::rect minus { plus.x - button_wide - studio::px ( 64.0f ), plus.y, button_wide, plus.h };
		uint64_t row_id = studio::stage_id ( spacing [ i ], id );
		base::writer shown;

		shown.number ( static_cast < int64_t > ( chosen->paragraph [ i ] ) ).add ( " px" );
		studio::label ( draw::rect { line.x + studio::px ( 12.0f ), line.y, minus.x - line.x - studio::px ( 16.0f ), line.h }, spacing_titles [ i ], draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );
		studio::label ( draw::rect { minus.x + button_wide, line.y, studio::px ( 64.0f ), line.h }, shown.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK ), studio::align::CENTER );
		studio::stage_mark ( studio::stage_id ( "minus", row_id ), minus );
		studio::stage_mark ( studio::stage_id ( "plus", row_id ), plus );

		if ( studio::button ( studio::stage_id ( "minus", row_id ), minus, "-", studio::button_kind::PLAIN ) ) {
			character_paragraph ( *chosen, spacing [ i ], static_cast < double > ( chosen->paragraph [ i ] ) - 10.0, nullptr );

			return;
		}

		if ( studio::button ( studio::stage_id ( "plus", row_id ), plus, "+", studio::button_kind::PLAIN ) ) {
			character_paragraph ( *chosen, spacing [ i ], static_cast < double > ( chosen->paragraph [ i ] ) + 10.0, nullptr );

			return;
		}
	}


	studio::cut_top ( body, studio::px ( 4.0f ) );

	if ( body.h < tall * 2.0f )
		return;

	base::writer box;
	const char* unit = chosen->range_unit.is ( "words" ) ? "Words" : chosen->range_unit.is ( "lines" ) ? "Lines" : "Letters";

	if ( chosen->box_width > 0.0f )
		box.number ( static_cast < int64_t > ( chosen->box_width ) ).add ( " x " ).number ( static_cast < int64_t > ( chosen->box_height ) );
	else
		box.add ( "Point text" );

	inspector_choice ( studio::stage_id ( "box", id ), studio::cut_top ( body, tall ), "Box", box.get ( ), "text_box width= height=" );
	inspector_choice ( studio::stage_id ( "unit", id ), studio::cut_top ( body, tall ), "Selector", unit, "text_range unit=" );
}