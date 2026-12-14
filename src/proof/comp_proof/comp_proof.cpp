#include "proof/comp_proof/comp_proof.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "media/images/png/png.h"
#include "base/base64/base64.h"
#include "actions/registry/registry.h"
#include "actions/script/script.h"
#include "mcp/server/server.h"
#include "base/json/json.h"
#include "base/strings/strings.h"
#include "base/math/math.h"
#include "proof/matte_proof/matte_proof.h"
#include "host/files/files.h"
#include "draw/canvas/canvas.h"

bool proof::cuts_land_on_their_frames ( ) {
	base::writer script;
	base::writer out;
	bool exact = true;

	comp::project_reset ( );
	script.add ( "comp_create name=Cuts width=16 height=16 rate=60 duration=3\nlayer_add_solid name=Base color=#0000ff width=16 height=16\n" );

	for ( int32_t k = 1; k <= 24; k++ ) {
		int32_t first = k * 7;

		script.add ( "layer_add_solid name=Cut" ).number ( k ).add ( " color=#ff0000 width=16 height=16\nlayer_set layer=Cut" ).number ( k );
		script.add ( " in=" ).fixed ( static_cast < double > ( first ) / 60.0, 15 ).add ( " out=" ).fixed ( static_cast < double > ( first + 5 ) / 60.0, 15 ).add ( "\n" );
	}

	if ( actions::script_run ( script.get ( ), out ) != 0 )
		return false;

	const comp::composition* cuts = comp::project_find ( "Cuts" );

	for ( int32_t k = 1; cuts && exact && k <= 24; k++ ) {
		int32_t first = k * 7;
		const int32_t frames [ 4 ] = { first - 1, first, first + 4, first + 5 };
		const bool red [ 4 ] = { false, true, true, false };

		for ( int32_t i = 0; i < 4 && exact; i++ ) {
			draw::canvas frame;

			comp::compose_frame ( *cuts, static_cast < double > ( frames [ i ] ) / 60.0, frame );

			uint32_t pixel = draw::canvas_pixel ( frame, 8, 8 );
			bool shows_red = ( ( pixel >> 16 ) & 255 ) > 200 && ( pixel & 255 ) < 50;

			exact = shows_red == red [ i ];
		}
	}

	comp::project_reset ( );

	return cuts && exact;
}

bool proof::transparent_pictures_keep_clean_edges ( ) {
	media::picture ring;
	base::list < uint8_t > bytes;
	base::writer path;
	base::writer script;
	base::writer out;

	ring.width = 200;
	ring.height = 150;
	ring.rgba.resize ( ring.width * ring.height * 4 );

	for ( int32_t y = 0; y < ring.height; y++ ) {
		for ( int32_t x = 0; x < ring.width; x++ ) {
			float dx = ( static_cast < float > ( x ) - 100.0f ) / 75.0f;
			float dy = ( static_cast < float > ( y ) - 75.0f ) / 50.0f;
			float alpha = base::clamp ( ( 1.0f - dx * dx - dy * dy ) * 6.0f, 0.0f, 1.0f );
			uint8_t* pixel = ring.rgba.data ( ) + ( y * ring.width + x ) * 4;

			if ( x > 90 && x < 110 )
				alpha = 0.0f;

			pixel [ 0 ] = 255;
			pixel [ 1 ] = 255;
			pixel [ 2 ] = 255;
			pixel [ 3 ] = static_cast < uint8_t > ( alpha * 255.0f + 0.5f );
		}
	}

	temp_path ( "slate_proof_ring.png", path );

	if ( !media::png_write ( ring, true, bytes ) || !host::write_file ( path.get ( ), bytes.data ( ), bytes.count ( ) ) )
		return false;

	comp::project_reset ( );
	script.add ( "footage_import path=\"" ).add ( path.get ( ) ).add ( "\"\ncomp_create name=Ring width=320 height=240\nlayer_add_solid name=Back color=#2060c0\nlayer_add_footage footage=slate_proof_ring.png\nproperty_set layer=slate_proof_ring.png property=rotation value=33\nproperty_set layer=slate_proof_ring.png property=position value=150.5,122.25" );

	if ( actions::script_run ( script.get ( ), out ) != 0 )
		return false;

	const comp::composition* made = comp::project_find ( "Ring" );
	const float back [ 3 ] = { 32.0f / 255.0f, 96.0f / 255.0f, 192.0f / 255.0f };
	const char* scales [ 2 ] = { "property_set layer=slate_proof_ring.png property=scale value=63,63", "property_set layer=slate_proof_ring.png property=scale value=231,231" };
	float worst = 0.0f;
	int32_t edges = 0;

	for ( int32_t pass = 0; made && pass < 2; pass++ ) {
		draw::canvas frame;

		out.clear ( );

		if ( actions::script_run ( scales [ pass ], out ) != 0 )
			return false;

		comp::compose_frame ( *made, 0.0, frame );

		for ( int32_t y = 0; y < frame.height; y++ ) {
			for ( int32_t x = 0; x < frame.width; x++ ) {
				uint32_t pixel = draw::canvas_pixel ( frame, x, y );
				float seen [ 3 ] = { static_cast < float > ( ( pixel >> 16 ) & 255 ) / 255.0f, static_cast < float > ( ( pixel >> 8 ) & 255 ) / 255.0f, static_cast < float > ( pixel & 255 ) / 255.0f };
				float red = draw::to_linear ( back [ 0 ] );
				float cover = ( draw::to_linear ( seen [ 0 ] ) - red ) / ( 1.0f - red );

				if ( cover > 0.02f && cover < 0.98f )
					edges++;

				for ( int32_t k = 1; k < 3; k++ ) {
					float under = draw::to_linear ( back [ k ] );
					float expected = draw::to_encoded ( cover + ( 1.0f - cover ) * under ) * 255.0f;

					float off = expected - seen [ k ] * 255.0f;

					if ( off < 0.0f )
						off = -off;

					if ( off > worst )
						worst = off;
				}
			}
		}
	}

	comp::project_reset ( );
	host::remove_file ( path.get ( ) );

	return made && edges > 500 && worst < 2.5f;
}

int32_t proof::soft_pixels ( const draw::canvas& frame ) {
	int32_t soft = 0;

	for ( int32_t p = 0; p < frame.width * frame.height; p++ ) {
		float alpha = frame.rgba [ p * 4 + 3 ];

		soft += alpha > 0.02f && alpha < 0.98f ? 1 : 0;
	}

	return soft;
}

bool proof::layer_switches_change_the_picture ( ) {
	base::writer out;
	base::writer path;
	draw::canvas plain;
	draw::canvas fx_off;
	draw::canvas fx_on;

	comp::project_reset ( );

	if ( actions::script_run ( "comp_create name=Switches width=96 height=64 rate=30 duration=2\nlayer_add_solid name=Card color=#e6c34a width=40 height=30\nproperty_set layer=Card property=rotation value=17", out ) != 0 )
		return false;

	comp::composition* made = comp::project_find ( "Switches" );

	if ( !made )
		return false;

	comp::compose_frame ( *made, 0.0, plain, 0, false );
	out.clear ( );
	actions::script_run ( "effect_add layer=Card effect=gaussian_blur radius=6", out );
	comp::compose_frame ( *made, 0.0, fx_on, 0, false );
	out.clear ( );

	bool fx_ok = actions::script_run ( "layer_set layer=Card effects=false", out ) == 0 && made->layers [ 0 ].effects_off;

	comp::compose_frame ( *made, 0.0, fx_off, 0, false );

	bool fx_same = fx_ok && fx_off.rgba.count ( ) == plain.rgba.count ( ) && soft_pixels ( fx_on ) > soft_pixels ( plain ) + 40;

	for ( int32_t i = 0; fx_same && i < plain.rgba.count ( ); i++ )
		fx_same = fx_off.rgba [ i ] == plain.rgba [ i ];

	draw::canvas rough;

	out.clear ( );
	actions::script_run ( "layer_set layer=Card effects=true\neffect_remove layer=Card effect=1\nlayer_set layer=Card quality=draft", out );
	comp::compose_frame ( *made, 0.0, rough, 0, false );

	bool draft_ok = made->layers [ 0 ].draft && soft_pixels ( plain ) > 20 && soft_pixels ( rough ) < soft_pixels ( plain ) / 4;
	draw::canvas kept;

	out.clear ( );
	actions::script_run ( "layer_set layer=Card quality=best\nlayer_add_solid name=Wash color=#2060c0 width=96 height=64\nlayer_set layer=Wash preserve_transparency=true", out );
	comp::compose_frame ( *made, 0.0, kept, 0, false );

	int32_t inside = 0;
	int32_t leaked = 0;

	for ( int32_t p = 0; p < kept.width * kept.height; p++ ) {
		float under = plain.rgba [ p * 4 + 3 ];
		float now = kept.rgba [ p * 4 + 3 ];

		leaked += under < 0.001f && now > 0.001f ? 1 : 0;
		inside += under > 0.99f && kept.rgba [ p * 4 + 2 ] > kept.rgba [ p * 4 ] ? 1 : 0;
	}

	bool preserve_ok = leaked == 0 && inside > 500 && base::absolute ( kept.rgba [ ( 32 * 96 + 48 ) * 4 + 3 ] - 1.0f ) < 0.001f;

	out.clear ( );

	bool adjust_ok = actions::script_run ( "layer_set layer=Wash preserve_transparency=false adjustment=true", out ) == 0 && made->layers [ 0 ].kind == comp::layer_kind::ADJUSTMENT;

	out.clear ( );
	adjust_ok = adjust_ok && actions::script_run ( "layer_set layer=Wash adjustment=false", out ) == 0 && made->layers [ 0 ].kind == comp::layer_kind::SOLID;
	out.clear ( );

	bool label_ok = actions::script_run ( "layer_set layer=Card label=9", out ) == 0 && made->layers [ 1 ].label == 9;

	out.clear ( );
	label_ok = label_ok && actions::script_run ( "layer_set layer=Card label=17", out ) != 0 && made->layers [ 1 ].label == 9;
	out.clear ( );
	label_ok = label_ok && actions::script_run ( "layer_set layer=Card quality=fine", out ) != 0;
	out.clear ( );

	draw::canvas small;
	draw::canvas sharp;

	actions::script_run ( "comp_create name=Tiny width=24 height=24 rate=30 duration=2\nlayer_add_shape name=Dot shape=ellipse width=16 color=#ffffff\ncomp_create name=Holder width=96 height=96 rate=30 duration=2\nlayer_add_comp source=Tiny\nproperty_set property=scale value=400,400", out );

	comp::composition* holder = comp::project_find ( "Holder" );

	if ( !holder || holder->layers.empty ( ) )
		return false;

	comp::compose_frame ( *holder, 0.0, small, 0, false );
	out.clear ( );
	actions::script_run ( "layer_set layer=1 collapse=true", out );
	comp::compose_frame ( *holder, 0.0, sharp, 0, false );

	bool collapse_ok = holder->layers [ 0 ].collapsed && soft_pixels ( small ) > soft_pixels ( sharp ) * 2 && soft_pixels ( sharp ) > 0;

	out.clear ( );
	adjust_ok = adjust_ok && actions::script_run ( "layer_set layer=1 adjustment=true", out ) != 0 && holder->layers [ 0 ].kind == comp::layer_kind::NESTED;

	out.clear ( );
	actions::script_run ( "comp_open comp=Switches\nlayer_set layer=Card shy=true\ncomp_set hide_shy=true motion_blur=false frame_blend=false", out );

	bool master_ok = made->hide_shy && !made->blur_on && !made->blend_on && made->layers [ 1 ].shy;

	temp_path ( "slate_proof_switches.slate", path );
	out.clear ( );

	base::writer saving;

	saving.add ( "layer_set layer=Card collapse=true quality=draft effects=false preserve_transparency=true\nproject_save path=\"" ).add ( path.get ( ) ).add ( "\"\nproject_open path=\"" ).add ( path.get ( ) ).add ( "\"" );

	bool saved = actions::script_run ( saving.get ( ), out ) == 0;
	comp::composition* back = comp::project_find ( "Switches" );
	const comp::layer* card = back ? comp::composition_find ( *back, "Card" ) : nullptr;
	bool round_ok = saved && card && card->shy && card->collapsed && card->draft && card->effects_off && card->preserve && card->label == 9 && back->hide_shy && !back->blur_on && !back->blend_on;

	host::remove_file ( path.get ( ) );
	comp::project_reset ( );

	return fx_same && draft_ok && preserve_ok && adjust_ok && label_ok && collapse_ok && master_ok && round_ok;
}

bool proof::failed_lines_stop_safely ( ) {
	base::writer out;
	base::writer path;
	base::json args;
	base::json result;
	base::writer error;

	comp::project_reset ( );

	if ( actions::script_run ( "comp_create name=Keep width=32 height=32\nlayer_add_solid name=Base\ncomp_create name=Other width=32 height=32", out ) != 0 )
		return false;

	out.clear ( );

	int32_t failed = actions::script_run ( "comp_create name=Keep width=32 height=32\nlayer_add_solid name=Stray\nlayer_add_solid name=Stray2", out );
	comp::composition* other = comp::project_find ( "Other" );
	comp::composition* keep = comp::project_find ( "Keep" );
	bool stopped = failed == 1 && other && other->layers.empty ( ) && keep && keep->layers.count ( ) == 1 && base::find ( out.get ( ), "stopped at line 1" ) >= 0;
	int32_t steps = comp::history_now.past.count ( );

	base::json_put ( args, "script", "layer_add_solid name=One\nlayer_set layer=Nope in=1\nlayer_add_solid name=Two" );

	bool ran = actions::registry_call ( "run_script", args, result, error ) && base::json_number ( result, "stopped_at", 0.0 ) == 2.0 && base::json_number ( result, "failed", 0.0 ) == 1.0;
	bool one_step = comp::history_now.past.count ( ) == steps + 1 && other->layers.count ( ) == 1 && other->layers [ 0 ].name.is ( "One" );
	bool undone = one_step && comp::history_undo ( ) && comp::project_find ( "Other" )->layers.empty ( );
	base::json going;

	base::json_put ( going, "script", "layer_add_solid name=One\nlayer_set layer=Nope in=1\nlayer_add_solid name=Two" );
	base::json_put ( going, "keep_going", true );

	bool kept_going = actions::registry_call ( "run_script", going, result, error ) && comp::project_find ( "Other" )->layers.count ( ) == 2;

	temp_path ( "slate_proof_batch.txt", path );

	const char* file_text = "layer_add_solid name=Three\n";
	bool written = host::write_file ( path.get ( ), file_text, base::length ( file_text ) );
	base::json from_file;

	base::json_put ( from_file, "path", path.get ( ) );

	bool filed = written && actions::registry_call ( "run_script", from_file, result, error ) && comp::project_find ( "Other" )->layers.count ( ) == 3;
	base::json both;
	base::json neither;

	base::json_put ( both, "script", "layer_add_solid" );
	base::json_put ( both, "path", path.get ( ) );

	bool refused = !actions::registry_call ( "run_script", both, result, error ) && !actions::registry_call ( "run_script", neither, result, error );

	host::remove_file ( path.get ( ) );
	comp::project_reset ( );

	return stopped && ran && one_step && undone && kept_going && filed && refused;
}

bool proof::undo_survives_saving ( ) {
	base::writer path;
	base::writer script;
	base::writer out;

	temp_path ( "slate_proof_history.slate", path );
	comp::project_reset ( );
	script.add ( "comp_create name=Steps width=32 height=32\nlayer_add_solid name=One color=#ff0000 width=8 height=8\nlayer_add_solid name=Two color=#00ff00 width=8 height=8\nproperty_set property=opacity value=40\nproject_save path=\"" ).add ( path.get ( ) ).add ( "\"" );

	bool built = actions::script_run ( script.get ( ), out ) == 0;
	int32_t steps = comp::history_now.past.count ( );

	comp::project_reset ( );

	bool emptied = comp::history_now.past.empty ( ) && comp::project_now.comps.empty ( );
	bool loaded = comp::project_load ( path.get ( ) ) && comp::history_now.past.count ( ) == steps;
	bool undone = loaded && comp::history_undo ( ) && comp::history_undo ( );
	comp::composition* in = comp::project_find ( "Steps" );
	bool back = undone && in && in->layers.count ( ) == 1 && in->layers [ 0 ].name.is ( "One" );
	bool redone = back && comp::history_redo ( );

	in = comp::project_find ( "Steps" );

	bool forward = redone && in && in->layers.count ( ) == 2 && comp::history_now.future.count ( ) == 1;

	host::remove_file ( path.get ( ) );
	comp::project_reset ( );

	return built && steps >= 4 && emptied && loaded && back && forward;
}

bool proof::json_round_trips ( ) {
	const char* text = "{\"name\":\"caf\\u00e9 \\ud83c\\udfac\",\"list\":[1,-2.5,true,null,\"a\\n\\\"b\\\"\"],\"deep\":{\"x\":1e3,\"empty\":[],\"none\":{}}}";
	base::json value;
	base::json again;
	base::writer first;
	base::writer second;

	if ( !base::json_parse ( text, base::length ( text ), value ) )
		return false;

	base::json_write ( value, first );

	if ( !base::json_parse ( first.get ( ), first.size ( ), again ) )
		return false;

	base::json_write ( again, second );

	const base::json* deep = base::json_find ( value, "deep" );
	const base::json* list = base::json_find ( value, "list" );

	if ( !deep || !list || list->items.count ( ) != 5 || list->items [ 1 ].number != -2.5 || !list->items [ 2 ].flag )
		return false;

	return base::equal ( first.get ( ), second.get ( ) ) && base::json_number ( *deep, "x", 0.0 ) == 1000.0 && base::equal ( base::json_text ( value, "name", "" ), "caf\xC3\xA9 \xF0\x9F\x8E\xAC" );
}

bool proof::json_rejects_bad_text ( ) {
	const char* bad [ 8 ] = { "", "{", "[1,]", "{\"a\":}", "{\"a\" 1}", "\"open", "[1] 2", "{\"a\":tru}" };
	base::json value;
	base::writer nested;

	for ( int32_t i = 0; i < 8; i++ )
		if ( base::json_parse ( bad [ i ], base::length ( bad [ i ] ), value ) )
			return false;

	for ( int32_t i = 0; i < 500; i++ )
		nested.letter ( '[' );

	return !base::json_parse ( nested.get ( ), nested.size ( ), value );
}

bool proof::keyframes_interpolate ( ) {
	comp::property position = comp::property_make ( "position", 3, 5.0f, 5.0f, 0.0f );
	float a [ 3 ] = { 0.0f, 100.0f, 0.0f };
	float b [ 3 ] = { 200.0f, 300.0f, 0.0f };
	float c [ 3 ] = { 50.0f, 50.0f, 0.0f };
	float out [ 4 ] = { };

	comp::property_at ( position, 3.0, out );

	if ( out [ 0 ] != 5.0f )
		return false;

	comp::property_set_key ( position, 2.0, b );
	comp::property_set_key ( position, 1.0, a );
	comp::property_set_key ( position, 4.0, c ).mode_out = comp::key_mode::HOLD;
	comp::property_set_key ( position, 6.0, a );
	comp::property_at ( position, 0.0, out );

	bool before = out [ 0 ] == 0.0f && out [ 1 ] == 100.0f;

	comp::property_at ( position, 1.5, out );

	bool middle = out [ 0 ] == 100.0f && out [ 1 ] == 200.0f;

	comp::property_at ( position, 5.0, out );

	bool held = out [ 0 ] == 50.0f;

	comp::property_at ( position, 9.0, out );

	bool after = out [ 0 ] == 0.0f && position.keys.count ( ) == 4 && position.keys [ 0 ].time == 1.0;

	return before && middle && held && after && comp::property_remove_key ( position, 2.0 ) && !comp::property_remove_key ( position, 2.5 );
}

bool proof::eased_keys_start_and_end_slow ( ) {
	comp::property opacity = comp::property_make ( "opacity", 1, 0.0f );
	float low = 0.0f;
	float high = 100.0f;
	float early = 0.0f;
	float half = 0.0f;
	float late = 0.0f;
	float last = -1.0f;
	bool rising = true;

	comp::keyframe& first = comp::property_set_key ( opacity, 0.0, &low );

	first.mode_out = comp::key_mode::BEZIER;

	comp::keyframe& second = comp::property_set_key ( opacity, 2.0, &high );

	second.mode_in = comp::key_mode::BEZIER;
	comp::property_at ( opacity, 0.2, &early );
	comp::property_at ( opacity, 1.0, &half );
	comp::property_at ( opacity, 1.8, &late );

	for ( int32_t i = 0; i <= 100; i++ ) {
		float now = 0.0f;

		comp::property_at ( opacity, static_cast < double > ( i ) * 0.02, &now );

		if ( now < last - 0.001f )
			rising = false;

		last = now;
	}

	return early < 6.0f && base::absolute ( half - 50.0f ) < 0.5f && late > 94.0f && rising && last == 100.0f;
}

bool proof::project_saves_and_loads ( ) {
	base::json first;
	base::json second;
	base::writer before;
	base::writer after;
	base::json result;
	base::json args;
	base::writer error;

	comp::project_reset ( );
	base::json_put ( args, "name", "Main" );
	actions::registry_call ( "comp_create", args, result, error );
	args = base::json { };
	base::json_put ( args, "color", "#e6c34a" );
	base::json_put ( args, "name", "Card" );
	actions::registry_call ( "layer_add_solid", args, result, error );
	args = base::json { };
	base::json_put ( args, "layer", "Card" );
	base::json_put ( args, "property", "rotation" );
	base::json_put ( args, "time", 1.0 );
	base::json_put ( args, "value", "45" );
	base::json_put ( args, "ease", "ease" );
	actions::registry_call ( "key_add", args, result, error );
	comp::project_write ( first );
	base::json_write ( first, before );
	comp::project_reset ( );

	if ( !base::json_parse ( before.get ( ), before.size ( ), second ) || !comp::project_read ( second ) )
		return false;

	base::json again;

	comp::project_write ( again );
	base::json_write ( again, after );

	comp::composition* main = comp::project_find ( "Main" );
	bool kept = main && main->layers.count ( ) == 1 && comp::layer_property ( main->layers [ 0 ], "rotation" )->keys.count ( ) == 1 && main->layers [ 0 ].color [ 2 ] < 0.3f;

	comp::project_reset ( );

	return kept && base::equal ( before.get ( ), after.get ( ) );
}

bool proof::actions_build_a_composition ( ) {
	base::writer out;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=Intro width=1280 height=720 rate=30 duration=5\nlayer_add_solid name=Back color=#101820\nlayer_add_solid name=Card color=#e6c34a width=400 height=200\nlayer_add_null name=Rig\nlayer_set layer=Card parent=Rig\nlayer_move layer=Rig to=3\nproperty_set layer=Card property=scale value=50\nkey_add layer=Card property=position time=0 value=100,360\nkey_add layer=Card property=position time=2 value=1180,360 ease=ease\ncomp_time time=1\nlayer_duplicate layer=Card", out );
	comp::composition* intro = comp::project_find ( "Intro" );

	if ( failed != 0 || !intro || intro->layers.count ( ) != 4 )
		return false;

	comp::layer* card = comp::composition_find ( *intro, "Card" );
	comp::layer* rig = comp::composition_find ( *intro, "Rig" );
	comp::layer* copy = comp::composition_find ( *intro, "Card 2" );
	float where [ 4 ] = { };
	float size [ 4 ] = { };

	if ( !card || !rig || !copy || card->parent != rig->id || comp::composition_index ( *intro, rig->id ) != 3 )
		return false;

	comp::property_at ( *comp::layer_property ( *card, "position" ), 1.0, where );
	comp::property_at ( *comp::layer_property ( *card, "scale" ), 1.0, size );

	bool placed = where [ 0 ] > 640.0f && where [ 0 ] < 900.0f && where [ 1 ] == 360.0f && size [ 0 ] == 50.0f && size [ 1 ] == 50.0f;
	bool copied = comp::layer_property ( *copy, "position" )->keys.count ( ) == 2 && copy->id != card->id && intro->rate == 30.0 && intro->time == 1.0;

	comp::project_reset ( );

	return placed && copied;
}

bool proof::actions_report_clear_errors ( ) {
	base::writer out;

	comp::project_reset ( );

	const char* const lines [ 9 ] = { "layer_add_solid name=A", "comp_create name=One", "comp_create name=One", "layer_add_solid color=red", "layer_remove layer=Missing", "comp_create width=wide", "no_such_action", "layer_add_solid nonsense=1", "key_add layer=1 property=position" };
	int32_t failed = 0;

	for ( const char* line : lines )
		failed += actions::script_run ( line, out );
	bool counted = failed == 8 && comp::project_now.comps.count ( ) == 1 && comp::history_now.past.count ( ) == 1;
	bool worded = base::find ( out.get ( ), "no composition is open" ) >= 0 && base::find ( out.get ( ), "already exists" ) >= 0 && base::find ( out.get ( ), "must be a number" ) >= 0 && base::find ( out.get ( ), "no action named" ) >= 0 && base::find ( out.get ( ), "unknown argument 'nonsense'" ) >= 0;

	comp::project_reset ( );

	return counted && worded;
}

bool proof::undo_restores_every_step ( ) {
	base::writer out;
	base::list < base::text > states;
	bool same = true;

	comp::project_reset ( );

	const char* steps [ 6 ] = { "comp_create name=A", "layer_add_solid name=One", "layer_add_solid name=Two color=#ff0000", "key_add layer=One property=opacity time=1 value=20", "layer_move layer=Two to=2", "layer_remove layer=One" };

	for ( int32_t i = 0; i < 6; i++ ) {
		base::json whole;
		base::writer text;

		comp::project_write ( whole );
		base::json_write ( whole, text );
		states.push ( base::text ( text.get ( ) ) );
		actions::script_run ( steps [ i ], out );
	}

	base::json last;
	base::writer final_text;

	comp::project_write ( last );
	base::json_write ( last, final_text );

	for ( int32_t i = 5; i >= 0 && same; i-- ) {
		base::json whole;
		base::writer text;

		same = actions::script_run ( "edit_undo", out ) == 0;
		comp::project_write ( whole );
		base::json_write ( whole, text );
		same = same && states [ i ].is ( text.get ( ) );
	}

	bool empty = actions::script_run ( "edit_undo", out ) == 1;

	for ( int32_t i = 0; i < 6 && same; i++ )
		same = actions::script_run ( "edit_redo", out ) == 0;

	base::json whole;
	base::writer text;

	comp::project_write ( whole );
	base::json_write ( whole, text );
	same = same && base::equal ( text.get ( ), final_text.get ( ) );
	comp::project_reset ( );

	return same && empty;
}

bool proof::script_runs_lines ( ) {
	base::text name;
	base::json args;
	base::writer error;
	const char* line = "layer_add_solid name=\"Lower third\" color=#ff8800 width=640 locked=true";

	if ( !actions::script_parse ( line, base::length ( line ), name, args, error ) )
		return false;

	bool parsed = name.is ( "layer_add_solid" ) && base::equal ( base::json_text ( args, "name", "" ), "Lower third" ) && base::json_number ( args, "width", 0.0 ) == 640.0 && base::json_flag ( args, "locked", false ) && base::equal ( base::json_text ( args, "color", "" ), "#ff8800" );
	base::writer out;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "# a comment\ncomp_create name=\"Two; words\" ; comp_list\n\n", out );
	bool ran = failed == 0 && comp::project_find ( "Two; words" ) != nullptr;

	comp::project_reset ( );

	return parsed && ran && !actions::script_parse ( "comp_create name=\"open", 21, name, args, error );
}

bool proof::mcp_lists_and_calls_tools ( ) {
	const char* hello = "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-06-18\",\"capabilities\":{},\"clientInfo\":{\"name\":\"proof\",\"version\":\"1\"}}}";
	const char* ready = "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}";
	const char* list = "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/list\"}";
	const char* make = "{\"jsonrpc\":\"2.0\",\"id\":\"a\",\"method\":\"tools/call\",\"params\":{\"name\":\"slate_comp_create\",\"arguments\":{\"name\":\"From agent\",\"width\":640,\"height\":360}}}";
	const char* wrong = "{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"tools/call\",\"params\":{\"name\":\"slate_layer_remove\",\"arguments\":{\"layer\":\"Nope\"}}}";
	const char* unknown = "{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"resources/list\"}";
	base::writer reply;
	base::json parsed;

	comp::project_reset ( );

	if ( !mcp::server_handle ( hello, base::length ( hello ), reply ) || base::find ( reply.get ( ), "\"serverInfo\"" ) < 0 || base::find ( reply.get ( ), "\"id\":1" ) < 0 )
		return false;

	reply.clear ( );

	if ( mcp::server_handle ( ready, base::length ( ready ), reply ) )
		return false;

	mcp::server_handle ( list, base::length ( list ), reply );

	if ( !base::json_parse ( reply.get ( ), reply.size ( ), parsed ) || base::find ( reply.get ( ), "\"slate_key_add\"" ) < 0 || base::find ( reply.get ( ), "\"inputSchema\"" ) < 0 )
		return false;

	reply.clear ( );
	mcp::server_handle ( make, base::length ( make ), reply );

	bool made = comp::project_find ( "From agent" ) != nullptr && base::find ( reply.get ( ), "\"isError\":false" ) >= 0 && base::find ( reply.get ( ), "\"id\":\"a\"" ) >= 0;

	reply.clear ( );
	mcp::server_handle ( wrong, base::length ( wrong ), reply );

	bool refused = base::find ( reply.get ( ), "\"isError\":true" ) >= 0 && base::find ( reply.get ( ), "no layer 'Nope'" ) >= 0;

	reply.clear ( );
	mcp::server_handle ( unknown, base::length ( unknown ), reply );

	bool missing = base::find ( reply.get ( ), "-32601" ) >= 0;

	reply.clear ( );
	mcp::server_handle ( "{oops", 5, reply );

	bool broken = base::find ( reply.get ( ), "-32700" ) >= 0;

	comp::project_reset ( );

	return made && refused && missing && broken;
}

bool proof::frames_composite_in_linear_light ( ) {
	base::writer out;
	draw::canvas frame;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=Mix width=200 height=100\nlayer_add_solid name=White color=#ffffff width=100 height=50\nproperty_set layer=White property=opacity value=50\nlayer_add_solid name=Red color=#ff0000 width=20 height=20\nproperty_set layer=Red property=position value=10,10", out );
	comp::composition* mix = comp::project_find ( "Mix" );

	if ( failed != 0 || !mix )
		return false;

	comp::compose_frame ( *mix, 0.0, frame );

	uint32_t middle = draw::canvas_pixel ( frame, 100, 50 );
	uint32_t corner = draw::canvas_pixel ( frame, 199, 99 );
	uint32_t red = draw::canvas_pixel ( frame, 10, 10 );
	uint32_t edge = draw::canvas_pixel ( frame, 49, 50 );
	bool blended = ( middle & 0xFF ) >= 186 && ( middle & 0xFF ) <= 189 && ( ( middle >> 8 ) & 0xFF ) == ( middle & 0xFF );

	comp::project_reset ( );

	return blended && corner == 0xFF000000u && red == 0xFFFF0000u && edge == 0xFF000000u;
}

bool proof::transforms_and_parents_place_layers ( ) {
	base::writer out;
	draw::canvas frame;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=Rig width=400 height=400\nlayer_add_solid name=Bar color=#00ff00 width=200 height=20\nproperty_set layer=Bar property=rotation value=90\nlayer_add_null name=Hand\nproperty_set layer=Hand property=position value=0,0\nproperty_set layer=Hand property=anchor value=0,0", out );
	comp::composition* rig = comp::project_find ( "Rig" );

	if ( failed != 0 || !rig )
		return false;

	comp::compose_frame ( *rig, 0.0, frame );

	bool turned = draw::canvas_pixel ( frame, 200, 110 ) == 0xFF00FF00u && draw::canvas_pixel ( frame, 200, 290 ) == 0xFF00FF00u && draw::canvas_pixel ( frame, 110, 200 ) == 0xFF000000u;

	failed = actions::script_run ( "layer_set layer=Bar parent=Hand\nproperty_set layer=Hand property=position value=100,0\nproperty_set layer=Hand property=scale value=50", out );
	comp::compose_frame ( *rig, 0.0, frame );

	bool followed = failed == 0 && draw::canvas_pixel ( frame, 200, 100 ) == 0xFF00FF00u && draw::canvas_pixel ( frame, 200, 60 ) == 0xFF00FF00u && draw::canvas_pixel ( frame, 200, 160 ) == 0xFF000000u && draw::canvas_pixel ( frame, 200, 200 ) == 0xFF000000u;

	failed = actions::script_run ( "layer_set layer=Bar solo=false shown=false", out );
	comp::compose_frame ( *rig, 0.0, frame );

	bool hidden = failed == 0 && draw::canvas_pixel ( frame, 200, 100 ) == 0xFF000000u;

	comp::project_reset ( );

	return turned && followed && hidden;
}

bool proof::render_tool_returns_a_picture ( ) {
	const char* make = "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/call\",\"params\":{\"name\":\"slate_comp_create\",\"arguments\":{\"name\":\"Tiny\",\"width\":16,\"height\":8}}}";
	const char* fill = "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/call\",\"params\":{\"name\":\"slate_layer_add_solid\",\"arguments\":{\"color\":\"#e6c34a\"}}}";
	const char* render = "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/call\",\"params\":{\"name\":\"slate_render_frame\",\"arguments\":{}}}";
	const char* pixel = "{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"tools/call\",\"params\":{\"name\":\"slate_render_pixel\",\"arguments\":{\"x\":3,\"y\":3}}}";
	base::writer reply;
	base::json parsed;
	base::list < uint8_t > file;
	media::picture read;
	const uint8_t sample [ 5 ] = { 0, 255, 16, 99, 7 };
	base::writer packed;
	base::list < uint8_t > back;

	base::base64_write ( sample, 5, packed );

	if ( !base::equal ( packed.get ( ), "AP8QYwc=" ) || !base::base64_read ( packed.get ( ), back ) || back.count ( ) != 5 || back [ 3 ] != 99 )
		return false;

	comp::project_reset ( );
	mcp::server_handle ( make, base::length ( make ), reply );
	reply.clear ( );
	mcp::server_handle ( fill, base::length ( fill ), reply );
	reply.clear ( );
	mcp::server_handle ( render, base::length ( render ), reply );

	if ( !base::json_parse ( reply.get ( ), reply.size ( ), parsed ) )
		return false;

	const base::json* result = base::json_find ( parsed, "result" );
	const base::json* content = result ? base::json_find ( *result, "content" ) : nullptr;

	if ( !content || content->items.count ( ) != 2 || !base::equal ( base::json_text ( content->items [ 1 ], "mimeType", "" ), "image/png" ) )
		return false;

	if ( !base::base64_read ( base::json_text ( content->items [ 1 ], "data", "" ), file ) || !media::png_read ( file.data ( ), file.count ( ), read ) )
		return false;

	bool pictured = read.width == 16 && read.height == 8 && read.rgba [ 0 ] == 0xE6 && read.rgba [ 1 ] == 0xC3 && read.rgba [ 2 ] == 0x4A && read.rgba [ 3 ] == 255;

	reply.clear ( );
	mcp::server_handle ( pixel, base::length ( pixel ), reply );

	bool read_back = base::find ( reply.get ( ), "#e6c34a" ) >= 0;

	comp::project_reset ( );

	return pictured && read_back;
}

bool proof::every_action_is_complete ( ) {
	actions::registry_fill ( );

	for ( int32_t i = 0; i < actions::registry_now.count ( ); i++ ) {
		const actions::action& each = actions::registry_now [ i ];

		if ( !each.name || !each.title || !each.menu || !each.about || !each.run || base::length ( each.about ) < 20 )
			return false;

		for ( int32_t k = 0; k < each.arg_count; k++ )
			if ( !each.args [ k ].name || !each.args [ k ].about )
				return false;

		for ( int32_t k = i + 1; k < actions::registry_now.count ( ); k++ )
			if ( base::equal ( each.name, actions::registry_now [ k ].name ) )
				return false;
	}

	return actions::registry_now.count ( ) >= 30;
}