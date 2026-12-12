#include "draw/shader_tree/shader_tree.h"
#include "draw/gpu_kernels/gpu_kernels.h"
#include "base/strings/strings.h"
#include "base/memory/memory.h"

const draw::shader_function draw::shader_functions [ 12 ] = {
	{ "min", op_min, 2, 0 }, { "max", op_max, 2, 0 }, { "dot", op_dp4, 2, 0 }, { "dot3", op_dp3, 2, 0 },
	{ "sqrt", op_sqrt, 1, 0 }, { "rsqrt", op_rsq, 1, 0 }, { "floor", op_round_ni, 1, 0 }, { "fract", op_frc, 1, 0 },
	{ "exp2", op_exp, 1, 0 }, { "log2", op_log, 1, 0 }, { "saturate", op_mov, 1, saturate_result }, { "copy", op_mov, 1, 0 }
};

const char* const draw::shader_to_hsl =
	"_high = max(_arg.x, max(_arg.y, _arg.z));"
	"_low = min(_arg.x, min(_arg.y, _arg.z));"
	"_spread = _high - _low;"
	"_light = (_high + _low) * 0.5;"
	"_sat = _spread / (1 - abs(2 * _light - 1) + 0.00001);"
	"_part = max(_spread, 0.00000000001);"
	"_red = (_arg.y - _arg.z) / _part + 6 * (1 - step(_arg.z, _arg.y));"
	"_green = (_arg.z - _arg.x) / _part + 2;"
	"_blue = (_arg.x - _arg.y) / _part + 4;"
	"_hue = mix(mix(_blue, _green, step(_high, _arg.y)), _red, step(_high, _arg.x)) * 60;"
	"_flat = 1 - step(_spread, 0.00001);"
	"_out = vec(_hue * _flat, _sat * _flat, _light, 0);";

const char* const draw::shader_from_hsl =
	"_hue = _arg.x - 360 * floor(_arg.x / 360);"
	"_chroma = (1 - abs(2 * _arg.z - 1)) * clamp(_arg.y, 0, 1);"
	"_sector = _hue / 60;"
	"_second = _chroma * (1 - abs(_sector - 2 * floor(_sector * 0.5) - 1));"
	"_base = _arg.z - _chroma * 0.5;"
	"_s1 = step(1, _sector); _s2 = step(2, _sector); _s3 = step(3, _sector); _s4 = step(4, _sector); _s5 = step(5, _sector);"
	"_red = mix(mix(mix(mix(mix(_chroma, _second, _s1), 0, _s2), 0, _s3), _second, _s4), _chroma, _s5);"
	"_green = mix(mix(mix(mix(mix(_second, _chroma, _s1), _chroma, _s2), _second, _s3), 0, _s4), 0, _s5);"
	"_blue = mix(mix(mix(mix(0, 0, _s1), _second, _s2), _chroma, _s3), _chroma, _s4) * (1 - _s5) + _second * _s5;"
	"_out = clamp(vec(_red, _green, _blue, 0) + _base, 0, 1);";

const char* const draw::shader_sample =
	"_sx = _arg.x - 0.5; _sy = _arg.y - 0.5;"
	"_sl = floor(_sx); _st = floor(_sy);"
	"_su = _sx - _sl; _sv = _sy - _st;"
	"_sp = pos;"
	"_sdx = _sl - _sp.x; _sdy = _st - _sp.y;"
	"_out = fetch(in0, _sdx, _sdy) * ((1 - _su) * (1 - _sv)) + fetch(in0, _sdx + 1, _sdy) * (_su * (1 - _sv)) + fetch(in0, _sdx, _sdy + 1) * ((1 - _su) * _sv) + fetch(in0, _sdx + 1, _sdy + 1) * (_su * _sv);";

const char* const draw::shader_angle =
	"_ay = _arg.x; _ax = _arg.y;"
	"_aw = abs(_ax); _at = abs(_ay);"
	"_ar = min(_aw, _at) / max(max(_aw, _at), 0.000000000000000000000000000001);"
	"_aq = _ar * _ar;"
	"_aa = _ar * (0.9998660 + _aq * (-0.3302995 + _aq * (0.1801410 + _aq * (-0.0851330 + _aq * 0.0208351))));"
	"_aa = mix(_aa, 1.5707963 - _aa, 1 - step(_at, _aw));"
	"_aa = mix(_aa, 3.14159265 - _aa, 1 - step(0, _ax));"
	"_out = mix(_aa, -_aa, 1 - step(0, _ay));";

const char* const draw::shader_noise =
	"_nx = _arg.x; _ny = _arg.y; _nz = _arg.z;"
	"_nl = floor(_nx); _nt = floor(_ny); _nb = floor(_nz);"
	"_na = _nx - _nl; _nd = _ny - _nt; _ne = _nz - _nb;"
	"_nslice = _arg.w + _nb * 7919;"
	"_nex = _na * _na * _na * (_na * (_na * 6 - 15) + 10);"
	"_ney = _nd * _nd * _nd * (_nd * (_nd * 6 - 15) + 10);"
	"_ne = _ne * _ne * (3 - 2 * _ne);"
	"_ng = floor(hash(vec(_nl, _nt, _nslice, 0)) * 8) * 0.78539816; _c0 = cos(_ng) * _na + sin(_ng) * _nd;"
	"_ng = floor(hash(vec(_nl + 1, _nt, _nslice, 0)) * 8) * 0.78539816; _c1 = cos(_ng) * (_na - 1) + sin(_ng) * _nd;"
	"_ng = floor(hash(vec(_nl, _nt + 1, _nslice, 0)) * 8) * 0.78539816; _c2 = cos(_ng) * _na + sin(_ng) * (_nd - 1);"
	"_ng = floor(hash(vec(_nl + 1, _nt + 1, _nslice, 0)) * 8) * 0.78539816; _c3 = cos(_ng) * (_na - 1) + sin(_ng) * (_nd - 1);"
	"_nr0 = mix(mix(_c0, _c1, _nex), mix(_c2, _c3, _nex), _ney);"
	"_ng = floor(hash(vec(_nl, _nt, _nslice + 7919, 0)) * 8) * 0.78539816; _c0 = cos(_ng) * _na + sin(_ng) * _nd;"
	"_ng = floor(hash(vec(_nl + 1, _nt, _nslice + 7919, 0)) * 8) * 0.78539816; _c1 = cos(_ng) * (_na - 1) + sin(_ng) * _nd;"
	"_ng = floor(hash(vec(_nl, _nt + 1, _nslice + 7919, 0)) * 8) * 0.78539816; _c2 = cos(_ng) * _na + sin(_ng) * (_nd - 1);"
	"_ng = floor(hash(vec(_nl + 1, _nt + 1, _nslice + 7919, 0)) * 8) * 0.78539816; _c3 = cos(_ng) * (_na - 1) + sin(_ng) * (_nd - 1);"
	"_nr1 = mix(mix(_c0, _c1, _nex), mix(_c2, _c3, _nex), _ney);"
	"_out = clamp(0.5 + mix(_nr0, _nr1, _ne) * 0.7071, 0, 1);";

const char* const draw::shader_noise_layer =
	"_nx = _arg.x; _ny = _arg.y; _nz = _arg.z;"
	"_nl = floor(_nx); _nt = floor(_ny); _nb = floor(_nz);"
	"_na = _nx - _nl; _nd = _ny - _nt; _ne = _nz - _nb;"
	"_nk = _arg.w;"
	"_nex = _na * _na * _na * (_na * (_na * 6 - 15) + 10);"
	"_ney = _nd * _nd * _nd * (_nd * (_nd * 6 - 15) + 10);"
	"_ne = _ne * _ne * (3 - 2 * _ne);"
	"_ng = floor(hash_layer(vec(_nl, _nt, _nk, _nb)) * 8) * 0.78539816; _c0 = cos(_ng) * _na + sin(_ng) * _nd;"
	"_ng = floor(hash_layer(vec(_nl + 1, _nt, _nk, _nb)) * 8) * 0.78539816; _c1 = cos(_ng) * (_na - 1) + sin(_ng) * _nd;"
	"_ng = floor(hash_layer(vec(_nl, _nt + 1, _nk, _nb)) * 8) * 0.78539816; _c2 = cos(_ng) * _na + sin(_ng) * (_nd - 1);"
	"_ng = floor(hash_layer(vec(_nl + 1, _nt + 1, _nk, _nb)) * 8) * 0.78539816; _c3 = cos(_ng) * (_na - 1) + sin(_ng) * (_nd - 1);"
	"_nr0 = mix(mix(_c0, _c1, _nex), mix(_c2, _c3, _nex), _ney);"
	"_ng = floor(hash_layer(vec(_nl, _nt, _nk, _nb + 1)) * 8) * 0.78539816; _c0 = cos(_ng) * _na + sin(_ng) * _nd;"
	"_ng = floor(hash_layer(vec(_nl + 1, _nt, _nk, _nb + 1)) * 8) * 0.78539816; _c1 = cos(_ng) * (_na - 1) + sin(_ng) * _nd;"
	"_ng = floor(hash_layer(vec(_nl, _nt + 1, _nk, _nb + 1)) * 8) * 0.78539816; _c2 = cos(_ng) * _na + sin(_ng) * (_nd - 1);"
	"_ng = floor(hash_layer(vec(_nl + 1, _nt + 1, _nk, _nb + 1)) * 8) * 0.78539816; _c3 = cos(_ng) * (_na - 1) + sin(_ng) * (_nd - 1);"
	"_nr1 = mix(mix(_c0, _c1, _nex), mix(_c2, _c3, _nex), _ney);"
	"_out = clamp(0.5 + mix(_nr0, _nr1, _ne) * 0.7071, 0, 1);";

const char* const draw::shader_sample_one =
	"_sx = _arg.x - 0.5; _sy = _arg.y - 0.5;"
	"_sl = floor(_sx); _st = floor(_sy);"
	"_su = _sx - _sl; _sv = _sy - _st;"
	"_sp = pos;"
	"_sdx = _sl - _sp.x; _sdy = _st - _sp.y;"
	"_out = fetch(in1, _sdx, _sdy) * ((1 - _su) * (1 - _sv)) + fetch(in1, _sdx + 1, _sdy) * (_su * (1 - _sv)) + fetch(in1, _sdx, _sdy + 1) * ((1 - _su) * _sv) + fetch(in1, _sdx + 1, _sdy + 1) * (_su * _sv);";

const char* const draw::shader_sample_in =
	"_qx = _arg.x - 0.5; _qy = _arg.y - 0.5;"
	"_ql = floor(_qx); _qt = floor(_qy);"
	"_qu = _qx - _ql; _qv = _qy - _qt;"
	"_out = pick(in0, vec(_ql, _qt, _arg.z, _arg.w)) * ((1 - _qu) * (1 - _qv)) + pick(in0, vec(_ql + 1, _qt, _arg.z, _arg.w)) * (_qu * (1 - _qv)) + pick(in0, vec(_ql, _qt + 1, _arg.z, _arg.w)) * ((1 - _qu) * _qv) + pick(in0, vec(_ql + 1, _qt + 1, _arg.z, _arg.w)) * (_qu * _qv);";

const char* const draw::shader_layers =
	"_lx = _arg.x; _ly = _arg.y; _lz = _arg.z; _ls = _arg.w; _lc = _arg2.x;"
	"_lsum = 0; _lw = 0.5; _ltotal = 0;"
	"repeat _li from 0 to _lc - 1 {"
	"  _lsum = _lsum + noise(vec(_lx, _ly, _lz, _ls + _li * 101)) * _lw;"
	"  _ltotal = _ltotal + _lw; _lw = _lw * 0.5; _lx = _lx * 2; _ly = _ly * 2;"
	"}"
	"_out = _lsum / max(_ltotal, 0.000000000000000000000000000001);";

void draw::shader_fail ( shader_parser& in, const char* message ) {
	if ( in.failed )
		return;

	in.failed = true;

	if ( in.error )
		in.error->add ( message );
}

void draw::shader_blank ( shader_parser& in ) {
	for ( ; ; ) {
		while ( *in.at == ' ' || *in.at == '\t' || *in.at == '\n' || *in.at == '\r' )
			in.at++;

		if ( in.at [ 0 ] != '/' || in.at [ 1 ] != '/' )
			return;

		while ( *in.at && *in.at != '\n' )
			in.at++;
	}
}

bool draw::shader_take ( shader_parser& in, char letter ) {
	shader_blank ( in );

	if ( *in.at != letter )
		return false;

	in.at++;

	return true;
}

int32_t draw::shader_name ( shader_parser& in, char* out, int32_t room ) {
	int32_t used = 0;

	shader_blank ( in );

	while ( ( *in.at >= 'a' && *in.at <= 'z' ) || ( *in.at >= 'A' && *in.at <= 'Z' ) || *in.at == '_' || ( used > 0 && *in.at >= '0' && *in.at <= '9' ) ) {
		if ( used + 1 < room )
			out [ used++ ] = *in.at;

		in.at++;
	}

	out [ used ] = 0;

	return used;
}

int32_t draw::shader_temp ( shader_parser& in ) {
	if ( in.temps >= 4000 )
		shader_fail ( in, "the program is too long" );

	return in.temps++;
}

void draw::shader_operand ( shader_parser& in, const shader_value& value ) {
	uint32_t parts = 2u | 1u << 2 | ( value.swizzle & 0xFFu ) << 4;
	uint32_t extended = value.modifier ? 1u << 31 : 0u;

	if ( value.source == shader_source::NUMBER ) {
		words_add ( in.body, words_operand ( 2, place_immediate, 0 ) );

		for ( int32_t i = 0; i < 4; i++ ) {
			uint32_t bits = 0;

			base::copy ( &bits, &value.number [ ( value.swizzle >> ( i * 2 ) ) & 3u ], 4 );
			words_add ( in.body, bits );
		}

		return;
	}

	words_add ( in.body, words_operand ( parts, value.source == shader_source::TEMP ? place_temp : place_constants, value.source == shader_source::TEMP ? 1 : 2 ) | extended );

	if ( value.modifier )
		words_add ( in.body, 1u | value.modifier << 6 );

	if ( value.source == shader_source::PARAM )
		words_add ( in.body, 0 );

	words_add ( in.body, static_cast < uint32_t > ( value.source == shader_source::PARAM ? value.index + 1 : value.index ) );
}

draw::shader_value draw::shader_emit ( shader_parser& in, uint32_t opcode, const shader_value* sources, int32_t count, uint32_t extra ) {
	shader_value made;

	made.source = shader_source::TEMP;
	made.index = shader_temp ( in );
	words_op ( in.body, opcode | extra );
	words_add ( in.body, words_operand ( words_mask ( 15 ), place_temp, 1 ) );
	words_add ( in.body, static_cast < uint32_t > ( made.index ) );

	for ( int32_t i = 0; i < count; i++ )
		shader_operand ( in, sources [ i ] );

	words_done ( in.body );

	return made;
}

draw::shader_value draw::shader_number ( float value ) {
	shader_value made;

	for ( int32_t i = 0; i < 4; i++ )
		made.number [ i ] = value;

	return made;
}

draw::shader_value draw::shader_load ( shader_parser& in, int32_t which, bool under ) {
	shader_value made;
	int32_t& known = under ? in.under_temp : in.input_temps [ which ];

	made.source = shader_source::TEMP;

	if ( known < 0 ) {
		known = shader_temp ( in );
		words_done ( in.body );
		kernel_load ( in.body, known, under ? place_access : place_resource, under ? 0 : which );

		if ( !under )
			in.inputs = in.inputs > which + 1 ? in.inputs : which + 1;
	}

	made.index = known;

	return made;
}

draw::shader_value draw::shader_flip ( shader_value value ) {
	if ( value.source == shader_source::NUMBER ) {
		for ( float& each : value.number )
			each = -each;
	} else {
		value.modifier ^= 1;
	}

	return value;
}

draw::shader_value draw::shader_two ( shader_parser& in, uint32_t opcode, const shader_value& a, const shader_value& b ) {
	shader_value pair [ 2 ] = { a, b };

	return shader_emit ( in, opcode, pair, 2 );
}

draw::shader_value draw::shader_step ( shader_parser& in, const shader_value& edge, const shader_value& x ) {
	return shader_two ( in, 1, shader_two ( in, op_ge, x, edge ), shader_number ( 1.0f ) );
}

draw::shader_value draw::shader_mix ( shader_parser& in, const shader_value& a, const shader_value& b, const shader_value& t ) {
	shader_value three [ 3 ] = { shader_two ( in, op_add, b, shader_flip ( a ) ), t, a };

	return shader_emit ( in, op_mad, three, 3 );
}

draw::shader_value draw::shader_pow ( shader_parser& in, const shader_value& a, const shader_value& b ) {
	shader_value scaled = shader_two ( in, op_mul, shader_emit ( in, op_log, &a, 1 ), b );

	return shader_emit ( in, op_exp, &scaled, 1 );
}

draw::shader_value draw::shader_curve ( shader_parser& in, const shader_value& value, bool encode ) {
	shader_value kept = shader_two ( in, op_min, shader_two ( in, op_max, value, shader_number ( 0.0f ) ), shader_number ( 1.0f ) );

	if ( encode ) {
		shader_value low = shader_two ( in, op_mul, kept, shader_number ( 12.92f ) );
		shader_value raised = shader_pow ( in, kept, shader_number ( 1.0f / 2.4f ) );
		shader_value three [ 3 ] = { raised, shader_number ( 1.055f ), shader_number ( -0.055f ) };
		shader_value high = shader_emit ( in, op_mad, three, 3 );

		return shader_mix ( in, low, high, shader_step ( in, shader_number ( 0.0031308f ), kept ) );
	}

	shader_value low = shader_two ( in, op_div, kept, shader_number ( 12.92f ) );
	shader_value three [ 3 ] = { kept, shader_number ( 1.0f / 1.055f ), shader_number ( 0.055f / 1.055f ) };
	shader_value high = shader_pow ( in, shader_emit ( in, op_mad, three, 3 ), shader_number ( 2.4f ) );

	return shader_mix ( in, low, high, shader_step ( in, shader_number ( 0.04045f ), kept ) );
}

void draw::shader_put_dest ( shader_parser& in, int32_t temp, uint32_t mask ) {
	words_add ( in.body, words_operand ( words_mask ( mask ), place_temp, 1 ) );
	words_add ( in.body, static_cast < uint32_t > ( temp ) );
}

void draw::shader_put_temp ( shader_parser& in, int32_t temp, uint32_t swizzle ) {
	words_add ( in.body, words_operand ( 2u | 1u << 2 | ( swizzle & 0xFFu ) << 4, place_temp, 1 ) );
	words_add ( in.body, static_cast < uint32_t > ( temp ) );
}

void draw::shader_put_size ( shader_parser& in, uint32_t swizzle ) {
	words_add ( in.body, words_operand ( 2u | 1u << 2 | ( swizzle & 0xFFu ) << 4, place_constants, 2 ) );
	words_add ( in.body, 0 );
	words_add ( in.body, 0 );
}

void draw::shader_put_ints ( shader_parser& in, int32_t a, int32_t b, int32_t c, int32_t d ) {
	words_add ( in.body, words_operand ( 2, place_immediate, 0 ) );
	words_add ( in.body, static_cast < uint32_t > ( a ) );
	words_add ( in.body, static_cast < uint32_t > ( b ) );
	words_add ( in.body, static_cast < uint32_t > ( c ) );
	words_add ( in.body, static_cast < uint32_t > ( d ) );
}

int32_t draw::shader_place ( shader_parser& in ) {
	int32_t made = shader_temp ( in );

	words_op ( in.body, op_udiv );
	shader_put_dest ( in, made, 2 );
	shader_put_dest ( in, made, 1 );
	words_add ( in.body, words_operand ( words_select ( 0 ), place_thread, 0 ) );
	shader_put_size ( in, 0x55 );
	words_done ( in.body );

	return made;
}

draw::shader_value draw::shader_spot ( shader_parser& in, bool size ) {
	shader_value made;

	made.source = shader_source::TEMP;
	made.index = shader_temp ( in );

	int32_t from = size ? -1 : shader_place ( in );

	words_op ( in.body, op_utof );
	shader_put_dest ( in, made.index, 15 );

	if ( size )
		shader_put_size ( in, 0xA9 );
	else
		shader_put_temp ( in, from, 0x54 );

	words_done ( in.body );

	return made;
}

void draw::shader_int_op ( shader_parser& in, uint32_t opcode, int32_t dest, int32_t a, uint32_t number ) {
	words_op ( in.body, opcode );

	if ( opcode == op_imul )
		words_add ( in.body, words_operand ( 0, place_null, 0 ) );

	shader_put_dest ( in, dest, 1 );
	shader_put_temp ( in, a, 0x00 );
	shader_put_ints ( in, static_cast < int32_t > ( number ), static_cast < int32_t > ( number ), static_cast < int32_t > ( number ), static_cast < int32_t > ( number ) );
	words_done ( in.body );
}

draw::shader_value draw::shader_grain ( shader_parser& in, const shader_value& seed, bool layer ) {
	shader_value made;
	shader_value part = seed;
	int32_t spot = shader_place ( in );
	int32_t hashed = shader_temp ( in );
	int32_t salt = shader_temp ( in );
	int32_t moved = shader_temp ( in );

	part.swizzle = ( part.swizzle & 3u ) * 0x55u;
	words_op ( in.body, op_ftou );
	shader_put_dest ( in, salt, 1 );
	shader_operand ( in, part );

	if ( layer ) {
		words_op ( in.body, op_iadd );
		shader_put_dest ( in, salt, 1 );
		shader_put_temp ( in, salt, 0x00 );
		words_add ( in.body, words_operand ( words_select ( 1 ), place_constants, 2 ) );
		words_add ( in.body, 0 );
		words_add ( in.body, 1 + 14 );
	}

	shader_int_op ( in, op_imul, hashed, spot, 374761393u );
	words_op ( in.body, op_imad );
	shader_put_dest ( in, hashed, 1 );
	shader_put_temp ( in, spot, 0x55 );
	shader_put_ints ( in, 668265263, 668265263, 668265263, 668265263 );
	shader_put_temp ( in, hashed, 0x00 );
	words_op ( in.body, op_imad );
	shader_put_dest ( in, hashed, 1 );
	shader_put_temp ( in, salt, 0x00 );
	shader_put_ints ( in, static_cast < int32_t > ( 2246822519u ), static_cast < int32_t > ( 2246822519u ), static_cast < int32_t > ( 2246822519u ), static_cast < int32_t > ( 2246822519u ) );
	shader_put_temp ( in, hashed, 0x00 );
	shader_int_op ( in, op_ushr, moved, hashed, 13u );
	words_op ( in.body, op_xor );
	shader_put_dest ( in, hashed, 1 );
	shader_put_temp ( in, moved, 0x00 );
	shader_put_temp ( in, hashed, 0x00 );
	shader_int_op ( in, op_imul, hashed, hashed, 1274126177u );
	shader_int_op ( in, op_ushr, moved, hashed, 16u );
	words_op ( in.body, op_xor );
	shader_put_dest ( in, hashed, 1 );
	shader_put_temp ( in, moved, 0x00 );
	shader_put_temp ( in, hashed, 0x00 );
	shader_int_op ( in, op_and, hashed, hashed, 0xFFFFFFu );
	words_op ( in.body, op_utof );
	shader_put_dest ( in, hashed, 1 );
	shader_put_temp ( in, hashed, 0x00 );
	words_done ( in.body );

	shader_value scale;

	made.source = shader_source::TEMP;
	made.index = hashed;
	made.swizzle = 0x00;
	scale = shader_number ( 1.0f / 16777216.0f );

	return shader_two ( in, op_mul, made, scale );
}

draw::shader_value draw::shader_item ( shader_parser& in, const shader_value& index ) {
	shader_value made;
	shader_value part = index;
	int32_t whole = shader_temp ( in );

	made.source = shader_source::TEMP;
	made.index = shader_temp ( in );
	part.swizzle = ( part.swizzle & 3u ) * 0x55u;
	words_op ( in.body, op_ftoi );
	shader_put_dest ( in, whole, 1 );
	shader_operand ( in, part );
	words_op ( in.body, op_ld_structured | 1u << 31 );
	words_add ( in.body, 0x80008302u );
	words_add ( in.body, 0x00199983u );
	shader_put_dest ( in, made.index, 15 );
	words_add ( in.body, words_operand ( words_select ( 0 ), place_temp, 1 ) );
	words_add ( in.body, static_cast < uint32_t > ( whole ) );
	words_add ( in.body, words_operand ( 1, place_immediate, 0 ) );
	words_add ( in.body, 0 );
	words_add ( in.body, words_operand ( words_swizzle ( 0, 1, 2, 3 ), place_resource, 1 ) );
	words_add ( in.body, 2 );
	words_done ( in.body );
	in.inputs = in.inputs > 3 ? in.inputs : 3;

	return made;
}

draw::shader_value draw::shader_pick ( shader_parser& in, int32_t which, const shader_value& spot ) {
	shader_value made;
	int32_t whole = shader_temp ( in );
	int32_t inside = shader_temp ( in );
	int32_t below = shader_temp ( in );
	int32_t last = shader_temp ( in );
	int32_t got = shader_temp ( in );

	words_op ( in.body, op_ftoi );
	shader_put_dest ( in, whole, 15 );
	shader_operand ( in, spot );
	words_op ( in.body, op_ige );
	shader_put_dest ( in, inside, 3 );
	shader_put_temp ( in, whole, 0x54 );
	shader_put_ints ( in, 0, 0, 0, 0 );
	words_op ( in.body, op_ilt );
	shader_put_dest ( in, below, 3 );
	shader_put_temp ( in, whole, 0x54 );
	shader_put_temp ( in, whole, 0xFE );
	words_op ( in.body, op_and );
	shader_put_dest ( in, inside, 3 );
	shader_put_temp ( in, inside, 0x54 );
	shader_put_temp ( in, below, 0x54 );
	words_op ( in.body, op_and );
	shader_put_dest ( in, inside, 1 );
	shader_put_temp ( in, inside, 0x00 );
	shader_put_temp ( in, inside, 0x55 );
	words_op ( in.body, op_iadd );
	shader_put_dest ( in, last, 3 );
	shader_put_temp ( in, whole, 0xFE );
	shader_put_ints ( in, -1, -1, -1, -1 );
	words_op ( in.body, op_imax );
	shader_put_dest ( in, whole, 3 );
	shader_put_temp ( in, whole, 0x54 );
	shader_put_ints ( in, 0, 0, 0, 0 );
	words_op ( in.body, op_imin );
	shader_put_dest ( in, whole, 3 );
	shader_put_temp ( in, whole, 0x54 );
	shader_put_temp ( in, last, 0x54 );
	words_op ( in.body, op_imad );
	shader_put_dest ( in, whole, 1 );
	shader_put_temp ( in, whole, 0x55 );
	shader_put_temp ( in, whole, 0xAA );
	shader_put_temp ( in, whole, 0x00 );
	words_op ( in.body, op_ld_structured | 1u << 31 );
	words_add ( in.body, 0x80008302u );
	words_add ( in.body, 0x00199983u );
	shader_put_dest ( in, got, 15 );
	words_add ( in.body, words_operand ( words_select ( 0 ), place_temp, 1 ) );
	words_add ( in.body, static_cast < uint32_t > ( whole ) );
	words_add ( in.body, words_operand ( 1, place_immediate, 0 ) );
	words_add ( in.body, 0 );
	words_add ( in.body, words_operand ( words_swizzle ( 0, 1, 2, 3 ), place_resource, 1 ) );
	words_add ( in.body, static_cast < uint32_t > ( which ) );
	shader_int_op ( in, op_and, inside, inside, 0x3f800000u );
	in.inputs = in.inputs > which + 1 ? in.inputs : which + 1;

	shader_value loaded;
	shader_value scale;

	loaded.source = shader_source::TEMP;
	loaded.index = got;
	scale.source = shader_source::TEMP;
	scale.index = inside;
	scale.swizzle = 0x00;
	made = shader_two ( in, op_mul, loaded, scale );

	return made;
}

draw::shader_value draw::shader_hash ( shader_parser& in, const shader_value& spot, bool layer ) {
	shader_value made;
	int32_t whole = shader_temp ( in );
	int32_t hashed = shader_temp ( in );
	int32_t moved = shader_temp ( in );

	words_op ( in.body, op_ftoi );
	shader_put_dest ( in, whole, 15 );
	shader_operand ( in, spot );
	words_op ( in.body, op_imad );
	shader_put_dest ( in, whole, 4 );
	shader_put_temp ( in, whole, 0xFF );
	shader_put_ints ( in, 7919, 7919, 7919, 7919 );
	shader_put_temp ( in, whole, 0xAA );

	if ( layer ) {
		words_op ( in.body, op_iadd );
		shader_put_dest ( in, whole, 4 );
		shader_put_temp ( in, whole, 0xAA );
		words_add ( in.body, words_operand ( words_select ( 1 ), place_constants, 2 ) );
		words_add ( in.body, 0 );
		words_add ( in.body, 1 + 14 );
	}
	shader_int_op ( in, op_imul, hashed, whole, 374761393u );
	words_op ( in.body, op_imad );
	shader_put_dest ( in, hashed, 1 );
	shader_put_temp ( in, whole, 0x55 );
	shader_put_ints ( in, 668265263, 668265263, 668265263, 668265263 );
	shader_put_temp ( in, hashed, 0x00 );
	words_op ( in.body, op_imad );
	shader_put_dest ( in, hashed, 1 );
	shader_put_temp ( in, whole, 0xAA );
	shader_put_ints ( in, static_cast < int32_t > ( 2246822519u ), static_cast < int32_t > ( 2246822519u ), static_cast < int32_t > ( 2246822519u ), static_cast < int32_t > ( 2246822519u ) );
	shader_put_temp ( in, hashed, 0x00 );
	shader_int_op ( in, op_ushr, moved, hashed, 13u );
	words_op ( in.body, op_xor );
	shader_put_dest ( in, hashed, 1 );
	shader_put_temp ( in, moved, 0x00 );
	shader_put_temp ( in, hashed, 0x00 );
	shader_int_op ( in, op_imul, hashed, hashed, 1274126177u );
	shader_int_op ( in, op_ushr, moved, hashed, 16u );
	words_op ( in.body, op_xor );
	shader_put_dest ( in, hashed, 1 );
	shader_put_temp ( in, moved, 0x00 );
	shader_put_temp ( in, hashed, 0x00 );
	shader_int_op ( in, op_and, hashed, hashed, 0xFFFFFFu );
	words_op ( in.body, op_utof );
	shader_put_dest ( in, hashed, 1 );
	shader_put_temp ( in, hashed, 0x00 );
	words_done ( in.body );
	made.source = shader_source::TEMP;
	made.index = hashed;
	made.swizzle = 0x00;

	return shader_two ( in, op_mul, made, shader_number ( 1.0f / 16777216.0f ) );
}

draw::shader_value draw::shader_fetch ( shader_parser& in, int32_t which, const shader_value& dx, const shader_value& dy, bool edge ) {
	shader_value made;
	shader_value parts [ 2 ] = { dx, dy };
	int32_t offset = shader_temp ( in );
	int32_t whole = shader_temp ( in );
	int32_t inside = shader_temp ( in );
	int32_t below = shader_temp ( in );
	int32_t last = shader_temp ( in );
	int32_t got = shader_temp ( in );

	for ( int32_t i = 0; i < 2; i++ ) {
		parts [ i ].swizzle = ( parts [ i ].swizzle & 3u ) * 0x55u;
		words_op ( in.body, op_mov );
		shader_put_dest ( in, offset, 1u << i );
		shader_operand ( in, parts [ i ] );
	}

	words_op ( in.body, op_ftoi );
	shader_put_dest ( in, whole, 3 );
	shader_put_temp ( in, offset, 0x54 );

	int32_t spot = shader_place ( in );

	words_op ( in.body, op_iadd );
	shader_put_dest ( in, spot, 3 );
	shader_put_temp ( in, spot, 0x54 );
	shader_put_temp ( in, whole, 0x54 );
	words_op ( in.body, op_ige );
	shader_put_dest ( in, inside, 3 );
	shader_put_temp ( in, spot, 0x54 );
	shader_put_ints ( in, 0, 0, 0, 0 );
	words_op ( in.body, op_ilt );
	shader_put_dest ( in, below, 3 );
	shader_put_temp ( in, spot, 0x54 );
	shader_put_size ( in, 0xA9 );
	words_op ( in.body, op_and );
	shader_put_dest ( in, inside, 3 );
	shader_put_temp ( in, inside, 0x54 );
	shader_put_temp ( in, below, 0x54 );
	words_op ( in.body, op_and );
	shader_put_dest ( in, inside, 1 );
	shader_put_temp ( in, inside, 0x00 );
	shader_put_temp ( in, inside, 0x55 );
	words_op ( in.body, op_iadd );
	shader_put_dest ( in, last, 3 );
	shader_put_size ( in, 0xA9 );
	shader_put_ints ( in, -1, -1, -1, -1 );
	words_op ( in.body, op_imax );
	shader_put_dest ( in, spot, 3 );
	shader_put_temp ( in, spot, 0x54 );
	shader_put_ints ( in, 0, 0, 0, 0 );
	words_op ( in.body, op_imin );
	shader_put_dest ( in, spot, 3 );
	shader_put_temp ( in, spot, 0x54 );
	shader_put_temp ( in, last, 0x54 );
	words_op ( in.body, op_imad );
	shader_put_dest ( in, spot, 1 );
	shader_put_temp ( in, spot, 0x55 );
	shader_put_size ( in, 0x55 );
	shader_put_temp ( in, spot, 0x00 );
	words_op ( in.body, op_ld_structured | 1u << 31 );
	words_add ( in.body, 0x80008302u );
	words_add ( in.body, 0x00199983u );
	shader_put_dest ( in, got, 15 );
	words_add ( in.body, words_operand ( words_select ( 0 ), place_temp, 1 ) );
	words_add ( in.body, static_cast < uint32_t > ( spot ) );
	words_add ( in.body, words_operand ( 1, place_immediate, 0 ) );
	words_add ( in.body, 0 );
	words_add ( in.body, words_operand ( words_swizzle ( 0, 1, 2, 3 ), place_resource, 1 ) );
	words_add ( in.body, static_cast < uint32_t > ( which ) );
	words_op ( in.body, op_and );
	shader_put_dest ( in, inside, 1 );
	shader_put_temp ( in, inside, 0x00 );
	shader_put_ints ( in, 0x3f800000, 0x3f800000, 0x3f800000, 0x3f800000 );
	words_done ( in.body );
	in.inputs = in.inputs > which + 1 ? in.inputs : which + 1;

	shader_value loaded;
	shader_value scale;

	loaded.source = shader_source::TEMP;
	loaded.index = got;

	if ( edge )
		return loaded;

	scale.source = shader_source::TEMP;
	scale.index = inside;
	scale.swizzle = 0x00;
	made = shader_two ( in, op_mul, loaded, scale );

	return made;
}

int32_t draw::shader_local_find ( shader_parser& in, const char* name, bool make ) {
	for ( int32_t i = 0; i < in.local_count; i++ )
		if ( base::equal ( in.locals [ i ].name, name ) )
			return in.locals [ i ].temp;

	if ( !make )
		return -1;

	if ( in.local_count >= shader_locals ) {
		shader_fail ( in, "too many names" );

		return 0;
	}

	shader_local& made = in.locals [ in.local_count++ ];

	base::copy ( made.name, name, static_cast < size_t > ( base::length ( name ) + 1 ) );
	made.temp = shader_temp ( in );

	return made.temp;
}

void draw::shader_assign ( shader_parser& in, int32_t temp, const shader_value& value ) {
	words_op ( in.body, op_mov );
	shader_put_dest ( in, temp, 15 );
	shader_operand ( in, value );
	words_done ( in.body );
}

bool draw::shader_uses ( const char* source, const char* name ) {
	int32_t size = base::length ( name );

	for ( const char* at = source; *at; at++ ) {
		char before = at > source ? at [ -1 ] : ' ';
		char after = at [ size ];
		bool edge_before = !( ( before >= 'a' && before <= 'z' ) || ( before >= 'A' && before <= 'Z' ) || ( before >= '0' && before <= '9' ) || before == '_' );
		bool edge_after = !( ( after >= 'a' && after <= 'z' ) || ( after >= 'A' && after <= 'Z' ) || ( after >= '0' && after <= '9' ) || after == '_' );

		if ( edge_before && edge_after && base::starts ( at, name ) )
			return true;
	}

	return false;
}

bool draw::shader_block ( shader_parser& in ) {
	if ( !shader_take ( in, '{' ) ) {
		shader_fail ( in, "expected {" );

		return false;
	}

	while ( !in.failed && !shader_take ( in, '}' ) ) {
		shader_blank ( in );

		if ( !*in.at ) {
			shader_fail ( in, "expected }" );

			return false;
		}

		shader_statement ( in );
	}

	return !in.failed;
}

bool draw::shader_repeat ( shader_parser& in ) {
	char name [ 32 ];
	char word [ 8 ];

	if ( in.depth >= 4 ) {
		shader_fail ( in, "repeat nests four deep at most" );

		return false;
	}

	if ( shader_name ( in, name, 32 ) < 1 || shader_name ( in, word, 8 ) < 1 || !base::equal ( word, "from" ) ) {
		shader_fail ( in, "write repeat name from first to last { ... }" );

		return false;
	}

	shader_value first = shader_expr ( in );

	if ( shader_name ( in, word, 8 ) < 1 || !base::equal ( word, "to" ) ) {
		shader_fail ( in, "write repeat name from first to last { ... }" );

		return false;
	}

	shader_value last = shader_expr ( in );

	if ( in.failed )
		return false;

	int32_t counter = shader_local_find ( in, name, true );
	int32_t end = shader_temp ( in );
	shader_value count;
	shader_value limit;

	shader_assign ( in, counter, first );
	shader_assign ( in, end, last );
	words_one ( in.body, op_loop );
	count.source = shader_source::TEMP;
	count.index = counter;
	limit.source = shader_source::TEMP;
	limit.index = end;

	shader_value past = shader_two ( in, op_lt, limit, count );

	words_op ( in.body, op_breakc, test_nonzero );
	shader_put_temp ( in, past.index, 0x00 );
	words_done ( in.body );
	in.depth++;
	shader_block ( in );
	in.depth--;
	shader_assign ( in, counter, shader_two ( in, op_add, count, shader_number ( 1.0f ) ) );
	words_one ( in.body, op_endloop );

	return !in.failed;
}

draw::shader_value draw::shader_inline ( shader_parser& in, const char* body, const shader_value* arguments, int32_t count ) {
	const char* kept = in.at;

	shader_assign ( in, shader_local_find ( in, "_arg", true ), arguments [ 0 ] );

	if ( count > 1 )
		shader_assign ( in, shader_local_find ( in, "_arg2", true ), arguments [ 1 ] );
	in.at = body;

	for ( ; ; ) {
		shader_blank ( in );

		if ( !*in.at || in.failed )
			break;

		shader_statement ( in );
	}

	in.at = kept;

	shader_value result;

	result.source = shader_source::TEMP;
	result.index = shader_local_find ( in, "_out", false );

	if ( result.index < 0 ) {
		shader_fail ( in, "a built-in function did not finish" );

		return shader_number ( 0.0f );
	}

	return shader_emit ( in, op_mov, &result, 1 );
}

draw::shader_value draw::shader_call ( shader_parser& in, const char* name ) {
	shader_value args [ 4 ];
	int32_t count = 0;

	if ( !shader_take ( in, ')' ) ) {
		do {
			if ( count >= 4 ) {
				shader_fail ( in, "too many values in a call" );

				return shader_number ( 0.0f );
			}

			args [ count++ ] = shader_expr ( in );
		} while ( !in.failed && shader_take ( in, ',' ) );

		if ( !shader_take ( in, ')' ) )
			shader_fail ( in, "expected ) after the call" );
	}

	if ( in.failed )
		return shader_number ( 0.0f );

	for ( const shader_function& each : shader_functions ) {
		if ( !base::equal ( name, each.name ) )
			continue;

		if ( count != each.count ) {
			shader_fail ( in, "wrong number of values in a call" );

			return shader_number ( 0.0f );
		}

		return shader_emit ( in, each.opcode, args, count, each.extra );
	}

	if ( base::equal ( name, "abs" ) && count == 1 ) {
		if ( args [ 0 ].source == shader_source::NUMBER ) {
			for ( float& each : args [ 0 ].number )
				each = each < 0.0f ? -each : each;

			return args [ 0 ];
		}

		args [ 0 ].modifier = 2;

		return shader_emit ( in, op_mov, args, 1 );
	}

	if ( base::equal ( name, "clamp" ) && count == 3 ) {
		shader_value low = shader_emit ( in, op_max, args, 2 );
		shader_value pair [ 2 ] = { low, args [ 2 ] };

		return shader_emit ( in, op_min, pair, 2 );
	}

	if ( base::equal ( name, "mix" ) && count == 3 )
		return shader_mix ( in, args [ 0 ], args [ 1 ], args [ 2 ] );

	if ( base::equal ( name, "step" ) && count == 2 )
		return shader_step ( in, args [ 0 ], args [ 1 ] );

	if ( base::equal ( name, "pow" ) && count == 2 )
		return shader_pow ( in, args [ 0 ], args [ 1 ] );

	if ( ( base::equal ( name, "sin" ) || base::equal ( name, "cos" ) ) && count == 1 ) {
		shader_value made;

		made.source = shader_source::TEMP;
		made.index = shader_temp ( in );
		words_op ( in.body, op_sincos );

		if ( base::equal ( name, "sin" ) ) {
			shader_put_dest ( in, made.index, 15 );
			words_add ( in.body, words_operand ( 0, place_null, 0 ) );
		} else {
			words_add ( in.body, words_operand ( 0, place_null, 0 ) );
			shader_put_dest ( in, made.index, 15 );
		}

		shader_operand ( in, args [ 0 ] );
		words_done ( in.body );

		return made;
	}

	if ( ( base::equal ( name, "grain" ) || base::equal ( name, "grain_layer" ) ) && count == 1 )
		return shader_grain ( in, args [ 0 ], base::equal ( name, "grain_layer" ) );

	if ( base::equal ( name, "sample" ) && count == 1 )
		return shader_inline ( in, shader_sample, args, 1 );

	if ( base::equal ( name, "angle" ) && count == 1 )
		return shader_inline ( in, shader_angle, args, 1 );

	if ( base::equal ( name, "noise" ) && count == 1 )
		return shader_inline ( in, shader_noise, args, 1 );

	if ( base::equal ( name, "noise_layer" ) && count == 1 )
		return shader_inline ( in, shader_noise_layer, args, 1 );

	if ( base::equal ( name, "sample1" ) && count == 1 )
		return shader_inline ( in, shader_sample_one, args, 1 );

	if ( base::equal ( name, "sample_in" ) && count == 1 )
		return shader_inline ( in, shader_sample_in, args, 1 );

	if ( base::equal ( name, "layers" ) && count == 2 )
		return shader_inline ( in, shader_layers, args, 2 );

	if ( base::equal ( name, "item" ) && count == 1 )
		return shader_item ( in, args [ 0 ] );

	if ( ( base::equal ( name, "hash" ) || base::equal ( name, "hash_layer" ) ) && count == 1 )
		return shader_hash ( in, args [ 0 ], base::equal ( name, "hash_layer" ) );

	if ( ( base::equal ( name, "to_hsl" ) || base::equal ( name, "from_hsl" ) ) && count == 1 )
		return shader_inline ( in, base::equal ( name, "to_hsl" ) ? shader_to_hsl : shader_from_hsl, args, 1 );

	if ( ( base::equal ( name, "encode" ) || base::equal ( name, "decode" ) ) && count == 1 )
		return shader_curve ( in, args [ 0 ], base::equal ( name, "encode" ) );

	if ( base::equal ( name, "vec" ) && count == 4 ) {
		shader_value made;

		made.source = shader_source::TEMP;
		made.index = shader_temp ( in );

		for ( int32_t i = 0; i < 4; i++ ) {
			shader_value part = args [ i ];

			part.swizzle = ( part.swizzle & 3u ) * 0x55u;
			words_op ( in.body, op_mov );
			words_add ( in.body, words_operand ( words_mask ( 1u << i ), place_temp, 1 ) );
			words_add ( in.body, static_cast < uint32_t > ( made.index ) );
			shader_operand ( in, part );
			words_done ( in.body );
		}

		return made;
	}

	shader_fail ( in, "unknown function" );

	return shader_number ( 0.0f );
}

draw::shader_value draw::shader_primary ( shader_parser& in ) {
	char name [ 32 ];
	shader_value made;

	shader_blank ( in );

	if ( shader_take ( in, '(' ) ) {
		made = shader_expr ( in );

		if ( !shader_take ( in, ')' ) )
			shader_fail ( in, "expected )" );
	} else if ( ( *in.at >= '0' && *in.at <= '9' ) || *in.at == '.' ) {
		double whole = 0.0;
		double part = 0.1;

		while ( *in.at >= '0' && *in.at <= '9' )
			whole = whole * 10.0 + ( *in.at++ - '0' );

		if ( *in.at == '.' ) {
			in.at++;

			while ( *in.at >= '0' && *in.at <= '9' ) {
				whole += ( *in.at++ - '0' ) * part;
				part *= 0.1;
			}
		}

		made = shader_number ( static_cast < float > ( whole ) );
	} else if ( shader_name ( in, name, 32 ) > 0 ) {
		bool numbered = name [ 1 ] >= '0' && name [ 1 ] <= '9';
		int32_t number = 0;

		for ( int32_t i = 1; numbered && name [ i ]; i++ )
			number = name [ i ] >= '0' && name [ i ] <= '9' ? number * 10 + ( name [ i ] - '0' ) : 1000;

		if ( in.at [ -1 ] != '(' && base::equal ( name, "pick" ) && shader_take ( in, '(' ) ) {
			char source [ 8 ];

			if ( shader_name ( in, source, 8 ) != 3 || !base::starts ( source, "in" ) || source [ 2 ] < '0' || source [ 2 ] > '7' || !shader_take ( in, ',' ) ) {
				shader_fail ( in, "write pick(in0, vec(x, y, width, height))" );

				return shader_number ( 0.0f );
			}

			shader_value spot = shader_expr ( in );

			if ( !shader_take ( in, ')' ) || in.failed ) {
				shader_fail ( in, "write pick(in0, vec(x, y, width, height))" );

				return shader_number ( 0.0f );
			}

			made = shader_pick ( in, source [ 2 ] - '0', spot );
		} else if ( shader_take ( in, '(' ) && ( base::equal ( name, "fetch" ) || base::equal ( name, "fetch_edge" ) ) ) {
			char source [ 8 ];

			if ( shader_name ( in, source, 8 ) != 3 || !base::starts ( source, "in" ) || source [ 2 ] < '0' || source [ 2 ] > '7' || !shader_take ( in, ',' ) ) {
				shader_fail ( in, "write fetch(in0, dx, dy)" );

				return shader_number ( 0.0f );
			}

			shader_value dx = shader_expr ( in );

			if ( !shader_take ( in, ',' ) )
				shader_fail ( in, "write fetch(in0, dx, dy)" );

			shader_value dy = shader_expr ( in );

			if ( !shader_take ( in, ')' ) )
				shader_fail ( in, "write fetch(in0, dx, dy)" );

			if ( in.failed )
				return shader_number ( 0.0f );

			made = shader_fetch ( in, source [ 2 ] - '0', dx, dy, base::equal ( name, "fetch_edge" ) );
		} else if ( in.at [ -1 ] == '(' ) {
			made = shader_call ( in, name );
		} else if ( base::equal ( name, "pos" ) || base::equal ( name, "size" ) ) {
			made = shader_spot ( in, base::equal ( name, "size" ) );
		} else if ( base::equal ( name, "under" ) ) {
			made = shader_load ( in, 0, true );
		} else if ( name [ 0 ] == 'p' && numbered && number < shader_params ) {
			made.source = shader_source::PARAM;
			made.index = number;
		} else if ( base::starts ( name, "in" ) && name [ 2 ] >= '0' && name [ 2 ] <= '9' && !name [ 3 ] && name [ 2 ] - '0' < shader_inputs ) {
			made = shader_load ( in, name [ 2 ] - '0', false );
		} else {
			int32_t found = shader_local_find ( in, name, false );

			if ( found < 0 ) {
				shader_fail ( in, "unknown name" );

				return shader_number ( 0.0f );
			}

			made.source = shader_source::TEMP;
			made.index = found;
		}
	} else {
		shader_fail ( in, "expected a value" );

		return shader_number ( 0.0f );
	}

	while ( !in.failed && shader_take ( in, '.' ) ) {
		char parts [ 8 ];
		int32_t count = shader_name ( in, parts, 8 );
		uint32_t picked = 0;

		if ( count < 1 || count > 4 ) {
			shader_fail ( in, "a swizzle has one to four of x, y, z, w" );

			break;
		}

		for ( int32_t i = 0; i < 4; i++ ) {
			char letter = parts [ i < count ? i : count - 1 ];
			int32_t which = letter == 'x' || letter == 'r' ? 0 : letter == 'y' || letter == 'g' ? 1 : letter == 'z' || letter == 'b' ? 2 : letter == 'w' || letter == 'a' ? 3 : -1;

			if ( which < 0 ) {
				shader_fail ( in, "a swizzle has one to four of x, y, z, w" );

				break;
			}

			picked |= ( ( made.swizzle >> ( which * 2 ) ) & 3u ) << ( i * 2 );
		}

		made.swizzle = picked;
	}

	return made;
}

draw::shader_value draw::shader_unary ( shader_parser& in ) {
	if ( !shader_take ( in, '-' ) )
		return shader_primary ( in );

	shader_value made = shader_unary ( in );

	if ( made.source == shader_source::NUMBER ) {
		for ( float& each : made.number )
			each = -each;
	} else {
		made.modifier ^= 1;
	}

	return made;
}

draw::shader_value draw::shader_term ( shader_parser& in ) {
	shader_value made = shader_unary ( in );

	while ( !in.failed ) {
		bool times = shader_take ( in, '*' );

		if ( !times && !shader_take ( in, '/' ) )
			break;

		shader_value pair [ 2 ] = { made, shader_unary ( in ) };

		made = shader_emit ( in, times ? op_mul : op_div, pair, 2 );
	}

	return made;
}

draw::shader_value draw::shader_expr ( shader_parser& in ) {
	shader_value made = shader_term ( in );

	while ( !in.failed ) {
		bool plus = shader_take ( in, '+' );

		if ( !plus && !shader_take ( in, '-' ) )
			break;

		shader_value other = shader_term ( in );

		if ( !plus ) {
			if ( other.source == shader_source::NUMBER ) {
				for ( float& each : other.number )
					each = -each;
			} else {
				other.modifier ^= 1;
			}
		}

		shader_value pair [ 2 ] = { made, other };

		made = shader_emit ( in, op_add, pair, 2 );
	}

	return made;
}

bool draw::shader_statement ( shader_parser& in ) {
	char name [ 32 ];

	if ( shader_name ( in, name, 32 ) < 1 ) {
		shader_fail ( in, "expected a name to set" );

		return false;
	}

	if ( base::equal ( name, "repeat" ) )
		return shader_repeat ( in );

	if ( !shader_take ( in, '=' ) ) {
		shader_fail ( in, "expected =" );

		return false;
	}

	shader_value value = shader_expr ( in );

	if ( !shader_take ( in, ';' ) )
		shader_fail ( in, "expected ; at the end of a line" );

	if ( in.failed )
		return false;

	if ( base::equal ( name, "out" ) ) {
		if ( in.out_temp < 0 )
			in.out_temp = shader_temp ( in );

		shader_assign ( in, in.out_temp, value );

		return true;
	}

	if ( base::equal ( name, "under" ) || base::equal ( name, "pos" ) || base::equal ( name, "size" ) || base::equal ( name, "repeat" ) || ( name [ 0 ] == 'p' && name [ 1 ] >= '0' && name [ 1 ] <= '9' ) || ( base::starts ( name, "in" ) && name [ 2 ] >= '0' && name [ 2 ] <= '9' ) ) {
		shader_fail ( in, "that name cannot be set" );

		return false;
	}

	shader_assign ( in, shader_local_find ( in, name, true ), value );

	return !in.failed;
}

bool draw::shader_compile ( const char* source, base::list < uint8_t >& out, base::writer& error ) {
	shader_parser in;
	shader_words made;

	in.at = source;
	in.error = &error;
	in.temps = 1;

	for ( int32_t& each : in.input_temps )
		each = -1;

	for ( int32_t i = 0; i < shader_inputs; i++ ) {
		char name [ 4 ] = { 'i', 'n', static_cast < char > ( '0' + i ), 0 };

		if ( shader_uses ( source, name ) )
			shader_load ( in, i, false );
	}

	if ( shader_uses ( source, "under" ) )
		shader_load ( in, 0, true );

	for ( ; ; ) {
		shader_blank ( in );

		if ( !*in.at || in.failed )
			break;

		shader_statement ( in );
	}

	words_done ( in.body );

	if ( !in.failed && in.out_temp < 0 )
		shader_fail ( in, "the program never sets out" );

	if ( in.failed )
		return false;

	words_start ( made, words_compute );
	kernel_declare ( made, in.inputs, in.temps, 1 + shader_params );
	kernel_guard ( made );

	for ( uint32_t token : in.body.tokens )
		made.tokens.push ( token );

	words_op ( made, op_store_structured );
	words_add ( made, words_operand ( words_mask ( 15 ), place_access, 1 ) );
	words_add ( made, 0 );
	words_add ( made, words_operand ( words_select ( 0 ), place_thread, 0 ) );
	words_add ( made, words_operand ( 1, place_immediate, 0 ) );
	words_add ( made, 0 );
	words_add ( made, words_operand ( words_swizzle ( 0, 1, 2, 3 ), place_temp, 1 ) );
	words_add ( made, static_cast < uint32_t > ( in.out_temp ) );
	words_one ( made, op_ret );
	words_finish ( made );
	words_pack ( made, out );

	return true;
}