#include "workbench/preview/preview.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "comp/proxy/proxy.h"
#include "comp/footage/footage.h"
#include "comp/scene/scene.h"
#include "comp/look/look.h"
#include "fx/shading/shading.h"
#include "host/clock/clock.h"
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

	key ^= static_cast < uint64_t > ( preview_now.resolution ) * 0x27d4eb2f165667c5ull;
	key ^= comp::look_key ( );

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
	if ( static_cast < int32_t > ( area.w ) != cached.width || static_cast < int32_t > ( area.h ) != cached.height ) {
		preview_show_scaled ( cached, target, area );

		return;
	}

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

void workbench::preview_show_scaled ( const preview_frame& cached, draw::surface& target, draw::rect area ) {
	draw::rect seen = draw::overlap ( area, target.clip );
	int32_t x0 = base::most ( static_cast < int32_t > ( seen.x ), 0 );
	int32_t y0 = base::most ( static_cast < int32_t > ( seen.y ), 0 );
	int32_t x1 = base::least ( static_cast < int32_t > ( seen.x + seen.w ), target.width );
	int32_t y1 = base::least ( static_cast < int32_t > ( seen.y + seen.h ), target.height );
	float step_x = static_cast < float > ( cached.width ) / base::most ( area.w, 1.0f );
	float step_y = static_cast < float > ( cached.height ) / base::most ( area.h, 1.0f );

	for ( int32_t y = y0; y < y1; y++ ) {
		int32_t sy = base::clamp ( static_cast < int32_t > ( ( static_cast < float > ( y ) + 0.5f - area.y ) * step_y ), 0, cached.height - 1 );
		const uint32_t* row = cached.pixels.data ( ) + static_cast < int64_t > ( sy ) * cached.width;
		uint32_t* out = target.pixels.data ( ) + static_cast < int64_t > ( y ) * target.width;

		for ( int32_t x = x0; x < x1; x++ )
			out [ x ] = row [ base::clamp ( static_cast < int32_t > ( ( static_cast < float > ( x ) + 0.5f - area.x ) * step_x ), 0, cached.width - 1 ) ];
	}
}

float workbench::preview_draft ( const comp::composition& open ) {
	int32_t width = preview_now.view_w;
	int32_t height = preview_now.view_h;

	if ( preview_now.resolution > 0 )
		return preview_now.region || !comp::compose_draftable ( open, true ) ? 1.0f : 1.0f / static_cast < float > ( preview_now.resolution );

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

	float draft = preview_draft ( open );

	if ( preview_now.moving && preview_now.adaptive >= 1.0f && preview_now.full_cost > preview_adapt_slow )
		preview_now.adaptive = preview_adapt_scale ( preview_now.full_cost );

	bool adapting = preview_now.moving && preview_now.drafts && !preview_now.region && preview_now.adaptive < draft && comp::compose_draftable ( open, true );

	if ( adapting ) {
		draft = preview_now.adaptive;
		comp::footage_scratch_now.rough = true;
	}

	double began = host::seconds_now ( );

	comp::footage_proxies_now = preview_now.proxies;
	comp::compose_now.draft = draft;
	comp::compose_frame ( open, time, out );
	comp::compose_now.draft = 1.0f;
	preview_now.cost = host::seconds_now ( ) - began;

	if ( !adapting )
		preview_now.full_cost = preview_now.cost;

	if ( preview_now.moving )
		preview_adapt ( preview_now.cost );

	comp::footage_proxies_now = proxies;
	draw::region_now = kept;
}

void workbench::preview_adapt ( double cost ) {
	if ( cost > preview_adapt_slow )
		preview_now.adaptive = base::most ( preview_now.adaptive * preview_adapt_scale ( cost ), preview_adapt_least );
	else if ( cost < preview_adapt_quick )
		preview_now.adaptive = base::least ( preview_now.adaptive * 2.0f, 1.0f );
}

bool workbench::preview_slicing ( const comp::composition& open, bool final ) {
	if ( preview_now.region || preview_now.proxies || fx::shading_now.device == fx::render_device::GPU )
		return false;

	if ( final )
		return preview_now.live && !preview_now.moving;

	return preview_now.moving && preview_now.drafts && comp::compose_draftable ( open, true );
}

bool workbench::preview_slice_run ( const comp::composition& open, double time, draw::canvas& out, double& shown_time ) {
	preview_slice& slice = preview_now.slice;
	uint64_t key = preview_key ( );

	bool final = !preview_now.moving;

	if ( slice.active && ( slice.comp != open.id || slice.key != key || slice.layers != open.layers.count ( ) || slice.final != final || ( final && slice.time != time ) ) )
		slice.active = false;

	if ( !slice.active ) {
		float draft = preview_draft ( open );
		bool unknown = preview_now.adaptive >= 1.0f && !final;

		if ( unknown && preview_now.full_cost > preview_adapt_slow )
			preview_now.adaptive = preview_adapt_scale ( preview_now.full_cost );
		else if ( unknown && preview_now.full_cost <= 0.0 )
			preview_now.adaptive = preview_adapt_least;

		slice.active = true;
		slice.final = final;
		slice.comp = open.id;
		slice.key = key;
		slice.time = time;
		slice.layers = open.layers.count ( );
		slice.next = open.layers.count ( ) - 1;
		slice.draft = final ? draft : base::least ( draft, preview_now.adaptive );
		slice.spent = 0.0;
		comp::compose_now.draft = slice.draft;
		draw::canvas_size ( slice.building, comp::compose_size ( open.width, 0 ), comp::compose_size ( open.height, 0 ) );
		draw::canvas_clear ( slice.building, open.background );
		comp::compose_now.draft = 1.0f;
	}

	double began = host::seconds_now ( );
	bool flat = comp::layer_flat_now;

	comp::layer_flat_now = false;
	comp::compose_now.draft = slice.draft;

	while ( slice.next >= 0 ) {
		slice.next = comp::compose_layer ( open, slice.time, slice.building, slice.next, 0, comp::compose_now.pictures [ 0 ], comp::compose_now.covers [ 0 ] ) - 1;

		if ( host::seconds_now ( ) - began > preview_slice_budget )
			break;
	}

	comp::compose_now.draft = 1.0f;
	comp::layer_flat_now = flat;
	slice.spent += host::seconds_now ( ) - began;

	if ( slice.next >= 0 )
		return false;

	out.width = slice.building.width;
	out.height = slice.building.height;
	out.rgba.swap ( slice.building.rgba );
	shown_time = slice.time;
	slice.active = false;
	preview_now.cost = slice.spent;

	if ( slice.final )
		preview_now.full_cost = slice.spent;
	else
		preview_adapt ( slice.spent );

	return true;
}

float workbench::preview_adapt_scale ( double cost ) {
	double wanted = base::root_wide ( preview_adapt_slow * 0.5 / base::most ( cost, 0.000001 ) );
	float step = 1.0f;

	while ( step > preview_adapt_least && static_cast < double > ( step ) > wanted )
		step *= 0.5f;

	return step;
}

void workbench::preview_motion ( bool moving, double now ) {
	bool resized = preview_now.view_w != preview_now.last_w || preview_now.view_h != preview_now.last_h;

	preview_now.last_w = preview_now.view_w;
	preview_now.last_h = preview_now.view_h;

	if ( moving || resized )
		preview_now.moved_at = now;

	preview_now.moving = preview_now.moved_at >= 0.0 && now - preview_now.moved_at < preview_settle;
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