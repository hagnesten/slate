#include "media/fonts/compact/compact.h"
#include "base/math/math.h"

uint32_t media::compact_byte ( const font_face& face, uint32_t at ) {
	return at < static_cast < uint32_t > ( face.file.count ( ) ) ? face.file [ static_cast < int32_t > ( at ) ] : 0;
}

uint32_t media::compact_offset ( const font_face& face, const compact_index& index, uint32_t which ) {
	uint32_t value = 0;
	uint32_t at = index.offsets + which * index.size;

	for ( uint32_t i = 0; i < index.size; i++ )
		value = ( value << 8 ) | compact_byte ( face, at + i );

	return value;
}

float media::compact_real ( const font_face& face, uint32_t& at ) {
	double whole = 0.0;
	double fraction = 0.0;
	double scale = 1.0;
	int32_t power = 0;
	int32_t stage = 0;
	bool negative = false;
	bool lower = false;
	bool done = false;

	while ( !done && at < static_cast < uint32_t > ( face.file.count ( ) ) ) {
		uint32_t both = compact_byte ( face, at++ );

		for ( int32_t half = 0; half < 2 && !done; half++ ) {
			uint32_t nibble = half == 0 ? both >> 4 : both & 15;

			if ( nibble <= 9 ) {
				if ( stage == 0 )
					whole = whole * 10.0 + nibble;
				else if ( stage == 1 )
					fraction += nibble * ( scale *= 0.1 );
				else
					power = power * 10 + static_cast < int32_t > ( nibble );
			} else if ( nibble == 10 ) {
				stage = 1;
			} else if ( nibble == 11 || nibble == 12 ) {
				stage = 2;
				lower = nibble == 12;
			} else if ( nibble == 14 ) {
				negative = true;
			} else if ( nibble == 15 ) {
				done = true;
			}
		}
	}

	double value = whole + fraction;

	for ( int32_t i = 0; i < power && i < 40; i++ )
		value = lower ? value * 0.1 : value * 10.0;

	return static_cast < float > ( negative ? -value : value );
}

media::compact_index media::compact_index_at ( const font_face& face, uint32_t at ) {
	compact_index made;

	made.count = font_u16 ( face, at );

	if ( made.count == 0 ) {
		made.end = at + 2;

		return made;
	}

	made.size = compact_byte ( face, at + 2 );
	made.offsets = at + 3;
	made.data = made.offsets + ( made.count + 1 ) * made.size - 1;
	made.end = made.data + compact_offset ( face, made, made.count );

	return made;
}

bool media::compact_item ( const font_face& face, const compact_index& index, uint32_t which, uint32_t& from, uint32_t& to ) {
	if ( which >= index.count || index.size < 1 || index.size > 4 )
		return false;

	from = index.data + compact_offset ( face, index, which );
	to = index.data + compact_offset ( face, index, which + 1 );

	return from <= to && to <= static_cast < uint32_t > ( face.file.count ( ) );
}

void media::compact_parse_dict ( const font_face& face, uint32_t from, uint32_t to, compact_dict& out ) {
	uint32_t at = from;

	while ( at < to ) {
		uint32_t b0 = compact_byte ( face, at );
		float value = 0.0f;

		if ( b0 <= 21 ) {
			uint32_t op = b0 == 12 ? 1200 + compact_byte ( face, at + 1 ) : b0;

			at += b0 == 12 ? 2 : 1;

			if ( op == 17 && out.count >= 1 )
				out.glyphs = out.operands [ 0 ];
			else if ( op == 18 && out.count >= 2 ) {
				out.private_size = out.operands [ 0 ];
				out.private_at = out.operands [ 1 ];
			} else if ( op == 19 && out.count >= 1 )
				out.subrs = out.operands [ 0 ];
			else if ( op == 1236 && out.count >= 1 )
				out.fonts = out.operands [ 0 ];
			else if ( op == 1237 && out.count >= 1 )
				out.select = out.operands [ 0 ];

			out.count = 0;

			continue;
		}

		if ( b0 == 28 ) {
			value = static_cast < float > ( font_s16 ( face, at + 1 ) );
			at += 3;
		} else if ( b0 == 29 ) {
			value = static_cast < float > ( static_cast < int32_t > ( font_u32 ( face, at + 1 ) ) );
			at += 5;
		} else if ( b0 == 30 ) {
			at++;
			value = compact_real ( face, at );
		} else if ( b0 >= 32 && b0 <= 246 ) {
			value = static_cast < float > ( static_cast < int32_t > ( b0 ) - 139 );
			at++;
		} else if ( b0 >= 247 && b0 <= 250 ) {
			value = static_cast < float > ( ( static_cast < int32_t > ( b0 ) - 247 ) * 256 + static_cast < int32_t > ( compact_byte ( face, at + 1 ) ) + 108 );
			at += 2;
		} else if ( b0 >= 251 && b0 <= 254 ) {
			value = static_cast < float > ( -( static_cast < int32_t > ( b0 ) - 251 ) * 256 - static_cast < int32_t > ( compact_byte ( face, at + 1 ) ) - 108 );
			at += 2;
		} else {
			at++;

			continue;
		}

		if ( out.count < compact_stack )
			out.operands [ out.count++ ] = value;
	}
}

bool media::compact_read ( font_face& face ) {
	uint32_t cff = font_table ( face, "CFF " );

	face.locals.clear ( );
	face.glyphs_at = 0;
	face.global_at = 0;
	face.select_at = 0;

	if ( !cff || compact_byte ( face, cff ) != 1 )
		return false;

	compact_index names = compact_index_at ( face, cff + compact_byte ( face, cff + 2 ) );
	compact_index tops = compact_index_at ( face, names.end );
	compact_index strings = compact_index_at ( face, tops.end );
	compact_dict top;
	uint32_t from = 0;
	uint32_t to = 0;

	if ( !compact_item ( face, tops, 0, from, to ) )
		return false;

	compact_parse_dict ( face, from, to, top );

	if ( top.glyphs <= 0.0f )
		return false;

	face.global_at = strings.end;
	face.glyphs_at = cff + static_cast < uint32_t > ( top.glyphs );

	if ( top.fonts > 0.0f ) {
		compact_index fonts = compact_index_at ( face, cff + static_cast < uint32_t > ( top.fonts ) );

		for ( uint32_t i = 0; i < fonts.count && i < 256; i++ ) {
			compact_dict font;
			compact_dict secret;

			if ( compact_item ( face, fonts, i, from, to ) )
				compact_parse_dict ( face, from, to, font );

			uint32_t base_at = cff + static_cast < uint32_t > ( font.private_at );

			compact_parse_dict ( face, base_at, base_at + static_cast < uint32_t > ( font.private_size ), secret );
			face.locals.push ( secret.subrs > 0.0f ? base_at + static_cast < uint32_t > ( secret.subrs ) : 0 );
		}

		face.select_at = top.select > 0.0f ? cff + static_cast < uint32_t > ( top.select ) : 0;
	} else {
		compact_dict secret;
		uint32_t base_at = cff + static_cast < uint32_t > ( top.private_at );

		compact_parse_dict ( face, base_at, base_at + static_cast < uint32_t > ( top.private_size ), secret );
		face.locals.push ( top.private_size > 0.0f && secret.subrs > 0.0f ? base_at + static_cast < uint32_t > ( secret.subrs ) : 0 );
	}

	return compact_index_at ( face, face.glyphs_at ).count > 0;
}

int32_t media::compact_bias ( uint32_t count ) {
	return count < 1240 ? 107 : count < 33900 ? 1131 : 32768;
}

void media::compact_close ( compact_run& run ) {
	if ( run.open && !run.out->empty ( ) )
		run.out->back ( ).last = true;

	run.open = false;
}

void media::compact_move ( compact_run& run, float dx, float dy ) {
	compact_close ( run );
	run.x += dx;
	run.y += dy;
	run.start_x = run.x;
	run.start_y = run.y;
}

void media::compact_line ( compact_run& run, float dx, float dy ) {
	if ( !run.open ) {
		font_point& first = run.out->emplace ( );

		first.x = run.x;
		first.y = run.y;
		run.open = true;
	}

	run.x += dx;
	run.y += dy;

	font_point& made = run.out->emplace ( );

	made.x = run.x;
	made.y = run.y;
}

void media::compact_curve ( compact_run& run, float ax, float ay, float bx, float by, float cx, float cy ) {
	if ( !run.open ) {
		font_point& first = run.out->emplace ( );

		first.x = run.x;
		first.y = run.y;
		run.open = true;
	}

	float p [ 8 ] = { run.x, run.y, run.x + ax, run.y + ay, run.x + ax + bx, run.y + ay + by, run.x + ax + bx + cx, run.y + ay + by + cy };

	for ( int32_t piece = 0; piece < compact_pieces; piece++ ) {
		float t0 = static_cast < float > ( piece ) / static_cast < float > ( compact_pieces );
		float t1 = static_cast < float > ( piece + 1 ) / static_cast < float > ( compact_pieces );
		float span = ( t1 - t0 ) / 3.0f;
		float q [ 8 ] = { };

		for ( int32_t axis = 0; axis < 2; axis++ ) {
			float a = p [ axis ];
			float b = p [ 2 + axis ];
			float c = p [ 4 + axis ];
			float d = p [ 6 + axis ];
			float u0 = 1.0f - t0;
			float u1 = 1.0f - t1;
			float at0 = u0 * u0 * u0 * a + 3.0f * u0 * u0 * t0 * b + 3.0f * u0 * t0 * t0 * c + t0 * t0 * t0 * d;
			float at1 = u1 * u1 * u1 * a + 3.0f * u1 * u1 * t1 * b + 3.0f * u1 * t1 * t1 * c + t1 * t1 * t1 * d;
			float slope0 = 3.0f * ( u0 * u0 * ( b - a ) + 2.0f * u0 * t0 * ( c - b ) + t0 * t0 * ( d - c ) );
			float slope1 = 3.0f * ( u1 * u1 * ( b - a ) + 2.0f * u1 * t1 * ( c - b ) + t1 * t1 * ( d - c ) );

			q [ axis ] = at0;
			q [ 2 + axis ] = at0 + slope0 * span;
			q [ 4 + axis ] = at1 - slope1 * span;
			q [ 6 + axis ] = at1;
		}

		font_point& control = run.out->emplace ( );

		control.x = ( 3.0f * ( q [ 2 ] + q [ 4 ] ) - q [ 0 ] - q [ 6 ] ) * 0.25f;
		control.y = ( 3.0f * ( q [ 3 ] + q [ 5 ] ) - q [ 1 ] - q [ 7 ] ) * 0.25f;
		control.on = false;

		font_point& end = run.out->emplace ( );

		end.x = q [ 6 ];
		end.y = q [ 7 ];
	}

	run.x = p [ 6 ];
	run.y = p [ 7 ];
}

void media::compact_hints ( compact_run& run ) {
	int32_t skip = !run.sized && ( run.depth & 1 ) ? 1 : 0;

	run.stems += ( run.depth - skip ) / 2;
	run.sized = true;
	run.depth = 0;
}

void media::compact_execute ( compact_run& run, uint32_t from, uint32_t to ) {
	const font_face& face = *run.face;
	uint32_t at = from;

	if ( ++run.calls > compact_depth ) {
		run.broken = true;

		return;
	}

	while ( at < to && !run.ended && !run.broken ) {
		uint32_t b0 = compact_byte ( face, at );
		float* s = run.stack;

		if ( b0 == 28 || b0 >= 32 ) {
			float value = 0.0f;

			if ( b0 == 28 ) {
				value = static_cast < float > ( font_s16 ( face, at + 1 ) );
				at += 3;
			} else if ( b0 <= 246 ) {
				value = static_cast < float > ( static_cast < int32_t > ( b0 ) - 139 );
				at++;
			} else if ( b0 <= 250 ) {
				value = static_cast < float > ( ( static_cast < int32_t > ( b0 ) - 247 ) * 256 + static_cast < int32_t > ( compact_byte ( face, at + 1 ) ) + 108 );
				at += 2;
			} else if ( b0 <= 254 ) {
				value = static_cast < float > ( -( static_cast < int32_t > ( b0 ) - 251 ) * 256 - static_cast < int32_t > ( compact_byte ( face, at + 1 ) ) - 108 );
				at += 2;
			} else {
				value = static_cast < float > ( static_cast < int32_t > ( font_u32 ( face, at + 1 ) ) ) / 65536.0f;
				at += 5;
			}

			if ( run.depth < compact_stack )
				s [ run.depth++ ] = value;

			continue;
		}

		at++;

		int32_t n = run.depth;
		int32_t b = 0;

		if ( b0 == 1 || b0 == 3 || b0 == 18 || b0 == 23 ) {
			compact_hints ( run );
		} else if ( b0 == 19 || b0 == 20 ) {
			compact_hints ( run );
			at += static_cast < uint32_t > ( ( run.stems + 7 ) / 8 );
		} else if ( b0 == 21 || b0 == 22 || b0 == 4 ) {
			int32_t wanted = b0 == 21 ? 2 : 1;

			b = !run.sized && n > wanted ? 1 : 0;
			run.sized = true;

			if ( n - b >= wanted )
				compact_move ( run, b0 == 4 ? 0.0f : s [ b ], b0 == 21 ? s [ b + 1 ] : b0 == 4 ? s [ b ] : 0.0f );

			run.depth = 0;
		} else if ( b0 == 14 ) {
			compact_close ( run );
			run.ended = true;
		} else if ( b0 == 5 ) {
			for ( int32_t i = 0; i + 1 < n; i += 2 )
				compact_line ( run, s [ i ], s [ i + 1 ] );

			run.depth = 0;
		} else if ( b0 == 6 || b0 == 7 ) {
			bool across = b0 == 6;

			for ( int32_t i = 0; i < n; i++ ) {
				compact_line ( run, across ? s [ i ] : 0.0f, across ? 0.0f : s [ i ] );
				across = !across;
			}

			run.depth = 0;
		} else if ( b0 == 8 || b0 == 24 ) {
			int32_t i = 0;

			for ( ; i + 5 < n && ( b0 == 8 || n - i >= 8 ); i += 6 )
				compact_curve ( run, s [ i ], s [ i + 1 ], s [ i + 2 ], s [ i + 3 ], s [ i + 4 ], s [ i + 5 ] );

			if ( b0 == 24 && i + 1 < n )
				compact_line ( run, s [ i ], s [ i + 1 ] );

			run.depth = 0;
		} else if ( b0 == 25 ) {
			int32_t i = 0;

			for ( ; i + 1 < n - 6; i += 2 )
				compact_line ( run, s [ i ], s [ i + 1 ] );

			if ( i + 5 < n )
				compact_curve ( run, s [ i ], s [ i + 1 ], s [ i + 2 ], s [ i + 3 ], s [ i + 4 ], s [ i + 5 ] );

			run.depth = 0;
		} else if ( b0 == 26 || b0 == 27 ) {
			int32_t i = n & 1;
			float extra = i ? s [ 0 ] : 0.0f;

			for ( ; i + 3 < n; i += 4 ) {
				if ( b0 == 26 )
					compact_curve ( run, extra, s [ i ], s [ i + 1 ], s [ i + 2 ], 0.0f, s [ i + 3 ] );
				else
					compact_curve ( run, s [ i ], extra, s [ i + 1 ], s [ i + 2 ], s [ i + 3 ], 0.0f );

				extra = 0.0f;
			}

			run.depth = 0;
		} else if ( b0 == 30 || b0 == 31 ) {
			bool across = b0 == 31;

			for ( int32_t i = 0; i + 3 < n; ) {
				bool last = n - i == 5;
				float tail = last ? s [ i + 4 ] : 0.0f;

				if ( across )
					compact_curve ( run, s [ i ], 0.0f, s [ i + 1 ], s [ i + 2 ], tail, s [ i + 3 ] );
				else
					compact_curve ( run, 0.0f, s [ i ], s [ i + 1 ], s [ i + 2 ], s [ i + 3 ], tail );

				i += last ? 5 : 4;
				across = !across;
			}

			run.depth = 0;
		} else if ( b0 == 10 || b0 == 29 ) {
			uint32_t where = b0 == 10 ? run.local_at : face.global_at;
			compact_index subrs = compact_index_at ( face, where );
			uint32_t sub_from = 0;
			uint32_t sub_to = 0;

			if ( !where || n < 1 ) {
				run.broken = true;

				break;
			}

			run.depth--;

			int32_t which = static_cast < int32_t > ( s [ run.depth ] ) + compact_bias ( subrs.count );

			if ( which < 0 || !compact_item ( face, subrs, static_cast < uint32_t > ( which ), sub_from, sub_to ) ) {
				run.broken = true;

				break;
			}

			compact_execute ( run, sub_from, sub_to );
		} else if ( b0 == 11 ) {
			break;
		} else if ( b0 == 12 ) {
			uint32_t e = compact_byte ( face, at++ );

			if ( e == 35 && n >= 12 ) {
				compact_curve ( run, s [ 0 ], s [ 1 ], s [ 2 ], s [ 3 ], s [ 4 ], s [ 5 ] );
				compact_curve ( run, s [ 6 ], s [ 7 ], s [ 8 ], s [ 9 ], s [ 10 ], s [ 11 ] );
			} else if ( e == 34 && n >= 7 ) {
				compact_curve ( run, s [ 0 ], 0.0f, s [ 1 ], s [ 2 ], s [ 3 ], 0.0f );
				compact_curve ( run, s [ 4 ], 0.0f, s [ 5 ], -s [ 2 ], s [ 6 ], 0.0f );
			} else if ( e == 36 && n >= 9 ) {
				compact_curve ( run, s [ 0 ], s [ 1 ], s [ 2 ], s [ 3 ], s [ 4 ], 0.0f );
				compact_curve ( run, s [ 5 ], 0.0f, s [ 6 ], s [ 7 ], s [ 8 ], -( s [ 1 ] + s [ 3 ] + s [ 7 ] ) );
			} else if ( e == 37 && n >= 11 ) {
				float dx = s [ 0 ] + s [ 2 ] + s [ 4 ] + s [ 6 ] + s [ 8 ];
				float dy = s [ 1 ] + s [ 3 ] + s [ 5 ] + s [ 7 ] + s [ 9 ];
				bool wide = base::absolute ( dx ) > base::absolute ( dy );

				compact_curve ( run, s [ 0 ], s [ 1 ], s [ 2 ], s [ 3 ], s [ 4 ], s [ 5 ] );
				compact_curve ( run, s [ 6 ], s [ 7 ], s [ 8 ], s [ 9 ], wide ? s [ 10 ] : -dx, wide ? -dy : s [ 10 ] );
			}

			run.depth = 0;
		} else {
			run.depth = 0;
		}
	}

	run.calls--;
}

bool media::compact_outline ( const font_face& face, int32_t glyph, base::list < font_point >& out ) {
	compact_index glyphs = compact_index_at ( face, face.glyphs_at );
	compact_run run;
	uint32_t from = 0;
	uint32_t to = 0;
	uint32_t font = 0;

	if ( !compact_item ( face, glyphs, static_cast < uint32_t > ( glyph ), from, to ) )
		return false;

	if ( face.select_at && compact_byte ( face, face.select_at ) == 0 ) {
		font = compact_byte ( face, face.select_at + 1 + static_cast < uint32_t > ( glyph ) );
	} else if ( face.select_at && compact_byte ( face, face.select_at ) == 3 ) {
		uint32_t ranges = font_u16 ( face, face.select_at + 1 );

		for ( uint32_t r = 0; r < ranges; r++ ) {
			uint32_t at = face.select_at + 3 + r * 3;

			if ( static_cast < uint32_t > ( glyph ) >= font_u16 ( face, at ) && static_cast < uint32_t > ( glyph ) < font_u16 ( face, at + 3 ) )
				font = compact_byte ( face, at + 2 );
		}
	}

	run.face = &face;
	run.out = &out;
	run.local_at = font < static_cast < uint32_t > ( face.locals.count ( ) ) ? face.locals [ static_cast < int32_t > ( font ) ] : 0;
	compact_execute ( run, from, to );
	compact_close ( run );

	return !run.broken;
}