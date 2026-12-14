#include "proof/plugin_proof/plugin_proof.h"
#include "plugins/plugin_host/plugin_host.h"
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

	const char* sources [ 6 ] = { "sdk/samples/glow/glow.c", "sdk/samples/block_wipe/block_wipe.c", "sdk/samples/beat_pulse/beat_pulse.c", "sdk/samples/star_field/star_field.c", "sdk/samples/ppm_import/ppm_import.c", "sdk/tests/crash/crash.c" };
	const char* names [ 6 ] = { "glow", "block_wipe", "beat_pulse", "star_field", "ppm_import", "crash" };

	for ( int32_t i = 0; i < 6; i++ ) {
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
	ok = actions::script_run ( "comp_open comp=Plugged\nsample_star_field count=3 seed=4", out ) == 0 && ok;
	ok = ok && comp::project_find ( "Plugged" ) && comp::project_find ( "Plugged" )->layers.count ( ) == 5;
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