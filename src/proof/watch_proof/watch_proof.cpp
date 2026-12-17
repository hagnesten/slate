#include "proof/watch_proof/watch_proof.h"
#include "proof/workbench_proof/workbench_proof.h"
#include "studio/watch/watch.h"
#include "workbench/views/scopes/scopes.h"
#include "workbench/preview/preview.h"
#include "workbench/views/graph/graph.h"
#include "base/memory/memory.h"
#include "studio/frame/frame.h"
#include "studio/stage/stage.h"
#include "studio/menus/menus.h"
#include "studio/finder/finder.h"
#include "studio/command/command.h"
#include "studio/capture/capture.h"
#include "comp/project/project.h"
#include "output/queue/queue.h"
#include "output/preset/preset.h"
#include "workbench/views/thumbs/thumbs.h"
#include "proof/matte_proof/matte_proof.h"
#include "actions/script/script.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void proof::watch_call ( int32_t id, const char* name, const char* arguments ) {
	base::writer line;

	line.add ( "{\"jsonrpc\":\"2.0\",\"id\":" ).number ( id ).add ( ",\"method\":\"tools/call\",\"params\":{\"name\":\"" ).add ( name ).add ( "\",\"arguments\":" ).add ( arguments ).add ( "}}" );
	studio::watch_receive ( line.get ( ), line.size ( ) );
}

void proof::watch_frames ( draw::surface& page, double from, double to ) {
	for ( double time = from; time <= to + 0.0001; time += 0.05 )
		pointer_frame ( page, 700.0f, 300.0f, false, false, false, time );
}

bool proof::watch_off_runs_calls_at_once ( ) {
	const char* hello = "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"clientInfo\":{\"name\":\"Tester\"}}}";

	comp::project_reset ( );
	studio::watch_reset ( );
	studio::watch_receive ( hello, base::length ( hello ) );
	watch_call ( 2, "slate_comp_create", "{\"name\":\"Now\"}" );

	bool ran = comp::project_find ( "Now" ) != nullptr && studio::watch_now.waiting.empty ( ) && studio::watch_now.replies.count ( ) == 2;
	bool named = studio::watch_now.who.is ( "Tester" ) && base::find ( studio::watch_now.replies [ 0 ].get ( ), "serverInfo" ) >= 0 && base::find ( studio::watch_now.replies [ 1 ].get ( ), "\"isError\":false" ) >= 0;
	bool told = studio::watch_now.lines.count ( ) == 1 && studio::watch_now.lines [ 0 ].is ( "New composition: Now" );

	comp::project_reset ( );
	studio::watch_reset ( );

	return ran && named && told;
}

bool proof::watch_shows_each_step_in_order ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;

	comp::project_reset ( );
	studio::watch_reset ( );
	studio::stage_forget ( );
	studio::finder_close ( );
	studio::menus_now.open = -1;
	studio::frame_now.active = studio::workspace::EDIT;
	studio::watch_now.on = true;
	draw::surface_size ( page, 1440, 900 );
	pointer_frame ( page, 700.0f, 300.0f, false, false, false, 0.0 );
	watch_call ( 1, "slate_comp_create", "{\"name\":\"Seen\"}" );
	watch_call ( 2, "slate_layer_add_solid", "{\"name\":\"Card\"}" );
	watch_call ( 3, "slate_property_set", "{\"layer\":\"Card\",\"property\":\"opacity\",\"value\":\"40\"}" );

	bool held = comp::project_now.comps.empty ( ) && studio::watch_now.waiting.count ( ) == 3 && studio::watch_now.replies.empty ( );

	pointer_frame ( page, 700.0f, 300.0f, false, false, false, 0.05 );
	pointer_frame ( page, 700.0f, 300.0f, false, false, false, 0.25 );

	float mid_x = studio::watch_now.x;
	bool moving = studio::watch_now.phase == 1 && comp::project_now.comps.empty ( ) && mid_x < 720.0f && mid_x > 100.0f;

	watch_frames ( page, 0.3, 0.9 );

	bool first = comp::project_now.comps.count ( ) == 1 && studio::watch_now.replies.count ( ) == 1 && studio::watch_now.x < 400.0f;
	comp::composition* seen = comp::project_find ( "Seen" );
	bool not_yet = seen && seen->layers.empty ( );

	watch_frames ( page, 0.95, 4.0 );
	seen = comp::project_find ( "Seen" );

	float opacity [ 4 ] = { };

	if ( seen && seen->layers.count ( ) == 1 )
		comp::property_at ( *comp::layer_property ( seen->layers [ 0 ], "opacity" ), 0.0, opacity );

	bool finished = seen && seen->layers.count ( ) == 1 && opacity [ 0 ] == 40.0f && studio::watch_now.waiting.empty ( ) && studio::watch_now.replies.count ( ) == 3 && studio::watch_now.phase == 0;
	bool ordered = finished && base::find ( studio::watch_now.replies [ 0 ].get ( ), "\"id\":1" ) >= 0 && base::find ( studio::watch_now.replies [ 2 ].get ( ), "\"id\":3" ) >= 0;
	bool at_property = studio::watch_now.x > 1100.0f;

	watch_frames ( page, 4.05, 6.0 );

	draw::surface rest;
	bool calm = !studio::motion_busy ( );

	studio::stage_forget ( );
	studio::watch_now.lit = -10.0;

	for ( int32_t i = 0; i < 3; i++ )
		pointer_frame ( page, 700.0f, 300.0f, false, false, false, 10.0 + i );

	for ( int32_t i = 0; i < 3; i++ )
		studio::capture_draw ( rest, 1440, 900, 20.0 + i );

	bool landed = base::same ( page.pixels.data ( ), rest.pixels.data ( ), 1440 * 900 * 4 );

	comp::project_reset ( );
	studio::watch_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;

	return held && moving && first && not_yet && finished && ordered && at_property && calm && landed;
}

bool proof::watch_pace_pause_and_stop ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;

	comp::project_reset ( );
	studio::watch_reset ( );
	studio::stage_forget ( );
	studio::frame_now.active = studio::workspace::EDIT;
	studio::watch_now.on = true;
	studio::watch_now.pace = 2;
	draw::surface_size ( page, 1440, 900 );
	pointer_frame ( page, 700.0f, 300.0f, false, false, false, 0.0 );
	watch_call ( 1, "slate_comp_create", "{\"name\":\"A\"}" );
	watch_frames ( page, 0.05, 0.35 );

	bool fast = comp::project_now.comps.count ( ) == 1;

	studio::watch_now.pace = 0;
	watch_frames ( page, 0.4, 1.0 );
	watch_call ( 2, "slate_comp_create", "{\"name\":\"B\"}" );
	watch_frames ( page, 1.05, 1.6 );

	bool slow = comp::project_now.comps.count ( ) == 1;

	studio::watch_now.paused = true;
	watch_frames ( page, 1.65, 5.0 );

	bool paused = comp::project_now.comps.count ( ) == 1 && studio::watch_now.waiting.count ( ) == 1;

	studio::watch_now.paused = false;
	watch_frames ( page, 5.05, 7.0 );

	bool resumed = comp::project_now.comps.count ( ) == 2;

	watch_call ( 3, "slate_comp_create", "{\"name\":\"C\"}" );
	pointer_frame ( page, 700.0f, 300.0f, false, false, false, 7.05 );
	pointer_click ( page, 1400.0f, 860.0f, 7.1 );

	bool stopped = studio::watch_now.stopped;

	watch_frames ( page, 7.2, 8.0 );
	watch_call ( 4, "slate_comp_create", "{\"name\":\"D\"}" );

	bool refused = comp::project_now.comps.count ( ) == 2 && studio::watch_now.waiting.empty ( ) && base::find ( studio::watch_now.replies [ studio::watch_now.replies.count ( ) - 1 ].get ( ), "has stopped the agent" ) >= 0 && base::find ( studio::watch_now.replies [ studio::watch_now.replies.count ( ) - 2 ].get ( ), "\"id\":3" ) >= 0;

	pointer_click ( page, 1400.0f, 860.0f, 8.1 );
	watch_call ( 5, "slate_comp_create", "{\"name\":\"E\"}" );
	studio::watch_now.pace = 2;
	watch_frames ( page, 8.2, 9.0 );

	bool allowed = !studio::watch_now.stopped && comp::project_find ( "E" ) != nullptr;

	comp::project_reset ( );
	studio::watch_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;

	return fast && slow && paused && resumed && stopped && refused && allowed;
}

bool proof::watch_follows_and_narrates ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;
	base::writer words;
	base::json args;

	comp::project_reset ( );
	output::queue_reset ( );
	studio::watch_reset ( );
	studio::stage_forget ( );
	studio::frame_now.active = studio::workspace::EDIT;
	studio::watch_now.on = true;
	studio::watch_now.pace = 2;
	draw::surface_size ( page, 1440, 900 );
	actions::script_run ( "comp_create name=F\nlayer_add_solid name=One\nlayer_add_solid name=Two", out );
	pointer_frame ( page, 700.0f, 300.0f, false, false, false, 0.0 );
	watch_call ( 1, "slate_key_add", "{\"layer\":\"One\",\"property\":\"rotation\",\"time\":1,\"value\":\"45\"}" );
	watch_frames ( page, 0.05, 0.6 );

	comp::composition* f = comp::project_find ( "F" );
	bool selected = f && comp::project_now.selected == comp::composition_find ( *f, "One" )->id;

	watch_call ( 2, "slate_render_add", "{\"path\":\"x.gif\"}" );
	watch_frames ( page, 0.65, 1.3 );

	bool delivered = studio::frame_now.active == studio::workspace::DELIVER && output::queue_now.jobs.count ( ) == 1;

	watch_call ( 3, "slate_layer_set", "{\"layer\":\"Two\",\"shown\":false}" );
	watch_frames ( page, 1.35, 2.0 );

	bool returned = studio::frame_now.active == studio::workspace::EDIT;

	watch_call ( 4, "slate_layer_remove", "{\"layer\":\"Ghost\"}" );
	watch_frames ( page, 2.05, 2.8 );

	bool narrated = studio::watch_now.lines.count ( ) == 4 && studio::watch_now.lines [ 0 ].is ( "Add keyframe: layer One, property rotation, value 45" ) && studio::watch_now.lines [ 1 ].is ( "Add to render queue: path x.gif" ) && studio::watch_now.lines [ 3 ].is ( "Delete layer: layer Ghost (refused)" );

	base::json_put ( args, "text", "Hello" );
	base::json_put ( args, "size", 90.0 );
	studio::watch_words ( "slate_layer_add_text", args, words );

	bool worded = base::equal ( words.get ( ), "New text: Hello" );

	comp::project_reset ( );
	output::queue_reset ( );
	studio::watch_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;

	return selected && delivered && returned && narrated && worded;
}

bool proof::shelves_add_effects_and_templates ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;

	comp::project_reset ( );
	studio::watch_reset ( );
	studio::stage_forget ( );
	studio::finder_close ( );
	studio::menus_now.open = -1;
	studio::frame_now.active = studio::workspace::MOTION;
	draw::surface_size ( page, 1440, 900 );
	actions::script_run ( "comp_create name=Shelf width=320 height=200\nlayer_add_solid name=Card", out );
	watch_frames ( page, 0.0, 1.0 );

	draw::rect first_effect;

	if ( studio::stage_find ( studio::stage_id ( static_cast < int64_t > ( 0 ), studio::stage_id ( "effects_shelf" ) ), first_effect ) )
		pointer_click ( page, first_effect.x + first_effect.w * 0.5f, first_effect.y + first_effect.h * 0.5f, 1.5 );

	watch_frames ( page, 1.6, 2.0 );

	comp::composition* shelf = comp::project_find ( "Shelf" );
	bool added = shelf && shelf->layers.count ( ) == 1 && shelf->layers [ 0 ].effects.count ( ) == 1 && shelf->layers [ 0 ].effects [ 0 ].kind.is ( "gaussian_blur" );

	studio::frame_now.active = studio::workspace::TEXT;
	watch_frames ( page, 2.1, 3.0 );
	pointer_click ( page, 150.0f, 114.0f, 3.5 );
	watch_frames ( page, 3.6, 4.0 );

	const comp::composition* made = comp::project_find ( "Lower third" );
	bool built = made && made->layers.count ( ) == 3 && comp::project_now.active == made->id;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;

	return added && built;
}

bool proof::scopes_and_mixer_read_the_frame ( ) {
	studio::frame_state kept = studio::frame_now;
	bool drafts = workbench::preview_now.drafts;
	draw::surface page;
	draw::surface again;
	base::writer out;

	workbench::preview_now.drafts = false;
	comp::project_reset ( );
	studio::watch_reset ( );
	studio::stage_forget ( );
	studio::finder_close ( );
	studio::menus_now.open = -1;
	actions::script_run ( "comp_create name=Half width=200 height=100\ncomp_set background=#000000\nlayer_add_solid name=White color=#ffffff width=100 height=100\nproperty_set property=position value=50,50\nscope_read", out );

	bool told = base::find ( out.get ( ), "\"average\":0.5" ) >= 0 && base::find ( out.get ( ), "\"brightest\":1" ) >= 0 && base::find ( out.get ( ), "\"black_share\":0.5" ) >= 0 && base::find ( out.get ( ), "\"clipped_share\":0.5" ) >= 0;

	studio::frame_now.active = studio::workspace::COLOR;
	draw::surface_size ( page, 1440, 900 );
	watch_frames ( page, 0.0, 1.0 );

	const workbench::scope_reading& seen = workbench::scopes_now.reading;
	bool measured = seen.samples > 1000 && base::absolute ( seen.average - 0.5f ) < 0.02f && seen.red [ workbench::scope_bins - 1 ] > seen.samples / 3 && seen.blue [ 0 ] > seen.samples / 3 && seen.wave [ workbench::scope_levels - 1 ] > 0 && seen.wave [ ( workbench::scope_columns - 1 ) * workbench::scope_levels ] > 0;

	studio::frame_now.active = studio::workspace::AUDIO;
	watch_frames ( page, 1.1, 2.0 );
	draw::surface_size ( again, 1440, 900 );
	again.pixels = page.pixels;
	watch_frames ( page, 2.1, 2.2 );

	bool steady = base::same ( page.pixels.data ( ), again.pixels.data ( ), 1440 * 900 * 4 );

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;
	workbench::preview_now.drafts = drafts;

	return told && measured && steady;
}

bool proof::scopes_show_parade_and_vectors ( ) {
	studio::frame_state kept = studio::frame_now;
	workbench::scope_mode mode = workbench::scopes_now.mode;
	draw::surface page;
	base::writer out;
	base::writer picked;

	comp::project_reset ( );
	studio::watch_reset ( );
	studio::stage_forget ( );
	studio::finder_close ( );
	studio::menus_now.open = -1;
	actions::script_run ( "comp_create name=Red width=200 height=100\ncomp_set background=#000000\nlayer_add_solid name=Red color=#ff0000 width=200 height=100\nscope_read", out );

	bool told = base::find ( out.get ( ), "\"red_average\":1," ) >= 0 && base::find ( out.get ( ), "\"black_share\":0," ) >= 0 && base::find ( out.get ( ), "\"green_average\":0," ) >= 0 && base::find ( out.get ( ), "\"saturation_peak\":1.02" ) >= 0 && base::find ( out.get ( ), "\"hue\":102" ) >= 0;
	actions::script_run ( "scope_view scope=sideways", picked );

	bool refused = base::find ( picked.get ( ), "scope must be" ) >= 0;

	picked.clear ( );
	actions::script_run ( "scope_view scope=vectorscope", picked );

	bool chose = refused && workbench::scopes_now.mode == workbench::scope_mode::VECTOR && base::find ( picked.get ( ), "Vectorscope" ) >= 0;

	studio::frame_now.active = studio::workspace::COLOR;
	draw::surface_size ( page, 1440, 900 );
	watch_frames ( page, 0.0, 1.0 );

	const workbench::scope_reading& seen = workbench::scopes_now.reading;
	int32_t red_x = static_cast < int32_t > ( ( -0.1146f + 0.5f ) * static_cast < float > ( workbench::scope_vector ) );
	int32_t red_y = static_cast < int32_t > ( ( 0.5f - 0.5f ) * static_cast < float > ( workbench::scope_vector ) );
	bool vectors = seen.vector [ red_y * workbench::scope_vector + red_x ] > seen.samples * 9 / 10;
	bool parade = seen.parade [ 0 ] [ workbench::scope_levels - 1 ] > 0 && seen.parade [ 1 ] [ 0 ] > 0 && seen.parade [ 1 ] [ workbench::scope_levels - 1 ] == 0;

	workbench::scopes_now.mode = workbench::scope_mode::PARADE;
	watch_frames ( page, 1.1, 2.0 );
	comp::project_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;
	workbench::scopes_now.mode = mode;

	return told && chose && vectors && parade;
}

bool proof::character_panel_sets_type ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;

	comp::project_reset ( );
	studio::watch_reset ( );
	studio::stage_forget ( );
	studio::finder_close ( );
	studio::menus_now.open = -1;
	studio::frame_now.active = studio::workspace::TEXT;
	draw::surface_size ( page, 1440, 900 );
	actions::script_run ( "template_apply name=quote_card title=Cut\nlayer_select layer=Quote", out );
	watch_frames ( page, 0.0, 1.0 );

	comp::composition* card = comp::project_find ( "Quote card" );
	comp::layer* quote = card ? comp::composition_find ( *card, "Quote" ) : nullptr;
	bool began = quote && quote->align.is ( "left" ) && !quote->bold;

	uint64_t id = quote ? studio::stage_id ( static_cast < int64_t > ( quote->id ), studio::stage_id ( "character" ) ) : 0;
	draw::rect spot;

	if ( studio::stage_find ( studio::stage_id ( "center", id ), spot ) )
		pointer_click ( page, spot.x + spot.w * 0.5f, spot.y + spot.h * 0.5f, 1.5 );

	watch_frames ( page, 1.6, 2.0 );
	quote = card ? comp::composition_find ( *card, "Quote" ) : nullptr;

	bool centered = quote && quote->align.is ( "center" );

	if ( studio::stage_find ( studio::stage_id ( "bold", id ), spot ) )
		pointer_click ( page, spot.x + spot.w * 0.5f, spot.y + spot.h * 0.5f, 2.5 );
	watch_frames ( page, 2.6, 3.0 );
	quote = card ? comp::composition_find ( *card, "Quote" ) : nullptr;

	bool heavy = quote && quote->bold;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;

	return began && centered && heavy;
}

bool proof::deliver_panel_sets_output ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	draw::rect rows;
	draw::rect add;
	base::writer out;
	base::writer folder;
	base::writer script;

	temp_path ( "slate_proof_out", folder );
	comp::project_reset ( );
	output::queue_reset ( );
	output::preset_reset ( );
	studio::watch_reset ( );
	studio::stage_forget ( );
	studio::finder_close ( );
	studio::menus_now.open = -1;
	studio::frame_now.active = studio::workspace::DELIVER;
	draw::surface_size ( page, 1440, 900 );
	script.add ( "comp_create name=\"Promo cut\" width=64 height=48 rate=10 duration=0.3\nlayer_add_solid color=#ff0000\nrender_preset folder=\"" ).add ( folder.get ( ) ).add ( "\"" );

	bool refused = actions::script_run ( "comp_create name=Bare width=64 height=48\nrender_add", out ) == 1 && output::queue_now.jobs.empty ( );

	comp::project_reset ( );

	bool began = actions::script_run ( script.get ( ), out ) == 0 && output::preset_now.kind == 0 && output::preset_now.quality == 90;

	watch_frames ( page, 0.0, 1.0 );

	bool found = studio::stage_find ( studio::stage_id ( "spot_output" ), rows ) && studio::stage_find ( studio::stage_id ( "spot_queue_add" ), add ) && rows.w > 200.0f;
	float tall = 28.0f;

	pointer_click ( page, rows.x + rows.w - 40.0f, rows.y + tall * 0.5f, 1.5 );
	watch_frames ( page, 1.6, 2.0 );

	bool cycled = output::preset_now.kind == 1;

	pointer_click ( page, rows.x + rows.w - 104.0f, rows.y + tall * 1.5f, 2.5 );
	watch_frames ( page, 2.6, 3.0 );
	pointer_click ( page, rows.x + rows.w - 30.0f, rows.y + tall * 3.5f, 3.5 );
	watch_frames ( page, 3.6, 4.0 );

	bool tuned = output::preset_now.quality == 85 && output::preset_now.scale == 50;

	pointer_click ( page, rows.x + rows.w - 40.0f, rows.y + tall * 2.5f, 4.1 );
	watch_frames ( page, 4.15, 4.3 );
	pointer_click ( page, rows.x + rows.w - 40.0f, rows.y + tall * 4.5f, 4.35 );
	watch_frames ( page, 4.4, 4.45 );

	bool shaped = output::preset_now.width == 3840 && output::preset_now.height == 2160 && output::preset_now.rate > 23.9 && output::preset_now.rate < 24.0;

	pointer_click ( page, add.x + add.w * 0.5f, add.y + add.h * 0.5f, 4.5 );
	watch_frames ( page, 4.6, 5.0 );

	bool queued = shaped && output::queue_now.jobs.count ( ) == 1 && output::queue_now.jobs [ 0 ].format.is ( "mov" ) && output::queue_now.jobs [ 0 ].codec.is ( "h264" ) && output::queue_now.jobs [ 0 ].quality == 85 && output::queue_now.jobs [ 0 ].scale == 50 && output::queue_now.jobs [ 0 ].width == 3840 && output::queue_now.jobs [ 0 ].rate > 23.9 && base::find ( output::queue_now.jobs [ 0 ].path.get ( ), "slate_proof_out/Promo_cut.mov" ) > 0;

	comp::project_reset ( );
	output::queue_reset ( );
	output::preset_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;

	return refused && began && found && cycled && tuned && queued;
}

bool proof::template_thumbnails_leave_the_project_alone ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;

	comp::project_reset ( );
	studio::watch_reset ( );
	studio::stage_forget ( );
	studio::finder_close ( );
	studio::menus_now.open = -1;
	studio::frame_now.active = studio::workspace::TEXT;
	workbench::thumbs_now = workbench::thumbs_state { };
	draw::surface_size ( page, 1440, 900 );
	actions::script_run ( "comp_create name=Mine width=320 height=180\nlayer_add_solid name=Card", out );

	int32_t past = comp::history_now.past.count ( );
	uint64_t stamp = comp::project_stamp;
	uint64_t next = comp::project_now.next_id;

	pointer_frame ( page, 700.0f, 300.0f, false, false, false, 0.0 );

	bool one = workbench::thumbs_now.made.count ( ) == 1;

	watch_frames ( page, 0.05, 0.3 );

	const workbench::thumb* first = workbench::thumb_find ( "lower_third" );
	bool several = workbench::thumbs_now.made.count ( ) == 7 && first && first->picture.width == 128 && first->picture.height == 72;
	bool untouched = comp::project_now.comps.count ( ) == 1 && comp::project_now.comps [ 0 ].name.is ( "Mine" ) && comp::project_now.comps [ 0 ].layers.count ( ) == 1 && comp::history_now.past.count ( ) == past && comp::project_stamp == stamp && comp::project_now.next_id == next;
	float gold = 0.0f;

	for ( int32_t i = 0; first && i < first->picture.width * first->picture.height; i++ )
		gold = base::most ( gold, first->picture.rgba [ i * 4 ] - first->picture.rgba [ i * 4 + 2 ] );

	workbench::thumbs_now.eager = true;
	pointer_frame ( page, 700.0f, 300.0f, false, false, false, 0.4 );
	workbench::thumbs_now.eager = false;

	bool filled = workbench::thumbs_now.made.count ( ) >= 9 && comp::project_now.comps.count ( ) == 1 && comp::history_now.past.count ( ) == past;

	workbench::thumbs_now = workbench::thumbs_state { };
	comp::project_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;

	return one && several && untouched && gold > 0.3f && filled;
}

bool proof::graph_editor_drags_keys ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	draw::rect body;
	base::writer out;

	comp::project_reset ( );
	studio::watch_reset ( );
	studio::stage_forget ( );
	studio::finder_close ( );
	studio::menus_now.open = -1;
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1440, 900 );
	actions::script_run ( "comp_create name=Curve width=320 height=200 rate=10 duration=4\nlayer_add_solid name=Card\nkey_add property=opacity time=1 value=20\nkey_add property=opacity time=3 value=80\nview_graph on=true", out );
	watch_frames ( page, 0.0, 1.0 );

	bool found = workbench::graph_now.on && studio::stage_find ( studio::stage_id ( "spot_graph" ), body ) && body.w > 400.0f;
	float per_second = ( body.w - 24.0f ) / 4.0f;
	float from_x = base::round ( body.x + per_second );
	float from_y = base::round ( body.y + body.h - 12.0f );
	float to_x = body.x + per_second * 2.0f;
	float to_y = body.y + body.h * 0.5f;

	pointer_frame ( page, from_x, from_y, false, false, false, 1.1 );
	pointer_frame ( page, from_x, from_y, true, true, false, 1.2 );
	pointer_frame ( page, ( from_x + to_x ) * 0.5f, ( from_y + to_y ) * 0.5f, true, false, false, 1.3 );
	pointer_frame ( page, to_x, to_y, true, false, false, 1.4 );
	pointer_frame ( page, to_x, to_y, false, false, true, 1.5 );

	comp::composition* curve = comp::project_find ( "Curve" );
	const comp::property* fade = curve ? comp::layer_property ( curve->layers [ 0 ], "opacity" ) : nullptr;
	bool moved = found && fade && fade->keys.count ( ) == 2 && fade->keys [ 0 ].time == 2.0 && base::absolute ( fade->keys [ 0 ].value [ 0 ] - 50.0f ) < 2.0f && fade->keys [ 1 ].time == 3.0;

	actions::script_run ( "edit_undo", out );
	curve = comp::project_find ( "Curve" );
	fade = curve ? comp::layer_property ( curve->layers [ 0 ], "opacity" ) : nullptr;

	bool undone = fade && fade->keys [ 0 ].time == 1.0 && fade->keys [ 0 ].value [ 0 ] == 20.0f;

	actions::script_run ( "view_graph on=false", out );

	bool closed = !workbench::graph_now.on;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;

	return moved && undone && closed;
}

bool proof::watch_controls_belong_to_the_person ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;

	comp::project_reset ( );
	studio::watch_reset ( );
	studio::stage_forget ( );
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1440, 900 );

	bool off_first = !studio::watch_now.on;

	actions::script_run ( "view_watch", out );

	bool turned_on = studio::watch_now.on;

	watch_call ( 1, "slate_view_watch", "{\"on\":false}" );
	watch_call ( 2, "slate_view_watch", "{\"stopped\":false,\"pace\":\"fast\"}" );

	bool protected_from_tools = studio::watch_now.on && studio::watch_now.pace == 1 && studio::watch_now.replies.count ( ) == 2 && base::find ( studio::watch_now.replies [ 0 ].get ( ), "controlled by the person" ) >= 0 && studio::watch_now.waiting.empty ( );

	pointer_frame ( page, 700.0f, 300.0f, false, false, false, 0.0 );
	pointer_frame ( page, 700.0f, 300.0f, false, false, false, 0.5 );

	draw::rect bin;
	bool strip = studio::stage_find ( studio::stage_id ( static_cast < int64_t > ( studio::view_kind::BIN ), studio::stage_id ( "spot_view" ) ), bin ) && bin.y + bin.h <= 844.0f;
	int32_t refused = actions::script_run ( "view_watch pace=warp", out );
	int32_t fine = actions::script_run ( "view_watch pace=slow\nview_watch paused=true\nview_watch on=false", out );
	bool set = fine == 0 && refused == 1 && studio::watch_now.pace == 0 && studio::watch_now.paused && !studio::watch_now.on;

	comp::project_reset ( );
	studio::watch_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;

	return off_first && turned_on && protected_from_tools && strip && set;
}