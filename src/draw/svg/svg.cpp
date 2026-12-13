#include "draw/svg/svg.h"
#include "draw/type/type.h"
#include "draw/working/working.h"
#include "media/fonts/library/library.h"
#include "media/fonts/kerning/kerning.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

const draw::svg_color_name draw::svg_color_names [ 20 ] = {
	{ "black", 0x000000 }, { "white", 0xFFFFFF }, { "red", 0xFF0000 }, { "green", 0x008000 }, { "blue", 0x0000FF },
	{ "yellow", 0xFFFF00 }, { "orange", 0xFFA500 }, { "purple", 0x800080 }, { "gray", 0x808080 }, { "grey", 0x808080 },
	{ "silver", 0xC0C0C0 }, { "maroon", 0x800000 }, { "navy", 0x000080 }, { "teal", 0x008080 }, { "lime", 0x00FF00 },
	{ "aqua", 0x00FFFF }, { "cyan", 0x00FFFF }, { "fuchsia", 0xFF00FF }, { "magenta", 0xFF00FF }, { "olive", 0x808000 }
};

bool draw::svg_is ( const uint8_t* data, int64_t size ) {
	int64_t look = base::least ( size, static_cast < int64_t > ( 4096 ) );

	for ( int64_t i = 0; i + 4 < look; i++ )
		if ( data [ i ] == '<' && data [ i + 1 ] == 's' && data [ i + 2 ] == 'v' && data [ i + 3 ] == 'g' && ( svg_blank ( static_cast < char > ( data [ i + 4 ] ) ) || data [ i + 4 ] == '>' ) )
			return true;

	return false;
}

bool draw::svg_blank ( char letter ) {
	return letter == ' ' || letter == '\t' || letter == '\n' || letter == '\r';
}

bool draw::svg_number ( const char*& at, float& out ) {
	const char* read = at;
	double whole = 0.0;
	double part = 0.1;
	double sign = 1.0;
	bool digits = false;

	while ( svg_blank ( *read ) || *read == ',' )
		read++;

	if ( *read == '-' || *read == '+' )
		sign = *read++ == '-' ? -1.0 : 1.0;

	while ( *read >= '0' && *read <= '9' ) {
		whole = whole * 10.0 + ( *read++ - '0' );
		digits = true;
	}

	if ( *read == '.' ) {
		read++;

		while ( *read >= '0' && *read <= '9' ) {
			whole += ( *read++ - '0' ) * part;
			part *= 0.1;
			digits = true;
		}
	}

	if ( !digits )
		return false;

	if ( ( *read == 'e' || *read == 'E' ) && ( ( read [ 1 ] >= '0' && read [ 1 ] <= '9' ) || ( ( read [ 1 ] == '-' || read [ 1 ] == '+' ) && read [ 2 ] >= '0' && read [ 2 ] <= '9' ) ) ) {
		int32_t power = 0;
		bool down = read [ 1 ] == '-';

		read += read [ 1 ] == '-' || read [ 1 ] == '+' ? 2 : 1;

		while ( *read >= '0' && *read <= '9' )
			power = base::least ( power * 10 + ( *read++ - '0' ), 60 );

		for ( int32_t i = 0; i < power; i++ )
			whole = down ? whole / 10.0 : whole * 10.0;
	}

	out = static_cast < float > ( whole * sign );
	at = read;

	return true;
}

bool draw::svg_flag ( const char*& at, bool& out ) {
	while ( svg_blank ( *at ) || *at == ',' )
		at++;

	if ( *at != '0' && *at != '1' )
		return false;

	out = *at++ == '1';

	return true;
}

bool draw::svg_color ( const char* value, svg_paint& out ) {
	const char* at = base::skip_blank ( value );
	uint32_t rgb = 0;

	if ( base::starts ( at, "none" ) || base::starts ( at, "transparent" ) ) {
		out.on = false;

		return true;
	}

	if ( *at == '#' ) {
		int32_t count = 0;

		at++;

		for ( ; count < 6; count++ ) {
			char letter = base::lower ( at [ count ] );
			uint32_t digit = letter >= '0' && letter <= '9' ? static_cast < uint32_t > ( letter - '0' ) : letter >= 'a' && letter <= 'f' ? static_cast < uint32_t > ( letter - 'a' + 10 ) : 16u;

			if ( digit > 15 )
				break;

			rgb = rgb << 4 | digit;
		}

		if ( count == 3 )
			rgb = ( ( rgb >> 8 ) & 15 ) * 0x110000 + ( ( rgb >> 4 ) & 15 ) * 0x1100 + ( rgb & 15 ) * 0x11;
		else if ( count != 6 )
			return false;
	} else if ( base::starts ( at, "rgb(" ) ) {
		float parts [ 3 ] = { };

		at += 4;

		for ( int32_t i = 0; i < 3; i++ ) {
			if ( !svg_number ( at, parts [ i ] ) )
				return false;

			if ( *at == '%' ) {
				parts [ i ] *= 2.55f;
				at++;
			}
		}

		rgb = static_cast < uint32_t > ( base::clamp ( parts [ 0 ], 0.0f, 255.0f ) + 0.5f ) << 16 | static_cast < uint32_t > ( base::clamp ( parts [ 1 ], 0.0f, 255.0f ) + 0.5f ) << 8 | static_cast < uint32_t > ( base::clamp ( parts [ 2 ], 0.0f, 255.0f ) + 0.5f );
	} else {
		char word [ 24 ] = { };
		int32_t used = 0;

		while ( used < 23 && ( ( *at >= 'a' && *at <= 'z' ) || ( *at >= 'A' && *at <= 'Z' ) ) )
			word [ used++ ] = base::lower ( *at++ );

		int32_t found = -1;

		for ( int32_t i = 0; i < 20; i++ )
			if ( base::equal ( word, svg_color_names [ i ].name ) )
				found = i;

		if ( found < 0 )
			return false;

		rgb = svg_color_names [ found ].rgb;
	}

	out.on = true;
	out.rgba [ 0 ] = static_cast < float > ( ( rgb >> 16 ) & 255 ) / 255.0f;
	out.rgba [ 1 ] = static_cast < float > ( ( rgb >> 8 ) & 255 ) / 255.0f;
	out.rgba [ 2 ] = static_cast < float > ( rgb & 255 ) / 255.0f;
	out.rgba [ 3 ] = 1.0f;

	return true;
}

void draw::svg_transform ( const char* value, affine& out ) {
	const char* at = value;

	for ( ; ; ) {
		float numbers [ 6 ] = { };
		int32_t count = 0;
		char name [ 16 ] = { };
		int32_t used = 0;

		while ( svg_blank ( *at ) || *at == ',' )
			at++;

		while ( used < 15 && ( ( *at >= 'a' && *at <= 'z' ) || ( *at >= 'A' && *at <= 'Z' ) ) )
			name [ used++ ] = *at++;

		while ( svg_blank ( *at ) )
			at++;

		if ( !used || *at != '(' )
			return;

		at++;

		while ( count < 6 && svg_number ( at, numbers [ count ] ) )
			count++;

		while ( *at && *at != ')' )
			at++;

		if ( *at == ')' )
			at++;

		affine step;

		if ( base::equal ( name, "matrix" ) && count == 6 ) {
			step.a = numbers [ 0 ];
			step.b = numbers [ 1 ];
			step.c = numbers [ 2 ];
			step.d = numbers [ 3 ];
			step.x = numbers [ 4 ];
			step.y = numbers [ 5 ];
		} else if ( base::equal ( name, "translate" ) && count >= 1 ) {
			step = affine_move ( numbers [ 0 ], count > 1 ? numbers [ 1 ] : 0.0f );
		} else if ( base::equal ( name, "scale" ) && count >= 1 ) {
			step = affine_scale ( numbers [ 0 ], count > 1 ? numbers [ 1 ] : numbers [ 0 ] );
		} else if ( base::equal ( name, "rotate" ) && count >= 1 ) {
			step = affine_turn ( numbers [ 0 ] );

			if ( count >= 3 )
				step = affine_join ( affine_move ( numbers [ 1 ], numbers [ 2 ] ), affine_join ( step, affine_move ( -numbers [ 1 ], -numbers [ 2 ] ) ) );
		} else if ( base::equal ( name, "skewX" ) && count >= 1 ) {
			step.c = base::sine ( numbers [ 0 ] * base::pi / 180.0f ) / base::cosine ( numbers [ 0 ] * base::pi / 180.0f );
		} else if ( base::equal ( name, "skewY" ) && count >= 1 ) {
			step.b = base::sine ( numbers [ 0 ] * base::pi / 180.0f ) / base::cosine ( numbers [ 0 ] * base::pi / 180.0f );
		}

		out = affine_join ( out, step );
	}
}

void draw::svg_arc ( outline& out, float x0, float y0, float rx, float ry, float turn, bool large, bool sweep, float x1, float y1 ) {
	rx = base::absolute ( rx );
	ry = base::absolute ( ry );

	if ( rx < 1.0e-6f || ry < 1.0e-6f || ( x0 == x1 && y0 == y1 ) ) {
		outline_point ( out, x1, y1 );

		return;
	}

	float angle = turn * base::pi / 180.0f;
	float c = base::cosine ( angle );
	float s = base::sine ( angle );
	float dx = ( x0 - x1 ) * 0.5f;
	float dy = ( y0 - y1 ) * 0.5f;
	float px = c * dx + s * dy;
	float py = -s * dx + c * dy;
	float stretch = px * px / ( rx * rx ) + py * py / ( ry * ry );

	if ( stretch > 1.0f ) {
		rx *= base::root ( stretch );
		ry *= base::root ( stretch );
	}

	float top = rx * rx * ry * ry - rx * rx * py * py - ry * ry * px * px;
	float bottom = rx * rx * py * py + ry * ry * px * px;
	float factor = bottom > 0.0f ? base::root ( base::most ( 0.0f, top / bottom ) ) : 0.0f;

	if ( large == sweep )
		factor = -factor;

	float cpx = factor * rx * py / ry;
	float cpy = -factor * ry * px / rx;
	float cx = c * cpx - s * cpy + ( x0 + x1 ) * 0.5f;
	float cy = s * cpx + c * cpy + ( y0 + y1 ) * 0.5f;
	float start = base::angle_of ( ( py - cpy ) / ry, ( px - cpx ) / rx );
	float sweep_angle = base::angle_of ( ( -py - cpy ) / ry, ( -px - cpx ) / rx ) - start;

	if ( !sweep && sweep_angle > 0.0f )
		sweep_angle -= 2.0f * base::pi;
	else if ( sweep && sweep_angle < 0.0f )
		sweep_angle += 2.0f * base::pi;

	int32_t pieces = base::clamp ( static_cast < int32_t > ( base::ceil ( base::absolute ( sweep_angle ) / ( base::pi * 0.5f ) - 0.001f ) ), 1, 4 );
	float each = sweep_angle / static_cast < float > ( pieces );
	float pull = 4.0f / 3.0f * base::sine ( each * 0.25f ) / base::cosine ( each * 0.25f );

	for ( int32_t i = 0; i < pieces; i++ ) {
		float a1 = start + each * static_cast < float > ( i );
		float a2 = a1 + each;
		float ux1 = base::cosine ( a1 ) - pull * base::sine ( a1 );
		float uy1 = base::sine ( a1 ) + pull * base::cosine ( a1 );
		float ux2 = base::cosine ( a2 ) + pull * base::sine ( a2 );
		float uy2 = base::sine ( a2 ) - pull * base::cosine ( a2 );
		float ux3 = base::cosine ( a2 );
		float uy3 = base::sine ( a2 );
		float end_x = i + 1 == pieces ? x1 : cx + c * rx * ux3 - s * ry * uy3;
		float end_y = i + 1 == pieces ? y1 : cy + s * rx * ux3 + c * ry * uy3;

		outline_cubic ( out, cx + c * rx * ux1 - s * ry * uy1, cy + s * rx * ux1 + c * ry * uy1, cx + c * rx * ux2 - s * ry * uy2, cy + s * rx * ux2 + c * ry * uy2, end_x, end_y );
	}
}

void draw::svg_path ( const char* value, outline& out ) {
	const char* at = value;
	char command = 0;
	float x = 0.0f;
	float y = 0.0f;
	float start_x = 0.0f;
	float start_y = 0.0f;
	float bend_x = 0.0f;
	float bend_y = 0.0f;
	char last = 0;
	bool drawing = false;

	for ( ; ; ) {
		while ( svg_blank ( *at ) || *at == ',' )
			at++;

		if ( !*at )
			break;

		if ( ( *at >= 'a' && *at <= 'z' ) || ( *at >= 'A' && *at <= 'Z' ) ) {
			command = *at++;

			if ( command == 'z' || command == 'Z' ) {
				if ( drawing )
					outline_close ( out );

				drawing = false;
				x = start_x;
				y = start_y;
				last = 'z';

				continue;
			}
		} else if ( !command ) {
			break;
		}

		bool relative = command >= 'a' && command <= 'z';
		char upper = base::upper ( command );
		float base_x = relative ? x : 0.0f;
		float base_y = relative ? y : 0.0f;
		float n [ 6 ] = { };
		int32_t wanted = upper == 'M' || upper == 'L' || upper == 'T' ? 2 : upper == 'H' || upper == 'V' ? 1 : upper == 'S' || upper == 'Q' ? 4 : upper == 'C' ? 6 : upper == 'A' ? 7 : 0;
		bool large = false;
		bool sweep = false;
		bool fine = wanted > 0;

		for ( int32_t i = 0; fine && i < wanted && upper != 'A'; i++ )
			fine = svg_number ( at, n [ i ] );

		if ( fine && upper == 'A' )
			fine = svg_number ( at, n [ 0 ] ) && svg_number ( at, n [ 1 ] ) && svg_number ( at, n [ 2 ] ) && svg_flag ( at, large ) && svg_flag ( at, sweep ) && svg_number ( at, n [ 3 ] ) && svg_number ( at, n [ 4 ] );

		if ( !fine )
			break;

		if ( upper == 'M' ) {
			if ( drawing )
				outline_end ( out, true );

			x = base_x + n [ 0 ];
			y = base_y + n [ 1 ];
			start_x = x;
			start_y = y;
			outline_point ( out, x, y );
			drawing = true;
			command = relative ? 'l' : 'L';
			last = 'M';

			continue;
		}

		if ( !drawing ) {
			outline_point ( out, x, y );
			drawing = true;
		}

		bool smooth_cubic = last == 'C' || last == 'S';
		bool smooth_quad = last == 'Q' || last == 'T';

		if ( upper == 'L' ) {
			x = base_x + n [ 0 ];
			y = base_y + n [ 1 ];
			outline_point ( out, x, y );
		} else if ( upper == 'H' ) {
			x = base_x + n [ 0 ];
			outline_point ( out, x, y );
		} else if ( upper == 'V' ) {
			y = base_y + n [ 0 ];
			outline_point ( out, x, y );
		} else if ( upper == 'C' ) {
			bend_x = base_x + n [ 2 ];
			bend_y = base_y + n [ 3 ];
			outline_cubic ( out, base_x + n [ 0 ], base_y + n [ 1 ], bend_x, bend_y, base_x + n [ 4 ], base_y + n [ 5 ] );
			x = base_x + n [ 4 ];
			y = base_y + n [ 5 ];
		} else if ( upper == 'S' ) {
			float first_x = smooth_cubic ? 2.0f * x - bend_x : x;
			float first_y = smooth_cubic ? 2.0f * y - bend_y : y;

			bend_x = base_x + n [ 0 ];
			bend_y = base_y + n [ 1 ];
			outline_cubic ( out, first_x, first_y, bend_x, bend_y, base_x + n [ 2 ], base_y + n [ 3 ] );
			x = base_x + n [ 2 ];
			y = base_y + n [ 3 ];
		} else if ( upper == 'Q' ) {
			bend_x = base_x + n [ 0 ];
			bend_y = base_y + n [ 1 ];
			outline_quad ( out, bend_x, bend_y, base_x + n [ 2 ], base_y + n [ 3 ] );
			x = base_x + n [ 2 ];
			y = base_y + n [ 3 ];
		} else if ( upper == 'T' ) {
			bend_x = smooth_quad ? 2.0f * x - bend_x : x;
			bend_y = smooth_quad ? 2.0f * y - bend_y : y;
			outline_quad ( out, bend_x, bend_y, base_x + n [ 0 ], base_y + n [ 1 ] );
			x = base_x + n [ 0 ];
			y = base_y + n [ 1 ];
		} else if ( upper == 'A' ) {
			svg_arc ( out, x, y, n [ 0 ], n [ 1 ], n [ 2 ], large, sweep, base_x + n [ 3 ], base_y + n [ 4 ] );
			x = base_x + n [ 3 ];
			y = base_y + n [ 4 ];
		}

		last = upper;
	}

	if ( drawing )
		outline_end ( out, true );
}

void draw::svg_points ( const char* value, bool closed, outline& out ) {
	const char* at = value;
	float x = 0.0f;
	float y = 0.0f;
	int32_t count = 0;

	while ( svg_number ( at, x ) && svg_number ( at, y ) ) {
		outline_point ( out, x, y );
		count++;
	}

	if ( count > 0 )
		outline_end ( out, !closed );
}

void draw::svg_property ( svg_state& state, const char* name, const char* value ) {
	const char* at = value;
	float number = 0.0f;

	if ( base::equal ( name, "fill" ) || base::equal ( name, "stroke" ) ) {
		svg_paint& paint = base::equal ( name, "fill" ) ? state.fill : state.stroke;

		paint.link [ 0 ] = 0;

		if ( base::starts ( base::skip_blank ( value ), "url(" ) ) {
			svg_link ( value, paint.link );
			paint.on = paint.link [ 0 ] != 0;
		} else {
			svg_color ( value, paint );
		}
	} else if ( base::equal ( name, "fill-rule" ) ) {
		state.even_fill = base::starts ( base::skip_blank ( value ), "evenodd" );
	} else if ( base::equal ( name, "clip-rule" ) ) {
		state.even_clip = base::starts ( base::skip_blank ( value ), "evenodd" );
	} else if ( base::equal ( name, "clip-path" ) ) {
		svg_link ( value, state.clip_link );
	} else if ( base::equal ( name, "stroke-dasharray" ) ) {
		state.dash_count = 0;

		while ( state.dash_count < svg_dash_room / 2 && svg_number ( at, number ) )
			state.dashes [ state.dash_count++ ] = base::most ( number, 0.0f );

		for ( int32_t i = 0; i < state.dash_count && state.dash_count % 2 == 1 && state.dash_count * 2 <= svg_dash_room; i++ )
			state.dashes [ state.dash_count + i ] = state.dashes [ i ];

		if ( state.dash_count % 2 == 1 )
			state.dash_count *= 2;
	} else if ( base::equal ( name, "stroke-dashoffset" ) && svg_number ( at, number ) ) {
		state.dash_offset = number;
	} else if ( base::equal ( name, "font-size" ) && svg_number ( at, number ) ) {
		state.font_size = base::clamp ( number, 0.0f, 4096.0f );
	} else if ( base::equal ( name, "font-family" ) ) {
		svg_copy_name ( value, state.font_family );
	} else if ( base::equal ( name, "font-weight" ) ) {
		const char* weight = base::skip_blank ( value );

		state.bold = base::starts ( weight, "bold" ) || ( svg_number ( at, number ) && number >= 600.0f );
	} else if ( base::equal ( name, "text-anchor" ) ) {
		const char* anchor = base::skip_blank ( value );

		state.anchor = base::starts ( anchor, "middle" ) ? 1 : base::starts ( anchor, "end" ) ? 2 : 0;
	} else if ( base::equal ( name, "stroke-width" ) && svg_number ( at, number ) ) {
		state.stroke_width = base::most ( number, 0.0f );
	} else if ( base::equal ( name, "opacity" ) && svg_number ( at, number ) ) {
		state.opacity *= base::clamp ( *at == '%' ? number / 100.0f : number, 0.0f, 1.0f );
	} else if ( base::equal ( name, "fill-opacity" ) && svg_number ( at, number ) ) {
		state.fill_opacity = base::clamp ( *at == '%' ? number / 100.0f : number, 0.0f, 1.0f );
	} else if ( base::equal ( name, "stroke-opacity" ) && svg_number ( at, number ) ) {
		state.stroke_opacity = base::clamp ( *at == '%' ? number / 100.0f : number, 0.0f, 1.0f );
	} else if ( base::equal ( name, "display" ) || base::equal ( name, "visibility" ) ) {
		state.hidden = base::starts ( base::skip_blank ( value ), "none" ) || base::starts ( base::skip_blank ( value ), "hidden" );
	}
}

void draw::svg_style ( svg_state& state, const char* value ) {
	const char* at = value;

	while ( *at ) {
		char name [ 32 ] = { };
		char held [ 128 ] = { };
		int32_t used = 0;

		at = base::skip_blank ( at );

		while ( *at && *at != ':' && *at != ';' ) {
			if ( used < 31 && !svg_blank ( *at ) )
				name [ used++ ] = *at;

			at++;
		}

		used = 0;

		if ( *at == ':' )
			at++;

		while ( *at && *at != ';' ) {
			if ( used < 127 )
				held [ used++ ] = *at;

			at++;
		}

		if ( *at == ';' )
			at++;

		if ( name [ 0 ] )
			svg_property ( state, name, held );
	}
}

const char* draw::svg_find ( const svg_reader& from, const char* name ) {
	for ( const svg_attribute& each : from.attributes )
		if ( base::equal ( each.name, name ) )
			return each.value;

	return nullptr;
}

float draw::svg_length ( const svg_reader& from, const char* name, float otherwise ) {
	const char* value = svg_find ( from, name );
	float number = 0.0f;

	return value && svg_number ( value, number ) ? number : otherwise;
}

void draw::svg_link ( const char* value, char* out ) {
	const char* at = base::skip_blank ( value );
	int32_t used = 0;

	out [ 0 ] = 0;

	if ( base::starts ( at, "url(" ) )
		at += 4;

	while ( *at == ' ' || *at == '\'' || *at == '"' || *at == '#' )
		at++;

	while ( *at && *at != ')' && *at != '\'' && *at != '"' && !svg_blank ( *at ) && used < svg_name_room - 1 )
		out [ used++ ] = *at++;

	out [ used ] = 0;
}

void draw::svg_copy_name ( const char* value, char* out ) {
	const char* at = base::skip_blank ( value );
	int32_t used = 0;

	while ( *at == '\'' || *at == '"' )
		at++;

	while ( *at && *at != ',' && *at != '\'' && *at != '"' && used < svg_name_room - 1 )
		out [ used++ ] = *at++;

	while ( used > 0 && svg_blank ( out [ used - 1 ] ) )
		used--;

	out [ used ] = 0;
}

bool draw::svg_outline ( const svg_reader& from, const char* tag, outline& shape ) {
	const char* value = nullptr;

	if ( base::equal ( tag, "rect" ) ) {
		float rx = svg_length ( from, "rx", svg_length ( from, "ry", 0.0f ) );
		float width = svg_length ( from, "width", 0.0f );
		float height = svg_length ( from, "height", 0.0f );

		if ( width > 0.0f && height > 0.0f )
			outline_rect ( shape, svg_length ( from, "x", 0.0f ), svg_length ( from, "y", 0.0f ), width, height, base::least ( rx, base::least ( width, height ) * 0.5f ) );
	} else if ( base::equal ( tag, "circle" ) ) {
		float r = svg_length ( from, "r", 0.0f );

		if ( r > 0.0f )
			outline_ellipse ( shape, svg_length ( from, "cx", 0.0f ), svg_length ( from, "cy", 0.0f ), r, r );
	} else if ( base::equal ( tag, "ellipse" ) ) {
		float rx = svg_length ( from, "rx", 0.0f );
		float ry = svg_length ( from, "ry", 0.0f );

		if ( rx > 0.0f && ry > 0.0f )
			outline_ellipse ( shape, svg_length ( from, "cx", 0.0f ), svg_length ( from, "cy", 0.0f ), rx, ry );
	} else if ( base::equal ( tag, "line" ) ) {
		outline_point ( shape, svg_length ( from, "x1", 0.0f ), svg_length ( from, "y1", 0.0f ) );
		outline_point ( shape, svg_length ( from, "x2", 0.0f ), svg_length ( from, "y2", 0.0f ) );
		outline_end ( shape, true );
	} else if ( base::equal ( tag, "polyline" ) || base::equal ( tag, "polygon" ) ) {
		if ( ( value = svg_find ( from, "points" ) ) )
			svg_points ( value, base::equal ( tag, "polygon" ), shape );
	} else if ( base::equal ( tag, "path" ) ) {
		if ( ( value = svg_find ( from, "d" ) ) )
			svg_path ( value, shape );
	} else {
		return false;
	}

	return !shape.xs.empty ( );
}

void draw::svg_bounds ( const outline& shape, float* box ) {
	float low_x = 1.0e30f;
	float low_y = 1.0e30f;
	float high_x = -1.0e30f;
	float high_y = -1.0e30f;

	for ( int32_t i = 0; i < shape.xs.count ( ); i++ ) {
		low_x = base::least ( low_x, shape.xs [ i ] );
		low_y = base::least ( low_y, shape.ys [ i ] );
		high_x = base::most ( high_x, shape.xs [ i ] );
		high_y = base::most ( high_y, shape.ys [ i ] );
	}

	box [ 0 ] = shape.xs.empty ( ) ? 0.0f : low_x;
	box [ 1 ] = shape.xs.empty ( ) ? 0.0f : low_y;
	box [ 2 ] = shape.xs.empty ( ) ? 0.0f : high_x - low_x;
	box [ 3 ] = shape.xs.empty ( ) ? 0.0f : high_y - low_y;
}

void draw::svg_stop_read ( const svg_reader& from, svg_gradient& into ) {
	svg_stop& made = into.stops.emplace ( );
	svg_paint color;
	float opacity = 1.0f;

	color.on = true;

	for ( const svg_attribute& each : from.attributes ) {
		const char* at = each.value;
		float number = 0.0f;

		if ( base::equal ( each.name, "offset" ) && svg_number ( at, number ) )
			made.offset = base::clamp ( *at == '%' ? number / 100.0f : number, 0.0f, 1.0f );

		if ( base::equal ( each.name, "stop-color" ) )
			svg_color ( each.value, color );

		if ( base::equal ( each.name, "stop-opacity" ) && svg_number ( at, number ) )
			opacity = base::clamp ( number, 0.0f, 1.0f );

		if ( !base::equal ( each.name, "style" ) )
			continue;

		const char* scan = each.value;

		while ( *scan ) {
			char name [ 32 ] = { };
			char held [ 128 ] = { };
			int32_t used = 0;

			scan = base::skip_blank ( scan );

			while ( *scan && *scan != ':' && *scan != ';' ) {
				if ( used < 31 && !svg_blank ( *scan ) )
					name [ used++ ] = *scan;

				scan++;
			}

			used = 0;
			scan += *scan == ':' ? 1 : 0;

			while ( *scan && *scan != ';' ) {
				if ( used < 127 )
					held [ used++ ] = *scan;

				scan++;
			}

			scan += *scan == ';' ? 1 : 0;

			const char* value = held;

			if ( base::equal ( name, "stop-color" ) )
				svg_color ( held, color );

			if ( base::equal ( name, "stop-opacity" ) && svg_number ( value, number ) )
				opacity = base::clamp ( number, 0.0f, 1.0f );
		}
	}

	if ( into.stops.count ( ) > 1 )
		made.offset = base::most ( made.offset, into.stops [ into.stops.count ( ) - 2 ].offset );

	for ( int32_t c = 0; c < 4; c++ )
		made.rgba [ c ] = color.rgba [ c ];

	made.rgba [ 3 ] *= opacity;
}

void draw::svg_gradient_read ( const svg_reader& from, bool radial, svg_gradient& into ) {
	float* const slots [ 9 ] = { &into.x1, &into.y1, &into.x2, &into.y2, &into.cx, &into.cy, &into.r, &into.fx, &into.fy };
	const char* const names [ 9 ] = { "x1", "y1", "x2", "y2", "cx", "cy", "r", "fx", "fy" };

	into.radial = radial;

	for ( const svg_attribute& each : from.attributes ) {
		const char* at = each.value;
		float number = 0.0f;

		if ( base::equal ( each.name, "id" ) )
			svg_copy_name ( each.value, into.id );

		if ( base::equal ( each.name, "href" ) )
			svg_link ( each.value, into.link );

		if ( base::equal ( each.name, "gradientUnits" ) )
			into.user = base::starts ( base::skip_blank ( each.value ), "userSpaceOnUse" );

		if ( base::equal ( each.name, "gradientTransform" ) )
			svg_transform ( each.value, into.shift );

		if ( base::equal ( each.name, "spreadMethod" ) )
			into.spread = base::starts ( base::skip_blank ( each.value ), "reflect" ) ? 1 : base::starts ( base::skip_blank ( each.value ), "repeat" ) ? 2 : 0;

		for ( int32_t k = 0; k < 9; k++ )
			if ( base::equal ( each.name, names [ k ] ) && svg_number ( at, number ) )
				*slots [ k ] = *at == '%' ? number / 100.0f : number;
	}
}

void draw::svg_collect ( const uint8_t* data, int64_t size, svg_reader& into ) {
	svg_reader scan;
	const char* name = nullptr;
	bool closing = false;
	bool empty = false;
	int32_t gradient = -1;
	int32_t clip = -1;

	scan.text.resize ( static_cast < int32_t > ( size ) + 1 );

	for ( int64_t i = 0; i < size; i++ )
		scan.text [ static_cast < int32_t > ( i ) ] = data [ i ] ? static_cast < char > ( data [ i ] ) : ' ';

	scan.text.back ( ) = 0;

	while ( svg_tag ( scan, name, closing, empty ) ) {
		bool linear = base::equal ( name, "linearGradient" );
		bool radial = base::equal ( name, "radialGradient" );

		if ( closing ) {
			gradient = linear || radial ? -1 : gradient;
			clip = base::equal ( name, "clipPath" ) ? -1 : clip;

			continue;
		}

		if ( ( linear || radial ) && into.gradients.count ( ) < 1024 ) {
			svg_gradient_read ( scan, radial, into.gradients.emplace ( ) );
			gradient = empty ? -1 : into.gradients.count ( ) - 1;

			continue;
		}

		if ( base::equal ( name, "stop" ) && gradient >= 0 && into.gradients [ gradient ].stops.count ( ) < 256 ) {
			svg_stop_read ( scan, into.gradients [ gradient ] );

			continue;
		}

		if ( base::equal ( name, "clipPath" ) && into.clips.count ( ) < 1024 ) {
			svg_clip& made = into.clips.emplace ( );
			const char* id = svg_find ( scan, "id" );
			const char* units = svg_find ( scan, "clipPathUnits" );

			if ( id )
				svg_copy_name ( id, made.id );

			made.box = units && base::starts ( base::skip_blank ( units ), "objectBoundingBox" );
			clip = empty ? -1 : into.clips.count ( ) - 1;

			continue;
		}

		if ( clip < 0 )
			continue;

		outline shape;
		const char* value = nullptr;

		if ( !svg_outline ( scan, name, shape ) )
			continue;

		if ( ( value = svg_find ( scan, "transform" ) ) ) {
			affine moved;

			svg_transform ( value, moved );
			outline_place ( shape, moved );
		}

		if ( ( value = svg_find ( scan, "clip-rule" ) ) )
			into.clips [ clip ].even = base::starts ( base::skip_blank ( value ), "evenodd" );

		outline_join ( into.clips [ clip ].shape, shape );
	}
}

int32_t draw::svg_gradient_find ( const svg_reader& from, const char* id ) {
	for ( int32_t i = 0; i < from.gradients.count ( ) && id [ 0 ]; i++ )
		if ( base::equal ( from.gradients [ i ].id, id ) )
			return i;

	return -1;
}

void draw::svg_gradient_color ( const svg_gradient& gradient, const base::list < svg_stop >& stops, float t, float* rgba ) {
	if ( gradient.spread == 1 ) {
		t = base::absolute ( t );
		t -= 2.0f * base::floor ( t * 0.5f );
		t = t > 1.0f ? 2.0f - t : t;
	} else if ( gradient.spread == 2 ) {
		t -= base::floor ( t );
	}

	t = base::clamp ( t, 0.0f, 1.0f );

	if ( stops.empty ( ) ) {
		rgba [ 3 ] = 0.0f;

		return;
	}

	if ( t <= stops [ 0 ].offset || stops.count ( ) == 1 ) {
		for ( int32_t c = 0; c < 4; c++ )
			rgba [ c ] = stops [ 0 ].rgba [ c ];

		return;
	}

	for ( int32_t i = 1; i < stops.count ( ); i++ ) {
		if ( t > stops [ i ].offset && i + 1 < stops.count ( ) )
			continue;

		float span = stops [ i ].offset - stops [ i - 1 ].offset;
		float along = span > 0.00001f ? base::clamp ( ( t - stops [ i - 1 ].offset ) / span, 0.0f, 1.0f ) : 1.0f;

		for ( int32_t c = 0; c < 4; c++ )
			rgba [ c ] = base::mix ( stops [ i - 1 ].rgba [ c ], stops [ i ].rgba [ c ], along );

		return;
	}
}

void draw::svg_gradient_cover ( const svg_reader& from, const svg_gradient& gradient, const affine& place, const float* box, const cover& covered, float opacity, const base::list < float >* mask, canvas& out ) {
	const base::list < svg_stop >* stops = &gradient.stops;
	affine space = gradient.shift;
	affine inverse;

	if ( stops->empty ( ) ) {
		int32_t linked = svg_gradient_find ( from, gradient.link );

		if ( linked >= 0 )
			stops = &from.gradients [ linked ].stops;
	}

	if ( !gradient.user )
		space = affine_join ( affine_join ( affine_move ( box [ 0 ], box [ 1 ] ), affine_scale ( base::most ( box [ 2 ], 0.0001f ), base::most ( box [ 3 ], 0.0001f ) ) ), space );

	if ( !affine_invert ( affine_join ( place, space ), inverse ) )
		return;

	float focus_x = gradient.fx < -1.0e29f ? gradient.cx : gradient.fx;
	float focus_y = gradient.fy < -1.0e29f ? gradient.cy : gradient.fy;

	for ( int32_t y = 0; y < covered.height; y++ ) {
		for ( int32_t x = 0; x < covered.width; x++ ) {
			float amount = covered.alpha [ y * covered.width + x ];
			int32_t px = covered.x + x;
			int32_t py = covered.y + y;

			if ( mask )
				amount *= ( *mask ) [ py * out.width + px ];

			if ( amount <= 0.0f )
				continue;

			float gx = 0.0f;
			float gy = 0.0f;
			float t = 0.0f;
			float encoded [ 4 ];
			float linear [ 3 ];

			affine_apply ( inverse, static_cast < float > ( px ) + 0.5f, static_cast < float > ( py ) + 0.5f, gx, gy );

			if ( gradient.radial ) {
				float cd_x = gradient.cx - focus_x;
				float cd_y = gradient.cy - focus_y;
				float pd_x = gx - focus_x;
				float pd_y = gy - focus_y;
				float a = cd_x * cd_x + cd_y * cd_y - gradient.r * gradient.r;
				float b = pd_x * cd_x + pd_y * cd_y;
				float c = pd_x * pd_x + pd_y * pd_y;

				if ( base::absolute ( a ) < 0.000001f )
					t = b != 0.0f ? c / ( 2.0f * b ) : 0.0f;
				else
					t = ( b - base::root ( base::most ( b * b - a * c, 0.0f ) ) ) / a;
			} else {
				float dx = gradient.x2 - gradient.x1;
				float dy = gradient.y2 - gradient.y1;
				float length = dx * dx + dy * dy;

				t = length > 0.0000001f ? ( ( gx - gradient.x1 ) * dx + ( gy - gradient.y1 ) * dy ) / length : 0.0f;
			}

			svg_gradient_color ( gradient, *stops, t, encoded );
			working_color ( encoded, linear );
			blend_over ( out.rgba.data ( ) + ( py * out.width + px ) * 4, linear, base::clamp ( amount * encoded [ 3 ] * opacity, 0.0f, 1.0f ), blend_mode::NORMAL, static_cast < uint32_t > ( px ), static_cast < uint32_t > ( py ), 0 );
		}
	}
}

void draw::svg_mask_cover ( const base::list < float >* mask, int32_t width, cover& covered ) {
	if ( !mask )
		return;

	for ( int32_t y = 0; y < covered.height; y++ )
		for ( int32_t x = 0; x < covered.width; x++ )
			covered.alpha [ y * covered.width + x ] *= ( *mask ) [ ( covered.y + y ) * width + covered.x + x ];
}

void draw::svg_clip_make ( svg_reader& from, svg_state& state, const float* box, int32_t width, int32_t height ) {
	const svg_clip* found = nullptr;
	outline shape;
	cover covered;

	for ( const svg_clip& each : from.clips )
		if ( state.clip_link [ 0 ] && base::equal ( each.id, state.clip_link ) )
			found = &each;

	state.clip_link [ 0 ] = 0;

	if ( !found || from.masks.count ( ) >= 4096 )
		return;

	shape = found->shape;

	if ( found->box )
		outline_place ( shape, affine_join ( affine_move ( box [ 0 ], box [ 1 ] ), affine_scale ( box [ 2 ], box [ 3 ] ) ) );

	outline_place ( shape, state.place );
	outline_cover ( shape, width, height, covered, found->even || state.even_clip );

	base::list < float >& made = from.masks.emplace ( );

	made.resize ( width * height );

	for ( int32_t y = 0; y < covered.height; y++ )
		for ( int32_t x = 0; x < covered.width; x++ )
			made [ ( covered.y + y ) * width + covered.x + x ] = covered.alpha [ y * covered.width + x ];

	if ( state.clip >= 0 )
		for ( int32_t i = 0; i < width * height; i++ )
			made [ i ] *= from.masks [ state.clip ] [ i ];

	state.clip = from.masks.count ( ) - 1;
}

void draw::svg_fill_paint ( const svg_reader& from, const svg_state& state, const svg_paint& paint, const outline& placed, const float* box, float opacity, bool even, bool joined, canvas& out ) {
	cover covered;
	const base::list < float >* mask = state.clip >= 0 ? &from.masks [ state.clip ] : nullptr;

	if ( joined )
		outline_cover_union ( placed, out.width, out.height, covered );
	else
		outline_cover ( placed, out.width, out.height, covered, even );

	if ( paint.link [ 0 ] ) {
		int32_t found = svg_gradient_find ( from, paint.link );

		if ( found >= 0 )
			svg_gradient_cover ( from, from.gradients [ found ], state.place, box, covered, opacity, mask, out );

		return;
	}

	svg_mask_cover ( mask, out.width, covered );
	canvas_cover ( out, covered, paint.rgba, opacity, blend_mode::NORMAL, 0 );
}

void draw::svg_paint_shape ( const svg_reader& from, const svg_state& state, const outline& shape, canvas& out ) {
	outline placed;
	outline dashed;
	float box [ 4 ];

	if ( state.hidden || shape.xs.empty ( ) )
		return;

	svg_bounds ( shape, box );

	if ( state.fill.on && state.fill_opacity * state.opacity > 0.0f ) {
		placed = shape;
		outline_place ( placed, state.place );
		svg_fill_paint ( from, state, state.fill, placed, box, state.fill_opacity * state.opacity, state.even_fill, false, out );
	}

	if ( state.stroke.on && state.stroke_width > 0.0f && state.stroke_opacity * state.opacity > 0.0f ) {
		outline_clear ( placed );

		if ( state.dash_count > 0 ) {
			outline_dash ( shape, state.dashes, state.dash_count, state.dash_offset, dashed );
			outline_stroke ( dashed, state.stroke_width, placed );
		} else {
			outline_stroke ( shape, state.stroke_width, placed );
		}

		outline_place ( placed, state.place );
		svg_fill_paint ( from, state, state.stroke, placed, box, state.stroke_opacity * state.opacity, false, true, out );
	}
}

int32_t draw::svg_entity ( const char* at, uint32_t& code ) {
	const char* const names [ 5 ] = { "&amp;", "&lt;", "&gt;", "&quot;", "&apos;" };
	const uint32_t codes [ 5 ] = { '&', '<', '>', '"', '\'' };

	for ( int32_t i = 0; i < 5; i++ ) {
		if ( !base::starts ( at, names [ i ] ) )
			continue;

		code = codes [ i ];

		return base::length ( names [ i ] );
	}

	if ( at [ 1 ] != '#' )
		return 0;

	bool hex = at [ 2 ] == 'x' || at [ 2 ] == 'X';
	int32_t read = hex ? 3 : 2;
	uint32_t value = 0;

	while ( at [ read ] && at [ read ] != ';' && read < 12 ) {
		char letter = base::lower ( at [ read ] );
		uint32_t digit = letter >= '0' && letter <= '9' ? static_cast < uint32_t > ( letter - '0' ) : hex && letter >= 'a' && letter <= 'f' ? static_cast < uint32_t > ( letter - 'a' + 10 ) : 99u;

		if ( digit > ( hex ? 15u : 9u ) )
			return 0;

		value = value * ( hex ? 16u : 10u ) + digit;
		read++;
	}

	if ( at [ read ] != ';' )
		return 0;

	code = value;

	return read + 1;
}

void draw::svg_text_run ( const svg_state& state, const char* words, int32_t size, float x, float y, outline& out, float& advance ) {
	const media::font_face* face = state.font_family [ 0 ] ? media::library_face ( state.font_family, state.bold ? "Bold" : "Regular" ) : nullptr;
	base::list < media::font_point > points;
	int32_t previous = -1;
	int32_t at = 0;

	advance = 0.0f;

	if ( !face && type_load ( ) )
		face = state.bold && type_shared.faces [ 1 ].ready ? &type_shared.faces [ 1 ] : &type_shared.faces [ 0 ];

	if ( !face || face->units <= 0 )
		return;

	float scale = state.font_size / static_cast < float > ( face->units );

	while ( at < size ) {
		uint32_t code = 0;
		int32_t ring = 0;

		at += base::next_code ( words + at, code );

		int32_t glyph = media::font_glyph ( *face, code );

		if ( previous >= 0 )
			advance += media::font_kern ( *face, previous, glyph ) * scale;

		previous = glyph;
		points.clear ( );

		if ( media::font_outline ( *face, glyph, points ) ) {
			for ( int32_t i = 0; i < points.count ( ); i++ ) {
				if ( !points [ i ].last )
					continue;

				outline_font_ring ( points.data ( ) + ring, i + 1 - ring, scale, x + advance, y, out );
				ring = i + 1;
			}
		}

		advance += media::font_advance ( *face, glyph ) * scale;
	}
}

void draw::svg_text ( svg_reader& from, svg_state state, canvas& out ) {
	base::list < svg_state > saved;
	base::list < svg_state > looks;
	base::list < outline > shapes;
	base::writer words;
	float pen_x = svg_length ( from, "x", 0.0f );
	float pen_y = svg_length ( from, "y", 0.0f );
	float chunk_x = pen_x;
	int32_t anchor = state.anchor;

	state.fill.on = state.fill.on || state.fill.link [ 0 ];
	const char* name = nullptr;
	bool closing = false;
	bool empty = false;
	bool spaced = true;
	char* text = from.text.data ( );
	int32_t size = from.text.count ( ) - 1;

	for ( ; ; ) {
		while ( from.at < size && text [ from.at ] != '<' ) {
			uint32_t code = static_cast < uint8_t > ( text [ from.at ] );
			int32_t used = text [ from.at ] == '&' ? svg_entity ( text + from.at, code ) : 0;

			from.at += used > 0 ? used : 1;

			if ( code == '\n' || code == '\r' || code == '\t' )
				code = ' ';

			if ( code == ' ' && spaced )
				continue;

			spaced = code == ' ';

			if ( code < 0x80 || used == 0 ) {
				words.letter ( static_cast < char > ( code ) );

				continue;
			}

			if ( code < 0x800 ) {
				words.letter ( static_cast < char > ( 0xC0 | ( code >> 6 ) ) );
			} else {
				words.letter ( static_cast < char > ( 0xE0 | ( code >> 12 ) ) );
				words.letter ( static_cast < char > ( 0x80 | ( ( code >> 6 ) & 0x3F ) ) );
			}

			words.letter ( static_cast < char > ( 0x80 | ( code & 0x3F ) ) );
		}

		float advance = 0.0f;
		int32_t length = words.size ( );

		while ( length > 0 && words.get ( ) [ length - 1 ] == ' ' && from.at < size && text [ from.at + 1 ] == '/' )
			length--;

		if ( length > 0 ) {
			outline& shape = shapes.emplace ( );

			svg_text_run ( state, words.get ( ), length, pen_x, pen_y, shape, advance );
			looks.push ( state );
			pen_x += advance;
		}

		words.clear ( );

		bool more = svg_tag ( from, name, closing, empty );
		bool moved = more && !closing && base::equal ( name, "tspan" ) && ( svg_find ( from, "x" ) || svg_find ( from, "y" ) );

		if ( !more || moved || ( closing && base::equal ( name, "text" ) ) ) {
			float shift = anchor == 1 ? -( pen_x - chunk_x ) * 0.5f : anchor == 2 ? -( pen_x - chunk_x ) : 0.0f;

			for ( int32_t i = 0; i < shapes.count ( ); i++ ) {
				outline_place ( shapes [ i ], affine_move ( shift, 0.0f ) );
				svg_paint_shape ( from, looks [ i ], shapes [ i ], out );
			}

			shapes.clear ( );
			looks.clear ( );
		}

		if ( !more || ( closing && base::equal ( name, "text" ) ) )
			return;

		if ( closing && base::equal ( name, "tspan" ) && !saved.empty ( ) ) {
			state = saved.back ( );
			saved.pop ( );

			continue;
		}

		if ( closing || !base::equal ( name, "tspan" ) )
			continue;

		const char* value = nullptr;

		if ( !empty )
			saved.push ( state );

		for ( const svg_attribute& each : from.attributes )
			if ( !base::equal ( each.name, "style" ) && !base::equal ( each.name, "x" ) && !base::equal ( each.name, "y" ) )
				svg_property ( state, each.name, each.value );

		if ( ( value = svg_find ( from, "style" ) ) )
			svg_style ( state, value );

		pen_x = svg_length ( from, "x", pen_x );
		pen_y = svg_length ( from, "y", pen_y );
		chunk_x = svg_find ( from, "x" ) ? pen_x : chunk_x;
		pen_x += svg_length ( from, "dx", 0.0f );
		pen_y += svg_length ( from, "dy", 0.0f );
	}
}

void draw::svg_shape ( svg_reader& from, const char* tag, canvas& out ) {
	svg_state state = from.states.back ( );
	outline shape;
	const char* value = nullptr;
	float box [ 4 ] = { };

	state.clip_link [ 0 ] = 0;

	for ( const svg_attribute& each : from.attributes )
		if ( !base::equal ( each.name, "style" ) && !base::equal ( each.name, "transform" ) )
			svg_property ( state, each.name, each.value );

	if ( ( value = svg_find ( from, "style" ) ) )
		svg_style ( state, value );

	if ( ( value = svg_find ( from, "transform" ) ) )
		svg_transform ( value, state.place );

	if ( base::equal ( tag, "g" ) || base::equal ( tag, "svg" ) || base::equal ( tag, "a" ) ) {
		svg_clip_make ( from, state, box, out.width, out.height );
		from.states.push ( state );

		return;
	}

	if ( base::equal ( tag, "text" ) ) {
		if ( from.last_empty )
			return;

		svg_clip_make ( from, state, box, out.width, out.height );
		svg_text ( from, state, out );

		return;
	}

	if ( !svg_outline ( from, tag, shape ) )
		return;

	if ( base::equal ( tag, "line" ) )
		state.fill.on = false;

	svg_bounds ( shape, box );
	svg_clip_make ( from, state, box, out.width, out.height );
	svg_paint_shape ( from, state, shape, out );
}

bool draw::svg_tag ( svg_reader& from, const char*& name, bool& closing, bool& empty ) {
	char* text = from.text.data ( );
	int32_t size = from.text.count ( ) - 1;

	from.attributes.clear ( );
	closing = false;
	empty = false;

	for ( ; ; ) {
		while ( from.at < size && text [ from.at ] != '<' )
			from.at++;

		if ( from.at >= size )
			return false;

		if ( base::starts ( text + from.at, "<!--" ) ) {
			int32_t found = base::find ( text + from.at + 4, "-->" );

			if ( found < 0 )
				return false;

			from.at += found + 7;

			continue;
		}

		if ( text [ from.at + 1 ] == '?' || text [ from.at + 1 ] == '!' ) {
			while ( from.at < size && text [ from.at ] != '>' )
				from.at++;

			continue;
		}

		break;
	}

	from.at++;

	if ( text [ from.at ] == '/' ) {
		closing = true;
		from.at++;
	}

	name = text + from.at;

	while ( from.at < size && !svg_blank ( text [ from.at ] ) && text [ from.at ] != '>' && text [ from.at ] != '/' )
		from.at++;

	for ( ; ; ) {
		while ( from.at < size && svg_blank ( text [ from.at ] ) )
			text [ from.at++ ] = 0;

		if ( from.at >= size )
			return false;

		if ( text [ from.at ] == '>' ) {
			text [ from.at++ ] = 0;
			from.last_empty = empty;

			return true;
		}

		if ( text [ from.at ] == '/' ) {
			text [ from.at++ ] = 0;
			empty = true;

			continue;
		}

		svg_attribute& made = from.attributes.emplace ( );

		made.name = text + from.at;

		while ( from.at < size && text [ from.at ] != '=' && !svg_blank ( text [ from.at ] ) && text [ from.at ] != '>' )
			from.at++;

		while ( from.at < size && ( svg_blank ( text [ from.at ] ) || text [ from.at ] == '=' ) )
			text [ from.at++ ] = 0;

		char quote = text [ from.at ];

		if ( quote != '"' && quote != '\'' ) {
			made.value = "";

			continue;
		}

		text [ from.at++ ] = 0;
		made.value = text + from.at;

		while ( from.at < size && text [ from.at ] != quote )
			from.at++;

		if ( from.at >= size )
			return false;

		text [ from.at++ ] = 0;

		const char* colon = made.name;

		for ( const char* scan = made.name; *scan; scan++ )
			if ( *scan == ':' )
				colon = scan + 1;

		made.name = colon;
	}
}

bool draw::svg_read ( const uint8_t* data, int64_t size, canvas& out ) {
	svg_reader from;
	const char* name = nullptr;
	bool closing = false;
	bool empty = false;
	bool started = false;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	if ( !svg_is ( data, size ) || size > 0x7FFFFFF0 )
		return false;

	from.text.resize ( static_cast < int32_t > ( size ) + 1 );

	for ( int64_t i = 0; i < size; i++ )
		from.text [ static_cast < int32_t > ( i ) ] = data [ i ] ? static_cast < char > ( data [ i ] ) : ' ';

	from.text.back ( ) = 0;
	svg_collect ( data, size, from );

	while ( svg_tag ( from, name, closing, empty ) ) {
		bool skipped_part = base::equal ( name, "defs" ) || base::equal ( name, "clipPath" ) || base::equal ( name, "mask" ) || base::equal ( name, "symbol" ) || base::equal ( name, "marker" ) || base::equal ( name, "pattern" ) || base::equal ( name, "style" ) || base::equal ( name, "linearGradient" ) || base::equal ( name, "radialGradient" ) || base::equal ( name, "title" ) || base::equal ( name, "desc" ) || base::equal ( name, "metadata" );
		bool group = base::equal ( name, "g" ) || base::equal ( name, "svg" ) || base::equal ( name, "a" );

		if ( from.skipping > 0 ) {
			if ( skipped_part && !empty )
				from.skipping += closing ? -1 : 1;

			continue;
		}

		if ( closing ) {
			if ( group && from.states.count ( ) > 1 )
				from.states.pop ( );

			if ( base::equal ( name, "svg" ) && from.states.count ( ) <= 1 )
				break;

			continue;
		}

		if ( skipped_part ) {
			if ( !empty )
				from.skipping = 1;

			continue;
		}

		if ( !started ) {
			if ( !base::equal ( name, "svg" ) )
				return false;

			float box [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
			const char* view = svg_find ( from, "viewBox" );
			int32_t numbers = 0;

			while ( view && numbers < 4 && svg_number ( view, box [ numbers ] ) )
				numbers++;

			bool boxed = numbers == 4 && box [ 2 ] > 0.0f && box [ 3 ] > 0.0f;
			float width = svg_length ( from, "width", boxed ? box [ 2 ] : 300.0f );
			float height = svg_length ( from, "height", boxed ? box [ 3 ] : 150.0f );
			const char* width_text = svg_find ( from, "width" );
			const char* height_text = svg_find ( from, "height" );

			if ( width_text && base::find ( width_text, "%" ) >= 0 )
				width = boxed ? box [ 2 ] : 300.0f;

			if ( height_text && base::find ( height_text, "%" ) >= 0 )
				height = boxed ? box [ 3 ] : 150.0f;

			int32_t wide = static_cast < int32_t > ( width + 0.5f );
			int32_t tall = static_cast < int32_t > ( height + 0.5f );

			if ( wide < 1 || tall < 1 || wide > svg_side_limit || tall > svg_side_limit )
				return false;

			canvas_size ( out, wide, tall );
			canvas_clear ( out, clear );

			svg_state root;

			root.fill.on = true;

			if ( boxed ) {
				float scale = base::least ( width / box [ 2 ], height / box [ 3 ] );

				root.place = affine_join ( affine_move ( ( width - box [ 2 ] * scale ) * 0.5f, ( height - box [ 3 ] * scale ) * 0.5f ), affine_join ( affine_scale ( scale, scale ), affine_move ( -box [ 0 ], -box [ 1 ] ) ) );
			}

			from.states.push ( root );
			from.attributes.clear ( );
			started = true;

			if ( empty )
				break;

			from.states.push ( root );

			continue;
		}

		if ( from.states.count ( ) > svg_depth_limit )
			return false;

		svg_shape ( from, name, out );

		if ( group && empty && from.states.count ( ) > 1 )
			from.states.pop ( );
	}

	return started;
}