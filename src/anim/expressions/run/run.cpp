#include "anim/expressions/run/run.h"
#include "anim/expressions/methods/methods.h"
#include "anim/expressions/faults/faults.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

base::list < anim::program_slot* > anim::program_cache;

const anim::program* anim::expression_program ( const char* source ) {
	for ( const program_slot* each : program_cache )
		if ( each->source.is ( source ) )
			return &each->code;

	program_slot* made = new program_slot;

	made->source = base::text ( source );
	parse_program ( source, made->code );
	program_cache.push ( made );

	return &made->code;
}

void anim::expression_forget ( ) {
	for ( program_slot* each : program_cache )
		delete each;

	program_cache.clear ( );
}

anim::value anim::value_number ( double number ) {
	value made;

	made.kind = value_kind::NUMBER;
	made.n [ 0 ] = number;

	return made;
}

anim::value anim::value_vector ( const double* parts, int32_t size ) {
	value made;

	made.kind = size <= 1 ? value_kind::NUMBER : value_kind::VECTOR;
	made.size = base::clamp ( size, 1, 4 );

	for ( int32_t i = 0; i < made.size; i++ )
		made.n [ i ] = parts [ i ];

	return made;
}

void anim::run_fail ( run_state& state, const char* what, const char* detail ) {
	base::writer said;

	if ( !state.error.empty ( ) )
		return;

	said.add ( what );

	if ( detail )
		said.add ( " '" ).add ( detail ).add ( "'" );

	state.error = base::text ( said.get ( ) );
}

bool anim::run_numbers ( run_state& state, const value& from, double* out, int32_t& size ) {
	size = 1;
	out [ 0 ] = 0.0;
	out [ 1 ] = 0.0;
	out [ 2 ] = 0.0;
	out [ 3 ] = 0.0;

	if ( from.kind == value_kind::NUMBER || from.kind == value_kind::VECTOR ) {
		size = from.size;

		for ( int32_t i = 0; i < size; i++ )
			out [ i ] = from.n [ i ];

		return true;
	}

	if ( from.kind == value_kind::PROPERTY && from.prop && from.layer && from.comp ) {
		value now = run_property_value ( state, *from.comp, *from.layer, *from.prop, state.time );

		return run_numbers ( state, now, out, size );
	}

	if ( from.kind == value_kind::STRING ) {
		base::parse_number ( from.string.get ( ), out [ 0 ] );

		return true;
	}

	run_fail ( state, "a number was expected here" );

	return false;
}

double anim::run_number ( run_state& state, const value& from ) {
	double parts [ 4 ];
	int32_t size = 1;

	run_numbers ( state, from, parts, size );

	return parts [ 0 ];
}

bool anim::run_truth ( run_state& state, const value& from ) {
	if ( from.kind == value_kind::NOTHING )
		return false;

	if ( from.kind == value_kind::STRING )
		return !from.string.empty ( );

	if ( from.kind == value_kind::NUMBER )
		return from.n [ 0 ] != 0.0;

	return true;
}

double anim::run_wrap_sine ( double angle, bool cosine ) {
	double turn = 6.283185307179586;
	double wrapped = angle - turn * static_cast < double > ( static_cast < int64_t > ( angle / turn ) );

	if ( wrapped > 3.141592653589793 )
		wrapped -= turn;

	if ( wrapped < -3.141592653589793 )
		wrapped += turn;

	return cosine ? base::cosine ( static_cast < float > ( wrapped ) ) : base::sine ( static_cast < float > ( wrapped ) );
}

double anim::run_arc ( double y, double x ) {
	double ax = x < 0.0 ? -x : x;
	double ay = y < 0.0 ? -y : y;
	double low = ax < ay ? ax : ay;
	double high = ax < ay ? ay : ax;

	if ( high <= 0.0 )
		return 0.0;

	double t = low / high;
	double s = t * t;
	double angle = t * ( 0.9998660 + s * ( -0.3302995 + s * ( 0.1801410 + s * ( -0.0851330 + s * 0.0208351 ) ) ) );

	if ( ay > ax )
		angle = 1.5707963267948966 - angle;

	if ( x < 0.0 )
		angle = 3.141592653589793 - angle;

	return y < 0.0 ? -angle : angle;
}

double anim::run_noise ( double at, uint32_t seed ) {
	double whole = base::floor ( static_cast < float > ( at ) );
	uint32_t cell = static_cast < uint32_t > ( static_cast < int64_t > ( whole ) );
	double part = at - whole;
	double fade = part * part * ( 3.0 - 2.0 * part );
	uint32_t a = ( cell * 374761393u + seed * 668265263u ) ^ 0x9E3779B9u;
	uint32_t b = ( ( cell + 1u ) * 374761393u + seed * 668265263u ) ^ 0x9E3779B9u;

	a = ( a ^ ( a >> 13 ) ) * 1274126177u;
	b = ( b ^ ( b >> 13 ) ) * 1274126177u;
	a ^= a >> 16;
	b ^= b >> 16;

	double first = static_cast < double > ( a & 0xFFFFFF ) / 8388608.0 - 1.0;
	double second = static_cast < double > ( b & 0xFFFFFF ) / 8388608.0 - 1.0;

	return first + ( second - first ) * fade;
}

const comp::property* anim::run_property ( const comp::layer& on, const char* name ) {
	if ( base::equal ( name, "anchorPoint" ) )
		name = "anchor";

	for ( const comp::property& each : on.properties )
		if ( base::equal ( each.name.get ( ), name ) )
			return &each;

	return nullptr;
}

anim::value anim::run_property_value ( run_state& state, const comp::composition& in, const comp::layer& on, const comp::property& which, double time ) {
	float now [ 4 ] = { };
	double parts [ 4 ] = { };

	if ( &which == state.prop && time == state.time ) {
		return value_vector ( state.start, state.size );
	}

	comp::property_at ( which, time, now );

	if ( &which != state.prop && !which.expression.empty ( ) ) {
		float start [ 4 ] = { now [ 0 ], now [ 1 ], now [ 2 ], now [ 3 ] };
		base::text problem;

		if ( !expression_run ( in, on, which, time, start, now, problem, state.depth + 1 ) )
			run_fail ( state, problem.get ( ) );
	}

	for ( int32_t i = 0; i < which.size; i++ )
		parts [ i ] = now [ i ];

	return value_vector ( parts, which.size );
}

anim::value anim::run_binary ( run_state& state, const char* op, const value& left, const value& right ) {
	double a [ 4 ];
	double b [ 4 ];
	double out [ 4 ] = { };
	int32_t size_a = 1;
	int32_t size_b = 1;

	if ( base::equal ( op, "+" ) && ( left.kind == value_kind::STRING || right.kind == value_kind::STRING ) ) {
		base::writer joined;
		value made;

		for ( int32_t side = 0; side < 2; side++ ) {
			const value& each = side == 0 ? left : right;

			if ( each.kind == value_kind::STRING )
				joined.add ( each.string.get ( ) );
			else
				run_format ( run_number ( state, each ), joined );
		}

		made.kind = value_kind::STRING;
		made.string = base::text ( joined.get ( ) );

		return made;
	}

	if ( ( base::equal ( op, "==" ) || base::equal ( op, "===" ) || base::equal ( op, "!=" ) || base::equal ( op, "!==" ) ) && left.kind == value_kind::STRING && right.kind == value_kind::STRING )
		return value_number ( left.string.is ( right.string.get ( ) ) == ( op [ 0 ] == '=' ) ? 1.0 : 0.0 );

	if ( !run_numbers ( state, left, a, size_a ) || !run_numbers ( state, right, b, size_b ) )
		return value { };

	int32_t size = size_a > size_b ? size_a : size_b;

	if ( base::equal ( op, "+" ) || base::equal ( op, "-" ) ) {
		for ( int32_t i = 0; i < size; i++ )
			out [ i ] = op [ 0 ] == '+' ? a [ i ] + b [ i ] : a [ i ] - b [ i ];

		return value_vector ( out, size );
	}

	if ( base::equal ( op, "*" ) || base::equal ( op, "/" ) || base::equal ( op, "%" ) ) {
		for ( int32_t i = 0; i < size; i++ ) {
			double x = size_a == 1 ? a [ 0 ] : a [ i ];
			double y = size_b == 1 ? b [ 0 ] : b [ i ];

			if ( op [ 0 ] == '*' )
				out [ i ] = x * y;
			else if ( y == 0.0 )
				out [ i ] = 0.0;
			else if ( op [ 0 ] == '/' )
				out [ i ] = x / y;
			else
				out [ i ] = x - y * static_cast < double > ( static_cast < int64_t > ( x / y ) );
		}

		return value_vector ( out, size );
	}

	if ( base::equal ( op, "<" ) )
		return value_number ( a [ 0 ] < b [ 0 ] ? 1.0 : 0.0 );

	if ( base::equal ( op, ">" ) )
		return value_number ( a [ 0 ] > b [ 0 ] ? 1.0 : 0.0 );

	if ( base::equal ( op, "<=" ) )
		return value_number ( a [ 0 ] <= b [ 0 ] ? 1.0 : 0.0 );

	if ( base::equal ( op, ">=" ) )
		return value_number ( a [ 0 ] >= b [ 0 ] ? 1.0 : 0.0 );

	bool same = size_a == size_b;

	for ( int32_t i = 0; i < size && same; i++ )
		same = a [ i ] == b [ i ];

	return value_number ( same == ( op [ 0 ] == '=' ) ? 1.0 : 0.0 );
}

anim::value anim::run_name ( run_state& state, const char* name ) {
	const char* const calls [ 30 ] = { "linear", "ease", "easeIn", "easeOut", "clamp", "wiggle", "random", "seedRandom", "loopOut", "loopIn", "length", "add", "sub", "mul", "div", "normalize", "dot", "degreesToRadians", "radiansToDegrees", "timeToFrames", "framesToTime", "effect", "comp", "valueAtTime", "key", "noise", "nearestKey", "lookAt", "posterizeTime", "cross" };
	value made;

	for ( int32_t i = state.names.count ( ) - 1; i >= 0; i-- )
		if ( state.names [ i ].is ( name ) )
			return state.values [ i ];

	if ( base::equal ( name, "time" ) )
		return value_number ( state.time );

	if ( base::equal ( name, "value" ) )
		return value_vector ( state.start, state.size );

	if ( base::equal ( name, "thisComp" ) ) {
		made.kind = value_kind::COMP;
		made.comp = state.comp;

		return made;
	}

	if ( base::equal ( name, "thisLayer" ) ) {
		made.kind = value_kind::LAYER;
		made.comp = state.comp;
		made.layer = state.layer;

		return made;
	}

	if ( base::equal ( name, "thisProperty" ) ) {
		made.kind = value_kind::PROPERTY;
		made.comp = state.comp;
		made.layer = state.layer;
		made.prop = state.prop;

		return made;
	}

	if ( base::equal ( name, "Math" ) ) {
		made.kind = value_kind::MATH;

		return made;
	}

	for ( int32_t i = 0; i < 30; i++ ) {
		if ( !base::equal ( name, calls [ i ] ) )
			continue;

		made.kind = value_kind::CALLABLE;
		made.string = base::text ( name );
		made.comp = state.comp;
		made.layer = state.layer;
		made.prop = state.prop;

		return made;
	}

	made.kind = value_kind::LAYER;
	made.comp = state.comp;
	made.layer = state.layer;

	value found = run_member ( state, made, name );

	if ( found.kind == value_kind::NOTHING && base::equal ( name, "numKeys" ) && state.prop )
		return value_number ( state.prop->keys.count ( ) );

	if ( found.kind == value_kind::NOTHING && state.error.empty ( ) )
		run_fail ( state, "nothing is named", name );

	return found;
}

anim::value anim::run_member ( run_state& state, const value& object, const char* name ) {
	value made;

	made.comp = object.comp;
	made.layer = object.layer;

	if ( object.kind == value_kind::OBJECT && object.index >= 0 && object.index < state.objects.count ( ) ) {
		const run_object& found = state.objects [ object.index ];

		for ( int32_t i = found.keys.count ( ) - 1; i >= 0; i-- )
			if ( found.keys [ i ].is ( name ) )
				return found.values [ i ];

		return made;
	}

	if ( object.kind == value_kind::LAYER && object.layer && object.comp && ( base::equal ( name, "toComp" ) || base::equal ( name, "fromComp" ) || base::equal ( name, "toWorld" ) || base::equal ( name, "fromWorld" ) ) ) {
		made.kind = value_kind::CALLABLE;
		made.string = base::text ( name );

		return made;
	}

	if ( object.kind == value_kind::COMP && object.comp ) {
		if ( base::equal ( name, "width" ) )
			return value_number ( object.comp->width );

		if ( base::equal ( name, "height" ) )
			return value_number ( object.comp->height );

		if ( base::equal ( name, "duration" ) )
			return value_number ( object.comp->duration );

		if ( base::equal ( name, "frameDuration" ) )
			return value_number ( 1.0 / object.comp->rate );

		if ( base::equal ( name, "numLayers" ) )
			return value_number ( object.comp->layers.count ( ) );

		if ( base::equal ( name, "name" ) ) {
			made.kind = value_kind::STRING;
			made.string = object.comp->name;

			return made;
		}

		if ( base::equal ( name, "layer" ) ) {
			made.kind = value_kind::CALLABLE;
			made.string = base::text ( "layer" );

			return made;
		}
	}

	if ( ( object.kind == value_kind::LAYER || object.kind == value_kind::TRANSFORM ) && object.layer && object.comp ) {
		const comp::property* found = run_property ( *object.layer, name );

		if ( found ) {
			made.kind = value_kind::PROPERTY;
			made.prop = found;

			return made;
		}

		if ( object.kind == value_kind::TRANSFORM )
			return made;

		if ( base::equal ( name, "transform" ) ) {
			made.kind = value_kind::TRANSFORM;

			return made;
		}

		if ( base::equal ( name, "index" ) )
			return value_number ( comp::composition_index ( *object.comp, object.layer->id ) + 1 );

		if ( base::equal ( name, "inPoint" ) )
			return value_number ( object.layer->in_point );

		if ( base::equal ( name, "outPoint" ) )
			return value_number ( object.layer->out_point );

		if ( base::equal ( name, "width" ) )
			return value_number ( object.layer->width );

		if ( base::equal ( name, "height" ) )
			return value_number ( object.layer->height );

		if ( base::equal ( name, "hasParent" ) )
			return value_number ( object.layer->parent ? 1.0 : 0.0 );

		if ( base::equal ( name, "name" ) ) {
			made.kind = value_kind::STRING;
			made.string = object.layer->name;

			return made;
		}

		if ( base::equal ( name, "parent" ) ) {
			for ( const comp::layer& each : object.comp->layers ) {
				if ( each.id != object.layer->parent )
					continue;

				made.kind = value_kind::LAYER;
				made.layer = &each;

				return made;
			}

			return made;
		}

		if ( base::equal ( name, "effect" ) ) {
			made.kind = value_kind::CALLABLE;
			made.string = base::text ( "effect" );

			return made;
		}
	}

	if ( object.kind == value_kind::PROPERTY && object.prop ) {
		made.prop = object.prop;

		if ( base::equal ( name, "value" ) && object.layer && object.comp )
			return run_property_value ( state, *object.comp, *object.layer, *object.prop, state.time );

		if ( base::equal ( name, "numKeys" ) )
			return value_number ( object.prop->keys.count ( ) );

		if ( base::equal ( name, "valueAtTime" ) || base::equal ( name, "key" ) || base::equal ( name, "wiggle" ) || base::equal ( name, "loopOut" ) || base::equal ( name, "loopIn" ) || base::equal ( name, "nearestKey" ) ) {
			made.kind = value_kind::CALLABLE;
			made.string = base::text ( name );

			return made;
		}

		if ( base::equal ( name, "name" ) ) {
			made.kind = value_kind::STRING;
			made.string = object.prop->name;

			return made;
		}
	}

	if ( object.kind == value_kind::KEY && object.prop && object.index >= 0 && object.index < object.prop->keys.count ( ) ) {
		const comp::keyframe& key = object.prop->keys [ object.index ];
		double parts [ 4 ] = { key.value [ 0 ], key.value [ 1 ], key.value [ 2 ], key.value [ 3 ] };

		if ( base::equal ( name, "time" ) )
			return value_number ( key.time );

		if ( base::equal ( name, "index" ) )
			return value_number ( object.index + 1 );

		if ( base::equal ( name, "value" ) )
			return value_vector ( parts, object.prop->size );
	}

	if ( object.kind == value_kind::MATH ) {
		if ( base::equal ( name, "PI" ) )
			return value_number ( 3.141592653589793 );

		if ( base::equal ( name, "E" ) )
			return value_number ( 2.718281828459045 );

		made.kind = value_kind::CALLABLE;
		made.index = 1;
		made.string = base::text ( name );

		return made;
	}

	if ( ( object.kind == value_kind::VECTOR || object.kind == value_kind::NUMBER ) && base::equal ( name, "length" ) )
		return value_number ( object.size );

	if ( object.kind == value_kind::STRING && base::equal ( name, "length" ) )
		return value_number ( object.string.size );

	if ( method_known ( object.kind, name ) )
		return method_bind ( object, name );

	return made;
}

anim::value anim::run_loop ( run_state& state, const char* kind, bool forward ) {
	const comp::property* on = state.prop;
	float now [ 4 ] = { };
	double parts [ 4 ] = { };

	if ( !on || on->keys.count ( ) < 2 )
		return value_vector ( state.start, state.size );

	double first = on->keys [ 0 ].time;
	double last = on->keys.back ( ).time;
	double span = last - first;
	bool outside = forward ? state.time > last : state.time < first;

	if ( !outside || span <= 0.0 )
		return value_vector ( state.start, state.size );

	double past = forward ? state.time - last : first - state.time;
	double laps = base::floor ( static_cast < float > ( past / span ) );
	double within = past - laps * span;
	double at = forward ? first + within : last - within;

	if ( base::equal ( kind, "pingpong" ) && ( static_cast < int64_t > ( laps ) % 2 == 0 ) )
		at = forward ? last - within : first + within;

	if ( base::equal ( kind, "continue" ) ) {
		float edge [ 4 ] = { };
		float near [ 4 ] = { };
		double step = 0.001;

		comp::property_at ( *on, forward ? last : first, edge );
		comp::property_at ( *on, forward ? last - step : first + step, near );

		for ( int32_t i = 0; i < on->size; i++ )
			parts [ i ] = edge [ i ] + ( edge [ i ] - near [ i ] ) / step * past;

		return value_vector ( parts, on->size );
	}

	comp::property_at ( *on, at, now );

	for ( int32_t i = 0; i < on->size; i++ ) {
		parts [ i ] = now [ i ];

		if ( base::equal ( kind, "offset" ) )
			parts [ i ] += ( on->keys.back ( ).value [ i ] - on->keys [ 0 ].value [ i ] ) * ( laps + 1.0 ) * ( forward ? 1.0 : -1.0 );
	}

	return value_vector ( parts, on->size );
}

void anim::run_format ( double number, base::writer& out ) {
	base::writer digits;
	int32_t end = 0;

	digits.fixed ( number, 3 );
	end = digits.size ( );

	while ( end > 0 && digits.get ( ) [ end - 1 ] == '0' )
		end--;

	if ( end > 0 && digits.get ( ) [ end - 1 ] == '.' )
		end--;

	out.add ( digits.get ( ), end );
}

anim::value anim::run_function ( run_state& state, const value& callee, const base::list < value >& args ) {
	value made;

	if ( callee.index < 0 || callee.index >= state.code->nodes.count ( ) || state.calls >= run_call_depth ) {
		run_fail ( state, "functions call each other too deeply" );

		return made;
	}

	const node& function = state.code->nodes [ callee.index ];
	int32_t mark = state.names.count ( );

	for ( int32_t i = 0; i < function.items.count ( ); i++ ) {
		state.names.push ( state.code->nodes [ function.items [ i ] ].name );
		state.values.push ( i < args.count ( ) ? args [ i ] : value_number ( 0.0 ) );
	}

	state.calls++;
	run_node ( state, function.a );
	state.calls--;

	if ( state.returning ) {
		made = state.returned;
		state.returning = false;
		state.returned = value { };
	}

	while ( state.names.count ( ) > mark ) {
		state.names.pop ( );
		state.values.pop ( );
	}

	return made;
}

anim::value anim::run_space ( run_state& state, const value& callee, const base::list < value >& args ) {
	double point [ 4 ] = { };
	int32_t size = 1;
	draw::affine place;
	draw::affine back;
	float x = 0.0f;
	float y = 0.0f;
	bool outward = callee.string.is ( "toComp" ) || callee.string.is ( "toWorld" );

	if ( args.empty ( ) || !run_numbers ( state, args [ 0 ], point, size ) || size < 2 || !callee.comp ) {
		run_fail ( state, "toComp and fromComp take a point such as [x, y]" );

		return value { };
	}

	place = comp::layer_place ( *callee.comp, *callee.layer, state.time );

	if ( outward ) {
		draw::affine_apply ( place, static_cast < float > ( point [ 0 ] ), static_cast < float > ( point [ 1 ] ), x, y );
	} else {
		if ( !draw::affine_invert ( place, back ) ) {
			run_fail ( state, "the layer is scaled to nothing" );

			return value { };
		}

		draw::affine_apply ( back, static_cast < float > ( point [ 0 ] ), static_cast < float > ( point [ 1 ] ), x, y );
	}

	point [ 0 ] = x;
	point [ 1 ] = y;

	return value_vector ( point, size );
}

bool anim::run_object_set ( run_state& state, const value& object, const char* key, const value& item ) {
	if ( object.kind != value_kind::OBJECT || object.index < 0 || object.index >= state.objects.count ( ) )
		return false;

	run_object& found = state.objects [ object.index ];

	for ( int32_t i = 0; i < found.keys.count ( ); i++ ) {
		if ( found.keys [ i ].is ( key ) ) {
			found.values [ i ] = item;

			return true;
		}
	}

	found.keys.push ( base::text ( key ) );
	found.values.push ( item );

	return true;
}

anim::value anim::run_call ( run_state& state, const value& callee, const base::list < value >& args ) {
	const char* name = callee.string.get ( );
	int32_t count = args.count ( );
	double a [ 4 ] = { };
	double b [ 4 ] = { };
	double out [ 4 ] = { };
	int32_t size_a = 1;
	int32_t size_b = 1;
	value made;

	if ( callee.kind == value_kind::FUNCTION )
		return run_function ( state, callee, args );

	if ( callee.kind == value_kind::CALLABLE && callee.layer && ( callee.string.is ( "toComp" ) || callee.string.is ( "fromComp" ) || callee.string.is ( "toWorld" ) || callee.string.is ( "fromWorld" ) ) )
		return run_space ( state, callee, args );

	if ( callee.kind == value_kind::EFFECT ) {
		if ( !callee.layer || callee.index < 0 || callee.index >= callee.layer->effects.count ( ) || count < 1 ) {
			run_fail ( state, "that effect does not exist" );

			return made;
		}

		for ( const comp::property& each : callee.layer->effects [ callee.index ].properties ) {
			if ( !base::equal_words ( each.name.get ( ), args [ 0 ].string.get ( ) ) )
				continue;

			made.kind = value_kind::PROPERTY;
			made.comp = callee.comp;
			made.layer = callee.layer;
			made.prop = &each;

			return made;
		}

		run_fail ( state, "the effect has no setting", args [ 0 ].string.get ( ) );

		return made;
	}

	if ( callee.kind != value_kind::CALLABLE ) {
		run_fail ( state, "that cannot be called" );

		return made;
	}

	if ( callee.index == method_callable )
		return method_call ( state, callee, args );

	if ( count > 0 )
		run_numbers ( state, args [ 0 ].kind == value_kind::STRING ? value_number ( 0.0 ) : args [ 0 ], a, size_a );

	if ( count > 1 )
		run_numbers ( state, args [ 1 ].kind == value_kind::STRING ? value_number ( 0.0 ) : args [ 1 ], b, size_b );

	if ( callee.index == 1 ) {
		if ( base::equal ( name, "sin" ) )
			return value_number ( run_wrap_sine ( a [ 0 ], false ) );

		if ( base::equal ( name, "cos" ) )
			return value_number ( run_wrap_sine ( a [ 0 ], true ) );

		if ( base::equal ( name, "tan" ) )
			return value_number ( run_wrap_sine ( a [ 0 ], false ) / run_wrap_sine ( a [ 0 ], true ) );

		if ( base::equal ( name, "atan2" ) )
			return value_number ( run_arc ( a [ 0 ], b [ 0 ] ) );

		if ( base::equal ( name, "atan" ) )
			return value_number ( run_arc ( a [ 0 ], 1.0 ) );

		if ( base::equal ( name, "abs" ) )
			return value_number ( a [ 0 ] < 0.0 ? -a [ 0 ] : a [ 0 ] );

		if ( base::equal ( name, "sqrt" ) )
			return value_number ( base::root ( static_cast < float > ( a [ 0 ] ) ) );

		if ( base::equal ( name, "pow" ) )
			return value_number ( base::power ( static_cast < float > ( a [ 0 ] ), static_cast < float > ( b [ 0 ] ) ) );

		if ( base::equal ( name, "exp" ) )
			return value_number ( base::exponent ( static_cast < float > ( a [ 0 ] ) ) );

		if ( base::equal ( name, "log" ) )
			return value_number ( base::logarithm ( static_cast < float > ( a [ 0 ] ) ) );

		if ( base::equal ( name, "floor" ) )
			return value_number ( base::floor ( static_cast < float > ( a [ 0 ] ) ) );

		if ( base::equal ( name, "ceil" ) )
			return value_number ( base::ceil ( static_cast < float > ( a [ 0 ] ) ) );

		if ( base::equal ( name, "round" ) )
			return value_number ( base::floor ( static_cast < float > ( a [ 0 ] + 0.5 ) ) );

		if ( base::equal ( name, "min" ) || base::equal ( name, "max" ) ) {
			double best = a [ 0 ];

			for ( int32_t i = 1; i < count; i++ ) {
				double next = run_number ( state, args [ i ] );

				best = ( name [ 1 ] == 'i' ) == ( next < best ) ? next : best;
			}

			return value_number ( best );
		}

		if ( base::equal ( name, "random" ) )
			name = "random";
		else {
			run_fail ( state, "Math has no function", name );

			return made;
		}
	}

	if ( base::equal ( name, "linear" ) || base::equal ( name, "ease" ) || base::equal ( name, "easeIn" ) || base::equal ( name, "easeOut" ) ) {
		double t = a [ 0 ];
		double low = count >= 5 ? run_number ( state, args [ 1 ] ) : 0.0;
		double high = count >= 5 ? run_number ( state, args [ 2 ] ) : 1.0;
		double from [ 4 ];
		double to [ 4 ];
		int32_t size_from = 1;
		int32_t size_to = 1;

		if ( count != 3 && count != 5 ) {
			run_fail ( state, "this takes 3 or 5 values:", name );

			return made;
		}

		run_numbers ( state, args [ count - 2 ], from, size_from );
		run_numbers ( state, args [ count - 1 ], to, size_to );

		double p = high == low ? 0.0 : base::clamp ( ( t - low ) / ( high - low ), 0.0, 1.0 );

		if ( base::equal ( name, "ease" ) )
			p = p * p * ( 3.0 - 2.0 * p );

		if ( base::equal ( name, "easeIn" ) )
			p = p * p;

		if ( base::equal ( name, "easeOut" ) )
			p = 1.0 - ( 1.0 - p ) * ( 1.0 - p );

		for ( int32_t i = 0; i < size_from; i++ )
			out [ i ] = from [ i ] + ( to [ i ] - from [ i ] ) * p;

		return value_vector ( out, size_from );
	}

	if ( base::equal ( name, "clamp" ) && count == 3 ) {
		double high = run_number ( state, args [ 2 ] );

		for ( int32_t i = 0; i < size_a; i++ )
			out [ i ] = base::clamp ( a [ i ], b [ 0 ], high );

		return value_vector ( out, size_a );
	}

	if ( base::equal ( name, "wiggle" ) && count >= 2 ) {
		uint32_t seed = static_cast < uint32_t > ( state.layer ? state.layer->id : 0 ) * 7919u + state.seed;

		for ( int32_t i = 0; state.prop && state.prop->name.get ( ) [ i ]; i++ )
			seed = seed * 31u + static_cast < uint8_t > ( state.prop->name.get ( ) [ i ] );

		for ( int32_t i = 0; i < state.size; i++ )
			out [ i ] = state.start [ i ] + b [ 0 ] * run_noise ( state.time * a [ 0 ], seed + static_cast < uint32_t > ( i ) * 101u );

		return value_vector ( out, state.size );
	}

	if ( base::equal ( name, "noise" ) )
		return value_number ( run_noise ( a [ 0 ], 17 ) );

	if ( base::equal ( name, "seedRandom" ) ) {
		state.seed = static_cast < uint32_t > ( static_cast < int64_t > ( a [ 0 ] ) );
		state.timeless = count > 1 && b [ 0 ] != 0.0;
		state.draws = 0;

		return made;
	}

	if ( base::equal ( name, "random" ) ) {
		uint32_t frame = state.timeless || !state.comp ? 0u : static_cast < uint32_t > ( static_cast < int64_t > ( state.time * state.comp->rate + 0.5 ) );
		uint32_t mixed = ( state.seed * 2246822519u + frame * 374761393u + state.draws++ * 668265263u + static_cast < uint32_t > ( state.layer ? state.layer->id : 0 ) * 3266489917u ) ^ 0x85EBCA6Bu;

		mixed = ( mixed ^ ( mixed >> 13 ) ) * 1274126177u;
		mixed ^= mixed >> 16;

		double unit = static_cast < double > ( mixed & 0xFFFFFF ) / 16777216.0;

		if ( count == 0 )
			return value_number ( unit );

		if ( count == 1 )
			return value_number ( unit * a [ 0 ] );

		return value_number ( a [ 0 ] + unit * ( b [ 0 ] - a [ 0 ] ) );
	}

	if ( base::equal ( name, "loopOut" ) || base::equal ( name, "loopIn" ) )
		return run_loop ( state, count > 0 && args [ 0 ].kind == value_kind::STRING ? args [ 0 ].string.get ( ) : "cycle", base::equal ( name, "loopOut" ) );

	if ( base::equal ( name, "length" ) ) {
		double sum = 0.0;

		for ( int32_t i = 0; i < 4; i++ )
			sum += ( a [ i ] - ( count > 1 ? b [ i ] : 0.0 ) ) * ( a [ i ] - ( count > 1 ? b [ i ] : 0.0 ) );

		return value_number ( base::root ( static_cast < float > ( sum ) ) );
	}

	if ( base::equal ( name, "add" ) && count == 2 )
		return run_binary ( state, "+", args [ 0 ], args [ 1 ] );

	if ( base::equal ( name, "sub" ) && count == 2 )
		return run_binary ( state, "-", args [ 0 ], args [ 1 ] );

	if ( base::equal ( name, "mul" ) && count == 2 )
		return run_binary ( state, "*", args [ 0 ], args [ 1 ] );

	if ( base::equal ( name, "div" ) && count == 2 )
		return run_binary ( state, "/", args [ 0 ], args [ 1 ] );

	if ( base::equal ( name, "dot" ) )
		return value_number ( a [ 0 ] * b [ 0 ] + a [ 1 ] * b [ 1 ] + a [ 2 ] * b [ 2 ] );

	if ( base::equal ( name, "cross" ) ) {
		out [ 0 ] = a [ 1 ] * b [ 2 ] - a [ 2 ] * b [ 1 ];
		out [ 1 ] = a [ 2 ] * b [ 0 ] - a [ 0 ] * b [ 2 ];
		out [ 2 ] = a [ 0 ] * b [ 1 ] - a [ 1 ] * b [ 0 ];

		return value_vector ( out, 3 );
	}

	if ( base::equal ( name, "normalize" ) ) {
		double far = base::root ( static_cast < float > ( a [ 0 ] * a [ 0 ] + a [ 1 ] * a [ 1 ] + a [ 2 ] * a [ 2 ] + a [ 3 ] * a [ 3 ] ) );

		for ( int32_t i = 0; i < size_a; i++ )
			out [ i ] = far > 0.0 ? a [ i ] / far : 0.0;

		return value_vector ( out, size_a );
	}

	if ( base::equal ( name, "lookAt" ) )
		return value_number ( run_arc ( b [ 1 ] - a [ 1 ], b [ 0 ] - a [ 0 ] ) * 180.0 / 3.141592653589793 );

	if ( base::equal ( name, "degreesToRadians" ) )
		return value_number ( a [ 0 ] * 3.141592653589793 / 180.0 );

	if ( base::equal ( name, "radiansToDegrees" ) )
		return value_number ( a [ 0 ] * 180.0 / 3.141592653589793 );

	if ( base::equal ( name, "timeToFrames" ) )
		return value_number ( base::floor ( static_cast < float > ( ( count > 0 ? a [ 0 ] : state.time ) * ( state.comp ? state.comp->rate : 24.0 ) + 0.0001 ) ) );

	if ( base::equal ( name, "framesToTime" ) )
		return value_number ( a [ 0 ] / ( state.comp ? state.comp->rate : 24.0 ) );

	if ( base::equal ( name, "posterizeTime" ) ) {
		if ( a [ 0 ] > 0.0 )
			state.time = base::floor ( static_cast < float > ( state.time * a [ 0 ] ) ) / a [ 0 ];

		return made;
	}

	if ( base::equal ( name, "layer" ) && callee.comp && count == 1 ) {
		const comp::composition& in = *callee.comp;

		made.kind = value_kind::LAYER;
		made.comp = callee.comp;

		for ( int32_t i = 0; i < in.layers.count ( ); i++ )
			if ( args [ 0 ].kind == value_kind::STRING ? in.layers [ i ].name.is ( args [ 0 ].string.get ( ) ) : i + 1 == static_cast < int32_t > ( a [ 0 ] ) )
				made.layer = &in.layers [ i ];

		if ( !made.layer )
			run_fail ( state, "there is no layer", args [ 0 ].kind == value_kind::STRING ? args [ 0 ].string.get ( ) : "with that number" );

		return made;
	}

	if ( base::equal ( name, "comp" ) && count == 1 && args [ 0 ].kind == value_kind::STRING ) {
		made.kind = value_kind::COMP;
		made.comp = comp::project_find ( args [ 0 ].string.get ( ) );

		if ( !made.comp )
			run_fail ( state, "there is no composition", args [ 0 ].string.get ( ) );

		return made;
	}

	if ( base::equal ( name, "effect" ) && callee.layer && count == 1 ) {
		made.kind = value_kind::EFFECT;
		made.comp = callee.comp;
		made.layer = callee.layer;
		made.index = -1;

		for ( int32_t i = 0; i < callee.layer->effects.count ( ); i++ ) {
			const fx::kind* known = fx::catalog_find ( callee.layer->effects [ i ].kind.get ( ) );

			if ( args [ 0 ].kind == value_kind::STRING ? ( base::equal_words ( callee.layer->effects [ i ].kind.get ( ), args [ 0 ].string.get ( ) ) || ( known && base::equal_words ( known->title, args [ 0 ].string.get ( ) ) ) ) : i + 1 == static_cast < int32_t > ( a [ 0 ] ) )
				made.index = made.index < 0 ? i : made.index;
		}

		if ( made.index < 0 )
			run_fail ( state, "the layer has no effect", args [ 0 ].kind == value_kind::STRING ? args [ 0 ].string.get ( ) : "with that number" );

		return made;
	}

	if ( base::equal ( name, "valueAtTime" ) && callee.prop && callee.layer && callee.comp && count == 1 )
		return run_property_value ( state, *callee.comp, *callee.layer, *callee.prop, a [ 0 ] );

	if ( ( base::equal ( name, "key" ) || base::equal ( name, "nearestKey" ) ) && callee.prop && count == 1 ) {
		made.kind = value_kind::KEY;
		made.prop = callee.prop;
		made.index = static_cast < int32_t > ( a [ 0 ] ) - 1;

		if ( base::equal ( name, "nearestKey" ) ) {
			double best = 1.0e30;

			for ( int32_t i = 0; i < callee.prop->keys.count ( ); i++ ) {
				double far = callee.prop->keys [ i ].time - a [ 0 ];

				far = far < 0.0 ? -far : far;

				if ( far < best ) {
					best = far;
					made.index = i;
				}
			}
		}

		if ( made.index < 0 || made.index >= callee.prop->keys.count ( ) )
			run_fail ( state, "there is no keyframe with that number" );

		return made;
	}

	run_fail ( state, "this was called with the wrong values:", name );

	return made;
}

anim::value anim::run_node ( run_state& state, int32_t index ) {
	value made;

	if ( index < 0 || !state.error.empty ( ) )
		return made;

	if ( --state.budget <= 0 ) {
		run_fail ( state, "the expression runs for too long" );

		return made;
	}

	const node& now = state.code->nodes [ index ];

	if ( now.kind == node_kind::NUMBER )
		return value_number ( now.number );

	if ( now.kind == node_kind::STRING ) {
		made.kind = value_kind::STRING;
		made.string = now.name;

		return made;
	}

	if ( now.kind == node_kind::NAME )
		return run_name ( state, now.name.get ( ) );

	if ( now.kind == node_kind::ARRAY ) {
		double parts [ 4 ] = { };
		int32_t count = base::least ( now.items.count ( ), 4 );

		for ( int32_t i = 0; i < count; i++ )
			parts [ i ] = run_number ( state, run_node ( state, now.items [ i ] ) );

		made = value_vector ( parts, count );
		made.kind = value_kind::VECTOR;
		made.size = base::most ( count, 1 );

		return made;
	}

	if ( now.kind == node_kind::UNARY ) {
		value inside = run_node ( state, now.a );

		if ( now.name.is ( "!" ) )
			return value_number ( run_truth ( state, inside ) ? 0.0 : 1.0 );

		if ( now.name.is ( "-" ) )
			return run_binary ( state, "*", inside, value_number ( -1.0 ) );

		return inside;
	}

	if ( now.kind == node_kind::BINARY ) {
		value left = run_node ( state, now.a );

		if ( now.name.is ( "&&" ) )
			return run_truth ( state, left ) ? run_node ( state, now.b ) : left;

		if ( now.name.is ( "||" ) )
			return run_truth ( state, left ) ? left : run_node ( state, now.b );

		return run_binary ( state, now.name.get ( ), left, run_node ( state, now.b ) );
	}

	if ( now.kind == node_kind::TERNARY )
		return run_truth ( state, run_node ( state, now.a ) ) ? run_node ( state, now.b ) : run_node ( state, now.c );

	if ( now.kind == node_kind::MEMBER ) {
		value object = run_node ( state, now.a );
		value found = run_member ( state, object, now.name.get ( ) );

		if ( found.kind == value_kind::NOTHING && state.error.empty ( ) )
			run_fail ( state, "there is nothing called", now.name.get ( ) );

		return found;
	}

	if ( now.kind == node_kind::INDEX ) {
		value object = run_node ( state, now.a );
		double parts [ 4 ];
		int32_t size = 1;
		int32_t at = static_cast < int32_t > ( run_number ( state, run_node ( state, now.b ) ) );

		if ( !run_numbers ( state, object, parts, size ) )
			return made;

		if ( at < 0 || at >= size ) {
			run_fail ( state, "an index is outside the value" );

			return made;
		}

		return value_number ( parts [ at ] );
	}

	if ( now.kind == node_kind::CALL ) {
		value callee = run_node ( state, now.a );
		base::list < value > args;

		for ( int32_t each : now.items )
			args.push ( run_node ( state, each ) );

		if ( !state.error.empty ( ) )
			return made;

		return run_call ( state, callee, args );
	}

	if ( now.kind == node_kind::FUNCTION ) {
		made.kind = value_kind::FUNCTION;
		made.index = index;
		made.comp = state.comp;
		made.layer = state.layer;

		if ( !now.name.empty ( ) ) {
			state.names.push ( now.name );
			state.values.push ( made );
		}

		return made;
	}

	if ( now.kind == node_kind::RETURN ) {
		state.returned = now.a >= 0 ? run_node ( state, now.a ) : value { };
		state.returning = state.error.empty ( );

		return state.returned;
	}

	if ( now.kind == node_kind::OBJECT ) {
		state.objects.emplace ( );

		int32_t slot = state.objects.count ( ) - 1;

		if ( slot > 10000 ) {
			run_fail ( state, "the expression makes too many objects" );

			return made;
		}

		for ( int32_t i = 0; i + 1 < now.items.count ( ); i += 2 ) {
			value item = run_node ( state, now.items [ i + 1 ] );

			state.objects [ slot ].keys.push ( state.code->nodes [ now.items [ i ] ].name );
			state.objects [ slot ].values.push ( item );
		}

		made.kind = value_kind::OBJECT;
		made.index = slot;

		return made;
	}

	if ( now.kind == node_kind::DECLARE ) {
		value start = now.a >= 0 ? run_node ( state, now.a ) : value_number ( 0.0 );

		state.names.push ( now.name );
		state.values.push ( start );

		return made;
	}

	if ( now.kind == node_kind::ASSIGN && state.code->nodes [ now.a ].kind == node_kind::MEMBER ) {
		const node& target = state.code->nodes [ now.a ];
		value object = run_node ( state, target.a );
		value right = run_node ( state, now.b );

		if ( !now.name.is ( "=" ) ) {
			value before = run_member ( state, object, target.name.get ( ) );

			right = run_binary ( state, now.name.get ( ) [ 0 ] == '+' ? "+" : now.name.get ( ) [ 0 ] == '-' ? "-" : now.name.get ( ) [ 0 ] == '*' ? "*" : "/", before, right );
		}

		if ( !run_object_set ( state, object, target.name.get ( ), right ) )
			run_fail ( state, "only objects take new fields, such as", target.name.get ( ) );

		return right;
	}

	if ( now.kind == node_kind::ASSIGN ) {
		const node& target = state.code->nodes [ now.a ];
		const char* name = target.kind == node_kind::INDEX ? state.code->nodes [ target.a ].name.get ( ) : target.name.get ( );
		value right = run_node ( state, now.b );
		int32_t slot = -1;

		for ( int32_t i = state.names.count ( ) - 1; i >= 0 && slot < 0; i-- )
			if ( state.names [ i ].is ( name ) )
				slot = i;

		if ( slot < 0 && now.name.is ( "=" ) && target.kind == node_kind::NAME ) {
			state.names.push ( target.name );
			state.values.push ( right );

			return right;
		}

		if ( slot < 0 ) {
			run_fail ( state, "nothing is named", name );

			return made;
		}

		if ( target.kind == node_kind::INDEX ) {
			int32_t at = static_cast < int32_t > ( run_number ( state, run_node ( state, target.b ) ) );
			double amount = run_number ( state, right );

			if ( at < 0 || at >= 4 || state.values [ slot ].kind == value_kind::STRING ) {
				run_fail ( state, "an index is outside the value" );

				return made;
			}

			state.values [ slot ].kind = value_kind::VECTOR;
			state.values [ slot ].size = base::most ( state.values [ slot ].size, at + 1 );
			state.values [ slot ].n [ at ] = now.name.is ( "=" ) ? amount : run_number ( state, run_binary ( state, now.name.get ( ) [ 0 ] == '+' ? "+" : now.name.get ( ) [ 0 ] == '-' ? "-" : now.name.get ( ) [ 0 ] == '*' ? "*" : "/", value_number ( state.values [ slot ].n [ at ] ), right ) );

			return state.values [ slot ];
		}

		if ( !now.name.is ( "=" ) ) {
			value before = state.values [ slot ];

			right = run_binary ( state, now.name.get ( ) [ 0 ] == '+' ? "+" : now.name.get ( ) [ 0 ] == '-' ? "-" : now.name.get ( ) [ 0 ] == '*' ? "*" : "/", before, right );
		}

		state.values [ slot ] = right;

		return right;
	}

	if ( now.kind == node_kind::BLOCK ) {
		for ( int32_t each : now.items ) {
			value step = run_node ( state, each );
			node_kind kind = state.code->nodes [ each ].kind;

			if ( state.returning )
				return state.returned;

			if ( kind != node_kind::DECLARE && kind != node_kind::IF && kind != node_kind::WHILE && kind != node_kind::FOR && kind != node_kind::FUNCTION && !( kind == node_kind::BLOCK && step.kind == value_kind::NOTHING ) )
				made = step;
		}

		return made;
	}

	if ( now.kind == node_kind::IF ) {
		if ( run_truth ( state, run_node ( state, now.a ) ) )
			return run_node ( state, now.b );

		return now.c >= 0 ? run_node ( state, now.c ) : made;
	}

	if ( now.kind == node_kind::WHILE ) {
		while ( state.error.empty ( ) && !state.returning && run_truth ( state, run_node ( state, now.a ) ) )
			made = run_node ( state, now.b );

		return made;
	}

	if ( now.kind == node_kind::FOR ) {
		run_node ( state, now.a );

		while ( state.error.empty ( ) && !state.returning && ( now.b < 0 || run_truth ( state, run_node ( state, now.b ) ) ) ) {
			made = run_node ( state, now.d );

			if ( !state.returning )
				run_node ( state, now.c );
		}

		return made;
	}

	return made;
}

bool anim::expression_run ( const comp::composition& in, const comp::layer& on, const comp::property& which, double time, const float* start, float* out, base::text& error, int32_t depth ) {
	const program* code = expression_program ( which.expression.get ( ) );
	run_state state;
	double parts [ 4 ];
	int32_t size = 1;

	for ( int32_t i = 0; i < which.size; i++ )
		out [ i ] = start [ i ];

	if ( !code || code->root < 0 || !code->error.empty ( ) ) {
		error = code ? code->error : base::text ( "the expression could not be read" );

		return false;
	}

	if ( depth > 12 ) {
		error = base::text ( "expressions refer to each other in a loop" );

		return false;
	}

	state.code = code;
	state.comp = &in;
	state.layer = &on;
	state.prop = &which;
	state.time = time;
	state.depth = depth;
	state.size = which.size;

	for ( int32_t i = 0; i < which.size; i++ )
		state.start [ i ] = start [ i ];

	value last = run_node ( state, code->root );

	if ( state.error.empty ( ) && last.kind == value_kind::NOTHING )
		run_fail ( state, "the expression gives no value" );

	if ( state.error.empty ( ) )
		run_numbers ( state, last, parts, size );

	if ( !state.error.empty ( ) ) {
		error = state.error;

		return false;
	}

	if ( size != which.size && !( size == 1 && which.size > 1 ) && !( size == 2 && which.size == 3 ) ) {
		base::writer said;

		said.add ( "the expression gives " ).number ( size ).add ( size == 1 ? " number but " : " numbers but " ).add ( which.name.get ( ) ).add ( " needs " ).number ( which.size );
		error = base::text ( said.get ( ) );

		return false;
	}

	for ( int32_t i = 0; i < which.size; i++ ) {
		double made = size == 1 ? parts [ 0 ] : i < size ? parts [ i ] : start [ i ];

		out [ i ] = made != made ? start [ i ] : static_cast < float > ( made );
	}

	return true;
}

void anim::property_value ( const comp::composition& in, const comp::layer& on, const comp::property& which, double time, float* out, int32_t depth ) {
	float start [ 4 ] = { };
	base::text error;

	comp::property_at ( which, time, start );

	for ( int32_t i = 0; i < which.size; i++ )
		out [ i ] = start [ i ];

	if ( which.expression.empty ( ) )
		return;

	if ( expression_run ( in, on, which, time, start, out, error, depth ) )
		fault_clear ( on.id, which.name.get ( ) );
	else
		fault_note ( on.id, which.name.get ( ), error.get ( ), time );
}

bool anim::expression_try ( const comp::composition& in, const comp::layer& on, comp::property& which, const char* source, double time, float* out, base::text& error ) {
	base::text kept = which.expression;
	float start [ 4 ] = { };
	program parsed;

	if ( !parse_program ( source, parsed ) ) {
		error = parsed.error;

		return false;
	}

	which.expression = base::text ( source );
	comp::property_at ( which, time, start );

	bool fine = expression_run ( in, on, which, time, start, out, error, 0 );

	which.expression = kept;

	return fine;
}

bool anim::expression_text ( const comp::composition& in, const comp::layer& on, const char* source, double time, base::text& out, base::text& error ) {
	const program* code = expression_program ( source );
	run_state state;
	value words;
	double parts [ 4 ];
	int32_t size = 1;

	if ( !code || code->root < 0 || !code->error.empty ( ) ) {
		error = code ? code->error : base::text ( "the expression could not be read" );

		return false;
	}

	state.code = code;
	state.comp = &in;
	state.layer = &on;
	state.time = time;
	words.kind = value_kind::STRING;
	words.string = on.words;
	state.names.push ( base::text ( "value" ) );
	state.values.push ( words );

	value last = run_node ( state, code->root );

	if ( state.error.empty ( ) && last.kind == value_kind::STRING ) {
		out = last.string;

		return true;
	}

	if ( state.error.empty ( ) && last.kind != value_kind::NOTHING && run_numbers ( state, last, parts, size ) ) {
		base::writer shown;

		for ( int32_t i = 0; i < size; i++ ) {
			shown.add ( i > 0 ? ", " : "" );
			run_format ( parts [ i ], shown );
		}

		out = base::text ( shown.get ( ) );

		return true;
	}

	error = state.error.empty ( ) ? base::text ( "the expression gives no text" ) : state.error;

	return false;
}