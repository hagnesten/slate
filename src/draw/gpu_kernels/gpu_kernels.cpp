#include "draw/gpu_kernels/gpu_kernels.h"

void draw::kernel_declare ( shader_words& into, int32_t reads, int32_t temps, int32_t constants ) {
	words_one ( into, op_dcl_global_flags, refactoring_allowed );
	words_op ( into, op_dcl_constant_buffer );
	words_add ( into, words_operand ( words_swizzle ( 0, 1, 2, 3 ), place_constants, 2 ) );
	words_add ( into, 0 );
	words_add ( into, static_cast < uint32_t > ( constants ) );

	for ( int32_t i = 0; i < reads; i++ ) {
		words_op ( into, op_dcl_resource_structured );
		words_add ( into, words_operand ( 0, place_resource, 1 ) );
		words_add ( into, static_cast < uint32_t > ( i ) );
		words_add ( into, 16 );
	}

	words_op ( into, op_dcl_uav_structured );
	words_add ( into, words_operand ( 0, place_access, 1 ) );
	words_add ( into, 0 );
	words_add ( into, 16 );
	words_op ( into, op_dcl_input );
	words_add ( into, words_operand ( words_mask ( 1 ), place_thread, 0 ) );
	words_op ( into, op_dcl_temps );
	words_add ( into, static_cast < uint32_t > ( temps ) );
	words_op ( into, op_dcl_thread_group );
	words_add ( into, kernel_group );
	words_add ( into, 1 );
	words_add ( into, 1 );
}

void draw::kernel_guard ( shader_words& into ) {
	words_op ( into, op_uge );
	words_add ( into, words_operand ( words_mask ( 1 ), place_temp, 1 ) );
	words_add ( into, 0 );
	words_add ( into, words_operand ( words_select ( 0 ), place_thread, 0 ) );
	words_add ( into, words_operand ( words_select ( 0 ), place_constants, 2 ) );
	words_add ( into, 0 );
	words_add ( into, 0 );
	words_op ( into, op_if, test_nonzero );
	words_add ( into, words_operand ( words_select ( 0 ), place_temp, 1 ) );
	words_add ( into, 0 );
	words_one ( into, op_ret );
	words_one ( into, op_endif );
}

void draw::kernel_load ( shader_words& into, int32_t temp, int32_t place, int32_t slot ) {
	words_op ( into, op_ld_structured | 1u << 31 );
	words_add ( into, 0x80008302u );
	words_add ( into, 0x00199983u );
	words_add ( into, words_operand ( words_mask ( 15 ), place_temp, 1 ) );
	words_add ( into, static_cast < uint32_t > ( temp ) );
	words_add ( into, words_operand ( words_select ( 0 ), place_thread, 0 ) );
	words_add ( into, words_operand ( 1, place_immediate, 0 ) );
	words_add ( into, 0 );
	words_add ( into, words_operand ( words_swizzle ( 0, 1, 2, 3 ), place, 1 ) );
	words_add ( into, static_cast < uint32_t > ( slot ) );
}

void draw::kernel_over ( base::list < uint8_t >& out ) {
	shader_words made;

	words_start ( made, words_compute );
	kernel_declare ( made, 1, 3, 1 );
	kernel_guard ( made );
	kernel_load ( made, 0, place_resource, 0 );
	words_op ( made, op_mul );
	words_add ( made, words_operand ( words_mask ( 15 ), place_temp, 1 ) );
	words_add ( made, 1 );
	words_add ( made, words_operand ( words_swizzle ( 0, 1, 2, 3 ), place_temp, 1 ) );
	words_add ( made, 0 );
	words_add ( made, words_operand ( words_swizzle ( 1, 1, 1, 1 ), place_constants, 2 ) );
	words_add ( made, 0 );
	words_add ( made, 0 );
	kernel_load ( made, 2, place_access, 0 );
	words_op ( made, op_mad );
	words_add ( made, words_operand ( words_mask ( 1 ), place_temp, 1 ) );
	words_add ( made, 0 );
	words_add ( made, words_operand ( words_select ( 3 ), place_temp, 1 ) | 1u << 31 );
	words_add ( made, negate_operand );
	words_add ( made, 0 );
	words_add ( made, words_operand ( words_select ( 1 ), place_constants, 2 ) );
	words_add ( made, 0 );
	words_add ( made, 0 );
	words_add ( made, words_operand ( 1, place_immediate, 0 ) );
	words_add ( made, 0x3f800000u );
	words_op ( made, op_mad );
	words_add ( made, words_operand ( words_mask ( 15 ), place_temp, 1 ) );
	words_add ( made, 0 );
	words_add ( made, words_operand ( words_swizzle ( 0, 1, 2, 3 ), place_temp, 1 ) );
	words_add ( made, 2 );
	words_add ( made, words_operand ( words_swizzle ( 0, 0, 0, 0 ), place_temp, 1 ) );
	words_add ( made, 0 );
	words_add ( made, words_operand ( words_swizzle ( 0, 1, 2, 3 ), place_temp, 1 ) );
	words_add ( made, 1 );
	words_op ( made, op_store_structured );
	words_add ( made, words_operand ( words_mask ( 15 ), place_access, 1 ) );
	words_add ( made, 0 );
	words_add ( made, words_operand ( words_select ( 0 ), place_thread, 0 ) );
	words_add ( made, words_operand ( 1, place_immediate, 0 ) );
	words_add ( made, 0 );
	words_add ( made, words_operand ( words_swizzle ( 0, 1, 2, 3 ), place_temp, 1 ) );
	words_add ( made, 0 );
	words_one ( made, op_ret );
	words_finish ( made );
	words_pack ( made, out );
}