#include "workbench/views/thumbs/thumbs.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "studio/stage/stage.h"
#include "studio/theme/theme.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

workbench::thumbs_state workbench::thumbs_now;

workbench::thumb* workbench::thumb_find ( const char* name ) {
	for ( thumb& each : thumbs_now.made )
		if ( each.name.is ( name ) )
			return &each;

	return nullptr;
}

void workbench::thumb_shrink ( const draw::canvas& from, int32_t width, draw::canvas& out ) {
	int32_t height = base::most ( from.height * width / base::most ( from.width, 1 ), 1 );

	draw::canvas_size ( out, width, height );

	for ( int32_t y = 0; y < height; y++ ) {
		int32_t y0 = y * from.height / height;
		int32_t y1 = base::most ( ( y + 1 ) * from.height / height, y0 + 1 );

		for ( int32_t x = 0; x < width; x++ ) {
			int32_t x0 = x * from.width / width;
			int32_t x1 = base::most ( ( x + 1 ) * from.width / width, x0 + 1 );
			float sum [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

			for ( int32_t sy = y0; sy < y1; sy++ )
				for ( int32_t sx = x0; sx < x1; sx++ )
					for ( int32_t c = 0; c < 4; c++ )
						sum [ c ] += from.rgba [ ( sy * from.width + sx ) * 4 + c ];

			for ( int32_t c = 0; c < 4; c++ )
				out.rgba [ ( y * width + x ) * 4 + c ] = sum [ c ] / static_cast < float > ( ( y1 - y0 ) * ( x1 - x0 ) );
		}
	}
}

void workbench::thumb_make ( const char* name, const char* group, int32_t mark ) {
	comp::project kept = static_cast < comp::project&& > ( comp::project_now );
	comp::history kept_history = static_cast < comp::history&& > ( comp::history_now );
	uint64_t stamp = comp::project_stamp;
	base::json args;
	base::json result;
	base::writer error;
	draw::canvas frame;

	thumb_forget ( name );

	thumb& made = thumbs_now.made.emplace ( );

	made.name = base::text ( name );
	made.mark = mark;
	comp::project_now = comp::project { };
	comp::history_now = comp::history { };
	args.kind = base::json_kind::OBJECT;
	base::json_put ( args, "name", name );
	base::json_put ( args, "title", "Title" );
	base::json_put ( args, "subtitle", "Second line" );

	if ( actions::registry_call ( "template_apply", args, result, error ) ) {
		const comp::composition* built = comp::project_comp ( comp::project_now.active );

		if ( built && built->width > 0 && built->height > 0 ) {
			float kept_draft = comp::compose_now.draft;

			if ( comp::compose_draftable ( *built, true ) )
				comp::compose_now.draft = base::clamp ( thumb_width * 2.0f / static_cast < float > ( base::most ( built->width, built->height ) ), 0.125f, 1.0f );

			comp::compose_frame ( *built, built->duration * ( base::equal_loose ( group, "Transitions" ) ? 0.3 : 0.6 ), frame );
			comp::compose_now.draft = kept_draft;
			thumb_shrink ( frame, built->width >= built->height ? 128 : base::most ( 128 * built->width / built->height, 8 ), made.picture );
		}
	}

	comp::project_now = static_cast < comp::project&& > ( kept );
	comp::history_now = static_cast < comp::history&& > ( kept_history );
	comp::project_stamp = stamp;
}

void workbench::thumb_forget ( const char* name ) {
	for ( int32_t i = 0; i < thumbs_now.made.count ( ); i++ ) {
		if ( !thumbs_now.made [ i ].name.is ( name ) )
			continue;

		thumbs_now.made [ i ] = thumbs_now.made.back ( );
		thumbs_now.made.pop ( );

		return;
	}
}

bool workbench::thumb_draw ( const char* name, int32_t mark, draw::rect box ) {
	draw::surface& target = *studio::stage_now.target;
	const thumb* found = thumb_find ( name );

	draw::fill ( target, box, studio::ink ( studio::tone::SUNKEN ) );

	if ( !found || found->mark != mark )
		return false;

	if ( found->picture.width > 0 ) {
		float scale = base::least ( box.w / static_cast < float > ( found->picture.width ), box.h / static_cast < float > ( found->picture.height ) );
		float wide = base::round ( static_cast < float > ( found->picture.width ) * scale );
		float tall = base::round ( static_cast < float > ( found->picture.height ) * scale );

		draw::canvas_show ( found->picture, target, draw::rect { box.x + base::round ( ( box.w - wide ) * 0.5f ), box.y + base::round ( ( box.h - tall ) * 0.5f ), wide, tall } );
	}

	return true;
}