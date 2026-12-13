#include "workbench/preview/preview.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "comp/proxy/proxy.h"
#include "base/memory/memory.h"
#include "base/math/math.h"

workbench::preview_state workbench::preview_now;

int64_t workbench::preview_index ( const comp::composition& open, double time ) {
	return static_cast < int64_t > ( base::most ( time, 0.0 ) * open.rate + 0.000001 );
}

uint64_t workbench::preview_key ( ) {
	uint64_t key = comp::project_stamp * 1000003u;

	if ( preview_now.region )
		key ^= ( static_cast < uint64_t > ( preview_now.region_x ) << 1 ) ^ ( static_cast < uint64_t > ( preview_now.region_y ) << 17 ) ^ ( static_cast < uint64_t > ( preview_now.region_w ) << 33 ) ^ ( static_cast < uint64_t > ( preview_now.region_h ) << 47 ) ^ 0x5bd1e995u;

	if ( preview_now.proxies )
		key ^= 0x9e3779b97f4a7c15ull;

	if ( !preview_now.drafts )
		key ^= 0xc2b2ae3d27d4eb4full;

	return key;
}

int64_t workbench::preview_bytes ( ) {
	int64_t total = 0;

	for ( const preview_frame& each : preview_now.frames )
		total += static_cast < int64_t > ( each.pixels.count ( ) ) * 4;

	return total;
}

workbench::preview_frame* workbench::preview_find ( const comp::composition& open, int64_t frame, int32_t width, int32_t height ) {
	uint64_t key = preview_key ( );

	for ( preview_frame& each : preview_now.frames ) {
		if ( each.comp != open.id || each.frame != frame || each.key != key || each.width != width || each.height != height )
			continue;

		each.used = ++preview_now.clock;

		return &each;
	}

	return nullptr;
}

void workbench::preview_trim ( ) {
	uint64_t key = preview_key ( );
	int64_t budget = preview_now.budget_mb * 1024 * 1024;

	for ( int32_t i = preview_now.frames.count ( ) - 1; i >= 0; i-- )
		if ( preview_now.frames [ i ].key != key )
			preview_now.frames.remove_at ( i );

	while ( !preview_now.frames.empty ( ) && preview_bytes ( ) > budget ) {
		int32_t oldest = 0;

		for ( int32_t i = 1; i < preview_now.frames.count ( ); i++ )
			if ( preview_now.frames [ i ].used < preview_now.frames [ oldest ].used )
				oldest = i;

		preview_now.frames.remove_at ( oldest );
	}
}

void workbench::preview_store ( const comp::composition& open, int64_t frame, const draw::canvas& picture, int32_t width, int32_t height ) {
	draw::surface made;

	if ( width <= 0 || height <= 0 || preview_now.budget_mb <= 0 )
		return;

	draw::surface_size_raw ( made, width, height );
	made.clip = draw::rect { 0.0f, 0.0f, static_cast < float > ( width ), static_cast < float > ( height ) };
	draw::canvas_show ( picture, made, made.clip );

	preview_frame* existing = preview_find ( open, frame, width, height );
	preview_frame& slot = existing ? *existing : preview_now.frames.emplace ( );

	slot.comp = open.id;
	slot.frame = frame;
	slot.key = preview_key ( );
	slot.width = width;
	slot.height = height;
	slot.used = ++preview_now.clock;
	slot.pixels = static_cast < base::list < uint32_t >&& > ( made.pixels );
	preview_trim ( );
}

void workbench::preview_show ( const preview_frame& cached, draw::surface& target, draw::rect area ) {
	int32_t left = static_cast < int32_t > ( area.x );
	int32_t top = static_cast < int32_t > ( area.y );
	int32_t x0 = base::most ( left, base::most ( static_cast < int32_t > ( target.clip.x ), 0 ) );
	int32_t y0 = base::most ( top, base::most ( static_cast < int32_t > ( target.clip.y ), 0 ) );
	int32_t x1 = base::least ( left + cached.width, base::least ( static_cast < int32_t > ( target.clip.x + target.clip.w ), target.width ) );
	int32_t y1 = base::least ( top + cached.height, base::least ( static_cast < int32_t > ( target.clip.y + target.clip.h ), target.height ) );

	if ( x1 <= x0 )
		return;

	for ( int32_t y = y0; y < y1; y++ )
		base::copy ( target.pixels.data ( ) + y * target.width + x0, cached.pixels.data ( ) + ( y - top ) * cached.width + ( x0 - left ), static_cast < size_t > ( x1 - x0 ) * 4 );
}

float workbench::preview_draft ( const comp::composition& open ) {
	int32_t width = preview_now.view_w;
	int32_t height = preview_now.view_h;

	if ( !preview_now.drafts || preview_now.region || width <= 0 || height <= 0 || !comp::compose_draftable ( open ) )
		return 1.0f;

	if ( width * 4 <= open.width && height * 4 <= open.height )
		return 0.25f;

	if ( width * 2 <= open.width && height * 2 <= open.height )
		return 0.5f;

	return 1.0f;
}

void workbench::preview_compose ( const comp::composition& open, double time, draw::canvas& out ) {
	draw::region kept = draw::region_now;
	bool proxies = comp::footage_proxies_now;

	if ( preview_now.region ) {
		draw::region_now.on = true;
		draw::region_now.width = open.width;
		draw::region_now.height = open.height;
		draw::region_now.x0 = base::clamp ( preview_now.region_x, 0, open.width );
		draw::region_now.y0 = base::clamp ( preview_now.region_y, 0, open.height );
		draw::region_now.x1 = base::clamp ( preview_now.region_x + preview_now.region_w, 0, open.width );
		draw::region_now.y1 = base::clamp ( preview_now.region_y + preview_now.region_h, 0, open.height );
	}

	comp::footage_proxies_now = preview_now.proxies;
	comp::compose_now.draft = preview_draft ( open );
	comp::compose_frame ( open, time, out );
	comp::compose_now.draft = 1.0f;
	comp::footage_proxies_now = proxies;
	draw::region_now = kept;
}

int32_t workbench::preview_cached ( const comp::composition& open, int64_t first, int64_t last ) {
	uint64_t key = preview_key ( );
	int32_t count = 0;

	for ( const preview_frame& each : preview_now.frames )
		if ( each.comp == open.id && each.key == key && each.frame >= first && each.frame <= last && each.width == preview_now.view_w && each.height == preview_now.view_h )
			count++;

	return count;
}

void workbench::preview_clear ( ) {
	preview_now.frames.clear ( );
}