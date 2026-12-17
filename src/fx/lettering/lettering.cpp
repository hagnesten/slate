#include "fx/lettering/lettering.h"
#include "fx/scribbles/scribbles.h"
#include "fx/blend_picks/blend_picks.h"
#include "fx/tools/tools.h"
#include "fx/mask_warps/mask_warps.h"
#include "comp/letters/letters.h"
#include "media/fonts/kerning/kerning.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const char* const fx::month_names [ 12 ] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };

void fx::date_from_days ( int64_t days, int32_t& year, int32_t& month, int32_t& day ) {
	int64_t z = days + 10957 + 719468;
	int64_t era = ( z >= 0 ? z : z - 146096 ) / 146097;
	int64_t inside = z - era * 146097;
	int64_t yoe = ( inside - inside / 1460 + inside / 36524 - inside / 146096 ) / 365;
	int64_t doy = inside - ( 365 * yoe + yoe / 4 - yoe / 100 );
	int64_t mp = ( 5 * doy + 2 ) / 153;

	day = static_cast < int32_t > ( doy - ( 153 * mp + 2 ) / 5 + 1 );
	month = static_cast < int32_t > ( mp < 10 ? mp + 3 : mp - 9 );
	year = static_cast < int32_t > ( yoe + era * 400 + ( month <= 2 ? 1 : 0 ) );
}

void fx::numbers_text ( const float values [ param_room ] [ 4 ], const context& when, base::writer& out ) {
	int32_t type = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ) ), 0, 6 );
	int32_t places = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 2 ] [ 0 ] + 0.5f ) ), 0, 10 );
	double value = values [ 1 ] [ 0 ];
	int64_t frame = static_cast < int64_t > ( base::floor_wide ( when.time * when.rate + 0.5 ) );

	out.clear ( );

	if ( values [ 3 ] [ 0 ] >= 0.5f )
		value *= static_cast < double > ( noise_at ( static_cast < uint32_t > ( frame ), 3u, 977u ) );

	if ( values [ 7 ] [ 0 ] >= 0.5f )
		value = type >= 5 ? value + when.time / 86400.0 : when.time;

	bool negative = value < 0.0;
	double size = negative ? -value : value;

	if ( type == 0 ) {
		out.fixed ( value, places );
	} else if ( type == 1 ) {
		base::writer full;
		int32_t digits = 0;

		full.fixed ( size, places );

		const char* text = full.get ( );

		while ( text [ digits ] >= '0' && text [ digits ] <= '9' )
			digits++;

		out.add ( negative ? "-" : "" );

		for ( int32_t i = digits; i < 6; i++ )
			out.add ( "0" );

		out.add ( text );
	} else if ( type == 2 || type == 3 ) {
		int64_t rate = base::most ( static_cast < int64_t > ( when.rate + 0.5 ), static_cast < int64_t > ( 1 ) );
		int64_t frames = static_cast < int64_t > ( base::floor_wide ( size * static_cast < double > ( rate ) + 0.0001 ) );
		int64_t seconds = frames / rate;

		out.add ( negative ? "-" : "" );

		if ( type == 2 )
			out.padded ( seconds / 3600, 2 ).add ( ":" ).padded ( seconds / 60 % 60, 2 ).add ( ":" ).padded ( seconds % 60, 2 ).add ( ":" ).padded ( frames % rate, 2 );
		else
			out.number ( seconds / 3600 ).add ( ":" ).padded ( seconds / 60 % 60, 2 ).add ( ":" ).padded ( seconds % 60, 2 );
	} else if ( type == 4 ) {
		base::writer raw;

		raw.hex ( static_cast < uint64_t > ( base::floor_wide ( size ) ), 0 );
		out.add ( negative ? "-" : "" );

		for ( const char* at = raw.get ( ); *at; at++ )
			out.letter ( *at >= 'a' && *at <= 'f' ? static_cast < char > ( *at - 'a' + 'A' ) : *at );
	} else {
		int32_t year = 0;
		int32_t month = 1;
		int32_t day = 1;

		date_from_days ( static_cast < int64_t > ( base::floor_wide ( value ) ), year, month, day );

		if ( type == 5 )
			out.number ( year ).add ( "/" ).padded ( month, 2 ).add ( "/" ).padded ( day, 2 );
		else
			out.add ( month_names [ base::clamp ( month - 1, 0, 11 ) ] ).add ( " " ).number ( day ).add ( ", " ).number ( year );
	}
}

void fx::lettering_outline ( const char* words, float size, float x, float y, draw::outline& out ) {
	comp::letters_style style;
	draw::affine place = draw::affine_move ( x, y + size * 0.35f );

	style.size = size;
	style.align = 1;
	draw::outline_clear ( out );
	comp::letters_outline ( words, style, out );
	draw::outline_place ( out, place );
}

void fx::lettering_fill ( draw::canvas& picture, const draw::outline& shape, const float* color, uint32_t seed ) {
	draw::cover covered;
	const float ink [ 4 ] = { color [ 0 ], color [ 1 ], color [ 2 ], 1.0f };

	if ( shape.xs.empty ( ) )
		return;

	draw::outline_cover_union ( shape, picture.width, picture.height, covered );
	draw::canvas_cover ( picture, covered, ink, 1.0f, draw::blend_mode::NORMAL, seed );
}

void fx::numbers ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::writer words;
	draw::outline shape;

	numbers_text ( values, when, words );
	lettering_outline ( words.get ( ), values [ 5 ] [ 0 ], static_cast < float > ( picture.width ) * values [ 4 ] [ 0 ] / 100.0f, static_cast < float > ( picture.height ) * values [ 4 ] [ 1 ] / 100.0f, shape );
	lettering_fill ( picture, shape, values [ 6 ], when.seed );
}

void fx::numbers_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	base::writer words;
	draw::outline shape;
	const float ink [ 4 ] = { values [ 6 ] [ 0 ], values [ 6 ] [ 1 ], values [ 6 ] [ 2 ], 1.0f };

	numbers_text ( values, when, words );
	lettering_outline ( words.get ( ), values [ 5 ] [ 0 ], static_cast < float > ( picture.width ) * values [ 4 ] [ 0 ] / 100.0f, static_cast < float > ( picture.height ) * values [ 4 ] [ 1 ] / 100.0f, shape );
	drawn_prepare ( picture, shape, ink, 1.0f, false, extra, table );
}

void fx::timecode_text ( const float values [ param_room ] [ 4 ], const context& when, base::writer& out ) {
	int32_t format = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ) ), 0, 4 );
	double rate = values [ 1 ] [ 0 ] > 0.0f ? static_cast < double > ( values [ 1 ] [ 0 ] ) : when.rate;
	int64_t frames = static_cast < int64_t > ( base::floor_wide ( when.time * rate + 0.0001 ) ) + static_cast < int64_t > ( base::floor ( values [ 2 ] [ 0 ] + 0.5f ) );
	int64_t base_rate = base::most ( static_cast < int64_t > ( rate + 0.5 ), static_cast < int64_t > ( 1 ) );
	bool negative = frames < 0;

	out.clear ( );
	out.add ( negative ? "-" : "" );
	frames = negative ? -frames : frames;

	if ( format == 2 ) {
		out.number ( frames );

		return;
	}

	if ( format == 3 ) {
		out.padded ( frames / 16, 4 ).add ( "+" ).padded ( frames % 16, 2 );

		return;
	}

	if ( format == 4 ) {
		out.fixed ( static_cast < double > ( frames ) / base::most ( rate, 0.001 ), 2 );

		return;
	}

	if ( format == 1 ) {
		int64_t drop = static_cast < int64_t > ( base_rate / 15 );
		int64_t ten = base_rate * 600 - drop * 9;
		int64_t one = base_rate * 60 - drop;
		int64_t tens = frames / ten;
		int64_t rest = frames % ten;

		frames += drop * 9 * tens + ( rest > drop ? drop * ( ( rest - drop ) / one ) : 0 );
	}

	int64_t seconds = frames / base_rate;

	out.padded ( seconds / 3600, 2 ).add ( ":" ).padded ( seconds / 60 % 60, 2 ).add ( ":" ).padded ( seconds % 60, 2 ).add ( format == 1 ? ";" : ":" ).padded ( frames % base_rate, 2 );
}

void fx::timecode_box ( const draw::outline& shape, float size, float* box ) {
	float pad = size * 0.2f;

	box [ 0 ] = 1.0e30f;
	box [ 1 ] = 1.0e30f;
	box [ 2 ] = -1.0e30f;
	box [ 3 ] = -1.0e30f;

	for ( int32_t i = 0; i < shape.xs.count ( ); i++ ) {
		box [ 0 ] = base::least ( box [ 0 ], shape.xs [ i ] );
		box [ 1 ] = base::least ( box [ 1 ], shape.ys [ i ] );
		box [ 2 ] = base::most ( box [ 2 ], shape.xs [ i ] );
		box [ 3 ] = base::most ( box [ 3 ], shape.ys [ i ] );
	}

	if ( shape.xs.empty ( ) ) {
		box [ 0 ] = box [ 1 ] = box [ 2 ] = box [ 3 ] = 0.0f;

		return;
	}

	box [ 0 ] -= pad;
	box [ 1 ] -= pad;
	box [ 2 ] += pad;
	box [ 3 ] += pad;
}

void fx::timecode ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::writer words;
	draw::outline shape;
	float box [ 4 ];
	float shade [ 3 ];
	float opacity = base::clamp ( values [ 7 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	timecode_text ( values, when, words );
	lettering_outline ( words.get ( ), values [ 4 ] [ 0 ], static_cast < float > ( picture.width ) * values [ 3 ] [ 0 ] / 100.0f, static_cast < float > ( picture.height ) * values [ 3 ] [ 1 ] / 100.0f, shape );
	timecode_box ( shape, values [ 4 ] [ 0 ], box );
	plain_color ( values [ 6 ], shade );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x );
			float py = static_cast < float > ( y );
			float cover = base::clamp ( base::least ( px + 1.0f, box [ 2 ] ) - base::most ( px, box [ 0 ] ), 0.0f, 1.0f ) * base::clamp ( base::least ( py + 1.0f, box [ 3 ] ) - base::most ( py, box [ 1 ] ), 0.0f, 1.0f ) * opacity;
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = shade [ c ] * cover + pixel [ c ] * ( 1.0f - cover );

			pixel [ 3 ] = cover + pixel [ 3 ] * ( 1.0f - cover );
		}
	}

	lettering_fill ( picture, shape, values [ 5 ], when.seed );
}

void fx::timecode_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	base::writer words;
	draw::outline shape;
	float shade [ 3 ];
	const float ink [ 4 ] = { values [ 5 ] [ 0 ], values [ 5 ] [ 1 ], values [ 5 ] [ 2 ], 1.0f };

	timecode_text ( values, when, words );
	lettering_outline ( words.get ( ), values [ 4 ] [ 0 ], static_cast < float > ( picture.width ) * values [ 3 ] [ 0 ] / 100.0f, static_cast < float > ( picture.height ) * values [ 3 ] [ 1 ] / 100.0f, shape );
	drawn_prepare ( picture, shape, ink, 1.0f, false, extra, table );
	timecode_box ( shape, values [ 4 ] [ 0 ], extra + 12 );
	plain_color ( values [ 6 ], shade );
	extra [ 16 ] = shade [ 0 ];
	extra [ 17 ] = shade [ 1 ];
	extra [ 18 ] = shade [ 2 ];
	extra [ 19 ] = base::clamp ( values [ 7 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
}

void fx::path_text_shape ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, draw::outline& out ) {
	char words [ 1024 ] = { };
	draw::outline path;
	base::list < float > points;
	base::list < media::font_point > shape;
	comp::letters_style style;

	draw::outline_clear ( out );
	style.size = base::most ( values [ 2 ] [ 0 ], 0.1f );

	const media::font_face* face = comp::letters_face ( style );

	if ( !face || !when.fetch_words || !when.fetch_words ( when.from, static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), when.time, words, 1024 ) )
		return;

	if ( !when.fetch_mask || !when.fetch_mask ( when.from, static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), when.time, path ) )
		return;

	int32_t end = path.ends.empty ( ) ? path.xs.count ( ) : path.ends [ 0 ];
	bool closed = path.open.empty ( ) || !path.open [ 0 ];
	float length = 0.0f;

	for ( int32_t i = 0; i < ( closed ? end : end - 1 ); i++ ) {
		float dx = path.xs [ ( i + 1 ) % end ] - path.xs [ i ];
		float dy = path.ys [ ( i + 1 ) % end ] - path.ys [ i ];

		length += base::root ( dx * dx + dy * dy );
	}

	if ( length < 1.0f )
		return;

	int32_t count = base::clamp ( static_cast < int32_t > ( length ), 2, 20000 );

	outline_resample ( path, count, points );

	float step = closed ? length / static_cast < float > ( count ) : length / static_cast < float > ( count - 1 );
	float scale = style.size / static_cast < float > ( face->units );
	float along = length * values [ 4 ] [ 0 ] / 100.0f;
	int32_t letters = 0;
	int32_t shown = 0;
	int32_t previous = 0;

	for ( int32_t at = 0; words [ at ]; ) {
		uint32_t code = 0;

		at += base::next_code ( words + at, code );
		letters++;
	}

	int32_t visible = static_cast < int32_t > ( base::floor ( static_cast < float > ( letters ) * base::clamp ( values [ 7 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) + 0.5f ) );

	for ( int32_t at = 0; words [ at ] && shown < visible; ) {
		uint32_t code = 0;

		at += base::next_code ( words + at, code );

		int32_t glyph = media::font_glyph ( *face, code );
		float advance = media::font_advance ( *face, glyph ) * scale;

		along += media::font_kern ( *face, previous, glyph ) * scale;
		previous = glyph;
		shown++;

		float middle = along + advance * 0.5f;

		along += advance + values [ 3 ] [ 0 ];

		if ( closed )
			middle -= length * base::floor ( middle / length );
		else if ( middle < 0.0f || middle > length )
			continue;

		float spot = middle / step;
		int32_t low = base::clamp ( static_cast < int32_t > ( base::floor ( spot ) ), 0, count - 1 );
		int32_t high = closed ? ( low + 1 ) % count : base::least ( low + 1, count - 1 );
		float part = base::clamp ( spot - static_cast < float > ( low ), 0.0f, 1.0f );
		float px = base::mix ( points [ low * 2 ], points [ high * 2 ], part );
		float py = base::mix ( points [ low * 2 + 1 ], points [ high * 2 + 1 ], part );
		float tx = points [ high * 2 ] - points [ low * 2 ];
		float ty = points [ high * 2 + 1 ] - points [ low * 2 + 1 ];
		float size = base::most ( base::root ( tx * tx + ty * ty ), 0.000001f );
		draw::outline letter;
		int32_t ring = 0;

		tx /= size;
		ty /= size;
		shape.clear ( );

		if ( !media::font_outline ( *face, glyph, shape ) )
			continue;

		for ( int32_t i = 0; i < shape.count ( ); i++ ) {
			if ( !shape [ i ].last )
				continue;

			draw::outline_font_ring ( shape.data ( ) + ring, i + 1 - ring, scale, -advance * 0.5f, -values [ 5 ] [ 0 ], letter );
			ring = i + 1;
		}

		for ( int32_t i = 0; i < letter.xs.count ( ); i++ ) {
			float lx = letter.xs [ i ];
			float ly = letter.ys [ i ];

			letter.xs [ i ] = px + lx * tx - ly * ty;
			letter.ys [ i ] = py + lx * ty + ly * tx;
		}

		draw::outline_join ( out, letter );
	}
}

void fx::path_text ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::outline shape;

	path_text_shape ( picture, values, when, shape );
	drawn_fill ( picture, shape, values [ 6 ], 1.0f, false, when.seed );
}

void fx::path_text_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	draw::outline shape;

	path_text_shape ( picture, values, when, shape );
	drawn_prepare ( picture, shape, values [ 6 ], 1.0f, false, extra, table );
}

void fx::lettering_add ( ) {
	kind& count = catalog_add ( "numbers", "Numbers", "Text", "Writes a number, a time, a timecode, a date or a hexadecimal value on the layer, from a keyable value, the composition time or a random draw each frame.", numbers );

	with_number ( count, "type", 0.0f, 0.0f, 6.0f, "0 number, 1 number with leading zeros, 2 timecode, 3 time, 4 hexadecimal, 5 numerical date, 6 long date" );
	with_number ( count, "value", 0.0f, -1000000000.0f, 1000000000.0f, "The value shown; seconds for times, days since January 1, 2000 for dates" );
	with_number ( count, "decimal_places", 2.0f, 0.0f, 10.0f, "Digits after the point" );
	with_number ( count, "random", 0.0f, 0.0f, 1.0f, "1 shows a new random value between 0 and the value every frame" );
	with_point ( count, "position", 50.0f, 50.0f, "Center of the text, in percent of width and height" );
	with_number ( count, "size", 64.0f, 1.0f, 2000.0f, "Text size in pixels" );
	with_color ( count, "fill_color", 0xFFFFFF, "Color of the text" );
	with_number ( count, "current_time", 0.0f, 0.0f, 1.0f, "1 shows the composition time instead of the value, and for dates adds it to the value" );
	with_shade ( count, drawn_shade );
	prepare_named ( "numbers", numbers_prepare );

	kind& clock = catalog_add ( "timecode", "Timecode", "Text", "Burns the time in as SMPTE timecode, drop-frame timecode, frames, 35 mm feet and frames or seconds, on a box behind the digits.", timecode );

	with_number ( clock, "format", 0.0f, 0.0f, 4.0f, "0 SMPTE hours:minutes:seconds:frames, 1 drop-frame SMPTE, 2 frames, 3 feet and frames at 16 frames a foot, 4 seconds" );
	with_number ( clock, "time_units", 0.0f, 0.0f, 1000.0f, "Frames per second to count in; 0 uses the composition rate" );
	with_number ( clock, "starting_frame", 0.0f, -10000000.0f, 10000000.0f, "Frame number shown at time zero" );
	with_point ( clock, "position", 50.0f, 88.0f, "Center of the timecode, in percent of width and height" );
	with_number ( clock, "size", 48.0f, 1.0f, 2000.0f, "Text size in pixels" );
	with_color ( clock, "text_color", 0xFFFFFF, "Color of the digits" );
	with_color ( clock, "box_color", 0x000000, "Color of the box behind the digits" );
	with_number ( clock, "box_opacity", 70.0f, 0.0f, 100.0f, "Strength of the box, in percent; 0 hides it" );
	with_shade ( clock, shade_join (
		"cx = clamp(min(pos.x + 1, p11.z) - max(pos.x, p11.x), 0, 1);"
		"cy = clamp(min(pos.y + 1, p11.w) - max(pos.y, p11.y), 0, 1);"
		"cover = cx * cy * p12.w;"
		"out = vec(p12.x, p12.y, p12.z, 1) * cover + under * (1 - cover);",
		"---",
		drawn_shade ) );
	prepare_named ( "timecode", timecode_prepare );

	kind& along = catalog_add ( "path_text", "Path text", "Text", "Sets the words of a text layer along one of this layer's masks, letter by letter, with size, tracking, a margin, a baseline shift and a write-on.", path_text );

	with_number ( along, "mask", 1.0f, 1.0f, 100.0f, "Mask whose path carries the text, counting from 1" );
	with_number ( along, "text_layer", 0.0f, 0.0f, 100000.0f, "Id of the text layer whose words are set; 0 uses this layer when it is a text layer" );
	with_number ( along, "size", 64.0f, 0.1f, 2000.0f, "Letter size in pixels" );
	with_number ( along, "tracking", 0.0f, -1000.0f, 1000.0f, "Extra space after each letter, in pixels" );
	with_number ( along, "left_margin", 0.0f, -1000.0f, 1000.0f, "Where the first letter sits along the path, in percent of its length" );
	with_number ( along, "baseline_shift", 0.0f, -2000.0f, 2000.0f, "Lifts the letters off the path, in pixels" );
	with_color ( along, "fill_color", 0xFFFFFF, "Color of the letters" );
	with_number ( along, "visible_characters", 100.0f, 0.0f, 100.0f, "Share of the letters shown, in percent; key it to type the text on" );
	with_shade ( along, drawn_shade );
	prepare_named ( "path_text", path_text_prepare );
}