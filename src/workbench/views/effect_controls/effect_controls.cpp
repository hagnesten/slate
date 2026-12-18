#include "workbench/views/effect_controls/effect_controls.h"
#include "workbench/views/inspector/inspector.h"
#include "studio/command/command.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/tool/tool.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "comp/project/project.h"
#include "comp/effect/effect.h"
#include "fx/catalog/catalog.h"
#include "draw/strokes/strokes.h"
#include "draw/icons/icons.h"
#include "base/json/json.h"
#include "base/math/math.h"

workbench::effect_controls_state workbench::effect_controls_now;

uint64_t workbench::effect_controls_key ( const comp::layer& on, int32_t index ) {
	return studio::stage_id ( static_cast < int64_t > ( index ), on.id );
}

bool workbench::effect_controls_is_folded ( uint64_t key ) {
	for ( uint64_t each : effect_controls_now.folded )
		if ( each == key )
			return true;

	return false;
}

void workbench::effect_controls_fold ( uint64_t key ) {
	for ( int32_t i = 0; i < effect_controls_now.folded.count ( ); i++ ) {
		if ( effect_controls_now.folded [ i ] == key ) {
			effect_controls_now.folded.remove_at ( i );

			return;
		}
	}

	effect_controls_now.folded.push ( key );
}

void workbench::effect_controls_run ( const char* action, int32_t index, const char* key, double value ) {
	base::json args;
	base::writer number;

	number.number ( index + 1 );
	args.kind = base::json_kind::OBJECT;
	base::json_put ( args, "effect", number.get ( ) );

	if ( key )
		base::json_put ( args, key, value );

	studio::command_run ( action, args );
}

bool workbench::effect_controls_header ( draw::rect row, comp::layer& on, int32_t index, const char* title, bool folded ) {
	draw::surface& target = *studio::stage_now.target;
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( index ), studio::stage_id ( "effect_controls_header" ) );
	float pad = studio::px ( 12.0f );
	float tall = studio::px ( 24.0f );
	float y = row.y + ( row.h - tall ) * 0.5f;
	const char* labels [ 4 ] = { "Up", "Down", "Reset", "Remove" };
	bool usable [ 4 ] = { index > 0, index + 1 < on.effects.count ( ), true, true };
	float right = row.x + row.w - pad;
	draw::rect buttons [ 4 ];
	float all_wide = 0.0f;

	for ( int32_t i = 0; i < 4; i++ )
		all_wide += studio::button_width ( labels [ i ] ) + studio::px ( 4.0f );

	float title_room = row.w - pad - studio::px ( 18.0f ) - studio::label_width ( title, draw::type_role::STRONG ) - studio::px ( 40.0f ) - pad;
	int32_t first = all_wide <= title_room ? 0 : 2;

	for ( int32_t i = 0; i < first; i++ ) {
		usable [ i ] = false;
		buttons [ i ] = draw::rect { };
	}

	for ( int32_t i = 3; i >= first; i-- ) {
		float wide = studio::button_width ( labels [ i ] );

		buttons [ i ] = draw::rect { right - wide, y, wide, tall };
		right -= wide + studio::px ( 4.0f );
	}

	draw::rect eye { right - studio::px ( 28.0f ), y, studio::px ( 28.0f ), tall };
	draw::rect twirl { row.x, row.y, eye.x - row.x - studio::px ( 4.0f ), row.h };
	float cx = row.x + pad + studio::px ( 5.0f );
	float cy = row.y + row.h * 0.5f;
	draw::color arrow = studio::ink ( studio::tone::INK_SOFT );

	draw::fill ( target, twirl, studio::ink ( studio::tone::HOVER, studio::stage_glow ( id, twirl ) * 0.6f ) );

	if ( folded )
		draw::triangle ( target, cx - studio::px ( 3.0f ), cy - studio::px ( 5.0f ), cx - studio::px ( 3.0f ), cy + studio::px ( 5.0f ), cx + studio::px ( 4.0f ), cy, arrow );
	else
		draw::triangle ( target, cx - studio::px ( 5.0f ), cy - studio::px ( 3.0f ), cx + studio::px ( 5.0f ), cy - studio::px ( 3.0f ), cx, cy + studio::px ( 4.0f ), arrow );

	studio::label ( draw::rect { row.x + pad + studio::px ( 18.0f ), row.y, twirl.w - pad - studio::px ( 18.0f ), row.h }, title, draw::type_role::STRONG, studio::ink ( on.effects [ index ].on ? studio::tone::INK : studio::tone::INK_FAINT ) );
	studio::stage_mark ( id, twirl );
	studio::stage_mark ( studio::stage_id ( "eye", id ), eye );

	if ( studio::tool ( studio::stage_id ( "eye", id ), eye, on.effects [ index ].on ? draw::icon::EYE : draw::icon::EYE_OFF, studio::ink ( on.effects [ index ].on ? studio::tone::INK_SOFT : studio::tone::INK_FAINT ), on.effects [ index ].on ? "Turn the effect off" : "Turn the effect on" ) ) {
		effect_controls_run ( "effect_set", index, "on", on.effects [ index ].on ? 0.0 : 1.0 );

		return true;
	}

	for ( int32_t i = 0; i < 4; i++ ) {
		uint64_t button_id = studio::stage_id ( labels [ i ], id );

		if ( !usable [ i ] ) {
			if ( i >= first )
				studio::label ( buttons [ i ], labels [ i ], draw::type_role::BODY, studio::ink ( studio::tone::INK_FAINT ), studio::align::CENTER );

			continue;
		}

		studio::stage_mark ( button_id, buttons [ i ] );

		if ( !studio::button ( button_id, buttons [ i ], labels [ i ], studio::button_kind::QUIET ) )
			continue;

		if ( i == 0 || i == 1 )
			effect_controls_run ( "effect_move", index, "to", static_cast < double > ( index + ( i == 0 ? 0 : 2 ) ) );
		else
			effect_controls_run ( i == 2 ? "effect_reset" : "effect_remove", index, nullptr, 0.0 );

		return true;
	}

	if ( studio::stage_pressed ( id, twirl ) )
		effect_controls_fold ( effect_controls_key ( on, index ) );

	return false;
}

float workbench::effect_controls_height ( const comp::layer& on, float tall ) {
	float total = 0.0f;

	for ( int32_t i = 0; i < on.effects.count ( ); i++ ) {
		total += tall + studio::px ( 8.0f );

		if ( !effect_controls_is_folded ( effect_controls_key ( on, i ) ) )
			total += tall * static_cast < float > ( on.effects [ i ].properties.count ( ) ) * 2.0f;
	}

	return total;
}

void workbench::effect_controls_view ( draw::rect area ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	comp::layer* chosen = nullptr;

	for ( int32_t i = 0; open && i < open->layers.count ( ); i++ )
		if ( open->layers [ i ].id == comp::project_now.selected )
			chosen = &open->layers [ i ];

	draw::rect body = studio::pane ( area, "Effect controls", chosen ? chosen->name.get ( ) : nullptr, draw::icon::FX );

	if ( !open || !chosen ) {
		studio::pane_hint ( body, "No layer selected", "Select a layer to see and change its effects" );

		return;
	}

	if ( chosen->effects.empty ( ) ) {
		studio::pane_hint ( body, "No effects", "Add effects from the Effects panel or with effect_add" );

		return;
	}

	float tall = studio::px ( studio::row_default );
	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	float whole = effect_controls_height ( *chosen, tall );

	if ( studio::stage_over ( body ) && studio::stage_now.mouse.wheel != 0.0f )
		effect_controls_now.scroll -= studio::stage_now.mouse.wheel * tall * 3.0f;

	effect_controls_now.scroll = base::round ( base::clamp ( effect_controls_now.scroll, 0.0f, base::most ( whole - body.h, 0.0f ) ) );
	target.clip = draw::overlap ( kept, body );

	draw::rect column { body.x, body.y - effect_controls_now.scroll, body.w, whole + tall };

	for ( int32_t i = 0; i < chosen->effects.count ( ); i++ ) {
		const fx::kind* known = fx::catalog_find ( chosen->effects [ i ].kind.get ( ) );
		bool folded = effect_controls_is_folded ( effect_controls_key ( *chosen, i ) );

		studio::cut_top ( column, studio::px ( 8.0f ) );

		if ( i > 0 )
			studio::divider_across ( column.x, column.y, column.w );

		if ( effect_controls_header ( studio::cut_top ( column, tall ), *chosen, i, known ? known->title : chosen->effects [ i ].kind.get ( ), folded ) )
			break;

		if ( folded )
			continue;

		bool joined = chosen->effects [ i ].kind.is ( "join" );

		for ( comp::property& each : chosen->effects [ i ].properties ) {
			base::writer path;

			if ( joined && !each.name.is ( "length" ) && !each.name.is ( "softness" ) )
				continue;

			path.add ( "fx" ).number ( i + 1 ).add ( "." ).add ( each.name.get ( ) );
			inspector_property ( *open, *chosen, each, path.get ( ), studio::cut_top ( column, tall ) );
			inspector_expression ( *chosen, path.get ( ), column, tall );
		}
	}

	target.clip = kept;
}