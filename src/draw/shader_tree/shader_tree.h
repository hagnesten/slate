#pragma once

#include "draw/shader_words/shader_words.h"
#include "base/writer/writer.h"

namespace draw {
	constexpr int32_t shader_inputs = 8;

	constexpr int32_t shader_params = 15;

	constexpr int32_t shader_locals = 96;

	constexpr uint32_t op_dp3 = 16;
	constexpr uint32_t op_dp4 = 17;
	constexpr uint32_t op_exp = 25;
	constexpr uint32_t op_frc = 26;
	constexpr uint32_t op_ge = 29;
	constexpr uint32_t op_log = 47;
	constexpr uint32_t op_lt = 49;
	constexpr uint32_t op_round_ni = 65;
	constexpr uint32_t op_rsq = 68;
	constexpr uint32_t op_sqrt = 75;
	constexpr uint32_t op_and = 1;
	constexpr uint32_t op_breakc = 3;
	constexpr uint32_t op_endloop = 22;
	constexpr uint32_t op_ftoi = 27;
	constexpr uint32_t op_iadd = 30;
	constexpr uint32_t op_ige = 33;
	constexpr uint32_t op_ilt = 34;
	constexpr uint32_t op_imad = 35;
	constexpr uint32_t op_imax = 36;
	constexpr uint32_t op_imin = 37;
	constexpr uint32_t op_loop = 48;
	constexpr uint32_t op_udiv = 78;
	constexpr uint32_t op_utof = 86;
	constexpr uint32_t op_ftou = 28;
	constexpr uint32_t op_imul = 38;
	constexpr uint32_t op_ushr = 85;
	constexpr uint32_t op_xor = 87;
	constexpr uint32_t op_sincos = 77;
	constexpr int32_t place_null = 13;
	constexpr uint32_t saturate_result = 1u << 13;
	constexpr uint32_t absolute_operand = 0x81;

	enum class shader_source {
		TEMP,
		PARAM,
		NUMBER
	};

	struct shader_value {
		shader_source source = shader_source::NUMBER;
		int32_t index = 0;
		float number [ 4 ] = { };
		uint32_t swizzle = 0xE4u;
		uint32_t modifier = 0;
	};

	struct shader_function {
		const char* name;
		uint32_t opcode;
		int32_t count;
		uint32_t extra;
	};

	extern const shader_function shader_functions [ 12 ];

	extern const char* const shader_to_hsl;

	extern const char* const shader_from_hsl;

	extern const char* const shader_sample;

	extern const char* const shader_angle;

	extern const char* const shader_noise;

	extern const char* const shader_layers;

	extern const char* const shader_noise_layer;

	extern const char* const shader_sample_one;

	extern const char* const shader_sample_in;

	struct shader_local {
		char name [ 32 ] = { };
		int32_t temp = 0;
	};

	struct shader_parser {
		const char* at = nullptr;
		shader_words body;
		int32_t temps = 0;
		int32_t inputs = 0;
		int32_t input_temps [ shader_inputs ] = { };
		int32_t under_temp = -1;
		int32_t out_temp = -1;
		bool failed = false;
		base::writer* error = nullptr;
		shader_local locals [ shader_locals ];
		int32_t local_count = 0;
		int32_t depth = 0;
	};

	void shader_fail ( shader_parser& in, const char* message );

	void shader_blank ( shader_parser& in );

	bool shader_take ( shader_parser& in, char letter );

	int32_t shader_name ( shader_parser& in, char* out, int32_t room );

	int32_t shader_temp ( shader_parser& in );

	void shader_operand ( shader_parser& in, const shader_value& value );

	shader_value shader_emit ( shader_parser& in, uint32_t opcode, const shader_value* sources, int32_t count, uint32_t extra = 0 );

	shader_value shader_number ( float value );

	shader_value shader_load ( shader_parser& in, int32_t which, bool under );

	shader_value shader_flip ( shader_value value );

	shader_value shader_two ( shader_parser& in, uint32_t opcode, const shader_value& a, const shader_value& b );

	shader_value shader_step ( shader_parser& in, const shader_value& edge, const shader_value& x );

	shader_value shader_mix ( shader_parser& in, const shader_value& a, const shader_value& b, const shader_value& t );

	shader_value shader_pow ( shader_parser& in, const shader_value& a, const shader_value& b );

	shader_value shader_curve ( shader_parser& in, const shader_value& value, bool encode );

	void shader_put_dest ( shader_parser& in, int32_t temp, uint32_t mask );

	void shader_put_temp ( shader_parser& in, int32_t temp, uint32_t swizzle );

	void shader_put_size ( shader_parser& in, uint32_t swizzle );

	void shader_put_ints ( shader_parser& in, int32_t a, int32_t b, int32_t c, int32_t d );

	int32_t shader_place ( shader_parser& in );

	shader_value shader_spot ( shader_parser& in, bool size );

	shader_value shader_fetch ( shader_parser& in, int32_t which, const shader_value& dx, const shader_value& dy, bool edge );

	void shader_int_op ( shader_parser& in, uint32_t opcode, int32_t dest, int32_t a, uint32_t number );

	shader_value shader_grain ( shader_parser& in, const shader_value& seed, bool layer );

	shader_value shader_hash ( shader_parser& in, const shader_value& spot, bool layer );

	shader_value shader_item ( shader_parser& in, const shader_value& index );

	shader_value shader_pick ( shader_parser& in, int32_t which, const shader_value& spot );

	int32_t shader_local_find ( shader_parser& in, const char* name, bool make );

	void shader_assign ( shader_parser& in, int32_t temp, const shader_value& value );

	bool shader_uses ( const char* source, const char* name );

	bool shader_block ( shader_parser& in );

	bool shader_repeat ( shader_parser& in );

	shader_value shader_inline ( shader_parser& in, const char* body, const shader_value* arguments, int32_t count );

	shader_value shader_call ( shader_parser& in, const char* name );

	shader_value shader_primary ( shader_parser& in );

	shader_value shader_unary ( shader_parser& in );

	shader_value shader_term ( shader_parser& in );

	shader_value shader_expr ( shader_parser& in );

	bool shader_statement ( shader_parser& in );

	bool shader_compile ( const char* source, base::list < uint8_t >& out, base::writer& error );
}