#include "draw/gpu_compose/gpu_compose.h"
#include "draw/gpu_kernels/gpu_kernels.h"
#include "draw/gpu_blend/gpu_blend.h"
#include "draw/gpu_place/gpu_place.h"
#include "draw/gpu_depth/gpu_depth.h"
#include "draw/gpu_mask/gpu_mask.h"
#include "draw/gpu_program/gpu_program.h"
#include "draw/shader_tree/shader_tree.h"

draw::gpu_kernels_state draw::gpu_kernels_now;

draw::gpu_hold_state draw::gpu_hold_now;

draw::gpu_hold_state draw::gpu_layer_now;

void draw::gpu_keep ( const canvas& picture ) {
	if ( gpu_hold_now.owner && gpu_hold_now.owner != &picture )
		return;

	gpu_hold_now.owner = &picture;
	gpu_hold_now.on_card = false;
	gpu_hold_now.card_newer = false;
	gpu_hold_now.blank = false;
}

bool draw::gpu_keep_blank ( const canvas& picture, const float* value ) {
	gpu_keep ( picture );

	if ( gpu_hold_now.owner != &picture )
		return false;

	gpu_hold_now.blank = true;

	for ( int32_t c = 0; c < 4; c++ )
		gpu_hold_now.blank_value [ c ] = value [ c ];

	return true;
}

bool draw::gpu_wash ( host::gpu_buffer& target, int32_t width, int32_t height, const float* value ) {
	host::gpu_buffer settings;
	shade_settings values;
	int32_t count = width * height;

	if ( !gpu_kernels_now.wash && !gpu_kernels_now.wash_failed ) {
		base::list < uint8_t > code;
		base::writer error;

		if ( shader_compile ( "out = p0;", code, error ) )
			gpu_kernels_now.wash = gpu_program ( code.data ( ), code.count ( ) );

		gpu_kernels_now.wash_failed = !gpu_kernels_now.wash;
	}

	if ( !gpu_kernels_now.wash || count < 1 )
		return false;

	values.count = static_cast < uint32_t > ( count );
	values.spare [ 0 ] = static_cast < uint32_t > ( width );
	values.spare [ 1 ] = static_cast < uint32_t > ( height );

	for ( int32_t c = 0; c < 4; c++ )
		values.params [ c ] = value [ c ];

	bool fine = host::gpu_constants ( settings, &values, sizeof ( values ) ) && host::gpu_run ( gpu_kernels_now.wash, settings, nullptr, 0, target, ( count + kernel_group - 1 ) / kernel_group );

	host::gpu_free ( settings );

	return fine;
}

draw::gpu_hold_state* draw::gpu_hold_of ( const canvas& picture ) {
	if ( gpu_hold_now.owner == &picture )
		return &gpu_hold_now;

	if ( gpu_layer_now.owner == &picture )
		return &gpu_layer_now;

	return nullptr;
}

void draw::gpu_keep_layer ( const canvas& picture ) {
	if ( gpu_layer_now.owner || gpu_hold_now.owner == &picture )
		return;

	gpu_layer_now.owner = &picture;
	gpu_layer_now.on_card = false;
	gpu_layer_now.card_newer = false;
	gpu_layer_now.blank = false;
}

void draw::gpu_drop ( const canvas& picture ) {
	if ( gpu_layer_now.owner != &picture )
		return;

	host::gpu_free ( gpu_layer_now.buffer );
	gpu_layer_now.owner = nullptr;
	gpu_layer_now.on_card = false;
	gpu_layer_now.card_newer = false;
}

void draw::gpu_settle ( canvas& picture ) {
	gpu_hold_state* hold = gpu_hold_of ( picture );

	if ( !hold )
		return;

	if ( hold->blank ) {
		canvas_flood ( picture, hold->blank_value );
		hold->blank = false;
	}

	if ( hold->card_newer ) {
		host::gpu_fetch ( hold->buffer, picture.rgba.data ( ), picture.width * picture.height * 16 );
		hold->fetches++;
	}

	hold->on_card = false;
	hold->card_newer = false;
}

void draw::gpu_let_go ( canvas& picture ) {
	gpu_hold_state* hold = gpu_hold_of ( picture );

	if ( !hold )
		return;

	gpu_settle ( picture );
	host::gpu_free ( hold->buffer );
	hold->owner = nullptr;
}

bool draw::gpu_hold_ready ( gpu_hold_state& hold, canvas& target ) {
	int32_t count = target.width * target.height;

	if ( hold.blank ) {
		host::gpu_free ( hold.buffer );
		hold.blank = false;

		if ( host::gpu_make ( hold.buffer, nullptr, count, 16, true ) && gpu_wash ( hold.buffer, target.width, target.height, hold.blank_value ) ) {
			hold.on_card = true;
			hold.card_newer = true;

			return true;
		}

		canvas_flood ( target, hold.blank_value );
		hold.on_card = false;
	}

	if ( !hold.on_card || hold.buffer.bytes != count * 16 ) {
		host::gpu_free ( hold.buffer );
		hold.on_card = false;
		hold.card_newer = false;

		if ( !host::gpu_make ( hold.buffer, target.rgba.data ( ), count, 16, true ) )
			return false;

		hold.on_card = true;
		hold.uploads++;
	}

	return true;
}

bool draw::gpu_lend ( const canvas& from, host::gpu_buffer& out ) {
	gpu_hold_state* hold = gpu_hold_of ( from );
	int32_t count = from.width * from.height;

	if ( !hold || hold->blank || count < 1 )
		return false;

	if ( !hold->on_card || hold->buffer.bytes != count * 16 ) {
		host::gpu_free ( hold->buffer );
		hold->on_card = false;
		hold->card_newer = false;

		if ( !host::gpu_make ( hold->buffer, from.rgba.data ( ), count, 16, true ) )
			return false;

		hold->on_card = true;
		hold->uploads++;
	}

	out = hold->buffer;

	return true;
}

bool draw::gpu_target ( canvas& target, host::gpu_buffer& out, bool& held ) {
	gpu_hold_state* hold = gpu_hold_of ( target );

	held = hold != nullptr;

	if ( !held )
		return host::gpu_make ( out, target.rgba.data ( ), target.width * target.height, 16, true );

	if ( !gpu_hold_ready ( *hold, target ) )
		return false;

	out = hold->buffer;

	return true;
}

bool draw::gpu_ready ( bool software ) {
	if ( host::gpu_now.ready && host::gpu_now.software == software && gpu_kernels_now.built )
		return gpu_kernels_now.over != nullptr;

	gpu_forget ( );

	if ( !host::gpu_open ( software ) )
		return false;

	base::list < uint8_t > code;

	kernel_over ( code );
	gpu_kernels_now.over = gpu_program ( code.data ( ), code.count ( ) );
	gpu_kernels_now.built = true;

	return gpu_kernels_now.over != nullptr;
}

void draw::gpu_forget ( ) {
	gpu_blend_forget ( );
	gpu_place_forget ( );
	gpu_depth_forget ( );
	gpu_mask_forget ( );
	host::gpu_free ( gpu_hold_now.buffer );
	gpu_hold_now = gpu_hold_state { };
	host::gpu_free ( gpu_layer_now.buffer );
	gpu_layer_now = gpu_hold_state { };
	host::gpu_release ( gpu_kernels_now.over );
	host::gpu_release ( gpu_kernels_now.wash );
	gpu_kernels_now = gpu_kernels_state { };
	host::gpu_close ( );
}

bool draw::gpu_shade ( void* kernel, canvas& target, const canvas* const* inputs, int32_t input_count, const float* params, int32_t param_count ) {
	host::gpu_buffer under;
	host::gpu_buffer reads [ 8 ];
	host::gpu_buffer settings;
	shade_settings values;
	int32_t count = target.width * target.height;
	bool fine = kernel && count > 0 && input_count >= 0 && input_count <= 8 && param_count >= 0 && param_count <= 60;

	for ( int32_t i = 0; fine && i < input_count; i++ )
		fine = inputs [ i ]->width * inputs [ i ]->height > 0;

	if ( !fine )
		return false;

	values.count = static_cast < uint32_t > ( count );
	values.spare [ 0 ] = static_cast < uint32_t > ( target.width );
	values.spare [ 1 ] = static_cast < uint32_t > ( target.height );

	for ( int32_t i = 0; i < param_count; i++ )
		values.params [ i ] = params [ i ];

	bool held = false;
	bool lent [ 8 ] = { };

	fine = gpu_target ( target, under, held ) && host::gpu_constants ( settings, &values, sizeof ( values ) );

	for ( int32_t i = 0; fine && i < input_count; i++ ) {
		lent [ i ] = gpu_lend ( *inputs [ i ], reads [ i ] );
		fine = lent [ i ] || host::gpu_make ( reads [ i ], inputs [ i ]->rgba.data ( ), inputs [ i ]->width * inputs [ i ]->height, 16, false );
	}

	fine = fine && host::gpu_run ( kernel, settings, reads, input_count, under, ( count + kernel_group - 1 ) / kernel_group );

	if ( held ) {
		gpu_hold_state* hold = gpu_hold_of ( target );

		hold->card_newer = hold->card_newer || fine;
	} else {
		fine = fine && host::gpu_fetch ( under, target.rgba.data ( ), count * 16 );
		host::gpu_free ( under );
	}

	host::gpu_free ( settings );

	for ( int32_t i = 0; i < 8; i++ )
		if ( !lent [ i ] )
			host::gpu_free ( reads [ i ] );

	return fine;
}

bool draw::gpu_passes ( void* const* kernels, int32_t count, canvas& picture, const canvas& table, const float* params, int32_t param_count ) {
	host::gpu_buffer front;
	host::gpu_buffer back;
	host::gpu_buffer original;
	host::gpu_buffer extra;
	host::gpu_buffer settings;
	shade_settings values;
	int32_t pixels = picture.width * picture.height;
	bool fine = pixels > 0 && count > 0 && param_count <= 60 && table.width * table.height > 0;

	if ( !fine )
		return false;

	values.count = static_cast < uint32_t > ( pixels );
	values.spare [ 0 ] = static_cast < uint32_t > ( picture.width );
	values.spare [ 1 ] = static_cast < uint32_t > ( picture.height );

	for ( int32_t i = 0; i < param_count; i++ )
		values.params [ i ] = params [ i ];

	gpu_hold_state* hold = gpu_hold_of ( picture );
	bool carded = hold && gpu_hold_ready ( *hold, picture );

	if ( carded ) {
		front = hold->buffer;
		hold->buffer = host::gpu_buffer { };
		fine = host::gpu_make ( back, nullptr, pixels, 16, true ) && host::gpu_make ( original, nullptr, pixels, 16, true ) && host::gpu_copy ( original, front );
	} else {
		fine = host::gpu_make ( front, picture.rgba.data ( ), pixels, 16, true ) && host::gpu_make ( back, nullptr, pixels, 16, true ) && host::gpu_make ( original, picture.rgba.data ( ), pixels, 16, false );
	}

	fine = fine && host::gpu_make ( extra, table.rgba.data ( ), table.width * table.height, 16, false ) && host::gpu_constants ( settings, &values, sizeof ( values ) );

	for ( int32_t i = 0; fine && i < count; i++ ) {
		host::gpu_buffer reads [ 3 ] = { front, original, extra };

		fine = host::gpu_copy ( back, front ) && host::gpu_run ( kernels [ i ], settings, reads, 3, back, ( pixels + kernel_group - 1 ) / kernel_group );

		host::gpu_buffer swapped = front;

		front = back;
		back = swapped;
	}

	if ( carded && fine ) {
		hold->buffer = front;
		hold->on_card = true;
		hold->card_newer = true;
	} else if ( carded ) {
		if ( hold->card_newer )
			host::gpu_fetch ( original, picture.rgba.data ( ), pixels * 16 );

		hold->on_card = false;
		hold->card_newer = false;
		host::gpu_free ( front );
	} else {
		fine = fine && host::gpu_fetch ( front, picture.rgba.data ( ), pixels * 16 );
		host::gpu_free ( front );
	}

	host::gpu_free ( back );
	host::gpu_free ( original );
	host::gpu_free ( extra );
	host::gpu_free ( settings );

	return fine;
}

bool draw::gpu_over ( canvas& target, const canvas& layer, float opacity ) {
	host::gpu_buffer under;
	host::gpu_buffer over;
	host::gpu_buffer settings;
	over_settings values;
	int32_t count = target.width * target.height;

	if ( !gpu_kernels_now.over || count < 1 || layer.width != target.width || layer.height != target.height )
		return false;

	values.count = static_cast < uint32_t > ( count );
	values.opacity = opacity;

	bool fine = host::gpu_make ( under, target.rgba.data ( ), count, 16, true ) && host::gpu_make ( over, layer.rgba.data ( ), count, 16, false ) && host::gpu_constants ( settings, &values, sizeof ( values ) );

	fine = fine && host::gpu_run ( gpu_kernels_now.over, settings, &over, 1, under, ( count + kernel_group - 1 ) / kernel_group );
	fine = fine && host::gpu_fetch ( under, target.rgba.data ( ), count * 16 );
	host::gpu_free ( under );
	host::gpu_free ( over );
	host::gpu_free ( settings );

	return fine;
}