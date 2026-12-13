#pragma once

#include "base/list/list.h"
#include "base/json/json.h"
#include "draw/canvas/canvas.h"

namespace comp {
	constexpr int32_t roto_colors = 6;

	struct roto {
		bool on = false;
		double at = 0.0;
		base::list < float > keep;
		base::list < float > drop;
		float size = 20.0f;
		float reach = 60.0f;
		float feather = 2.0f;
		float choke = 0.0f;
		float contrast = 50.0f;
		base::list < float > keep_colors;
		base::list < float > drop_colors;
		int32_t first_frame = 0;
		base::list < float > shift;
	};

	void roto_color ( const float* pixel, float* rgb );

	void roto_cluster ( const base::list < float >& samples, int32_t wanted, base::list < float >& centers );

	void roto_region ( const base::list < float >& points, float dx, float dy, float radius, int32_t width, int32_t height, base::list < float >& cover );

	bool roto_learn ( const draw::canvas& picture, roto& into );

	void roto_offset ( const roto& from, double time, double rate, float& dx, float& dy );

	float roto_chance ( const roto& from, const float* rgb );

	void roto_matte ( const roto& from, double time, double rate, const draw::canvas& picture, base::list < float >& matte );

	void roto_apply ( const roto& from, double time, double rate, draw::canvas& picture );

	void roto_write ( const roto& from, base::json& out );

	bool roto_read ( const base::json& from, roto& out );
}