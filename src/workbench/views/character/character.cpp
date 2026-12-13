#include "workbench/views/character/character.h"
#include "workbench/views/inspector/inspector.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "studio/finder/finder.h"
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

void workbench::character_view ( draw::rect area ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	comp::layer* chosen = open ? comp::composition_layer ( *open, comp::project_now.selected ) : nullptr;
	draw::rect body = studio::pane ( area, "Character", chosen && chosen->kind == comp::layer_kind::TEXT ? chosen->name.get ( ) : nullptr, draw::icon::CHARACTER );
	float tall = studio::px ( 28.0f );
	const char* const sides [ 3 ] = { "left", "center", "right" };
	const char* const side_titles [ 3 ] = { "Left", "Center", "Right" };
	const char* const settings [ 6 ] = { "font_size", "tracking", "leading", "fill", "stroke", "stroke_width" };

	if ( !chosen || chosen->kind != comp::layer_kind::TEXT ) {
		studio::pane_hint ( body, "Character", open ? "Select a text layer" : "Opens with a composition" );

		return;
	}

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

	studio::cut_top ( body, studio::px ( 8.0f ) );
	studio::divider_across ( body.x, body.y, body.w );

	if ( body.h < tall * 3.0f + studio::px ( 16.0f ) )
		return;

	inspector_caption ( studio::cut_top ( body, tall ), "Paragraph" );

	draw::rect row = studio::cut_top ( body, tall );
	float gap = studio::px ( 4.0f );
	float wide = base::floor ( ( row.w - studio::px ( 24.0f ) - gap * 2.0f ) / 3.0f );

	for ( int32_t i = 0; i < 3; i++ ) {
		draw::rect box { row.x + studio::px ( 12.0f ) + ( wide + gap ) * static_cast < float > ( i ), row.y + studio::px ( 2.0f ), wide, row.h - studio::px ( 4.0f ) };

		if ( studio::button ( studio::stage_id ( sides [ i ], id ), box, side_titles [ i ], chosen->align.is ( sides [ i ] ) ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) ) {
			character_set ( *chosen, "align", sides [ i ], false, false );

			return;
		}
	}

	studio::cut_top ( body, studio::px ( 4.0f ) );

	draw::rect weight = studio::cut_top ( body, tall );
	draw::rect bold { weight.x + studio::px ( 12.0f ), weight.y + studio::px ( 2.0f ), wide, weight.h - studio::px ( 4.0f ) };
	draw::rect under { bold.x + wide + gap, bold.y, wide, bold.h };

	if ( studio::button ( studio::stage_id ( "bold", id ), bold, "Bold", chosen->bold ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) ) {
		character_set ( *chosen, "bold", "", !chosen->bold, true );

		return;
	}

	if ( studio::button ( studio::stage_id ( "underline", id ), under, "Underline", chosen->underline ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) ) {
		character_set ( *chosen, "underline", "", !chosen->underline, true );

		return;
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