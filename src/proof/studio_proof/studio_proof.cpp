#include "proof/studio_proof/studio_proof.h"
#include "studio/motion/motion.h"
#include "studio/theme/theme.h"
#include "studio/audit/audit.h"
#include "studio/stage/stage.h"
#include "studio/frame/frame.h"
#include "studio/finder/finder.h"
#include "studio/menus/menus.h"
#include "studio/command/command.h"
#include "studio/widgets/field/field.h"
#include "proof/workbench_proof/workbench_proof.h"
#include "workbench/views/info_view/info_view.h"
#include "workbench/views/shortcut_view/shortcut_view.h"
#include "studio/keymap/keymap.h"
#include "studio/shortcut_actions/shortcut_actions.h"
#include "proof/matte_proof/matte_proof.h"
#include "actions/registry/registry.h"
#include "host/files/files.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "base/strings/strings.h"
#include "draw/surface/surface.h"
#include "base/math/math.h"
#include "base/memory/memory.h"

bool proof::motion_lands_exactly ( ) {
	studio::motion_state kept = studio::motion_shared;
	studio::motion_value slide;
	draw::surface moved;
	draw::surface rest;
	float last = 0.0f;
	bool rising = true;

	studio::motion_shared.level = studio::motion_level::FULL;
	studio::motion_begin ( 10.0 );
	studio::motion_snap ( slide, 12.0f );
	studio::motion_aim ( slide, 187.0f, studio::motion_normal );
	last = slide.now;

	for ( int32_t frame = 1; frame <= 40; frame++ ) {
		studio::motion_begin ( 10.0 + frame / 120.0 );

		float now = studio::motion_read ( slide );

		if ( now < last )
			rising = false;

		last = now;
	}

	bool settled = !slide.moving && !studio::motion_busy ( ) && last == 187.0f;

	draw::surface_size ( moved, 240, 32 );
	draw::surface_size ( rest, 240, 32 );
	draw::clear ( moved, draw::from_hex ( 0x101010 ) );
	draw::clear ( rest, draw::from_hex ( 0x101010 ) );
	draw::fill_round ( moved, draw::rect { last, 4.0f, 40.0f, 24.0f }, 4.0f, draw::from_hex ( 0xE6C34A ) );
	draw::fill_round ( rest, draw::rect { 187.0f, 4.0f, 40.0f, 24.0f }, 4.0f, draw::from_hex ( 0xE6C34A ) );

	bool same = base::same ( moved.pixels.data ( ), rest.pixels.data ( ), 240 * 32 * 4 );

	studio::motion_shared = kept;

	return settled && rising && same;
}

bool proof::motion_can_be_interrupted ( ) {
	studio::motion_state kept = studio::motion_shared;
	studio::motion_value fade;

	studio::motion_shared.level = studio::motion_level::FULL;
	studio::motion_begin ( 0.0 );
	studio::motion_aim ( fade, 1.0f, studio::motion_slow );
	studio::motion_begin ( 0.1 );

	float middle = studio::motion_read ( fade );

	studio::motion_aim ( fade, 0.0f, studio::motion_slow );

	bool from_here = fade.from == middle && middle > 0.0f && middle < 1.0f;

	studio::motion_begin ( 0.11 );

	float after = studio::motion_read ( fade );
	bool no_jump = base::absolute ( after - middle ) < 0.2f && after <= middle;

	studio::motion_begin ( 1.0 );

	bool landed = studio::motion_read ( fade ) == 0.0f && !fade.moving;

	studio::motion_shared = kept;

	return from_here && no_jump && landed;
}

bool proof::motion_levels_shorten_or_skip ( ) {
	studio::motion_state kept = studio::motion_shared;
	studio::motion_value value;

	studio::motion_shared.level = studio::motion_level::OFF;
	studio::motion_begin ( 0.0 );
	studio::motion_aim ( value, 50.0f );

	bool skipped = !value.moving && value.now == 50.0f;

	studio::motion_shared.level = studio::motion_level::REDUCED;
	studio::motion_aim ( value, 0.0f, studio::motion_slow );

	bool shortened = value.moving && value.seconds == studio::motion_quick;

	studio::motion_shared.level = studio::motion_level::FULL;

	bool bounded = studio::motion_length ( 5.0f ) == studio::motion_slow && studio::motion_length ( 0.001f ) == studio::motion_quick;
	bool eased = studio::ease_at ( studio::motion_ease::OUT, 0.0f ) == 0.0f && studio::ease_at ( studio::motion_ease::OUT, 1.0f ) == 1.0f && studio::ease_at ( studio::motion_ease::IN_OUT, 0.5f ) == 0.5f && studio::ease_at ( studio::motion_ease::IN_OUT, 1.0f ) == 1.0f;

	studio::motion_shared = kept;

	return skipped && shortened && bounded && eased;
}

bool proof::theme_tones_keep_contrast ( ) {
	bool kept = studio::theme_now.dark;
	bool good = true;

	for ( int32_t pass = 0; pass < 2; pass++ ) {
		studio::theme_set ( pass == 0 );

		draw::color ink = studio::ink ( studio::tone::INK );
		draw::color panel = studio::ink ( studio::tone::PANEL );
		draw::color soft = studio::ink ( studio::tone::INK_SOFT );
		float ink_light = ink.r * 0.2126f + ink.g * 0.7152f + ink.b * 0.0722f;
		float panel_light = panel.r * 0.2126f + panel.g * 0.7152f + panel.b * 0.0722f;
		float soft_light = soft.r * 0.2126f + soft.g * 0.7152f + soft.b * 0.0722f;

		if ( base::absolute ( ink_light - panel_light ) < 0.6f || base::absolute ( soft_light - panel_light ) < 0.25f )
			good = false;

		if ( studio::ink ( studio::tone::LINE, 0.5f ).a != 0.5f )
			good = false;
	}

	studio::theme_set ( kept );

	return good;
}

bool proof::spacing_audit_finds_nothing ( ) {
	base::writer report;
	int32_t found = studio::audit_all ( report );

	if ( found != 0 )
		host::print ( report.size ( ) ? report.get ( ) : "the spacing audit found problems\n" );

	return found == 0;
}

void proof::key_frame ( draw::surface& page, host::key code, uint32_t letter, bool ctrl, bool shift, double time ) {
	studio::pointer nowhere;

	studio::stage_feed ( code, letter, ctrl, shift );
	studio::stage_begin ( page, nowhere, time );
	studio::frame_draw ( );
	studio::stage_end ( );
}

bool proof::fields_edit_text ( ) {
	studio::field_text text;

	studio::stage_forget ( );
	studio::field_set ( text, "caf\xC3\xA9" );
	studio::stage_feed ( host::key::NONE, '!' );
	studio::stage_feed ( host::key::LEFT, 0 );
	studio::stage_feed ( host::key::LEFT, 0 );
	studio::stage_feed ( host::key::BACKSPACE, 0 );
	studio::field_type ( text );

	bool cut = base::equal ( studio::field_get ( text ), "ca\xC3\xA9!" ) && text.caret == 2;

	studio::stage_feed ( host::key::NONE, 0x20AC );
	studio::stage_feed ( host::key::END, 0 );
	studio::stage_feed ( host::key::BACKSPACE, 0 );
	studio::stage_feed ( host::key::HOME, 0 );
	studio::stage_feed ( host::key::REMOVE, 0 );
	studio::field_type ( text );

	bool edited = base::equal ( studio::field_get ( text ), "a\xE2\x82\xAC\xC3\xA9" ) && text.caret == 0;

	studio::stage_forget ( );

	return cut && edited;
}

bool proof::finder_finds_and_runs ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;
	const char* typed = "solid";
	const char* line = "comp_create name=Typed width=320 height=200";

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::finder_close ( );
	studio::menus_now.open = -1;
	draw::surface_size ( page, 1440, 900 );
	actions::script_run ( "comp_create name=Main", out );
	key_frame ( page, host::key::F, 0, true, false, 0.0 );

	bool opened = studio::finder_now.open;

	for ( int32_t i = 0; typed [ i ]; i++ )
		key_frame ( page, host::key::NONE, static_cast < uint32_t > ( typed [ i ] ), false, false, 0.1 + i * 0.01 );

	pointer_click ( page, 200.0f, 502.0f, 0.3 );

	bool blocked = comp::project_now.comps.count ( ) == 1 && !studio::finder_now.open;

	key_frame ( page, host::key::F, 0, true, false, 0.31 );

	for ( int32_t i = 0; typed [ i ]; i++ )
		key_frame ( page, host::key::NONE, static_cast < uint32_t > ( typed [ i ] ), false, false, 0.32 + i * 0.01 );

	key_frame ( page, host::key::ENTER, 0, false, false, 0.4 );

	comp::composition* main = comp::project_find ( "Main" );
	bool ran = main && main->layers.count ( ) == 1 && !studio::finder_now.open && studio::command_now.message.is ( "New solid" );

	key_frame ( page, host::key::F, 0, true, false, 0.5 );

	for ( int32_t i = 0; line [ i ]; i++ )
		key_frame ( page, host::key::NONE, static_cast < uint32_t > ( line [ i ] ), false, false, 0.6 + i * 0.001 );

	key_frame ( page, host::key::ENTER, 0, false, false, 0.7 );

	comp::composition* made = comp::project_find ( "Typed" );
	bool commanded = made && made->width == 320 && !studio::finder_now.open;

	key_frame ( page, host::key::F, 0, true, false, 0.8 );
	key_frame ( page, host::key::NONE, 'z', false, false, 0.81 );
	key_frame ( page, host::key::NONE, 'q', false, false, 0.82 );
	key_frame ( page, host::key::ENTER, 0, false, false, 0.83 );

	bool nothing = studio::finder_now.open;

	key_frame ( page, host::key::ESCAPE, 0, false, false, 0.9 );

	bool closed = !studio::finder_now.open;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;

	return opened && blocked && ran && commanded && nothing && closed;
}

bool proof::menus_run_actions ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::finder_close ( );
	studio::menus_now.open = -1;
	draw::surface_size ( page, 1440, 900 );
	pointer_frame ( page, 700.0f, 700.0f, false, false, false, 0.0 );
	pointer_click ( page, 176.0f, 20.0f, 0.1 );

	bool opened = studio::menus_now.open >= 0 && base::equal ( studio::menus_now.names [ studio::menus_now.open ], "Composition" );

	pointer_frame ( page, 240.0f, 20.0f, false, false, false, 0.2 );

	bool followed = studio::menus_now.open >= 0 && base::equal ( studio::menus_now.names [ studio::menus_now.open ], "Layer" );

	pointer_frame ( page, 176.0f, 20.0f, false, false, false, 0.3 );
	pointer_frame ( page, 200.0f, 56.0f, false, false, false, 0.5 );
	pointer_click ( page, 200.0f, 56.0f, 0.6 );

	bool created = comp::project_now.comps.count ( ) == 1 && studio::menus_now.open < 0;

	pointer_click ( page, 176.0f, 20.0f, 0.7 );
	pointer_click ( page, 900.0f, 700.0f, 0.8 );

	bool dismissed = studio::menus_now.open < 0 && comp::project_now.comps.count ( ) == 1;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;

	return opened && followed && created && dismissed;
}

bool proof::shortcuts_reach_actions ( ) {
	studio::frame_state kept = studio::frame_now;
	bool dark = studio::theme_now.dark;
	draw::surface page;
	base::writer out;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::finder_close ( );
	studio::menus_now.open = -1;
	draw::surface_size ( page, 1440, 900 );
	key_frame ( page, host::key::N, 0, true, false, 0.0 );
	key_frame ( page, host::key::Y, 0, true, false, 0.1 );
	key_frame ( page, host::key::D, 0, true, false, 0.2 );

	comp::composition* open = comp::project_comp ( comp::project_now.active );
	bool built = open && open->layers.count ( ) == 2;

	key_frame ( page, host::key::REMOVE, 0, false, false, 0.3 );

	bool removed = open && open->layers.count ( ) == 1;

	key_frame ( page, host::key::Z, 0, true, false, 0.4 );
	open = comp::project_comp ( comp::project_now.active );

	bool undone = open && open->layers.count ( ) == 2;

	key_frame ( page, host::key::Z, 0, true, true, 0.5 );
	open = comp::project_comp ( comp::project_now.active );

	bool redone = open && open->layers.count ( ) == 1;

	key_frame ( page, host::key::T, 0, true, false, 0.6 );

	bool themed = studio::theme_now.dark != dark;
	studio::shortcut parsed = studio::shortcut_parse ( "Ctrl+Shift+Z" );
	bool read = parsed.known && parsed.ctrl && parsed.shift && parsed.code == host::key::Z && !studio::shortcut_parse ( "Hyper+Q" ).known && studio::shortcut_parse ( "Delete" ).code == host::key::REMOVE;

	studio::theme_set ( dark );
	comp::project_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;

	return built && removed && undone && redone && themed && read;
}

bool proof::round_shapes_cover_whole_pixels ( ) {
	draw::surface page;

	draw::surface_size ( page, 64, 64 );
	draw::clear ( page, draw::from_hex ( 0x000000 ) );
	draw::fill_round ( page, draw::rect { 8.0f, 8.0f, 48.0f, 48.0f }, 6.0f, draw::from_hex ( 0xFFFFFF ) );

	uint32_t corner = page.pixels [ 8 * 64 + 8 ] & 0xFF;
	uint32_t edge = page.pixels [ 8 * 64 + 32 ] & 0xFF;
	uint32_t middle = page.pixels [ 32 * 64 + 32 ] & 0xFF;
	uint32_t outside = page.pixels [ 7 * 64 + 32 ] & 0xFF;
	uint32_t mirrored = page.pixels [ 55 * 64 + 55 ] & 0xFF;

	return corner < 128 && edge == 255 && middle == 255 && outside == 0 && mirrored == corner;
}

bool proof::shortcuts_change_save_and_fire ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	draw::surface page;
	base::writer out;
	base::writer folder;
	base::writer file;
	base::list < uint8_t > saved;
	double time = 0.0;

	temp_path ( "slate_proof_keymap", folder );
	host::make_folder ( folder.get ( ) );
	file.add ( folder.get ( ) ).add ( "/shortcuts.json" );
	host::remove_file ( file.get ( ) );
	studio::keymap_open ( folder.get ( ) );
	comp::project_reset ( );

	bool moved = actions::script_run ( "shortcut_set action=comp_create keys=ctrl+shift+k", out ) == 0 && base::equal ( studio::shortcut_action ( "comp_create" )->keys, "Ctrl+Shift+K" );
	bool refused = actions::script_run ( "shortcut_set action=comp_create keys=Ctrl+D", out ) != 0 && actions::script_run ( "shortcut_set action=comp_create keys=Ctrl+Q+Z", out ) != 0 && actions::script_run ( "shortcut_set action=nothing keys=F2", out ) != 0;

	moved = moved && actions::script_run ( "shortcut_set action=layer_split keys=Ctrl+D replace=true", out ) == 0 && base::equal ( studio::shortcut_action ( "layer_split" )->keys, "Ctrl+D" ) && !studio::shortcut_action ( "layer_duplicate" )->keys;

	bool stored = host::read_file ( file.get ( ), saved ) && saved.count ( ) > 10;

	actions::script_run ( "shortcut_reset", out );
	studio::keymap_open ( folder.get ( ) );

	const char* create_default = studio::keymap_default ( "comp_create" );
	bool reloaded = stored && base::equal ( studio::shortcut_action ( "comp_create" )->keys ? studio::shortcut_action ( "comp_create" )->keys : "", create_default ? create_default : "" ) && base::equal ( studio::shortcut_action ( "layer_duplicate" )->keys, "Ctrl+D" );

	actions::script_run ( "shortcut_set action=comp_create keys=Ctrl+Shift+K", out );
	studio::keymap_open ( folder.get ( ) );
	reloaded = reloaded && base::equal ( studio::shortcut_action ( "comp_create" )->keys, "Ctrl+Shift+K" );

	bool listed = false;
	base::json args;
	base::json result;
	base::writer error;

	args.kind = base::json_kind::OBJECT;
	base::json_put ( args, "changed", true );
	listed = actions::registry_call ( "shortcut_list", args, result, error ) && base::json_find ( result, "shortcuts" ) && base::json_find ( result, "shortcuts" )->items.count ( ) == 1;

	studio::stage_forget ( );
	studio::motion_shared.level = studio::motion_level::OFF;
	studio::frame_now.active = studio::workspace::EDIT;
	workbench::shortcut_view_now = workbench::shortcut_view_state { };
	draw::surface_size ( page, 1920, 1080 );
	actions::script_run ( "comp_create name=Keys width=64 height=36 duration=1\nlayer_add_solid name=Card\nlayer_select layer=Card\npanel_place slot=right panel=shortcuts\nview_workspace name=edit", out );
	studio::field_set ( workbench::shortcut_view_now.search, "Duplicate layer" );

	uint64_t id = studio::stage_id ( "shortcuts" );
	bool rebound = panel_click ( page, studio::stage_id ( "layer_duplicate", studio::stage_id ( "row", id ) ), time += 1.0 ) && workbench::shortcut_view_now.chosen.is ( "layer_duplicate" );

	rebound = rebound && panel_click ( page, studio::stage_id ( static_cast < int64_t > ( 0 ), studio::stage_id ( "do", id ) ), time += 1.0 ) && workbench::shortcut_view_now.capturing;
	key_frame ( page, static_cast < host::key > ( 118 ), 0, true, false, time += 1.0 );
	rebound = rebound && !workbench::shortcut_view_now.capturing && base::equal ( studio::shortcut_action ( "layer_duplicate" )->keys, "Ctrl+F7" );

	comp::composition* keys_comp = comp::project_find ( "Keys" );
	int32_t before = keys_comp ? keys_comp->layers.count ( ) : 0;

	key_frame ( page, static_cast < host::key > ( 118 ), 0, true, false, time += 1.0 );
	keys_comp = comp::project_find ( "Keys" );

	bool fired = keys_comp && keys_comp->layers.count ( ) == before + 1;

	if ( !moved || !refused || !stored || !reloaded || !listed || !rebound || !fired ) {
		base::writer said;

		said.add ( "shortcuts: moved " ).add ( moved ? "ok" : "no" ).add ( ", refused " ).add ( refused ? "ok" : "no" ).add ( ", stored " ).add ( stored ? "ok" : "no" ).add ( ", reloaded " ).add ( reloaded ? "ok" : "no" ).add ( ", listed " ).add ( listed ? "ok" : "no" ).add ( ", rebound " ).add ( rebound ? "ok" : "no" ).add ( ", fired " ).add ( fired ? "ok" : "no" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	actions::script_run ( "shortcut_reset", out );
	host::remove_file ( file.get ( ) );
	studio::keymap_now.open = false;
	comp::project_reset ( );
	studio::stage_forget ( );
	workbench::shortcut_view_now = workbench::shortcut_view_state { };
	studio::motion_shared = motion;
	studio::frame_now = kept;

	return moved && refused && stored && reloaded && listed && rebound && fired;
}

bool proof::info_panel_reads_the_picture ( ) {
	base::writer out;
	base::json args;
	base::json result;
	base::writer error;

	comp::project_reset ( );
	workbench::info_now = workbench::info_state { };

	bool made = actions::script_run ( "comp_create name=Info width=64 height=36 duration=1 rate=24\nlayer_add_solid name=Back color=#204080\nlayer_add_solid name=Box color=#e6c34a width=16 height=16", out ) == 0;
	bool unpinned = actions::script_run ( "info_read", out ) != 0;

	args.kind = base::json_kind::OBJECT;
	base::json_put ( args, "x", 4.0 );
	base::json_put ( args, "y", 4.0 );

	bool corner = actions::registry_call ( "info_read", args, result, error ) && base::equal ( base::json_text ( result, "color", "" ), "#204080" ) && base::equal ( base::json_text ( result, "layer", "" ), "Back" ) && base::json_flag ( result, "pinned", false );
	const base::json* bytes = base::json_find ( result, "rgba" );
	const base::json* linear = base::json_find ( result, "linear" );
	bool values = bytes && bytes->items.count ( ) == 4 && bytes->items [ 0 ].number == 32.0 && bytes->items [ 1 ].number == 64.0 && bytes->items [ 2 ].number == 128.0 && bytes->items [ 3 ].number == 255.0 && linear && linear->items.count ( ) == 4 && base::absolute ( static_cast < float > ( linear->items [ 3 ].number ) - 1.0f ) < 0.001f && linear->items [ 2 ].number > linear->items [ 0 ].number;
	bool pinned = workbench::info_now.pinned && workbench::info_now.pin_x == 4.0f;
	bool center = actions::script_run ( "info_read x=32 y=18 pin=false", out ) == 0 && workbench::info_now.pin_x == 4.0f;
	base::json again;

	center = center && actions::registry_call ( "info_read", args, again, error );
	base::json_put ( args, "x", 32.0 );
	base::json_put ( args, "y", 18.0 );
	center = center && actions::registry_call ( "info_read", args, again, error ) && base::equal ( base::json_text ( again, "color", "" ), "#e6c34a" ) && base::equal ( base::json_text ( again, "layer", "" ), "Box" );

	bool outside = actions::script_run ( "info_read x=64 y=0", out ) != 0 && actions::script_run ( "info_read x=-1 y=3", out ) != 0;
	bool follows = actions::script_run ( "layer_set layer=Box shown=false\ninfo_read x=32 y=18", out ) == 0;
	base::json hidden;

	follows = follows && actions::registry_call ( "info_read", args, hidden, error ) && base::equal ( base::json_text ( hidden, "color", "" ), "#204080" );
	comp::project_reset ( );
	workbench::info_now = workbench::info_state { };

	return made && unpinned && corner && values && pinned && center && outside && follows;
}