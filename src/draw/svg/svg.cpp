#include "draw/svg/svg.h"
#include "base/strings/strings.h"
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

	if ( base::equal ( name, "fill" ) ) {
		svg_color ( value, state.fill );
	} else if ( base::equal ( name, "stroke" ) ) {
		svg_color ( value, state.stroke );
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

void draw::svg_paint_shape ( const svg_state& state, const outline& shape, canvas& out ) {
	outline placed;
	cover covered;

	if ( state.hidden || shape.xs.empty ( ) )
		return;

	if ( state.fill.on && state.fill_opacity * state.opacity > 0.0f ) {
		placed = shape;
		outline_place ( placed, state.place );
		outline_cover ( placed, out.width, out.height, covered );
		canvas_cover ( out, covered, state.fill.rgba, state.fill_opacity * state.opacity, blend_mode::NORMAL, 0 );
	}

	if ( state.stroke.on && state.stroke_width > 0.0f && state.stroke_opacity * state.opacity > 0.0f ) {
		outline_clear ( placed );
		outline_stroke ( shape, state.stroke_width, placed );
		outline_place ( placed, state.place );
		outline_cover_union ( placed, out.width, out.height, covered );
		canvas_cover ( out, covered, state.stroke.rgba, state.stroke_opacity * state.opacity, blend_mode::NORMAL, 0 );
	}
}

void draw::svg_shape ( svg_reader& from, const char* tag, canvas& out ) {
	svg_state state = from.states.back ( );
	outline shape;
	const char* value = nullptr;

	for ( const svg_attribute& each : from.attributes )
		if ( !base::equal ( each.name, "style" ) && !base::equal ( each.name, "transform" ) )
			svg_property ( state, each.name, each.value );

	if ( ( value = svg_find ( from, "style" ) ) )
		svg_style ( state, value );

	if ( ( value = svg_find ( from, "transform" ) ) )
		svg_transform ( value, state.place );

	if ( base::equal ( tag, "g" ) || base::equal ( tag, "svg" ) || base::equal ( tag, "a" ) ) {
		from.states.push ( state );

		return;
	}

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
		state.fill.on = false;
	} else if ( base::equal ( tag, "polyline" ) || base::equal ( tag, "polygon" ) ) {
		if ( ( value = svg_find ( from, "points" ) ) )
			svg_points ( value, base::equal ( tag, "polygon" ), shape );
	} else if ( base::equal ( tag, "path" ) ) {
		if ( ( value = svg_find ( from, "d" ) ) )
			svg_path ( value, shape );
	}

	svg_paint_shape ( state, shape, out );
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

	while ( svg_tag ( from, name, closing, empty ) ) {
		bool skipped_part = base::equal ( name, "defs" ) || base::equal ( name, "clipPath" ) || base::equal ( name, "mask" ) || base::equal ( name, "symbol" ) || base::equal ( name, "marker" ) || base::equal ( name, "pattern" ) || base::equal ( name, "style" ) || base::equal ( name, "text" ) || base::equal ( name, "linearGradient" ) || base::equal ( name, "radialGradient" ) || base::equal ( name, "title" ) || base::equal ( name, "desc" ) || base::equal ( name, "metadata" );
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