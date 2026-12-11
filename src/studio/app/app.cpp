#include "studio/app/app.h"
#include "studio/theme/theme.h"
#include "studio/capture/capture.h"
#include "proof/runner/runner.h"
#include "draw/type/type.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const char* studio::argument_after ( const host::arguments& given, const char* name ) {
	for ( int32_t i = 1; i + 1 < given.count; i++ )
		if ( base::equal ( given.items [ i ], name ) )
			return given.items [ i + 1 ];

	return nullptr;
}

bool studio::argument_has ( const host::arguments& given, const char* name ) {
	for ( int32_t i = 1; i < given.count; i++ )
		if ( base::equal ( given.items [ i ], name ) )
			return true;

	return false;
}

int32_t studio::run ( const host::arguments& given ) {
	if ( argument_has ( given, "--version" ) ) {
		base::writer line;

		host::print ( line.add ( "Slate " ).add ( version ).add ( "\n" ).get ( ) );

		return 0;
	}

	if ( argument_has ( given, "--self-test" ) )
		return proof::run_all ( argument_after ( given, "--only" ) ) == 0 ? 0 : 1;

	const char* capture = argument_after ( given, "--capture" );

	if ( capture ) {
		draw::surface frame;

		theme_set ( !argument_has ( given, "--light" ) );
		draw::surface_size ( frame, 960, 320 );
		draw::clear ( frame, ink ( tone::WINDOW ) );
		draw::fill_round ( frame, draw::rect { 16.0f, 16.0f, 928.0f, 288.0f }, radius_panel, ink ( tone::PANEL ) );
		draw::outline_round ( frame, draw::rect { 16.0f, 16.0f, 928.0f, 288.0f }, radius_panel, 1.0f, ink ( tone::LINE ) );
		draw::type_draw ( frame, "Composition", draw::type_role::CAPTION, 32.0f, 40.0f, ink ( tone::INK_SOFT ), 1.0f );
		draw::type_draw ( frame, "The quick brown fox jumps over the lazy dog 0123456789", draw::type_role::BODY, 32.0f, 72.0f, ink ( tone::INK ), 1.0f );
		draw::type_draw ( frame, "Layers, keyframes and effects: Slate 0.1", draw::type_role::STRONG, 32.0f, 100.0f, ink ( tone::INK ), 1.0f );
		draw::type_draw ( frame, "The quick brown fox jumps over the lazy dog 0123456789", draw::type_role::BODY, 32.0f, 140.0f, ink ( tone::INK ), 1.5f );
		draw::type_draw ( frame, "Trimmed text that is far too long for its box", draw::type_role::BODY, 32.0f, 180.0f, ink ( tone::INK_SOFT ), 1.0f, 160.0f );
		draw::fill_round ( frame, draw::rect { 32.0f, 216.0f, 96.0f, 28.0f }, radius_control, ink ( tone::ACCENT ) );
		draw::type_draw ( frame, "Render", draw::type_role::STRONG, 60.0f, 230.0f, ink ( tone::ACCENT_INK ), 1.0f );
		draw::outline_round ( frame, draw::rect { 136.0f, 216.0f, 96.0f, 28.0f }, radius_control, 1.0f, ink ( tone::LINE ) );
		draw::type_draw ( frame, "Cancel", draw::type_role::BODY, 164.0f, 230.0f, ink ( tone::INK ), 1.0f );

		return save_surface ( frame, capture ) ? 0 : 1;
	}

	return 0;
}