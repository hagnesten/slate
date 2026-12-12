#include "studio/record/record.h"
#include "studio/frame/frame.h"
#include "studio/stage/stage.h"
#include "studio/menus/menus.h"
#include "studio/watch/watch.h"
#include "output/queue/queue.h"
#include "studio/finder/finder.h"
#include "studio/theme/theme.h"
#include "studio/scale/scale.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/rail/rail.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "draw/strokes/strokes.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

studio::record_state studio::record_now;

void studio::record_begin ( int32_t width, int32_t height ) {
	record_now = record_state { };
	record_now.width = width;
	record_now.height = height;
	record_now.x = static_cast < float > ( width ) * 0.5f;
	record_now.y = static_cast < float > ( height ) * 0.5f;
	draw::surface_size ( record_now.page, width, height );
	draw::surface_size ( record_now.shown, width, height );
	media::gif_begin ( record_now.film, width, height );
	stage_forget ( );
	finder_close ( );
	menus_now.open = -1;
}

void studio::record_cursor ( draw::surface& target, float x, float y ) {
	draw::color dark = draw::from_hex ( 0x101214 );
	draw::color light = draw::from_hex ( 0xFFFFFF );

	target.clip = draw::rect { 0.0f, 0.0f, static_cast < float > ( target.width ), static_cast < float > ( target.height ) };
	draw::triangle ( target, x - 1.5f, y - 3.0f, x - 1.5f, y + 20.0f, x + 5.0f, y + 15.0f, dark );
	draw::triangle ( target, x - 1.5f, y - 3.0f, x + 5.0f, y + 15.0f, x + 15.0f, y + 13.5f, dark );
	draw::triangle ( target, x, y, x, y + 17.0f, x + 4.5f, y + 13.0f, light );
	draw::triangle ( target, x, y, x + 4.5f, y + 13.0f, x + 11.5f, y + 12.0f, light );
}

void studio::record_step ( bool down, bool pressed, bool released ) {
	pointer mouse;

	mouse.inside = true;
	mouse.x = base::round ( record_now.x );
	mouse.y = base::round ( record_now.y );
	mouse.down = down;
	mouse.pressed = pressed;
	mouse.released = released;
	stage_begin ( record_now.page, mouse, record_now.time );
	frame_draw ( );
	stage_end ( );
	record_now.shown.pixels = record_now.page.pixels;
	if ( !watch_now.on )
		record_cursor ( record_now.shown, mouse.x, mouse.y );

	media::gif_frame ( record_now.film, record_now.shown.pixels.data ( ), 3 );
	record_now.time += 0.03;
}

void studio::record_hold ( int32_t frames ) {
	for ( int32_t i = 0; i < frames; i++ )
		record_step ( false, false, false );
}

void studio::record_move ( float x, float y, int32_t frames ) {
	float from_x = record_now.x;
	float from_y = record_now.y;

	for ( int32_t i = 1; i <= frames; i++ ) {
		float t = ease_at ( motion_ease::IN_OUT, static_cast < float > ( i ) / static_cast < float > ( frames ) );

		record_now.x = base::mix ( from_x, x, t );
		record_now.y = base::mix ( from_y, y, t );
		record_step ( false, false, false );
	}
}

void studio::record_click ( ) {
	record_step ( true, true, false );
	record_step ( true, false, false );
	record_step ( false, false, true );
}

void studio::record_drag ( float x, float y, int32_t frames ) {
	float from_x = record_now.x;
	float from_y = record_now.y;

	record_step ( true, true, false );

	for ( int32_t i = 1; i <= frames; i++ ) {
		float t = ease_at ( motion_ease::IN_OUT, static_cast < float > ( i ) / static_cast < float > ( frames ) );

		record_now.x = base::mix ( from_x, x, t );
		record_now.y = base::mix ( from_y, y, t );
		record_step ( true, false, false );
	}

	record_step ( false, false, true );
}

void studio::record_key ( host::key code, uint32_t letter, bool ctrl ) {
	stage_feed ( code, letter, ctrl, false );
	record_step ( false, false, false );
}

void studio::record_type ( const char* text ) {
	for ( int32_t i = 0; text [ i ]; i++ ) {
		record_key ( host::key::NONE, static_cast < uint32_t > ( text [ i ] ), false );
		record_step ( false, false, false );
	}
}

void studio::record_tool ( const char* name, const char* arguments ) {
	base::writer line;

	line.add ( "{\"jsonrpc\":\"2.0\",\"id\":" ).number ( watch_now.waiting.count ( ) + watch_now.handled + 1 ).add ( ",\"method\":\"tools/call\",\"params\":{\"name\":\"" ).add ( name ).add ( "\",\"arguments\":" ).add ( arguments ).add ( "}}" );
	watch_receive ( line.get ( ), line.size ( ) );
}

float studio::record_menu_x ( const char* name ) {
	float x = px ( rail_width );

	menus_gather ( );

	for ( int32_t i = 0; i < menus_now.count; i++ ) {
		float wide = label_width ( menus_now.names [ i ], draw::type_role::BODY ) + px ( 16.0f );

		if ( base::equal ( menus_now.names [ i ], name ) )
			return x + wide * 0.5f;

		x += wide;
	}

	return x;
}

bool studio::record_save ( const char* path ) {
	media::gif_end ( record_now.film );

	return host::write_file ( path, record_now.film.file.data ( ), record_now.film.file.count ( ) );
}

bool studio::record_demo ( const char* name, const char* path ) {
	base::writer out;

	comp::project_reset ( );
	theme_set ( true );
	scale_set ( 1.0f );
	frame_now.active = workspace::EDIT;

	if ( actions::script_run ( "comp_create name=Intro width=1920 height=1080 rate=30 duration=5\ncomp_set background=#14181d\nlayer_add_solid name=Stripe color=#e6c34a width=1920 height=12\nproperty_set layer=Stripe property=position value=960,760\nlayer_add_solid name=Card color=#2c3136 width=720 height=360\nproperty_set layer=Card property=rotation value=-6\nlayer_set layer=Card in=0.5 out=4\nlayer_add_solid name=Dot color=#e5484d width=96 height=96\nkey_add layer=Dot property=position time=0.5 value=640,400\nkey_add layer=Dot property=position time=3 value=1280,400 ease=ease\nlayer_select layer=Dot\ncomp_time time=1.5\ncomp_create name=Outro width=1080 height=1920\ncomp_open comp=Intro", out ) != 0 )
		return false;

	record_begin ( 1280, 800 );
	record_hold ( 12 );

	if ( base::equal ( name, "workspaces" ) ) {
		const int32_t order [ 5 ] = { 1, 2, 3, 6, 0 };

		for ( int32_t i = 0; i < 5; i++ ) {
			record_move ( 32.0f, 76.0f + 56.0f * static_cast < float > ( order [ i ] ), 12 );
			record_click ( );
			record_hold ( 16 );
		}
	} else if ( base::equal ( name, "menus" ) ) {
		record_move ( record_menu_x ( "Layer" ), 20.0f, 14 );
		record_click ( );
		record_hold ( 10 );
		record_move ( record_menu_x ( "Animation" ), 20.0f, 8 );
		record_hold ( 8 );
		record_move ( record_menu_x ( "View" ), 20.0f, 6 );
		record_hold ( 8 );
		record_move ( record_menu_x ( "View" ) + 24.0f, 56.0f, 8 );
		record_hold ( 4 );
		record_click ( );
		record_hold ( 20 );
		record_move ( 640.0f, 20.0f, 12 );
		record_click ( );
		record_hold ( 10 );
		record_type ( "solid" );
		record_hold ( 10 );
		record_key ( host::key::ENTER, 0, false );
		record_hold ( 22 );
		record_key ( host::key::T, 0, true );
		record_hold ( 18 );
	} else if ( base::equal ( name, "timeline" ) ) {
		record_move ( 200.0f, 570.0f, 14 );
		record_click ( );
		record_hold ( 8 );
		record_move ( 200.0f, 598.0f, 6 );
		record_click ( );
		record_hold ( 8 );
		record_move ( 80.0f, 542.0f, 10 );
		record_click ( );
		record_hold ( 12 );
		record_click ( );
		record_hold ( 10 );
		record_move ( 420.0f, 514.0f, 12 );
		record_drag ( 1100.0f, 514.0f, 40 );
		record_hold ( 6 );
		record_move ( 200.0f, 542.0f, 12 );
		record_click ( );
		record_move ( 1168.0f, 182.0f, 14 );
		record_drag ( 1048.0f, 182.0f, 30 );
		record_hold ( 14 );
	} else if ( base::equal ( name, "watch" ) ) {
		const char* hello = "{\"jsonrpc\":\"2.0\",\"id\":0,\"method\":\"initialize\",\"params\":{\"clientInfo\":{\"name\":\"Claude\"}}}";

		comp::project_reset ( );
		watch_reset ( );
		watch_now.on = true;
		record_now.x = 640.0f;
		record_now.y = 760.0f;
		watch_receive ( hello, base::length ( hello ) );
		record_hold ( 10 );
		record_tool ( "slate_comp_create", "{\"name\":\"Logo\",\"width\":1280,\"height\":720,\"duration\":3}" );
		record_tool ( "slate_comp_set", "{\"background\":\"#14181d\"}" );
		record_tool ( "slate_layer_add_shape", "{\"name\":\"Disc\",\"shape\":\"ellipse\",\"width\":260,\"color\":\"#e6c34a\"}" );
		record_tool ( "slate_fx_glow", "{\"threshold\":20,\"radius\":60}" );
		record_tool ( "slate_layer_add_text", "{\"text\":\"Slate\",\"size\":150,\"bold\":true,\"color\":\"#14181d\"}" );
		record_tool ( "slate_property_set", "{\"property\":\"position\",\"value\":\"640,412\"}" );
		record_tool ( "slate_key_add", "{\"layer\":\"Disc\",\"property\":\"scale\",\"time\":0,\"value\":\"0\"}" );
		record_tool ( "slate_key_add", "{\"layer\":\"Disc\",\"property\":\"scale\",\"time\":1,\"value\":\"100\",\"ease\":\"ease\"}" );
		record_tool ( "slate_expression_set", "{\"layer\":\"Slate\",\"property\":\"opacity\",\"expression\":\"ease(time, 0.6, 1.4, 0, 100)\"}" );
		record_tool ( "slate_comp_time", "{\"time\":1.5}" );
		record_tool ( "slate_layer_remove", "{\"layer\":\"Ghost\"}" );
		record_tool ( "slate_render_add", "{\"path\":\"logo.gif\",\"scale\":50}" );

		for ( int32_t i = 0; i < 600 && ( !watch_now.waiting.empty ( ) || watch_now.phase != 0 ); i++ )
			record_step ( false, false, false );

		record_hold ( 30 );
		watch_reset ( );
		output::queue_reset ( );
	} else {
		return false;
	}

	bool saved = record_save ( path );

	comp::project_reset ( );
	stage_forget ( );

	return saved;
}