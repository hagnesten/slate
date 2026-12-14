#include "comp/source_cuts/source_cuts.h"
#include "comp/compose/compose.h"
#include "media/video/scene_cuts/scene_cuts.h"
#include "base/math/math.h"

bool comp::source_cuts_known ( const footage& from ) {
	return from.cuts_sensitivity >= 0.0 && from.cuts_stamp == from.stamp;
}

bool comp::source_cuts_find ( footage& from, double sensitivity ) {
	if ( from.film.frames.count ( ) < 2 || from.film.stills || from.film.rate <= 0.0 )
		return false;

	if ( source_cuts_known ( from ) && from.cuts_sensitivity == sensitivity )
		return true;

	base::list < float > distances;
	base::list < int32_t > frames;
	media::scene_probe before;
	media::scene_probe now;
	media::picture image;
	int32_t count = from.film.frames.count ( );

	for ( int32_t i = 0; i < count; i++ ) {
		bool rough = false;

		if ( !footage_picture ( from, i, image, rough ) ) {
			distances.push ( 0.0f );

			continue;
		}

		media::scene_probe_of ( image, now );
		distances.push ( i == 0 ? 0.0f : media::scene_distance ( before, now ) );
		before = now;
	}

	media::scene_cuts ( distances, from.film.rate, sensitivity, frames );
	from.cuts.clear ( );

	for ( int32_t frame : frames )
		from.cuts.push ( static_cast < double > ( frame ) / from.film.rate );

	from.cuts_sensitivity = sensitivity;
	from.cuts_stamp = from.stamp;

	return true;
}

void comp::source_cuts_in_layer ( const composition& in, const layer& which, base::list < double >& out ) {
	out.clear ( );

	const footage* source = which.kind == layer_kind::FOOTAGE ? project_footage ( which.source ) : nullptr;

	if ( !source || !source_cuts_known ( *source ) || source->cuts.empty ( ) || in.rate <= 0.0 )
		return;

	double step = 1.0 / in.rate;
	double from = which.in_point;
	double before = layer_time ( in, which, from );

	for ( double at = from + step; at < which.out_point + step * 0.5; at += step ) {
		double now = layer_time ( in, which, at );
		double low = base::least ( before, now );
		double high = base::most ( before, now );

		for ( double cut : source->cuts ) {
			if ( cut > low + 0.000001 && cut <= high + 0.000001 && at < which.out_point - 0.000001 ) {
				out.push ( at );

				break;
			}
		}

		before = now;
	}
}

double comp::source_cuts_clean ( const footage& from, double time, double& previous, double& next ) {
	previous = 0.0;
	next = footage_length ( from );

	for ( double cut : from.cuts ) {
		if ( cut > time + 0.000001 ) {
			next = cut;

			break;
		}

		previous = cut;
	}

	return next - time;
}