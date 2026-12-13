#include "comp/solve/solve.h"
#include "base/math/math.h"

void comp::solve_axes ( const float* camera, float* across, float* down, float* facing ) {
	float pan = camera [ 3 ] * base::pi / 180.0f;
	float tilt = camera [ 4 ] * base::pi / 180.0f;
	float roll = camera [ 5 ] * base::pi / 180.0f;
	float cos_x = base::cosine ( tilt );
	float sin_x = base::sine ( tilt );
	float cos_y = base::cosine ( pan );
	float sin_y = base::sine ( pan );
	float cos_z = base::cosine ( roll );
	float sin_z = base::sine ( roll );
	float side [ 3 ] = { cos_y, 0.0f, -sin_y };
	float under [ 3 ] = { sin_x * sin_y, cos_x, sin_x * cos_y };

	for ( int32_t c = 0; c < 3; c++ ) {
		across [ c ] = cos_z * side [ c ] + sin_z * under [ c ];
		down [ c ] = -sin_z * side [ c ] + cos_z * under [ c ];
	}

	facing [ 0 ] = cos_x * sin_y;
	facing [ 1 ] = -sin_x;
	facing [ 2 ] = cos_x * cos_y;
}

bool comp::solve_project ( const solve_input& from, const float* camera, const float* place, float& u, float& v ) {
	float across [ 3 ];
	float down [ 3 ];
	float facing [ 3 ];
	double d [ 3 ] = { static_cast < double > ( place [ 0 ] ) - camera [ 0 ], static_cast < double > ( place [ 1 ] ) - camera [ 1 ], static_cast < double > ( place [ 2 ] ) - camera [ 2 ] };

	solve_axes ( camera, across, down, facing );

	double z = facing [ 0 ] * d [ 0 ] + facing [ 1 ] * d [ 1 ] + facing [ 2 ] * d [ 2 ];

	if ( z < 0.001 )
		return false;

	double x = across [ 0 ] * d [ 0 ] + across [ 1 ] * d [ 1 ] + across [ 2 ] * d [ 2 ];
	double y = down [ 0 ] * d [ 0 ] + down [ 1 ] * d [ 1 ] + down [ 2 ] * d [ 2 ];

	u = from.width * 0.5f + static_cast < float > ( from.focal * x / z );
	v = from.height * 0.5f + static_cast < float > ( from.focal * y / z );

	return true;
}

void comp::solve_point ( const solve_input& from, const base::list < float >& depths, int32_t point, float* place ) {
	float rx = from.seen [ point * from.frames * 2 ] - from.width * 0.5f;
	float ry = from.seen [ point * from.frames * 2 + 1 ] - from.height * 0.5f;
	float rz = from.focal;
	float length = base::root ( rx * rx + ry * ry + rz * rz );
	float depth = depths [ point ];

	place [ 0 ] = from.width * 0.5f + rx / length * depth;
	place [ 1 ] = from.height * 0.5f + ry / length * depth;
	place [ 2 ] = -from.focal + rz / length * depth;
}

float comp::solve_residuals ( const solve_input& from, const base::list < float >& cameras, const base::list < float >& depths, base::list < float >& out ) {
	float total = 0.0f;

	out.resize ( from.points * from.frames * 2 );

	for ( int32_t p = 0; p < from.points; p++ ) {
		float place [ 3 ];

		solve_point ( from, depths, p, place );

		for ( int32_t f = 0; f < from.frames; f++ ) {
			int32_t at = ( p * from.frames + f ) * 2;
			float u = 0.0f;
			float v = 0.0f;

			out [ at ] = 0.0f;
			out [ at + 1 ] = 0.0f;

			if ( !from.present [ p * from.frames + f ] )
				continue;

			if ( !solve_project ( from, cameras.data ( ) + f * 6, place, u, v ) ) {
				out [ at ] = 1000.0f;
				out [ at + 1 ] = 1000.0f;
			} else {
				out [ at ] = u - from.seen [ at ];
				out [ at + 1 ] = v - from.seen [ at + 1 ];
			}

			total += out [ at ] * out [ at ] + out [ at + 1 ] * out [ at + 1 ];
		}
	}

	return total;
}

bool comp::solve_linear ( base::list < double >& matrix, base::list < double >& vector, int32_t size ) {
	for ( int32_t k = 0; k < size; k++ ) {
		double pivot = matrix [ k * size + k ];

		for ( int32_t j = 0; j < k; j++ )
			pivot -= matrix [ k * size + j ] * matrix [ k * size + j ];

		if ( pivot <= 1.0e-12 )
			return false;

		pivot = static_cast < double > ( base::root ( static_cast < float > ( pivot ) ) );

		double fine = pivot;

		for ( int32_t step = 0; step < 3; step++ ) {
			double full = matrix [ k * size + k ];

			for ( int32_t j = 0; j < k; j++ )
				full -= matrix [ k * size + j ] * matrix [ k * size + j ];

			fine = 0.5 * ( fine + full / fine );
		}

		matrix [ k * size + k ] = fine;

		for ( int32_t i = k + 1; i < size; i++ ) {
			double sum = matrix [ i * size + k ];

			for ( int32_t j = 0; j < k; j++ )
				sum -= matrix [ i * size + j ] * matrix [ k * size + j ];

			matrix [ i * size + k ] = sum / fine;
		}
	}

	for ( int32_t i = 0; i < size; i++ ) {
		double sum = vector [ i ];

		for ( int32_t j = 0; j < i; j++ )
			sum -= matrix [ i * size + j ] * vector [ j ];

		vector [ i ] = sum / matrix [ i * size + i ];
	}

	for ( int32_t i = size - 1; i >= 0; i-- ) {
		double sum = vector [ i ];

		for ( int32_t j = i + 1; j < size; j++ )
			sum -= matrix [ j * size + i ] * vector [ j ];

		vector [ i ] = sum / matrix [ i * size + i ];
	}

	return true;
}

bool comp::solve_camera ( const solve_input& from, solve_result& out ) {
	int32_t frames = from.frames;
	int32_t points = from.points;
	int32_t size = ( frames - 1 ) * 6 + ( points - 1 );
	int32_t observed = 0;
	float best = 1.0e30f;
	const float shares [ 5 ] = { 1.0f, 0.5f, 0.0f, 0.75f, 0.25f };

	if ( frames < 2 || points < 4 || size > 2000 || from.seen.count ( ) != frames * points * 2 || from.present.count ( ) != frames * points )
		return false;

	for ( int32_t p = 0; p < points; p++ )
		if ( !from.present [ p * frames ] )
			return false;

	for ( int32_t i = 0; i < frames * points; i++ )
		observed += from.present [ i ];

	for ( int32_t start = 0; start < 5 && best > 0.0001f * static_cast < float > ( observed ); start++ ) {
		base::list < float > cameras;
		base::list < float > depths;
		int32_t rounds = 0;

		cameras.resize ( frames * 6 );
		depths.resize ( points );

		for ( int32_t p = 0; p < points; p++ )
			depths [ p ] = from.depth;

		for ( int32_t f = 0; f < frames; f++ ) {
			float shift_u = 0.0f;
			float shift_v = 0.0f;
			int32_t count = 0;

			for ( int32_t p = 0; p < points; p++ ) {
				if ( !from.present [ p * frames + f ] )
					continue;

				shift_u += from.seen [ ( p * frames + f ) * 2 ] - from.seen [ p * frames * 2 ];
				shift_v += from.seen [ ( p * frames + f ) * 2 + 1 ] - from.seen [ p * frames * 2 + 1 ];
				count++;
			}

			shift_u /= static_cast < float > ( base::most ( count, 1 ) );
			shift_v /= static_cast < float > ( base::most ( count, 1 ) );
			cameras [ f * 6 ] = from.width * 0.5f - shift_u * from.depth / from.focal * ( 1.0f - shares [ start ] );
			cameras [ f * 6 + 1 ] = from.height * 0.5f - shift_v * from.depth / from.focal * ( 1.0f - shares [ start ] );
			cameras [ f * 6 + 2 ] = -from.focal;
			cameras [ f * 6 + 3 ] = f > 0 ? base::angle_of ( -shift_u * shares [ start ], from.focal ) * 180.0f / base::pi : 0.0f;
			cameras [ f * 6 + 4 ] = f > 0 ? base::angle_of ( shift_v * shares [ start ], from.focal ) * 180.0f / base::pi : 0.0f;
			cameras [ f * 6 + 5 ] = 0.0f;
		}

		cameras [ 0 ] = from.width * 0.5f;
		cameras [ 1 ] = from.height * 0.5f;

		float cost = solve_refine ( from, cameras, depths, rounds );

		if ( cost < best ) {
			best = cost;
			out.cameras = cameras;
			out.rounds = rounds;
			out.places.resize ( points * 3 );

			for ( int32_t p = 0; p < points; p++ )
				solve_point ( from, depths, p, out.places.data ( ) + p * 3 );
		}
	}

	out.error = observed > 0 ? base::root ( best / static_cast < float > ( observed ) ) : 0.0f;

	return true;
}

float comp::solve_refine ( const solve_input& from, base::list < float >& cameras, base::list < float >& depths, int32_t& rounds ) {
	int32_t frames = from.frames;
	int32_t points = from.points;
	int32_t size = ( frames - 1 ) * 6 + ( points - 1 );
	base::list < float > residual;
	base::list < float > trial;
	base::list < double > normal;
	base::list < double > gradient;
	double damping = 0.001;
	float cost = solve_residuals ( from, cameras, depths, residual );

	normal.resize ( size * size );
	gradient.resize ( size );

	for ( rounds = 0; rounds < 300 && cost > 1.0e-8f; rounds++ ) {
		for ( int32_t i = 0; i < size * size; i++ )
			normal [ i ] = 0.0;

		for ( int32_t i = 0; i < size; i++ )
			gradient [ i ] = 0.0;

		for ( int32_t p = 0; p < points; p++ ) {
			float place [ 3 ];

			solve_point ( from, depths, p, place );

			for ( int32_t f = 0; f < frames; f++ ) {
				int32_t at = ( p * frames + f ) * 2;
				int32_t columns [ 7 ];
				float jacobian [ 2 ] [ 7 ] = { };
				int32_t used = 0;
				float u0 = 0.0f;
				float v0 = 0.0f;

				if ( !from.present [ p * frames + f ] || !solve_project ( from, cameras.data ( ) + f * 6, place, u0, v0 ) )
					continue;

				for ( int32_t k = 0; f > 0 && k < 6; k++ ) {
					float ahead [ 6 ];
					float behind [ 6 ];
					float ua = 0.0f;
					float va = 0.0f;
					float ub = 0.0f;
					float vb = 0.0f;
					float step = k < 3 ? 0.5f : 0.01f;

					for ( int32_t c = 0; c < 6; c++ ) {
						ahead [ c ] = cameras [ f * 6 + c ];
						behind [ c ] = cameras [ f * 6 + c ];
					}

					ahead [ k ] += step;
					behind [ k ] -= step;

					if ( !solve_project ( from, ahead, place, ua, va ) || !solve_project ( from, behind, place, ub, vb ) )
						continue;

					jacobian [ 0 ] [ used ] = ( ua - ub ) / ( 2.0f * step );
					jacobian [ 1 ] [ used ] = ( va - vb ) / ( 2.0f * step );
					columns [ used++ ] = ( f - 1 ) * 6 + k;
				}

				if ( p > 0 ) {
					base::list < float > nudged = depths;
					float ahead [ 3 ];
					float behind [ 3 ];
					float ua = 0.0f;
					float va = 0.0f;
					float ub = 0.0f;
					float vb = 0.0f;
					float step = base::most ( depths [ p ] * 0.002f, 0.01f );

					nudged [ p ] = depths [ p ] + step;
					solve_point ( from, nudged, p, ahead );
					nudged [ p ] = depths [ p ] - step;
					solve_point ( from, nudged, p, behind );

					if ( solve_project ( from, cameras.data ( ) + f * 6, ahead, ua, va ) && solve_project ( from, cameras.data ( ) + f * 6, behind, ub, vb ) ) {
						jacobian [ 0 ] [ used ] = ( ua - ub ) / ( 2.0f * step );
						jacobian [ 1 ] [ used ] = ( va - vb ) / ( 2.0f * step );
						columns [ used++ ] = ( frames - 1 ) * 6 + p - 1;
					}
				}

				for ( int32_t a = 0; a < used; a++ ) {
					for ( int32_t b = 0; b < used; b++ )
						normal [ columns [ a ] * size + columns [ b ] ] += static_cast < double > ( jacobian [ 0 ] [ a ] * jacobian [ 0 ] [ b ] + jacobian [ 1 ] [ a ] * jacobian [ 1 ] [ b ] );

					gradient [ columns [ a ] ] -= static_cast < double > ( jacobian [ 0 ] [ a ] * residual [ at ] + jacobian [ 1 ] [ a ] * residual [ at + 1 ] );
				}
			}
		}

		bool better = false;

		for ( int32_t attempt = 0; attempt < 10 && !better; attempt++ ) {
			base::list < double > damped = normal;
			base::list < double > step = gradient;

			for ( int32_t i = 0; i < size; i++ )
				damped [ i * size + i ] += damping * ( normal [ i * size + i ] + 1.0e-6 );

			if ( !solve_linear ( damped, step, size ) ) {
				damping *= 10.0;

				continue;
			}

			base::list < float > next_cameras = cameras;
			base::list < float > next_depths = depths;

			for ( int32_t f = 1; f < frames; f++ )
				for ( int32_t k = 0; k < 6; k++ )
					next_cameras [ f * 6 + k ] += static_cast < float > ( step [ ( f - 1 ) * 6 + k ] );

			for ( int32_t p = 1; p < points; p++ )
				next_depths [ p ] = base::most ( next_depths [ p ] + static_cast < float > ( step [ ( frames - 1 ) * 6 + p - 1 ] ), from.focal * 0.05f );

			float next_cost = solve_residuals ( from, next_cameras, next_depths, trial );

			if ( next_cost < cost ) {
				better = cost - next_cost > cost * 1.0e-9f;
				cameras = next_cameras;
				depths = next_depths;
				residual = trial;
				cost = next_cost;
				damping = base::most ( damping * 0.3, 1.0e-9 );

				if ( !better )
					attempt = 10;
			} else {
				damping *= 10.0;
			}
		}

		if ( !better )
			break;
	}

	return cost;
}