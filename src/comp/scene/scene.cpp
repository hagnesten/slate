#include "comp/scene/scene.h"
#include "comp/compose/compose.h"
#include "comp/solve/solve.h"
#include "comp/look/look.h"
#include "comp/project/project.h"
#include "draw/blend/blend.h"
#include "draw/working/working.h"
#include "base/math/math.h"

const char* const comp::light_kind_names [ light_kind_count ] = { "point", "spot", "parallel", "ambient" };

bool comp::layer_flat_now = false;

comp::flat_frame comp::flat_frame_now;

void comp::scene_flat_sample ( const scene_plane& plane, float u, float v, float* out ) {
	draw::canvas_sample ( plane.flat, ( u - plane.origin [ 0 ] ) * plane.scale, ( v - plane.origin [ 1 ] ) * plane.scale, out );
}

bool comp::scene_frame_for ( const composition& in, const layer& which, double time, flat_frame& out ) {
	out = flat_frame ( );

	if ( which.width <= 0.0f || which.height <= 0.0f || !which.effects.empty ( ) || which.matte || !which.fills.empty ( ) || which.cutout.on || !which.pins.empty ( ) || !which.strokes.empty ( ) )
		return false;

	draw::affine place = layer_place ( in, which, time );
	float low_x = 0.0f;
	float low_y = 0.0f;
	float high_x = static_cast < float > ( in.width );
	float high_y = static_cast < float > ( in.height );
	const float corners [ 8 ] [ 2 ] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f }, { -0.5f, -0.5f }, { 0.5f, -0.5f }, { -0.5f, 0.5f }, { 0.5f, 0.5f } };

	for ( int32_t k = 0; k < 8; k++ ) {
		float x = 0.0f;
		float y = 0.0f;

		draw::affine_apply ( place, corners [ k ] [ 0 ] * which.width, corners [ k ] [ 1 ] * which.height, x, y );
		low_x = base::least ( low_x, x );
		low_y = base::least ( low_y, y );
		high_x = base::most ( high_x, x );
		high_y = base::most ( high_y, y );
	}

	low_x = base::floor ( low_x ) - 2.0f;
	low_y = base::floor ( low_y ) - 2.0f;
	high_x = base::ceil ( high_x ) + 2.0f;
	high_y = base::ceil ( high_y ) + 2.0f;

	if ( low_x >= -2.0f && low_y >= -2.0f && high_x <= static_cast < float > ( in.width ) + 2.0f && high_y <= static_cast < float > ( in.height ) + 2.0f )
		return false;

	float area = ( high_x - low_x ) * ( high_y - low_y );

	out.on = true;
	out.origin [ 0 ] = low_x;
	out.origin [ 1 ] = low_y;
	out.scale = area > scene_flat_most ? base::root ( scene_flat_most / area ) : 1.0f;
	out.width = base::most ( static_cast < int32_t > ( ( high_x - low_x ) * out.scale ), 1 );
	out.height = base::most ( static_cast < int32_t > ( ( high_y - low_y ) * out.scale ), 1 );

	return true;
}

void comp::scene_rotate ( const scene_view& view, float* vector ) {
	if ( !view.turned )
		return;

	float v [ 3 ] = { vector [ 0 ], vector [ 1 ], vector [ 2 ] };

	vector [ 0 ] = view.view_x [ 0 ] * v [ 0 ] + view.view_x [ 1 ] * v [ 1 ] + view.view_x [ 2 ] * v [ 2 ];
	vector [ 1 ] = view.view_y [ 0 ] * v [ 0 ] + view.view_y [ 1 ] * v [ 1 ] + view.view_y [ 2 ] * v [ 2 ];
	vector [ 2 ] = view.view_z [ 0 ] * v [ 0 ] + view.view_z [ 1 ] * v [ 1 ] + view.view_z [ 2 ] * v [ 2 ];
}

void comp::scene_place ( const scene_view& view, float* point ) {
	if ( !view.turned )
		return;

	float v [ 3 ] = { point [ 0 ] - view.eye [ 0 ], point [ 1 ] - view.eye [ 1 ], point [ 2 ] - view.eye [ 2 ] };

	scene_rotate ( view, v );

	for ( int32_t c = 0; c < 3; c++ )
		point [ c ] = view.eye [ c ] + v [ c ];
}

void comp::scene_view_read ( const composition& in, double time, scene_view& out ) {
	float eye [ 4 ] = { static_cast < float > ( in.width ) * 0.5f, static_cast < float > ( in.height ) * 0.5f, -static_cast < float > ( in.width ) * 1.3889f, 0.0f };
	float zoom [ 4 ] = { static_cast < float > ( in.width ) * 1.3889f, 0.0f, 0.0f, 0.0f };
	float pan [ 4 ] = { };
	float lean [ 4 ] = { };
	float roll [ 4 ] = { };
	float focus [ 4 ] = { };
	float aperture [ 4 ] = { };
	float aim [ 6 ] = { };

	out = scene_view ( );

	for ( const layer& each : in.layers ) {
		if ( each.kind != layer_kind::CAMERA || !layer_live ( each, time ) )
			continue;

		layer_value ( in, each, "position", time, eye );
		layer_value ( in, each, "zoom", time, zoom );
		layer_value ( in, each, "rotation_y", time, pan );
		layer_value ( in, each, "rotation_x", time, lean );
		layer_value ( in, each, "rotation", time, roll );
		focus [ 0 ] = zoom [ 0 ];
		layer_value ( in, each, "focus_distance", time, focus );
		layer_value ( in, each, "aperture", time, aperture );
		out.blur = each.focus_blur && aperture [ 0 ] > 0.0f;

		break;
	}

	if ( look_camera ( in, eye, zoom, pan, lean, roll ) ) {
		out.blur = false;
		focus [ 0 ] = zoom [ 0 ];
	}

	for ( int32_t c = 0; c < 3; c++ )
		out.eye [ c ] = eye [ c ];

	out.focal = base::most ( zoom [ 0 ], 1.0f );
	out.focus = base::most ( focus [ 0 ], 1.0f );
	out.aperture = base::most ( aperture [ 0 ], 0.0f );
	aim [ 3 ] = pan [ 0 ];
	aim [ 4 ] = lean [ 0 ];
	aim [ 5 ] = roll [ 0 ];
	out.turned = aim [ 3 ] != 0.0f || aim [ 4 ] != 0.0f || aim [ 5 ] != 0.0f;

	if ( out.turned )
		solve_axes ( aim, out.view_x, out.view_y, out.view_z );
}

int32_t comp::scene_lamps_read ( const composition& in, double time, const scene_view& view, scene_lamp* out ) {
	int32_t count = 0;

	for ( const layer& each : in.layers ) {
		if ( each.kind != layer_kind::LIGHT || !layer_live ( each, time ) || count >= scene_most_lamps )
			continue;

		scene_lamp& lamp = out [ count++ ];
		float at [ 4 ] = { };
		float aim [ 4 ] = { static_cast < float > ( in.width ) * 0.5f, static_cast < float > ( in.height ) * 0.5f, 0.0f, 0.0f };
		float tint [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float power [ 4 ] = { 100.0f, 0.0f, 0.0f, 0.0f };
		float floor [ 4 ] = { 20.0f, 0.0f, 0.0f, 0.0f };
		float cone [ 4 ] = { 90.0f, 0.0f, 0.0f, 0.0f };
		float feather [ 4 ] = { 50.0f, 0.0f, 0.0f, 0.0f };
		float darkness [ 4 ] = { 100.0f, 0.0f, 0.0f, 0.0f };
		float softness [ 4 ] = { };

		layer_value ( in, each, "position", time, at );
		layer_value ( in, each, "aim", time, aim );
		layer_value ( in, each, "color", time, tint );
		layer_value ( in, each, "intensity", time, power );
		layer_value ( in, each, "ambient", time, floor );
		layer_value ( in, each, "cone_angle", time, cone );
		layer_value ( in, each, "cone_feather", time, feather );
		layer_value ( in, each, "shadow_darkness", time, darkness );
		layer_value ( in, each, "shadow_diffusion", time, softness );
		draw::working_color ( tint, lamp.tint );
		lamp.kind = base::clamp ( each.light_kind, 0, light_kind_count - 1 );
		lamp.power = base::most ( power [ 0 ] / 100.0f, 0.0f );
		lamp.floor = base::clamp ( floor [ 0 ] / 100.0f, 0.0f, 1.0f );
		lamp.cone = base::clamp ( cone [ 0 ], 1.0f, 180.0f );
		lamp.feather = base::clamp ( feather [ 0 ], 0.0f, 100.0f );
		lamp.shadows = each.light_shadows;
		lamp.darkness = base::clamp ( darkness [ 0 ] / 100.0f, 0.0f, 1.0f );
		lamp.softness = base::clamp ( softness [ 0 ], 0.0f, 200.0f );

		float direction [ 3 ] = { aim [ 0 ] - at [ 0 ], aim [ 1 ] - at [ 1 ], aim [ 2 ] - at [ 2 ] };
		float size = base::root ( direction [ 0 ] * direction [ 0 ] + direction [ 1 ] * direction [ 1 ] + direction [ 2 ] * direction [ 2 ] );

		for ( int32_t c = 0; c < 3; c++ ) {
			lamp.at [ c ] = at [ c ];
			lamp.aim [ c ] = size > 0.0001f ? direction [ c ] / size : ( c == 2 ? 1.0f : 0.0f );
		}

		scene_place ( view, lamp.at );
		scene_rotate ( view, lamp.aim );
	}

	return count;
}

bool comp::scene_needed ( const composition& in, double time, int32_t first, int32_t last ) {
	int32_t drawn = 0;
	int32_t lamps = 0;
	bool special = false;

	for ( int32_t i = first; i <= last; i++ ) {
		const layer& each = in.layers [ i ];
		float thick [ 4 ] = { };

		if ( each.kind == layer_kind::CAMERA || each.kind == layer_kind::LIGHT || !layer_drawn ( in, each, time ) || layer_opacity ( in, each, time ) <= 0.0f )
			continue;

		if ( each.blurred || each.kind == layer_kind::ADJUSTMENT )
			return false;

		layer_value ( in, each, "extrusion", time, thick );
		special = special || thick [ 0 ] > 0.0f || scene_model_for ( each );
		drawn++;
	}

	for ( const layer& each : in.layers ) {
		if ( each.kind == layer_kind::LIGHT && layer_live ( each, time ) ) {
			lamps++;
			special = special || each.light_kind != 0 || each.light_shadows;
		}

		if ( each.kind == layer_kind::CAMERA && layer_live ( each, time ) )
			special = special || each.focus_blur;
	}

	return drawn > 0 && ( drawn >= 2 || lamps >= 2 || special );
}

void comp::scene_plane_read ( const composition& in, const layer& which, double time, int32_t depth, const scene_view& view, scene_plane& out ) {
	float pivot [ 4 ] = { };
	float tilt [ 4 ] = { };
	float swing [ 4 ] = { };
	float thick [ 4 ] = { };
	float side [ 4 ] = { -1.0f, 0.0f, 0.0f, 1.0f };
	bool flat = layer_flat_now;
	flat_frame kept = flat_frame_now;

	scene_frame_for ( in, which, time, flat_frame_now );
	out.origin [ 0 ] = flat_frame_now.on ? flat_frame_now.origin [ 0 ] : 0.0f;
	out.origin [ 1 ] = flat_frame_now.on ? flat_frame_now.origin [ 1 ] : 0.0f;
	out.scale = flat_frame_now.on ? flat_frame_now.scale : 1.0f;
	layer_flat_now = true;
	layer_picture ( in, which, time, out.flat, depth );
	layer_flat_now = flat;
	flat_frame_now = kept;
	layer_value ( in, which, "position", time, pivot );
	layer_value ( in, which, "rotation_x", time, tilt );
	layer_value ( in, which, "rotation_y", time, swing );
	layer_value ( in, which, "extrusion", time, thick );
	layer_value ( in, which, "side_color", time, side );

	float cos_x = base::cosine ( tilt [ 0 ] * base::pi / 180.0f );
	float sin_x = base::sine ( tilt [ 0 ] * base::pi / 180.0f );
	float cos_y = base::cosine ( swing [ 0 ] * base::pi / 180.0f );
	float sin_y = base::sine ( swing [ 0 ] * base::pi / 180.0f );
	float across [ 3 ] = { cos_y, 0.0f, -sin_y };
	float down [ 3 ] = { sin_x * sin_y, cos_x, sin_x * cos_y };
	float facing [ 3 ] = { cos_x * sin_y, -sin_x, cos_x * cos_y };

	out.which = &which;
	out.center [ 0 ] = pivot [ 0 ];
	out.center [ 1 ] = pivot [ 1 ];
	scene_rotate ( view, across );
	scene_rotate ( view, down );
	scene_rotate ( view, facing );
	scene_place ( view, pivot );

	for ( int32_t c = 0; c < 3; c++ ) {
		out.pivot [ c ] = pivot [ c ];
		out.across [ c ] = across [ c ];
		out.down [ c ] = down [ c ];
		out.facing [ c ] = facing [ c ];
	}

	out.reach = facing [ 0 ] * ( pivot [ 0 ] - view.eye [ 0 ] ) + facing [ 1 ] * ( pivot [ 1 ] - view.eye [ 1 ] ) + facing [ 2 ] * ( pivot [ 2 ] - view.eye [ 2 ] );
	out.thick = base::clamp ( thick [ 0 ], 0.0f, 10000.0f );
	out.model = scene_model_for ( which );

	if ( out.model ) {
		float size [ 4 ] = { 100.0f, 100.0f, 0.0f, 0.0f };
		float turn [ 4 ] = { };

		layer_value ( in, which, "scale", time, size );
		layer_value ( in, which, "rotation", time, turn );
		out.model_scale [ 0 ] = size [ 0 ] / 100.0f;
		out.model_scale [ 1 ] = size [ 1 ] / 100.0f;
		out.model_scale [ 2 ] = ( size [ 2 ] != 0.0f ? size [ 2 ] : size [ 0 ] ) / 100.0f;
		out.spin = turn [ 0 ] * base::pi / 180.0f;
	}
	out.opacity = layer_opacity ( in, which, time );
	out.blend = which.blend;
	out.seed = static_cast < uint32_t > ( time * in.rate + 0.5 ) + static_cast < uint32_t > ( which.id ) * 977u;

	if ( side [ 0 ] >= 0.0f )
		draw::working_color ( side, out.side );
	else
		out.side [ 0 ] = -1.0f;
}

float comp::scene_alpha ( const scene_plane& plane, const float* point ) {
	float sample [ 4 ] = { };
	float local [ 3 ] = { point [ 0 ] - plane.pivot [ 0 ], point [ 1 ] - plane.pivot [ 1 ], point [ 2 ] - plane.pivot [ 2 ] };

	scene_flat_sample ( plane, plane.center [ 0 ] + local [ 0 ] * plane.across [ 0 ] + local [ 1 ] * plane.across [ 1 ] + local [ 2 ] * plane.across [ 2 ], plane.center [ 1 ] + local [ 0 ] * plane.down [ 0 ] + local [ 1 ] * plane.down [ 1 ] + local [ 2 ] * plane.down [ 2 ], sample );

	return sample [ 3 ];
}

const media::mesh_model* comp::scene_model_for ( const layer& which ) {
	if ( which.kind != layer_kind::FOOTAGE || !which.source )
		return nullptr;

	const footage* held = project_footage ( which.source );

	return held && !held->model.points.empty ( ) ? &held->model : nullptr;
}

void comp::scene_model_point ( const scene_plane& plane, const float* from, float* out ) {
	const media::mesh_model& model = *plane.model;
	float lx = ( from [ 0 ] - ( model.low [ 0 ] + model.high [ 0 ] ) * 0.5f ) * plane.model_scale [ 0 ] * 100.0f;
	float ly = -( from [ 1 ] - ( model.low [ 1 ] + model.high [ 1 ] ) * 0.5f ) * plane.model_scale [ 1 ] * 100.0f;
	float lz = -( from [ 2 ] - ( model.low [ 2 ] + model.high [ 2 ] ) * 0.5f ) * plane.model_scale [ 2 ] * 100.0f;
	float c = base::cosine ( plane.spin );
	float s = base::sine ( plane.spin );
	float rx = lx * c - ly * s;
	float ry = lx * s + ly * c;

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = plane.pivot [ k ] + rx * plane.across [ k ] + ry * plane.down [ k ] + lz * plane.facing [ k ];
}

void comp::scene_mesh_raster ( const scene_view& view, scene_plane& plane, int32_t width, int32_t height ) {
	const media::mesh_model& model = *plane.model;
	float half_w = static_cast < float > ( width ) * 0.5f;
	float half_h = static_cast < float > ( height ) * 0.5f;

	plane.mesh_width = width;
	plane.mesh_height = height;
	plane.mesh_world.clear ( );

	for ( int32_t c = 0; c < 3; c++ ) {
		plane.mesh_low [ c ] = 1.0e30f;
		plane.mesh_high [ c ] = -1.0e30f;
	}

	for ( int32_t i = 0; i + 2 < model.points.count ( ); i += 3 ) {
		float placed [ 3 ];

		scene_model_point ( plane, model.points.data ( ) + i, placed );

		for ( int32_t c = 0; c < 3; c++ ) {
			plane.mesh_world.push ( placed [ c ] );
			plane.mesh_low [ c ] = base::least ( plane.mesh_low [ c ], placed [ c ] );
			plane.mesh_high [ c ] = base::most ( plane.mesh_high [ c ], placed [ c ] );
		}
	}

	plane.mesh_depth.resize ( width * height );
	plane.mesh_color.resize ( width * height * 4 );
	plane.mesh_normal.resize ( width * height * 3 );

	for ( int32_t i = 0; i < width * height; i++ )
		plane.mesh_depth [ i ] = 0.0f;

	for ( int32_t t = 0; t * 9 + 8 < model.points.count ( ); t++ ) {
		float points [ 3 ] [ 3 ];
		float sx [ 3 ];
		float sy [ 3 ];
		float inverse [ 3 ];
		bool behind = false;

		for ( int32_t k = 0; k < 3; k++ ) {
			for ( int32_t c = 0; c < 3; c++ )
				points [ k ] [ c ] = plane.mesh_world [ t * 9 + k * 3 + c ];

			float rx = points [ k ] [ 0 ] - view.eye [ 0 ];
			float ry = points [ k ] [ 1 ] - view.eye [ 1 ];
			float rz = points [ k ] [ 2 ] - view.eye [ 2 ];

			if ( rz < 1.0f ) {
				behind = true;

				break;
			}

			sx [ k ] = view.focal * rx / rz + half_w;
			sy [ k ] = view.focal * ry / rz + half_h;
			inverse [ k ] = view.focal / rz;
		}

		if ( behind )
			continue;

		float area = ( sx [ 1 ] - sx [ 0 ] ) * ( sy [ 2 ] - sy [ 0 ] ) - ( sy [ 1 ] - sy [ 0 ] ) * ( sx [ 2 ] - sx [ 0 ] );

		if ( base::absolute ( area ) < 1.0e-6f )
			continue;

		float e1 [ 3 ] = { points [ 1 ] [ 0 ] - points [ 0 ] [ 0 ], points [ 1 ] [ 1 ] - points [ 0 ] [ 1 ], points [ 1 ] [ 2 ] - points [ 0 ] [ 2 ] };
		float e2 [ 3 ] = { points [ 2 ] [ 0 ] - points [ 0 ] [ 0 ], points [ 2 ] [ 1 ] - points [ 0 ] [ 1 ], points [ 2 ] [ 2 ] - points [ 0 ] [ 2 ] };
		float normal [ 3 ] = { e1 [ 1 ] * e2 [ 2 ] - e1 [ 2 ] * e2 [ 1 ], e1 [ 2 ] * e2 [ 0 ] - e1 [ 0 ] * e2 [ 2 ], e1 [ 0 ] * e2 [ 1 ] - e1 [ 1 ] * e2 [ 0 ] };
		float size = base::root ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );
		float toward = ( view.eye [ 0 ] - points [ 0 ] [ 0 ] ) * normal [ 0 ] + ( view.eye [ 1 ] - points [ 0 ] [ 1 ] ) * normal [ 1 ] + ( view.eye [ 2 ] - points [ 0 ] [ 2 ] ) * normal [ 2 ];

		if ( size < 1.0e-12f )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			normal [ c ] = normal [ c ] / size * ( toward < 0.0f ? -1.0f : 1.0f );

		const float* tint = model.colors.data ( ) + t * 4;
		int32_t x0 = base::most ( static_cast < int32_t > ( base::floor ( base::least ( sx [ 0 ], base::least ( sx [ 1 ], sx [ 2 ] ) ) ) ), 0 );
		int32_t x1 = base::least ( static_cast < int32_t > ( base::ceil ( base::most ( sx [ 0 ], base::most ( sx [ 1 ], sx [ 2 ] ) ) ) ), width - 1 );
		int32_t y0 = base::most ( static_cast < int32_t > ( base::floor ( base::least ( sy [ 0 ], base::least ( sy [ 1 ], sy [ 2 ] ) ) ) ), 0 );
		int32_t y1 = base::least ( static_cast < int32_t > ( base::ceil ( base::most ( sy [ 0 ], base::most ( sy [ 1 ], sy [ 2 ] ) ) ) ), height - 1 );

		for ( int32_t py = y0; py <= y1; py++ ) {
			for ( int32_t px = x0; px <= x1; px++ ) {
				float cx = static_cast < float > ( px ) + 0.5f;
				float cy = static_cast < float > ( py ) + 0.5f;
				float w0 = ( ( sx [ 2 ] - sx [ 1 ] ) * ( cy - sy [ 1 ] ) - ( sy [ 2 ] - sy [ 1 ] ) * ( cx - sx [ 1 ] ) ) / area;
				float w1 = ( ( sx [ 0 ] - sx [ 2 ] ) * ( cy - sy [ 2 ] ) - ( sy [ 0 ] - sy [ 2 ] ) * ( cx - sx [ 2 ] ) ) / area;
				float w2 = 1.0f - w0 - w1;

				if ( w0 < 0.0f || w1 < 0.0f || w2 < 0.0f )
					continue;

				float near = w0 * inverse [ 0 ] + w1 * inverse [ 1 ] + w2 * inverse [ 2 ];

				if ( near <= 0.0f )
					continue;

				float depth = 1.0f / near;
				int32_t at = py * width + px;

				if ( plane.mesh_depth [ at ] > 0.0f && plane.mesh_depth [ at ] <= depth )
					continue;

				float texel [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
				int32_t look = t < model.looks.count ( ) ? model.looks [ t ] : -1;

				if ( look >= 0 && look < model.images.count ( ) && t * 6 + 5 < model.uvs.count ( ) ) {
					const float* spot = model.uvs.data ( ) + t * 6;
					float u = ( w0 * spot [ 0 ] * inverse [ 0 ] + w1 * spot [ 2 ] * inverse [ 1 ] + w2 * spot [ 4 ] * inverse [ 2 ] ) / near;
					float v = ( w0 * spot [ 1 ] * inverse [ 0 ] + w1 * spot [ 3 ] * inverse [ 1 ] + w2 * spot [ 5 ] * inverse [ 2 ] ) / near;

					scene_texel ( model.images [ look ], u, v, texel );
				}

				float alpha = tint [ 3 ] * texel [ 3 ];

				if ( alpha <= 0.0f )
					continue;

				plane.mesh_depth [ at ] = depth;

				for ( int32_t c = 0; c < 3; c++ ) {
					plane.mesh_color [ at * 4 + c ] = tint [ c ] * texel [ c ] * alpha;
					plane.mesh_normal [ at * 3 + c ] = normal [ c ];
				}

				plane.mesh_color [ at * 4 + 3 ] = alpha;
			}
		}
	}
}

void comp::scene_texel ( const media::picture& image, float u, float v, float* out ) {
	if ( image.width < 1 || image.height < 1 || image.rgba.count ( ) < image.width * image.height * 4 ) {
		out [ 0 ] = 1.0f;
		out [ 1 ] = 1.0f;
		out [ 2 ] = 1.0f;
		out [ 3 ] = 1.0f;

		return;
	}

	float wrapped_u = u - base::floor ( u );
	float wrapped_v = v - base::floor ( v );
	int32_t x = base::clamp ( static_cast < int32_t > ( wrapped_u * static_cast < float > ( image.width ) ), 0, image.width - 1 );
	int32_t y = base::clamp ( static_cast < int32_t > ( wrapped_v * static_cast < float > ( image.height ) ), 0, image.height - 1 );
	const uint8_t* pixel = image.rgba.data ( ) + ( y * image.width + x ) * 4;
	float encoded [ 4 ] = { pixel [ 0 ] / 255.0f, pixel [ 1 ] / 255.0f, pixel [ 2 ] / 255.0f, pixel [ 3 ] / 255.0f };

	draw::working_color ( encoded, out );
	out [ 3 ] = encoded [ 3 ];
}

bool comp::scene_mesh_blocks ( const scene_plane& plane, const float* point, const float* toward ) {
	float near = 0.0f;
	float far = 1.0f;

	for ( int32_t c = 0; c < 3; c++ ) {
		if ( base::absolute ( toward [ c ] ) < 1.0e-9f ) {
			if ( point [ c ] < plane.mesh_low [ c ] || point [ c ] > plane.mesh_high [ c ] )
				return false;

			continue;
		}

		float a = ( plane.mesh_low [ c ] - point [ c ] ) / toward [ c ];
		float b = ( plane.mesh_high [ c ] - point [ c ] ) / toward [ c ];

		near = base::most ( near, base::least ( a, b ) );
		far = base::least ( far, base::most ( a, b ) );

		if ( near > far )
			return false;
	}

	for ( int32_t i = 0; i + 8 < plane.mesh_world.count ( ); i += 9 ) {
		const float* p = plane.mesh_world.data ( ) + i;
		float e1 [ 3 ] = { p [ 3 ] - p [ 0 ], p [ 4 ] - p [ 1 ], p [ 5 ] - p [ 2 ] };
		float e2 [ 3 ] = { p [ 6 ] - p [ 0 ], p [ 7 ] - p [ 1 ], p [ 8 ] - p [ 2 ] };
		float h [ 3 ] = { toward [ 1 ] * e2 [ 2 ] - toward [ 2 ] * e2 [ 1 ], toward [ 2 ] * e2 [ 0 ] - toward [ 0 ] * e2 [ 2 ], toward [ 0 ] * e2 [ 1 ] - toward [ 1 ] * e2 [ 0 ] };
		float a = e1 [ 0 ] * h [ 0 ] + e1 [ 1 ] * h [ 1 ] + e1 [ 2 ] * h [ 2 ];

		if ( base::absolute ( a ) < 1.0e-9f )
			continue;

		float f = 1.0f / a;
		float s [ 3 ] = { point [ 0 ] - p [ 0 ], point [ 1 ] - p [ 1 ], point [ 2 ] - p [ 2 ] };
		float u = f * ( s [ 0 ] * h [ 0 ] + s [ 1 ] * h [ 1 ] + s [ 2 ] * h [ 2 ] );

		if ( u < 0.0f || u > 1.0f )
			continue;

		float q [ 3 ] = { s [ 1 ] * e1 [ 2 ] - s [ 2 ] * e1 [ 1 ], s [ 2 ] * e1 [ 0 ] - s [ 0 ] * e1 [ 2 ], s [ 0 ] * e1 [ 1 ] - s [ 1 ] * e1 [ 0 ] };
		float v = f * ( toward [ 0 ] * q [ 0 ] + toward [ 1 ] * q [ 1 ] + toward [ 2 ] * q [ 2 ] );

		if ( v < 0.0f || u + v > 1.0f )
			continue;

		float t = f * ( e2 [ 0 ] * q [ 0 ] + e2 [ 1 ] * q [ 1 ] + e2 [ 2 ] * q [ 2 ] );

		if ( t > 0.0001f && t < 1.0f )
			return true;
	}

	return false;
}

bool comp::scene_mesh_cast ( const scene_view& view, const scene_plane& plane, float x, float y, scene_hit& out ) {
	int32_t px = static_cast < int32_t > ( base::floor ( x + static_cast < float > ( plane.mesh_width ) * 0.5f ) );
	int32_t py = static_cast < int32_t > ( base::floor ( y + static_cast < float > ( plane.mesh_height ) * 0.5f ) );

	if ( px < 0 || py < 0 || px >= plane.mesh_width || py >= plane.mesh_height )
		return false;

	int32_t at = py * plane.mesh_width + px;
	float depth = plane.mesh_depth [ at ];

	if ( depth <= 0.0f )
		return false;

	float ray [ 3 ] = { x, y, view.focal };
	float length = base::root ( x * x + y * y + view.focal * view.focal );
	float facing = base::absolute ( ray [ 0 ] * plane.mesh_normal [ at * 3 ] + ray [ 1 ] * plane.mesh_normal [ at * 3 + 1 ] + ray [ 2 ] * plane.mesh_normal [ at * 3 + 2 ] ) / length;
	float shade = plane.unlit ? 0.35f + 0.65f * facing : 1.0f;

	for ( int32_t c = 0; c < 3; c++ ) {
		out.color [ c ] = plane.mesh_color [ at * 4 + c ] * shade;
		out.normal [ c ] = plane.mesh_normal [ at * 3 + c ];
		out.point [ c ] = view.eye [ c ] + ray [ c ] * depth;
	}

	out.color [ 3 ] = plane.mesh_color [ at * 4 + 3 ];
	out.depth = depth;
	out.side = false;

	return out.color [ 3 ] > 0.0f;
}

bool comp::scene_cast ( const scene_view& view, const scene_plane& plane, float x, float y, scene_hit& out ) {
	if ( plane.model )
		return scene_mesh_cast ( view, plane, x, y, out );

	float ray [ 3 ] = { x, y, view.focal };
	float toward = plane.facing [ 0 ] * ray [ 0 ] + plane.facing [ 1 ] * ray [ 1 ] + plane.facing [ 2 ] * ray [ 2 ];

	if ( base::absolute ( toward ) <= 0.00001f )
		return false;

	float front = plane.reach / toward;
	float side = plane.reach > 0.0f ? -1.0f : 1.0f;

	if ( plane.thick <= 0.0f ) {
		if ( front <= 0.0f )
			return false;

		float hit [ 3 ] = { ray [ 0 ] * front + view.eye [ 0 ] - plane.pivot [ 0 ], ray [ 1 ] * front + view.eye [ 1 ] - plane.pivot [ 1 ], ray [ 2 ] * front + view.eye [ 2 ] - plane.pivot [ 2 ] };

		scene_flat_sample ( plane, plane.center [ 0 ] + hit [ 0 ] * plane.across [ 0 ] + hit [ 1 ] * plane.across [ 1 ] + hit [ 2 ] * plane.across [ 2 ], plane.center [ 1 ] + hit [ 0 ] * plane.down [ 0 ] + hit [ 1 ] * plane.down [ 1 ] + hit [ 2 ] * plane.down [ 2 ], out.color );

		for ( int32_t c = 0; c < 3; c++ ) {
			out.point [ c ] = hit [ c ] + plane.pivot [ c ];
			out.normal [ c ] = side * plane.facing [ c ];
		}

		out.depth = front;
		out.side = false;

		return out.color [ 3 ] > 0.0f;
	}

	float back = ( plane.reach + plane.thick ) / toward;
	float near = base::least ( front, back );
	float far = base::most ( front, back );

	if ( far <= 0.0f )
		return false;

	near = base::most ( near, 0.0001f );

	float sweep_u = base::absolute ( ray [ 0 ] * plane.across [ 0 ] + ray [ 1 ] * plane.across [ 1 ] + ray [ 2 ] * plane.across [ 2 ] ) * ( far - near );
	float sweep_v = base::absolute ( ray [ 0 ] * plane.down [ 0 ] + ray [ 1 ] * plane.down [ 1 ] + ray [ 2 ] * plane.down [ 2 ] ) * ( far - near );
	int32_t steps = base::clamp ( static_cast < int32_t > ( base::ceil ( base::most ( sweep_u, sweep_v ) ) ) + 2, 2, 160 );

	for ( int32_t k = 0; k < steps; k++ ) {
		float t = near + ( far - near ) * static_cast < float > ( k ) / static_cast < float > ( steps - 1 );
		float hit [ 3 ] = { ray [ 0 ] * t + view.eye [ 0 ] - plane.pivot [ 0 ], ray [ 1 ] * t + view.eye [ 1 ] - plane.pivot [ 1 ], ray [ 2 ] * t + view.eye [ 2 ] - plane.pivot [ 2 ] };
		float u = plane.center [ 0 ] + hit [ 0 ] * plane.across [ 0 ] + hit [ 1 ] * plane.across [ 1 ] + hit [ 2 ] * plane.across [ 2 ];
		float v = plane.center [ 1 ] + hit [ 0 ] * plane.down [ 0 ] + hit [ 1 ] * plane.down [ 1 ] + hit [ 2 ] * plane.down [ 2 ];
		float sample [ 4 ] = { };

		scene_flat_sample ( plane, u, v, sample );

		if ( k == 0 && sample [ 3 ] > 0.0f ) {
			for ( int32_t c = 0; c < 4; c++ )
				out.color [ c ] = sample [ c ];

			for ( int32_t c = 0; c < 3; c++ ) {
				out.point [ c ] = hit [ c ] + plane.pivot [ c ];
				out.normal [ c ] = ( near == front ? side : -side ) * plane.facing [ c ];
			}

			out.depth = t;
			out.side = false;

			if ( sample [ 3 ] >= 0.5f )
				return true;

			continue;
		}

		if ( sample [ 3 ] < 0.5f )
			continue;

		float left [ 4 ] = { };
		float right [ 4 ] = { };
		float up [ 4 ] = { };
		float under [ 4 ] = { };

		scene_flat_sample ( plane, u - 1.0f, v, left );
		scene_flat_sample ( plane, u + 1.0f, v, right );
		scene_flat_sample ( plane, u, v - 1.0f, up );
		scene_flat_sample ( plane, u, v + 1.0f, under );

		float gx = right [ 3 ] - left [ 3 ];
		float gy = under [ 3 ] - up [ 3 ];
		float normal [ 3 ] = { -( gx * plane.across [ 0 ] + gy * plane.down [ 0 ] ), -( gx * plane.across [ 1 ] + gy * plane.down [ 1 ] ), -( gx * plane.across [ 2 ] + gy * plane.down [ 2 ] ) };
		float size = base::root ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );
		float straight = sample [ 3 ] > 0.0f ? 1.0f / sample [ 3 ] : 0.0f;

		for ( int32_t c = 0; c < 3; c++ ) {
			out.color [ c ] = plane.side [ 0 ] >= 0.0f ? plane.side [ c ] : sample [ c ] * straight;
			out.point [ c ] = hit [ c ] + plane.pivot [ c ];
			out.normal [ c ] = size > 0.0001f ? normal [ c ] / size : side * plane.facing [ c ];
		}

		out.color [ 3 ] = 1.0f;
		out.depth = t;
		out.side = true;

		return true;
	}

	return out.color [ 3 ] > 0.0f;
}

float comp::scene_shadow ( const scene_plane* planes, int32_t count, int32_t self, const scene_lamp& lamp, const float* point ) {
	float lit = 1.0f;
	float toward [ 3 ];

	for ( int32_t c = 0; c < 3; c++ )
		toward [ c ] = lamp.kind == 2 ? -lamp.aim [ c ] * 100000.0f : lamp.at [ c ] - point [ c ];

	for ( int32_t i = 0; i < count && lit > 0.0f; i++ ) {
		const scene_plane& other = planes [ i ];

		if ( i == self || !other.which->casts_shadows )
			continue;

		if ( other.model ) {
			if ( scene_mesh_blocks ( other, point, toward ) )
				lit *= 1.0f - lamp.darkness;

			continue;
		}

		float denom = other.facing [ 0 ] * toward [ 0 ] + other.facing [ 1 ] * toward [ 1 ] + other.facing [ 2 ] * toward [ 2 ];

		if ( base::absolute ( denom ) < 0.000001f )
			continue;

		float t = ( other.facing [ 0 ] * ( other.pivot [ 0 ] - point [ 0 ] ) + other.facing [ 1 ] * ( other.pivot [ 1 ] - point [ 1 ] ) + other.facing [ 2 ] * ( other.pivot [ 2 ] - point [ 2 ] ) ) / denom;

		if ( t <= 0.0001f || t >= 1.0f )
			continue;

		float spot [ 3 ] = { point [ 0 ] + toward [ 0 ] * t, point [ 1 ] + toward [ 1 ] * t, point [ 2 ] + toward [ 2 ] * t };
		float blocked = 0.0f;

		if ( lamp.softness <= 0.0f ) {
			blocked = scene_alpha ( other, spot );
		} else {
			const float taps [ 9 ] [ 2 ] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { -1.0f, 0.0f }, { 0.0f, 1.0f }, { 0.0f, -1.0f }, { 0.7f, 0.7f }, { -0.7f, 0.7f }, { 0.7f, -0.7f }, { -0.7f, -0.7f } };

			for ( int32_t k = 0; k < 9; k++ ) {
				float moved [ 3 ];

				for ( int32_t c = 0; c < 3; c++ )
					moved [ c ] = spot [ c ] + ( other.across [ c ] * taps [ k ] [ 0 ] + other.down [ c ] * taps [ k ] [ 1 ] ) * lamp.softness;

				blocked += scene_alpha ( other, moved ) / 9.0f;
			}
		}

		lit *= 1.0f - base::clamp ( blocked, 0.0f, 1.0f ) * lamp.darkness;
	}

	return lit;
}

void comp::scene_light ( const scene_plane* planes, int32_t count, int32_t self, const scene_lamp* lamps, int32_t lamp_count, scene_hit& hit ) {
	float total [ 3 ] = { };
	const layer& which = *planes [ self ].which;

	if ( !which.accepts_lights || lamp_count == 0 ) {
		for ( int32_t c = 0; c < 3 && hit.side; c++ )
			hit.color [ c ] *= 0.65f;

		return;
	}

	for ( int32_t k = 0; k < lamp_count; k++ ) {
		const scene_lamp& lamp = lamps [ k ];

		if ( lamp.kind == 3 ) {
			for ( int32_t c = 0; c < 3; c++ )
				total [ c ] += lamp.tint [ c ] * lamp.power;

			continue;
		}

		float to [ 3 ];

		for ( int32_t c = 0; c < 3; c++ )
			to [ c ] = lamp.kind == 2 ? -lamp.aim [ c ] : lamp.at [ c ] - hit.point [ c ];

		float far = base::root ( to [ 0 ] * to [ 0 ] + to [ 1 ] * to [ 1 ] + to [ 2 ] * to [ 2 ] );
		float facing = far > 0.0001f ? ( hit.normal [ 0 ] * to [ 0 ] + hit.normal [ 1 ] * to [ 1 ] + hit.normal [ 2 ] * to [ 2 ] ) / far : 1.0f;
		float cone = 1.0f;

		if ( lamp.kind == 1 && far > 0.0001f ) {
			float along = -( lamp.aim [ 0 ] * to [ 0 ] + lamp.aim [ 1 ] * to [ 1 ] + lamp.aim [ 2 ] * to [ 2 ] ) / far;
			float kept = base::clamp ( along, -1.0f, 1.0f );
			float angle = base::angle_of ( base::root ( 1.0f - kept * kept ), kept ) * 180.0f / base::pi;
			float half = lamp.cone * 0.5f;
			float inner = half * ( 1.0f - lamp.feather / 100.0f );

			cone = angle <= inner ? 1.0f : angle >= half ? 0.0f : 1.0f - ( angle - inner ) / base::most ( half - inner, 0.0001f );
		}

		float shade = lamp.shadows && which.accepts_shadows ? scene_shadow ( planes, count, self, lamp, hit.point ) : 1.0f;
		float lit = lamp.floor + ( 1.0f - lamp.floor ) * base::clamp ( facing, 0.0f, 1.0f ) * lamp.power * cone * shade;

		for ( int32_t c = 0; c < 3; c++ )
			total [ c ] += lit * lamp.tint [ c ];
	}

	for ( int32_t c = 0; c < 3; c++ )
		hit.color [ c ] = hit.side ? hit.color [ c ] * total [ c ] : base::least ( hit.color [ c ] * total [ c ], hit.color [ 3 ] );
}

void comp::scene_blur ( const scene_view& view, draw::canvas& picture, const base::list < float >& depth ) {
	int32_t width = picture.width;
	int32_t height = picture.height;
	base::list < double > sums;
	base::list < float > radius;
	float widest = 0.0f;

	sums.resize ( ( width + 1 ) * ( height + 1 ) * 4 );
	radius.resize ( width * height );

	for ( int32_t i = 0; i < width * height; i++ ) {
		float z = depth [ i ] * view.focal;

		radius [ i ] = depth [ i ] > 0.0f ? base::least ( view.aperture * base::absolute ( z - view.focus ) / base::most ( z, 1.0f ), 64.0f ) : -1.0f;
		widest = base::most ( widest, radius [ i ] );
	}

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			const float* pixel = picture.rgba.data ( ) + ( y * width + x ) * 4;

			for ( int32_t c = 0; c < 4; c++ )
				sums [ ( ( y + 1 ) * ( width + 1 ) + x + 1 ) * 4 + c ] = pixel [ c ] + sums [ ( y * ( width + 1 ) + x + 1 ) * 4 + c ] + sums [ ( ( y + 1 ) * ( width + 1 ) + x ) * 4 + c ] - sums [ ( y * ( width + 1 ) + x ) * 4 + c ];
		}
	}

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			float r = radius [ y * width + x ] < 0.0f ? widest : radius [ y * width + x ];
			int32_t reach = static_cast < int32_t > ( r + 0.5f );

			if ( reach < 1 )
				continue;

			int32_t x0 = base::most ( x - reach, 0 );
			int32_t y0 = base::most ( y - reach, 0 );
			int32_t x1 = base::least ( x + reach + 1, width );
			int32_t y1 = base::least ( y + reach + 1, height );
			double area = static_cast < double > ( ( x1 - x0 ) * ( y1 - y0 ) );
			float* pixel = picture.rgba.data ( ) + ( y * width + x ) * 4;

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] = static_cast < float > ( ( sums [ ( y1 * ( width + 1 ) + x1 ) * 4 + c ] - sums [ ( y0 * ( width + 1 ) + x1 ) * 4 + c ] - sums [ ( y1 * ( width + 1 ) + x0 ) * 4 + c ] + sums [ ( y0 * ( width + 1 ) + x0 ) * 4 + c ] ) / area );
		}
	}
}

void comp::scene_draw ( const composition& in, double time, int32_t first, int32_t last, int32_t depth, draw::canvas& out ) {
	scene_view view;
	scene_lamp lamps [ scene_most_lamps ];
	base::list < scene_plane > planes;
	base::list < draw::canvas > shaded;
	base::list < base::list < float > > depths;

	scene_view_read ( in, time, view );

	int32_t lamp_count = scene_lamps_read ( in, time, view, lamps );

	for ( int32_t i = last; i >= first && planes.count ( ) < scene_most_planes; i-- ) {
		const layer& each = in.layers [ i ];

		if ( each.kind == layer_kind::CAMERA || each.kind == layer_kind::LIGHT || !layer_drawn ( in, each, time ) || layer_opacity ( in, each, time ) <= 0.0f )
			continue;

		scene_plane_read ( in, each, time, depth, view, planes.emplace ( ) );
	}

	int32_t count = planes.count ( );

	for ( scene_plane& each : planes ) {
		if ( !each.model )
			continue;

		each.unlit = lamp_count == 0;
		scene_mesh_raster ( view, each, out.width, out.height );
	}

	int32_t y0 = 0;
	int32_t y1 = out.height;
	int32_t x0 = 0;
	int32_t x1 = out.width;
	float half_w = static_cast < float > ( in.width ) * 0.5f;
	float half_h = static_cast < float > ( in.height ) * 0.5f;

	draw::region_rows ( out, y0, y1 );
	draw::region_columns ( out, x0, x1 );

	if ( view.blur ) {
		for ( int32_t p = 0; p < count; p++ ) {
			draw::canvas& made = shaded.emplace ( );
			base::list < float >& near = depths.emplace ( );

			draw::canvas_size ( made, out.width, out.height );
			near.resize ( out.width * out.height );

			for ( int32_t y = y0; y < y1; y++ ) {
				for ( int32_t x = x0; x < x1; x++ ) {
					scene_hit hit;

					if ( !scene_cast ( view, planes [ p ], static_cast < float > ( x ) + 0.5f - half_w, static_cast < float > ( y ) + 0.5f - half_h, hit ) )
						continue;

					scene_light ( planes.data ( ), count, p, lamps, lamp_count, hit );

					for ( int32_t c = 0; c < 4; c++ )
						made.rgba [ ( y * out.width + x ) * 4 + c ] = hit.color [ c ];

					near [ y * out.width + x ] = hit.depth;
				}
			}

			scene_blur ( view, made, near );
		}
	}

	scene_sample samples [ scene_most_planes ];

	for ( int32_t y = y0; y < y1; y++ ) {
		for ( int32_t x = x0; x < x1; x++ ) {
			int32_t found = 0;

			for ( int32_t p = 0; p < count; p++ ) {
				scene_sample& made = samples [ found ];

				if ( view.blur ) {
					const float* pixel = shaded [ p ].rgba.data ( ) + ( y * out.width + x ) * 4;

					if ( pixel [ 3 ] <= 0.0f )
						continue;

					for ( int32_t c = 0; c < 4; c++ )
						made.color [ c ] = pixel [ c ];

					made.depth = depths [ p ] [ y * out.width + x ];
					made.depth = made.depth > 0.0f ? made.depth : 1.0e30f;
				} else {
					scene_hit hit;

					if ( !scene_cast ( view, planes [ p ], static_cast < float > ( x ) + 0.5f - half_w, static_cast < float > ( y ) + 0.5f - half_h, hit ) )
						continue;

					scene_light ( planes.data ( ), count, p, lamps, lamp_count, hit );

					for ( int32_t c = 0; c < 4; c++ )
						made.color [ c ] = hit.color [ c ];

					made.depth = hit.depth;
				}

				made.plane = p;
				found++;
			}

			for ( int32_t a = 1; a < found; a++ ) {
				scene_sample moving = samples [ a ];
				int32_t b = a - 1;

				while ( b >= 0 && ( samples [ b ].depth < moving.depth || ( samples [ b ].depth == moving.depth && samples [ b ].plane > moving.plane ) ) ) {
					samples [ b + 1 ] = samples [ b ];
					b--;
				}

				samples [ b + 1 ] = moving;
			}

			float* pixel = out.rgba.data ( ) + ( y * out.width + x ) * 4;

			for ( int32_t k = 0; k < found; k++ ) {
				const scene_sample& each = samples [ k ];
				const scene_plane& plane = planes [ each.plane ];
				float alpha = each.color [ 3 ];

				if ( alpha <= 0.0f )
					continue;

				float straight [ 3 ] = { each.color [ 0 ] / alpha, each.color [ 1 ] / alpha, each.color [ 2 ] / alpha };

				draw::blend_over ( pixel, straight, alpha * plane.opacity, static_cast < draw::blend_mode > ( base::clamp ( plane.blend, 0, draw::blend_count - 1 ) ), static_cast < uint32_t > ( x ), static_cast < uint32_t > ( y ), plane.seed );
			}
		}
	}
}