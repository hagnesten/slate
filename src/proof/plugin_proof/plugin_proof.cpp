#include "proof/plugin_proof/plugin_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "proof/beat_proof/beat_proof.h"
#include "plugins/plugin_host/plugin_host.h"
#include "plugins/plugin_scripts/plugin_scripts.h"
#include "plugins/plugin_menus/plugin_menus.h"
#include "plugins/plugin_effect/plugin_effect.h"
#include "fx/catalog/catalog.h"
#include "fx/shading/shading.h"
#include "actions/registry/registry.h"
#include "media/sound/wav/wav.h"
#include "actions/script/script.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "comp/footage/footage.h"
#include "host/files/files.h"
#include "host/process/process.h"
#include "host/clock/clock.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool proof::plugin_compiler ( base::writer& out ) {
	char given [ 512 ] = { };

	if ( host::environment_read ( "SLATE_CLANG", given, 512 ) && host::file_exists ( given ) ) {
		out.add ( given );

		return true;
	}

#if defined ( _WIN32 )
	const char* places [ 6 ] = { "C:/Program Files/Microsoft Visual Studio/2022/Community/VC/Tools/Llvm/x64/bin/clang.exe", "C:/Program Files/Microsoft Visual Studio/2022/Professional/VC/Tools/Llvm/x64/bin/clang.exe", "C:/Program Files/Microsoft Visual Studio/2022/Enterprise/VC/Tools/Llvm/x64/bin/clang.exe", "C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Tools/Llvm/x64/bin/clang.exe", "C:/Program Files/LLVM/bin/clang.exe", "C:/Program Files/Microsoft Visual Studio/2022/BuildTools/VC/Tools/Llvm/x64/bin/clang.exe" };
#else
	const char* places [ 6 ] = { "/usr/bin/clang", "/usr/local/bin/clang", "/opt/homebrew/opt/llvm/bin/clang", "/usr/local/opt/llvm/bin/clang", "/usr/bin/clang-21", "/usr/bin/clang-18" };
#endif

	for ( const char* each : places ) {
		if ( host::file_exists ( each ) ) {
			out.add ( each );

			return true;
		}
	}

	return false;
}

void proof::plugin_folder ( base::writer& out ) {
#if defined ( _WIN32 )
	out.add ( "build/plugin_samples/windows" );
#elif defined ( __APPLE__ )
	out.add ( "build/plugin_samples/mac" );
#else
	out.add ( "build/plugin_samples/linux" );
#endif
}

bool proof::plugin_build ( const char* compiler, const char* source, const char* target, base::writer& log ) {
	base::list < base::text > arguments;
	host::child_process child;

	arguments.push ( base::text ( compiler ) );
#if defined ( _WIN32 )
	const char* flags [ 11 ] = { "--target=x86_64-pc-windows-msvc", "-O2", "-shared", "-nostdlib", "-ffreestanding", "-fno-builtin", "-mno-stack-arg-probe", "-fvisibility=hidden", "-fuse-ld=lld", "-Wl,/NOENTRY", "-Wl,/NOIMPLIB" };
#elif defined ( __APPLE__ )
	const char* flags [ 11 ] = { "-O2", "-dynamiclib", "-nostdlib", "-ffreestanding", "-fno-builtin", "-fvisibility=hidden", "-undefined", "dynamic_lookup", "-fPIC", "-Wall", "-Wno-unused-parameter" };
#else
	const char* flags [ 11 ] = { "-O2", "-shared", "-fPIC", "-nostdlib", "-ffreestanding", "-fno-builtin", "-fvisibility=hidden", "-fuse-ld=lld", "-Wl,-z,defs", "-Wall", "-Wno-unused-parameter" };
#endif

	for ( const char* each : flags )
		arguments.push ( base::text ( each ) );

	arguments.push ( base::text ( "-o" ) );
	arguments.push ( base::text ( target ) );
	arguments.push ( base::text ( source ) );
	host::remove_file ( target );

	if ( !host::process_start ( arguments, child ) ) {
		log.add ( "could not start " ).add ( compiler ).add ( "\n" );

		return false;
	}

	double started = host::seconds_now ( );
	base::list < base::text > lines;

	while ( host::process_running ( child ) && host::seconds_now ( ) - started < 120.0 ) {
		host::process_lines ( child, lines );
		host::sleep_for ( 0.01 );
	}

	host::process_lines ( child, lines );

	for ( const base::text& each : lines )
		log.add ( each.get ( ) ? each.get ( ) : "" ).add ( "\n" );

	return child.code == 0 && host::file_exists ( target );
}

bool proof::plugin_frame ( const char* comp, double time, draw::canvas& out ) {
	comp::composition* made = comp::project_find ( comp );

	if ( !made )
		return false;

	comp::compose_frame ( *made, time, out );

	return out.width > 0;
}

float proof::plugin_pixel ( const draw::canvas& from, int32_t x, int32_t y, int32_t channel ) {
	if ( x < 0 || y < 0 || x >= from.width || y >= from.height )
		return -1.0f;

	return from.rgba [ ( static_cast < int64_t > ( y ) * from.width + x ) * 4 + channel ];
}

bool proof::plugins_build_load_and_render ( ) {
	base::writer compiler;
	base::writer folder;
	base::writer log;
	base::writer out;
	bool ok = true;

	if ( !plugin_compiler ( compiler ) ) {
		host::print ( "no clang was found, so the plugin samples were not built; set SLATE_CLANG to test them\n" );

		return true;
	}

	plugin_folder ( folder );
	host::make_folder ( "build" );
	host::make_folder ( "build/plugin_samples" );
	host::make_folder ( folder.get ( ) );

	const char* sources [ 10 ] = { "sdk/samples/glow/glow.c", "sdk/samples/block_wipe/block_wipe.c", "sdk/samples/beat_pulse/beat_pulse.c", "sdk/samples/star_field/star_field.c", "sdk/samples/ppm_import/ppm_import.c", "sdk/samples/quick_panel/quick_panel.c", "sdk/samples/spot_tool/spot_tool.c", "sdk/samples/sky_layer/sky_layer.c", "sdk/samples/y4m/y4m.c", "sdk/tests/crash/crash.c" };
	const char* names [ 10 ] = { "glow", "block_wipe", "beat_pulse", "star_field", "ppm_import", "quick_panel", "spot_tool", "sky_layer", "y4m", "crash" };

	for ( int32_t i = 0; i < 10; i++ ) {
		base::writer target;
		base::writer problem;

		target.add ( folder.get ( ) ).letter ( '/' ).add ( names [ i ] ).add ( ".slx" );

		if ( !plugin_build ( compiler.get ( ), sources [ i ], target.get ( ), log ) ) {
			host::print ( log.size ( ) ? log.get ( ) : "a plugin sample did not build\n" );

			return false;
		}

		if ( !plugins::plugin_load ( target.get ( ), problem ) ) {
			host::print ( problem.get ( ) );
			host::print ( "\n" );

			return false;
		}
	}

	comp::project_reset ( );

	const char* setup = "comp_create name=Plugged width=320 height=180 duration=2 rate=10\nlayer_add_solid name=Back color=#000000\nlayer_add_shape name=Dot shape=ellipse width=40 color=#ffffff\nfx_sample_glow layer=Dot radius=12 intensity=2 threshold=0.5";
	draw::canvas frame;

	ok = actions::script_run ( setup, out ) == 0 && ok;
	ok = plugin_frame ( "Plugged", 0.0, frame ) && ok;

	float center = plugin_pixel ( frame, 160, 90, 0 );
	float near = plugin_pixel ( frame, 190, 90, 0 );
	float far = plugin_pixel ( frame, 240, 90, 0 );
	bool glowed = center > 0.95f && near > 0.05f && near < 0.9f && far < 0.001f;

	if ( !glowed ) {
		base::writer said;

		said.add ( "glow pixels " ).fixed ( center, 3 ).letter ( ' ' ).fixed ( near, 3 ).letter ( ' ' ).fixed ( far, 3 ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	ok = ok && glowed;
	ok = actions::script_run ( "comp_create name=Wipe width=200 height=100 duration=2 rate=10\nlayer_add_solid name=White color=#ffffff\nfx_sample_block_wipe layer=White completion=0 block_size=10 softness=0", out ) == 0 && ok;
	ok = plugin_frame ( "Wipe", 0.0, frame ) && ok;

	float covered = 0.0f;

	for ( int32_t y = 0; y < frame.height; y++ )
		for ( int32_t x = 0; x < frame.width; x++ )
			covered += plugin_pixel ( frame, x, y, 0 );

	bool whole = frame.width > 0 && covered > frame.width * frame.height * 0.99f;

	ok = actions::script_run ( "effect_set layer=White completion=50", out ) == 0 && ok;
	ok = plugin_frame ( "Wipe", 0.0, frame ) && ok;
	covered = 0.0f;

	for ( int32_t y = 0; y < frame.height; y++ )
		for ( int32_t x = 0; x < frame.width; x++ )
			covered += plugin_pixel ( frame, x, y, 0 );

	bool half = frame.width > 0 && covered > frame.width * frame.height * 0.3f && covered < frame.width * frame.height * 0.7f;

	ok = actions::script_run ( "effect_set layer=White completion=100", out ) == 0 && ok;
	ok = plugin_frame ( "Wipe", 0.0, frame ) && ok;

	bool gone = plugin_pixel ( frame, 50, 50, 0 ) < 0.001f && plugin_pixel ( frame, 150, 20, 0 ) < 0.001f;

	if ( !whole || !half || !gone )
		host::print ( "the block wipe did not cover, half cover and clear the layer\n" );

	ok = ok && whole && half && gone;
	ok = actions::script_run ( "comp_create name=Pulse width=64 height=64 duration=2 rate=10\nlayer_add_solid name=Grey color=#808080\nfx_sample_beat_pulse layer=Grey base=0.5", out ) == 0 && ok;
	ok = plugin_frame ( "Pulse", 0.5, frame ) && ok;

	bool dimmed = base::absolute ( plugin_pixel ( frame, 30, 30, 0 ) - 0.5f * 0.21586f ) < 0.01f;

	if ( !dimmed ) {
		base::writer said;

		said.add ( "beat pulse in silence gave " ).fixed ( plugin_pixel ( frame, 30, 30, 0 ), 4 ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	ok = ok && dimmed;
	ok = actions::script_run ( "comp_open comp=Plugged", out ) == 0 && ok;

	int32_t star_steps = comp::history_now.past.count ( );

	ok = actions::script_run ( "sample_star_field count=3 seed=4", out ) == 0 && ok;
	ok = ok && comp::project_find ( "Plugged" ) && comp::project_find ( "Plugged" )->layers.count ( ) == 5;

	if ( comp::history_now.past.count ( ) != star_steps + 1 )
		host::print ( "the star field action was not one undo step\n" );

	ok = ok && comp::history_now.past.count ( ) == star_steps + 1;

	base::writer missing_out;
	bool pressed = actions::script_run ( "plugin_panel_press panel=quick_layers item=Title\nplugin_panel_press panel=\"Quick layers\" item=Box", out ) == 0;
	comp::composition* plugged = comp::project_find ( "Plugged" );
	bool panel_built = pressed && plugged && plugged->layers.count ( ) == 7 && plugged->layers [ 0 ].name.is ( "Quick box" ) && plugged->layers [ 1 ].name.is ( "Quick title" );
	bool panel_refused = actions::script_run ( "plugin_panel_press panel=quick_layers item=Nothing", missing_out ) != 0;
	bool crash_panel = actions::script_run ( "plugin_panel_press panel=test_crash_panel item=\"Crash now\"", missing_out ) != 0 && !plugins::plugins_now.loaded [ plugins::plugin_find ( "Test Crash" ) ].enabled;

	if ( !panel_built || !panel_refused || !crash_panel )
		host::print ( "the plugin panels did not press, refuse or catch their crash\n" );

	ok = ok && panel_built && panel_refused && crash_panel;

	int32_t before_stars = plugged ? plugged->layers.count ( ) : 0;
	bool starred = actions::script_run ( "sample_star_field_few", out ) == 0 && comp::project_find ( "Plugged" )->layers.count ( ) == before_stars + 12;
	const actions::action* few = plugins::menu_action ( "sample_star_field_few" );
	bool in_menu = few && base::equal ( few->menu, "Layer" ) && base::equal ( few->group, "Star field" ) && base::equal ( few->title, "A few stars" );

	comp::history_undo ( );

	bool undone = comp::project_find ( "Plugged" )->layers.count ( ) == before_stars;

	if ( !starred || !in_menu || !undone ) {
		base::writer said;

		said.add ( "the star field menu item: ran " ).add ( starred ? "yes" : "no" ).add ( ", in menu " ).add ( in_menu ? "yes" : "no" ).add ( ", undone " ).add ( undone ? "yes" : "no" ).add ( ", layers " ).number ( before_stars ).letter ( ' ' ).number ( comp::project_find ( "Plugged" )->layers.count ( ) ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	ok = ok && starred && in_menu && undone;

	int32_t before_spot = comp::project_find ( "Plugged" )->layers.count ( );
	bool spot_used = actions::script_run ( "viewer_tool tool=Spot\nplugin_tool_use tool=sample_spot x=100 y=50 to_x=130 to_y=90", out ) == 0;
	comp::composition* spotted = comp::project_find ( "Plugged" );
	const comp::property* spot_place = spotted->layers.count ( ) > before_spot ? comp::layer_property ( spotted->layers [ 0 ], "position" ) : nullptr;
	bool spot_made = spot_used && spotted->layers.count ( ) == before_spot + 1 && spotted->layers [ 0 ].name.is ( "Spot 1" ) && spot_place && base::absolute ( spot_place->value [ 0 ] - 100.0f ) < 0.01f && base::absolute ( spot_place->value [ 1 ] - 50.0f ) < 0.01f;

	comp::history_undo ( );

	bool spot_undone = comp::project_find ( "Plugged" )->layers.count ( ) == before_spot;
	bool tool_crash = actions::script_run ( "plugin_enable plugin=\"Test Crash\" on=true", out ) == 0 && actions::script_run ( "plugin_tool_use tool=test_crash_tool x=10 y=10 to_x=20 to_y=20", missing_out ) != 0 && !plugins::plugins_now.loaded [ plugins::plugin_find ( "Test Crash" ) ].enabled && comp::history_now.holding == 0;

	if ( !spot_made || !spot_undone || !tool_crash ) {
		base::writer said;

		said.add ( "the spot tool: made " ).add ( spot_made ? "yes" : "no" ).add ( ", undone " ).add ( spot_undone ? "yes" : "no" ).add ( ", crash caught " ).add ( tool_crash ? "yes" : "no" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	ok = ok && spot_made && spot_undone && tool_crash;

	int32_t before_sky = comp::project_find ( "Plugged" )->layers.count ( );
	int32_t sky_steps = comp::history_now.past.count ( );
	bool sky_added = actions::script_run ( "layer_add_night_sky name=Night", out ) == 0;
	comp::composition* skied = comp::project_find ( "Plugged" );
	bool sky_layer = sky_added && skied->layers.count ( ) == before_sky + 1 && skied->layers [ 0 ].name.is ( "Night" ) && skied->layers [ 0 ].effects.count ( ) == 1 && comp::history_now.past.count ( ) == sky_steps + 1;

	ok = plugin_frame ( "Plugged", 0.0, frame ) && ok;

	float sky_top = plugin_pixel ( frame, 10, 2, 2 );
	float sky_low = plugin_pixel ( frame, 10, 150, 2 );
	bool sky_drawn = sky_top < 0.05f && sky_low > sky_top + 0.1f && plugin_pixel ( frame, 160, 90, 0 ) < 0.1f;

	comp::history_undo ( );

	bool sky_undone = comp::project_find ( "Plugged" )->layers.count ( ) == before_sky;

	if ( !sky_layer || !sky_drawn || !sky_undone ) {
		base::writer said;

		said.add ( "the night sky layer type: added " ).add ( sky_layer ? "yes" : "no" ).add ( ", drawn " ).fixed ( sky_top, 4 ).letter ( ' ' ).fixed ( sky_low, 4 ).add ( ", undone " ).add ( sky_undone ? "yes" : "no" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	ok = ok && sky_layer && sky_drawn && sky_undone;

	const fx::kind* sky_kind = fx::catalog_find ( "sample_sky" );
	bool sky_gpu = sky_kind && sky_kind->shade;

	fx::shading_now.software = true;

	if ( sky_gpu && fx::shading_ready ( ) ) {
		float values [ fx::param_room ] [ 4 ] = { };
		fx::context when;
		draw::canvas processor;
		draw::canvas graphics;
		const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

		draw::canvas_size ( processor, 37, 29 );
		draw::canvas_clear ( processor, clear );
		graphics = processor;

		for ( int32_t i = 0; i < sky_kind->param_count; i++ )
			for ( int32_t c = 0; c < 4; c++ )
				values [ i ] [ c ] = sky_kind->params [ i ].start [ c ];

		values [ 3 ] [ 0 ] = 43.0f;
		sky_gpu = plugins::plugin_effect_render ( *sky_kind, processor, values, when, 1.0f ) && plugins::plugin_shade_render ( *sky_kind, graphics, values, when );

		float worst = 0.0f;

		for ( int32_t i = 0; sky_gpu && i < processor.rgba.count ( ); i++ )
			worst = base::most ( worst, base::absolute ( processor.rgba [ i ] - graphics.rgba [ i ] ) );

		if ( !sky_gpu || worst > 0.003f ) {
			base::writer said;

			said.add ( "the sky's GPU path does not match its processor path: ran " ).add ( sky_gpu ? "yes" : "no" ).add ( ", worst " ).fixed ( worst, 5 ).add ( "\n" );
			host::print ( said.get ( ) );
		}

		sky_gpu = sky_gpu && worst <= 0.003f;
	}

	fx::shading_forget ( );
	fx::shading_now = fx::shading_state { };

	base::writer bad_shade;

	sky_gpu = sky_gpu && !plugins::plugin_shade_check ( "out = nothing_here;", bad_shade ) && bad_shade.size ( ) > 0;
	ok = ok && sky_gpu;

	base::writer y4m_path;
	base::writer y4m_script;
	base::list < uint8_t > y4m_file;

	temp_path ( "slate_proof_export.y4m", y4m_path );
	y4m_script.add ( "comp_open comp=Plugged\nrender_add path=\"" ).add ( y4m_path.get ( ) ).add ( "\" from=0 to=0.5\nrender_start" );

	bool exported = actions::script_run ( y4m_script.get ( ), out ) == 0 && host::read_file ( y4m_path.get ( ), y4m_file );
	const char* y4m_head = "YUV4MPEG2 W320 H180 F10000:1000 Ip A1:1 C444 XCOLORRANGE=FULL\n";
	int32_t head_size = base::length ( y4m_head );
	int64_t frame_bytes = 6 + 320 * 180 * 3;
	bool y4m_right = exported && y4m_file.count ( ) == head_size + frame_bytes * 5 && base::same ( y4m_file.data ( ), y4m_head, head_size ) && base::same ( y4m_file.data ( ) + head_size, "FRAME\n", 6 );
	bool y4m_bright = y4m_right && y4m_file [ head_size + 6 + 90 * 320 + 160 ] > 240 && y4m_file [ head_size + 6 + 10 * 320 + 10 ] < 16;
	bool y4m_refused = actions::script_run ( "render_add path=wrong.mov format=y4m", missing_out ) != 0;
	base::writer import_script;
	bool imported = false;

	import_script.add ( "footage_import path=\"" ).add ( y4m_path.get ( ) ).add ( "\"" );

	if ( y4m_right && actions::script_run ( import_script.get ( ), out ) == 0 && !comp::project_now.media.empty ( ) ) {
		const comp::footage& movie = comp::project_now.media.back ( );
		draw::canvas rendered;

		ok = plugin_frame ( "Plugged", 0.0, rendered ) && ok;

		const draw::canvas& shown = comp::footage_frame ( movie, 0.0 );
		bool sized = movie.film.plugin >= 0 && movie.film.width == 320 && movie.film.height == 180 && base::absolute ( movie.film.rate - 10.0 ) < 0.001 && movie.film.frames.count ( ) == 5;
		bool same = shown.width == 320 && base::absolute ( plugin_pixel ( shown, 160, 90, 1 ) - base::least ( plugin_pixel ( rendered, 160, 90, 1 ), 1.0f ) ) < 0.05f && base::absolute ( plugin_pixel ( shown, 10, 10, 1 ) - plugin_pixel ( rendered, 10, 10, 1 ) ) < 0.02f && base::absolute ( plugin_pixel ( shown, 188, 90, 1 ) - base::least ( plugin_pixel ( rendered, 188, 90, 1 ), 1.0f ) ) < 0.05f;
		const draw::canvas& last = comp::footage_frame ( movie, 0.45 );

		imported = sized && same && last.width == 320;

		if ( !imported ) {
			base::writer said;

			said.add ( "the y4m movie importer: sized " ).add ( sized ? "yes" : "no" ).add ( ", picture " ).fixed ( plugin_pixel ( shown, 188, 90, 1 ), 3 ).letter ( ' ' ).fixed ( plugin_pixel ( rendered, 188, 90, 1 ), 3 ).add ( "\n" );
			host::print ( said.get ( ) );
		}
	}

	ok = ok && imported;
	host::remove_file ( y4m_path.get ( ) );

	if ( !y4m_right || !y4m_bright || !y4m_refused ) {
		base::writer said;

		said.add ( "the y4m exporter: written " ).add ( exported ? "yes" : "no" ).add ( ", bytes " ).number ( y4m_file.count ( ) ).add ( ", picture " ).add ( y4m_bright ? "yes" : "no" ).add ( ", refused " ).add ( y4m_refused ? "yes" : "no" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	ok = ok && y4m_right && y4m_bright && y4m_refused;
	ok = actions::script_run ( "viewer_tool tool=select\nplugin_enable plugin=\"Test Crash\" on=true", out ) == 0 && ok;
	ok = actions::script_run ( "plugin_enable plugin=\"Test Crash\" on=true\nlayer_remove layer=\"Quick box\"\nlayer_remove layer=\"Quick title\"", out ) == 0 && ok;
	ok = actions::script_run ( "fx_test_crash layer=Back where=0", out ) == 0 && ok;
	ok = plugin_frame ( "Plugged", 0.0, frame ) && ok;

	int32_t crash = plugins::plugin_find ( "Test Crash" );
	bool caught = crash >= 0 && !plugins::plugins_now.loaded [ crash ].enabled && base::find ( plugins::plugins_now.loaded [ crash ].problem.get ( ), "crashed" ) >= 0;
	bool still = plugin_pixel ( frame, 160, 90, 0 ) > 0.95f && plugin_pixel ( frame, 190, 90, 0 ) > 0.05f;

	ok = actions::script_run ( "plugin_enable plugin=\"Test Crash\" on=true\neffect_set layer=Back where=1", out ) == 0 && ok;
	ok = plugin_frame ( "Plugged", 0.0, frame ) && ok;

	bool caught_again = !plugins::plugins_now.loaded [ crash ].enabled;

	ok = actions::script_run ( "plugin_enable plugin=\"Test Crash\" on=true", out ) == 0 && ok;

	bool action_caught = actions::script_run ( "test_crash_action", out ) != 0 && !plugins::plugins_now.loaded [ crash ].enabled;

	if ( !caught || !still || !caught_again || !action_caught )
		host::print ( "a plugin crash was not caught\n" );

	ok = ok && caught && still && caught_again && action_caught;

	const uint8_t binary [ 17 ] = { 'P', '6', '\n', '2', ' ', '1', '\n', '2', '5', '5', '\n', 255, 255, 255, 128, 128, 128 };
	const char* text = "P2\n# a comment\n1 1\n255\n0\n";
	draw::canvas picture;
	bool binary_read = comp::footage_still ( binary, 17, picture, -1 ) && picture.width == 2 && picture.height == 1 && base::absolute ( plugin_pixel ( picture, 0, 0, 1 ) - 1.0f ) < 0.001f && base::absolute ( plugin_pixel ( picture, 1, 0, 2 ) - 0.21586f ) < 0.002f && base::absolute ( plugin_pixel ( picture, 1, 0, 3 ) - 1.0f ) < 0.001f;
	bool text_read = comp::footage_still ( reinterpret_cast < const uint8_t* > ( text ), base::length ( text ), picture, -1 ) && picture.width == 1 && plugin_pixel ( picture, 0, 0, 1 ) < 0.001f && base::absolute ( plugin_pixel ( picture, 0, 0, 3 ) - 1.0f ) < 0.001f;
	bool refused = !comp::footage_still ( reinterpret_cast < const uint8_t* > ( "P6\n0 0\n255\n" ), 11, picture, -1 );

	if ( !binary_read || !text_read || !refused ) {
		base::writer said;

		said.add ( "the ppm importer did not read its pictures: binary " ).add ( binary_read ? "yes" : "no" ).add ( ", text " ).add ( text_read ? "yes" : "no" ).add ( ", refused " ).add ( refused ? "yes" : "no" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	ok = ok && binary_read && text_read && refused;

	base::writer junk_path;
	base::writer problem;

	junk_path.add ( folder.get ( ) ).add ( "/junk.slx" );
	host::write_file ( junk_path.get ( ), "not a plugin", 12 );
	ok = !plugins::plugin_load ( junk_path.get ( ), problem ) && ok;
	host::remove_file ( junk_path.get ( ) );
	comp::project_reset ( );

	if ( !ok )
		host::print ( out.size ( ) ? out.get ( ) : "plugins failed\n" );

	return ok;
}

int32_t proof::plugin_layer_keys ( const char* comp, const char* layer, const char* property ) {
	comp::composition* found = comp::project_find ( comp );

	if ( !found )
		return -1;

	for ( comp::layer& each : found->layers ) {
		if ( !each.name.is ( layer ) )
			continue;

		const comp::property* kept = comp::layer_property ( each, property );

		return kept ? kept->keys.count ( ) : -1;
	}

	return -1;
}

bool proof::script_plugins_run_and_reload ( ) {
	base::writer out;
	base::writer sound_path;
	base::writer csv_path;
	base::writer live;
	base::writer script;
	media::sound track;
	base::list < uint8_t > file;
	draw::canvas frame;
	bool ok = true;

	comp::project_reset ( );
	ok = actions::script_run ( "plugin_load path=sdk/samples/scripts/neon_glow\nplugin_load path=sdk/samples/scripts/soft_wipe\nplugin_load path=sdk/samples/scripts/beat_bounce\nplugin_load path=sdk/samples/scripts/csv_titles\nplugin_load path=sdk/samples/scripts/lower_third", out ) == 0 && ok;
	ok = actions::script_run ( "comp_create name=Scripted width=320 height=180 duration=6 rate=24\nlayer_add_text name=Sign text=OPEN size=60 color=#ffffff\nneon_glow layer=Sign color=#33ffcc size=12", out ) == 0 && ok;

	comp::composition* scripted = comp::project_find ( "Scripted" );
	bool glowing = scripted && !scripted->layers.empty ( ) && scripted->layers [ 0 ].effects.count ( ) == 3;

	ok = actions::script_run ( "layer_add_solid name=Plate color=#ff0000\ncomp_time time=1\nsoft_wipe_in layer=Plate seconds=2 angle=45", out ) == 0 && ok;
	ok = plugin_frame ( "Scripted", 1.0, frame ) && ok;

	float hidden = plugin_pixel ( frame, 160, 90, 0 );

	ok = plugin_frame ( "Scripted", 3.5, frame ) && ok;

	float shown = plugin_pixel ( frame, 160, 90, 0 );
	bool wiped = hidden < 0.05f && shown > 0.95f && plugin_layer_keys ( "Scripted", "Plate", "fx1.progress" ) == 2;

	temp_path ( "slate_proof_plugin_beat.wav", sound_path );
	beat_track ( track, 120.0, 0.25, 6.0 );
	ok = media::wav_write ( track, 16, file ) && host::write_file ( sound_path.get ( ), file.data ( ), file.count ( ) ) && ok;
	script.add ( "footage_import path=\"" ).add ( sound_path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_plugin_beat.wav\nbeat_bounce layer=Sign strength=20" );
	ok = actions::script_run ( script.get ( ), out ) == 0 && ok;

	int32_t bounces = plugin_layer_keys ( "Scripted", "Sign", "scale" );
	bool bounced = bounces >= 20;

	temp_path ( "slate_proof_titles.csv", csv_path );
	const char* rows = "start,end,text\n0,2,Hello\n2,4,\"World, again\"\n";

	ok = host::write_file ( csv_path.get ( ), rows, base::length ( rows ) ) && ok;
	script.clear ( );
	script.add ( "import_csv_titles path=\"" ).add ( csv_path.get ( ) ).add ( "\" size=40" );

	int32_t before = scripted ? scripted->layers.count ( ) : 0;

	ok = actions::script_run ( script.get ( ), out ) == 0 && ok;
	scripted = comp::project_find ( "Scripted" );

	bool titled = scripted && scripted->layers.count ( ) == before + 2 && scripted->layers [ 0 ].name.is ( "Title 2" ) && base::absolute ( scripted->layers [ 0 ].in_point - 2.0 ) < 0.001;
	int32_t steps = comp::history_now.past.count ( );

	ok = actions::script_run ( "plugin_load path=sdk/samples/scripts/note_stamp\nplugin_tool_use tool=note_stamp x=50 y=60 to_x=150 to_y=60", out ) == 0 && ok;
	scripted = comp::project_find ( "Scripted" );

	bool stamped = scripted && scripted->layers.count ( ) >= 2 && scripted->layers [ 0 ].name.is ( "Note 1 line" ) && scripted->layers [ 1 ].name.is ( "Note 1" ) && comp::history_now.past.count ( ) == steps + 1;

	comp::history_undo ( );
	scripted = comp::project_find ( "Scripted" );
	stamped = stamped && scripted && !scripted->layers [ 0 ].name.is ( "Note 1 line" ) && !scripted->layers [ 1 ].name.is ( "Note 1" );

	if ( !stamped )
		host::print ( "the note stamp tool did not drop its note and line as one undo step\n" );

	ok = ok && stamped;
	steps = comp::history_now.past.count ( );
	ok = actions::script_run ( "plugin_load path=sdk/samples/scripts/backdrops\nlayer_add_sunset_backdrop", out ) == 0 && ok;
	scripted = comp::project_find ( "Scripted" );

	bool backdrop = scripted && scripted->layers [ 0 ].name.is ( "Sunset backdrop" ) && scripted->layers [ 0 ].effects.count ( ) == 1 && comp::history_now.past.count ( ) == steps + 1;

	if ( !backdrop )
		host::print ( "the sunset backdrop layer type did not add its layer as one undo step\n" );

	comp::history_undo ( );
	ok = ok && backdrop;
	steps = comp::history_now.past.count ( );
	ok = actions::script_run ( "comp_time time=0\nlower_third name=Ada title=Engineer", out ) == 0 && ok;

	bool third = plugin_layer_keys ( "Scripted", "Ada bar", "position" ) == 4 && plugin_layer_keys ( "Scripted", "Ada title", "position" ) == 4 && comp::history_now.past.count ( ) == steps + 1;

	ok = actions::script_run ( "plugin_panel_press panel=\"Lower thirds\" item=Guest", out ) == 0 && ok;
	third = third && plugin_layer_keys ( "Scripted", "Robin Hale bar", "position" ) == 4 && plugin_layer_keys ( "Scripted", "Sam Ortiz bar", "position" ) < 0;
	ok = actions::script_run ( "lower_third_host", out ) == 0 && ok;

	const actions::action* host_item = plugins::menu_action ( "lower_third_host" );

	third = third && plugin_layer_keys ( "Scripted", "Sam Ortiz bar", "position" ) == 4 && host_item && base::equal ( host_item->menu, "Layer" ) && base::equal ( host_item->group, "Lower third" ) && base::equal ( host_item->title, "Host" );

	temp_path ( "slate_proof_live_plugin", live );
	host::make_folder ( live.get ( ) );

	base::writer manifest;
	base::writer source;
	base::json args;
	base::json result;
	base::writer error;

	manifest.add ( live.get ( ) ).add ( "/plugin.json" );
	source.add ( live.get ( ) ).add ( "/hello.ssc" );
	const char* first_manifest = "{\"name\": \"Live\", \"actions\": [{\"name\": \"live_hello\", \"script\": \"hello.ssc\"}]}";
	const char* second_manifest = "{\"name\": \"Live\", \"actions\": [{\"name\": \"live_bye\", \"script\": \"hello.ssc\"}], \"panels\": [{\"name\": \"live_panel\", \"items\": [{\"button\": \"Bye\", \"action\": \"live_bye\"}]}]}";

	ok = host::write_file ( manifest.get ( ), first_manifest, base::length ( first_manifest ) ) && ok;
	ok = host::write_file ( source.get ( ), "print(\"one\")", 12 ) && ok;
	ok = plugins::plugin_load ( live.get ( ), error ) && ok;
	args.kind = base::json_kind::OBJECT;

	bool first = actions::registry_call ( "live_hello", args, result, error ) && base::equal ( base::json_text ( result, "output", "" ), "one\n" );

	ok = host::write_file ( source.get ( ), "print(\"two\")", 12 ) && ok;

	bool second = actions::registry_call ( "live_hello", args, result, error ) && base::equal ( base::json_text ( result, "output", "" ), "two\n" );

	host::sleep_for ( 0.05 );
	ok = host::write_file ( manifest.get ( ), second_manifest, base::length ( second_manifest ) ) && ok;

	bool reloaded = plugins::script_reload ( ) >= 1;
	bool added = actions::registry_call ( "live_bye", args, result, error ) && actions::script_run ( "plugin_panel_press panel=live_panel item=Bye", out ) == 0;
	base::writer gone_error;
	bool gone = !actions::registry_call ( "live_hello", args, result, gone_error ) && base::find ( gone_error.get ( ), "no longer" ) >= 0;

	if ( !glowing || !wiped || !bounced || !titled || !third || !first || !second || !reloaded || !added || !gone ) {
		base::writer said;

		said.add ( "script plugins: glow " ).add ( glowing ? "ok" : "no" ).add ( ", wipe " ).add ( wiped ? "ok" : "no" ).add ( ", bounce " ).number ( bounces ).add ( ", titles " ).add ( titled ? "ok" : "no" ).add ( ", lower third " ).add ( third ? "ok" : "no" ).add ( ", live " ).add ( first ? "1" : "-" ).add ( second ? "2" : "-" ).add ( reloaded ? "r" : "-" ).add ( added ? "a" : "-" ).add ( gone ? "g" : "-" ).add ( "\n" ).add ( error.size ( ) ? error.get ( ) : "" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	ok = ok && glowing && wiped && bounced && titled && third && first && second && reloaded && added && gone;
	host::remove_file ( source.get ( ) );
	host::remove_file ( manifest.get ( ) );
	host::remove_file ( sound_path.get ( ) );
	host::remove_file ( csv_path.get ( ) );
	comp::project_reset ( );

	if ( !ok )
		host::print ( out.size ( ) ? out.get ( ) : "script plugins failed\n" );

	return ok;
}