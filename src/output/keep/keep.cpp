#include "output/keep/keep.h"
#include "output/queue/queue.h"
#include "output/preset/preset.h"
#include "media/color/spaces/spaces.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void output::queue_keep_write ( base::json& out ) {
	base::json& list = base::json_set ( out, "renders" );

	list.kind = base::json_kind::ARRAY;

	for ( const job& each : queue_now.jobs ) {
		base::json& made = base::json_add ( list );
		bool finished = each.state == job_state::DONE || each.state == job_state::FAILED || each.state == job_state::CANCELED;

		base::json_put ( made, "comp", static_cast < double > ( each.source ) );
		base::json_put ( made, "path", each.path.get ( ) );
		base::json_put ( made, "format", each.format.get ( ) );
		base::json_put ( made, "codec", each.codec.get ( ) );
		base::json_put ( made, "from", each.from );
		base::json_put ( made, "to", each.to );
		base::json_put ( made, "scale", static_cast < double > ( each.scale ) );
		base::json_put ( made, "width", static_cast < double > ( each.width ) );
		base::json_put ( made, "height", static_cast < double > ( each.height ) );
		base::json_put ( made, "rate", each.rate );
		base::json_put ( made, "fit", fit_names [ base::clamp ( each.fit, 0, 2 ) ] );
		base::json_put ( made, "quality", static_cast < double > ( each.quality ) );
		base::json_put ( made, "progressive", each.progressive );
		base::json_put ( made, "space", media::spaces [ base::clamp ( each.space, 0, media::space_count - 1 ) ].name );
		base::json_put ( made, "state", finished ? job_state_names [ static_cast < int32_t > ( each.state ) ] : "waiting" );

		if ( !each.note.empty ( ) )
			base::json_put ( made, "note", each.note.get ( ) );
	}
}

void output::queue_keep_read ( const base::json& from ) {
	const base::json* list = base::json_find ( from, "renders" );

	queue_reset ( );

	for ( int32_t i = 0; list && i < list->items.count ( ); i++ ) {
		const base::json& each = list->items [ i ];
		const comp::composition* source = comp::project_comp ( static_cast < uint64_t > ( base::json_number ( each, "comp", 0.0 ) ) );
		const char* state = base::json_text ( each, "state", "waiting" );
		int32_t space = media::space_find ( base::json_text ( each, "space", "srgb" ) );

		if ( !source )
			continue;

		int32_t fit = fit_find ( base::json_text ( each, "fit", "fit" ) );
		job& made = queue_add ( *source, base::json_text ( each, "path", "" ), base::json_text ( each, "format", "png" ), base::json_number ( each, "from", 0.0 ), base::json_number ( each, "to", source->duration ), static_cast < int32_t > ( base::json_number ( each, "scale", 100.0 ) ), static_cast < int32_t > ( base::json_number ( each, "width", 0.0 ) ), static_cast < int32_t > ( base::json_number ( each, "height", 0.0 ) ), base::json_number ( each, "rate", 0.0 ), fit >= 0 ? fit : 0 );

		made.codec = base::text ( base::json_text ( each, "codec", "jpeg" ) );
		made.quality = static_cast < int32_t > ( base::clamp ( base::json_number ( each, "quality", 90.0 ), 1.0, 100.0 ) );
		made.progressive = base::json_flag ( each, "progressive", false );
		made.space = space >= 0 ? space : 0;
		made.note = base::text ( base::json_text ( each, "note", "" ) );

		if ( base::equal ( state, "done" ) ) {
			made.state = job_state::DONE;
			made.done = made.total;
		} else if ( base::equal ( state, "failed" ) ) {
			made.state = job_state::FAILED;
		} else if ( base::equal ( state, "canceled" ) ) {
			made.state = job_state::CANCELED;
		}
	}
}