#include "shell/app/app.h"
#include "shell/theme/theme.h"
#include "shell/capture/capture.h"
#include "render/type/type.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const char* shell::argument_after ( const platform::arguments& given, const char* name ) {
	for ( int32_t i = 1; i + 1 < given.count; i++ )
		if ( base::equal ( given.items [ i ], name ) )
			return given.items [ i + 1 ];

	return nullptr;
}

bool shell::argument_has ( const platform::arguments& given, const char* name ) {
	for ( int32_t i = 1; i < given.count; i++ )
		if ( base::equal ( given.items [ i ], name ) )
			return true;

	return false;
}

int32_t shell::run ( const platform::arguments& given ) {
	if ( argument_has ( given, "--version" ) ) {
		base::writer line;

		platform::print ( line.add ( "Slate " ).add ( version ).add ( "\n" ).get ( ) );

		return 0;
	}

	const char* capture = argument_after ( given, "--capture" );

	if ( capture ) {
		render::surface frame;

		theme_set ( !argument_has ( given, "--light" ) );
		render::surface_size ( frame, 960, 320 );
		render::clear ( frame, ink ( tone::WINDOW ) );
		render::fill_round ( frame, render::rect { 16.0f, 16.0f, 928.0f, 288.0f }, radius_panel, ink ( tone::PANEL ) );
		render::outline_round ( frame, render::rect { 16.0f, 16.0f, 928.0f, 288.0f }, radius_panel, 1.0f, ink ( tone::LINE ) );
		render::type_draw ( frame, "Composition", render::type_role::CAPTION, 32.0f, 40.0f, ink ( tone::INK_SOFT ), 1.0f );
		render::type_draw ( frame, "The quick brown fox jumps over the lazy dog 0123456789", render::type_role::BODY, 32.0f, 72.0f, ink ( tone::INK ), 1.0f );
		render::type_draw ( frame, "Layers, keyframes and effects: Slate 0.1", render::type_role::STRONG, 32.0f, 100.0f, ink ( tone::INK ), 1.0f );
		render::type_draw ( frame, "The quick brown fox jumps over the lazy dog 0123456789", render::type_role::BODY, 32.0f, 140.0f, ink ( tone::INK ), 1.5f );
		render::type_draw ( frame, "Trimmed text that is far too long for its box", render::type_role::BODY, 32.0f, 180.0f, ink ( tone::INK_SOFT ), 1.0f, 160.0f );
		render::fill_round ( frame, render::rect { 32.0f, 216.0f, 96.0f, 28.0f }, radius_control, ink ( tone::ACCENT ) );
		render::type_draw ( frame, "Render", render::type_role::STRONG, 60.0f, 230.0f, ink ( tone::ACCENT_INK ), 1.0f );
		render::outline_round ( frame, render::rect { 136.0f, 216.0f, 96.0f, 28.0f }, radius_control, 1.0f, ink ( tone::LINE ) );
		render::type_draw ( frame, "Cancel", render::type_role::BODY, 164.0f, 230.0f, ink ( tone::INK ), 1.0f );

		return save_surface ( frame, capture ) ? 0 : 1;
	}

	return 0;
}