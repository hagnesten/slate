#include "workbench/views/info_view/info_view.h"
#include "workbench/views/inspector/inspector.h"
#include "workbench/preview/preview.h"
#include "comp/compose/compose.h"
#include "comp/handles/handles.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/icons/icons.h"
#include "base/math/math.h"

workbench::info_state workbench::info_now;

void workbench::info_point ( draw::rect canvas, const comp::composition& open ) {
	info_now.over = canvas.w > 0.0f && canvas.h > 0.0f && studio::stage_over ( canvas );

	if ( !info_now.over )
		return;

	info_now.x = ( studio::stage_now.mouse.x - canvas.x ) / canvas.w * static_cast < float > ( open.width );
	info_now.y = ( studio::stage_now.mouse.y - canvas.y ) / canvas.h * static_cast < float > ( open.height );
}

bool workbench::info_read ( comp::composition& open, float x, float y, info_reading& out ) {
	out.valid = false;
	out.x = x;
	out.y = y;

	int32_t px = static_cast < int32_t > ( base::floor ( x ) );
	int32_t py = static_cast < int32_t > ( base::floor ( y ) );

	if ( px < 0 || py < 0 || px >= open.width || py >= open.height )
		return false;

	uint64_t stamp = preview_key ( );

	if ( info_now.comp != open.id || info_now.time != open.time || info_now.stamp != stamp || info_now.frame.width != open.width || info_now.frame.height != open.height ) {
		comp::layer_guides_now = false;
		comp::compose_frame ( open, open.time, info_now.frame );
		comp::layer_guides_now = true;
		info_now.comp = open.id;
		info_now.time = open.time;
		info_now.stamp = stamp;
	}

	if ( info_now.frame.width != open.width || info_now.frame.height != open.height )
		return false;

	const float* pixel = info_now.frame.rgba.data ( ) + ( static_cast < int64_t > ( py ) * info_now.frame.width + px ) * 4;

	for ( int32_t c = 0; c < 4; c++ )
		out.linear [ c ] = pixel [ c ];

	out.pixel = draw::canvas_pixel ( info_now.frame, px, py );

	const comp::layer* picked = comp::handle_pick ( open, open.time, x, y );

	out.layer = base::text ( picked ? picked->name.get ( ) : "" );
	out.valid = true;

	return true;
}

void workbench::info_row ( draw::rect& area, const char* name, const char* value, bool strong ) {
	float tall = studio::px ( 24.0f );
	float pad = studio::px ( 12.0f );

	if ( area.h < tall )
		return;

	draw::rect row = studio::cut_top ( area, tall );

	studio::label ( draw::rect { row.x + pad, row.y, studio::px ( 88.0f ), row.h }, name, draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );
	studio::label ( draw::rect { row.x + pad + studio::px ( 92.0f ), row.y, row.w - pad * 2.0f - studio::px ( 92.0f ), row.h }, value, strong ? draw::type_role::NUMBERS : draw::type_role::BODY, studio::ink ( studio::tone::INK ), studio::align::RIGHT );
}

void workbench::info_view ( draw::rect area ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	draw::rect body = studio::pane ( area, "Info", nullptr, draw::icon::INSPECTOR );

	if ( !open ) {
		studio::pane_hint ( body, "No composition open", "Open a composition and move the pointer over the viewer" );

		return;
	}

	bool live = info_now.over;
	float x = live ? info_now.x : info_now.pin_x;
	float y = live ? info_now.y : info_now.pin_y;
	info_reading reading;

	if ( live || info_now.pinned )
		info_read ( *open, x, y, reading );

	inspector_caption ( studio::cut_top ( body, studio::px ( studio::row_default ) ), live ? "Under the pointer" : info_now.pinned ? "At the pinned point" : "Pointer" );

	if ( !reading.valid ) {
		info_row ( body, "Color", "Move the pointer over the picture", false );
	} else {
		draw::surface& target = *studio::stage_now.target;
		float pad = studio::px ( 12.0f );
		draw::rect swatch = studio::cut_top ( body, studio::px ( 40.0f ) );
		draw::rect chip { swatch.x + pad, swatch.y + studio::px ( 6.0f ), studio::px ( 72.0f ), studio::px ( 28.0f ) };
		base::writer hex;
		base::writer bytes;
		base::writer floats;
		base::writer where;

		draw::fill_round ( target, chip, studio::px ( 4.0f ), draw::from_hex ( reading.pixel & 0xFFFFFFu ) );
		draw::outline_round ( target, chip, studio::px ( 4.0f ), 1.0f, studio::ink ( studio::tone::LINE ) );
		hex.add ( "#" ).hex ( reading.pixel & 0xFFFFFFu, 6 );
		studio::label ( draw::rect { chip.x + chip.w + pad, swatch.y, swatch.w - chip.w - pad * 3.0f, swatch.h }, hex.get ( ), draw::type_role::STRONG, studio::ink ( studio::tone::INK ), studio::align::RIGHT );

		bytes.number ( static_cast < int32_t > ( ( reading.pixel >> 16 ) & 0xFF ) ).add ( "  " ).number ( static_cast < int32_t > ( ( reading.pixel >> 8 ) & 0xFF ) ).add ( "  " ).number ( static_cast < int32_t > ( reading.pixel & 0xFF ) ).add ( "  " ).number ( static_cast < int32_t > ( reading.pixel >> 24 ) );
		info_row ( body, "R G B A", bytes.get ( ), true );

		for ( int32_t c = 0; c < 4; c++ )
			floats.add ( c ? "  " : "" ).fixed ( reading.linear [ c ], 3 );

		info_row ( body, "Linear", floats.get ( ), true );
		where.number ( static_cast < int32_t > ( base::floor ( reading.x ) ) ).add ( ", " ).number ( static_cast < int32_t > ( base::floor ( reading.y ) ) );
		info_row ( body, "X, Y", where.get ( ), true );
		info_row ( body, "Layer", reading.layer.empty ( ) ? "None" : reading.layer.get ( ), false );
	}

	inspector_caption ( studio::cut_top ( body, studio::px ( studio::row_default ) ), "Composition" );

	base::writer shape;
	base::writer moment;

	bool whole_rate = open->rate == static_cast < double > ( static_cast < int64_t > ( open->rate ) );

	shape.number ( open->width ).add ( " x " ).number ( open->height ).add ( ", " ).fixed ( open->rate, whole_rate ? 0 : 3 ).add ( " fps" );
	moment.fixed ( open->time, 3 ).add ( " s, frame " ).number ( static_cast < int32_t > ( open->time * open->rate + 0.0001 ) );
	info_row ( body, "Name", open->name.get ( ), false );
	info_row ( body, "Size", shape.get ( ), true );
	info_row ( body, "Time", moment.get ( ), true );

	const comp::layer* chosen = nullptr;

	for ( const comp::layer& each : open->layers )
		if ( each.id == comp::project_now.selected )
			chosen = &each;

	info_row ( body, "Selected", chosen ? chosen->name.get ( ) : "None", false );
}