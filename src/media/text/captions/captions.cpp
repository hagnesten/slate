#include "media/text/captions/captions.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const media::caption_color media::caption_colors [ 8 ] = {
	{ "white", 0xFFFFFFu },
	{ "lime", 0x00FF00u },
	{ "cyan", 0x00FFFFu },
	{ "red", 0xFF0000u },
	{ "yellow", 0xFFFF00u },
	{ "magenta", 0xFF00FFu },
	{ "blue", 0x0000FFu },
	{ "black", 0x000000u }
};

bool media::captions_color ( const char* text, int32_t size, float* out ) {
	uint32_t rgb = 0;

	if ( size >= 4 && text [ 0 ] == '#' ) {
		int32_t digits = 0;

		for ( int32_t i = 1; i < size; i++ ) {
			char c = base::lower ( text [ i ] );
			uint32_t value = c >= '0' && c <= '9' ? static_cast < uint32_t > ( c - '0' ) : c >= 'a' && c <= 'f' ? static_cast < uint32_t > ( c - 'a' + 10 ) : 16;

			if ( value > 15 )
				return false;

			rgb = rgb << 4 | value;
			digits++;
		}

		if ( digits == 3 )
			rgb = ( ( rgb >> 8 ) & 15 ) * 0x110000u + ( ( rgb >> 4 ) & 15 ) * 0x1100u + ( rgb & 15 ) * 0x11u;
		else if ( digits != 6 )
			return false;
	} else {
		bool found = false;

		for ( const caption_color& each : caption_colors ) {
			bool same = base::length ( each.name ) == size;

			for ( int32_t i = 0; same && i < size; i++ )
				same = base::lower ( text [ i ] ) == each.name [ i ];

			if ( same ) {
				rgb = each.rgb;
				found = true;
			}
		}

		if ( !found )
			return false;
	}

	out [ 0 ] = static_cast < float > ( ( rgb >> 16 ) & 255 ) / 255.0f;
	out [ 1 ] = static_cast < float > ( ( rgb >> 8 ) & 255 ) / 255.0f;
	out [ 2 ] = static_cast < float > ( rgb & 255 ) / 255.0f;
	out [ 3 ] = 1.0f;

	return true;
}

void media::captions_settings ( const char* text, int32_t at, int32_t end, cue& into ) {
	while ( at < end ) {
		while ( at < end && ( text [ at ] == ' ' || text [ at ] == '\t' ) )
			at++;

		int32_t stop = at;

		while ( stop < end && text [ stop ] != ' ' && text [ stop ] != '\t' )
			stop++;

		if ( stop - at > 6 && base::starts ( text + at, "align:" ) ) {
			const char* value = text + at + 6;

			into.align = base::text ( base::starts ( value, "start" ) || base::starts ( value, "left" ) ? "left" : base::starts ( value, "end" ) || base::starts ( value, "right" ) ? "right" : "center" );
		} else if ( stop - at > 5 && base::starts ( text + at, "line:" ) && text [ stop - 1 ] == '%' ) {
			float value = 0.0f;
			int32_t digits = 0;

			for ( int32_t i = at + 5; i < stop - 1 && text [ i ] >= '0' && text [ i ] <= '9'; i++, digits++ )
				value = value * 10.0f + static_cast < float > ( text [ i ] - '0' );

			if ( digits > 0 )
				into.line = base::clamp ( value, 0.0f, 100.0f );
		}

		at = stop;
	}
}

void media::captions_style ( const char* raw, cue& into ) {
	base::writer plain;
	int32_t size = base::length ( raw );

	for ( int32_t at = 0; at < size; ) {
		if ( raw [ at ] == '<' ) {
			int32_t close = at + 1;

			while ( close < size && raw [ close ] != '>' )
				close++;

			const char* tag = raw + at + 1;
			int32_t length = close - at - 1;

			if ( length >= 1 && tag [ 0 ] != '/' ) {
				char first = base::lower ( tag [ 0 ] );
				bool lone = length == 1 || tag [ 1 ] == ' ' || tag [ 1 ] == '.';

				if ( first == 'b' && lone )
					into.bold = true;
				else if ( first == 'i' && lone )
					into.italic = true;
				else if ( first == 'u' && lone )
					into.underline = true;
				else if ( first == 'v' && lone ) {
					int32_t name = 1;

					while ( name < length && tag [ name ] != ' ' )
						name++;

					while ( name < length && tag [ name ] == ' ' )
						name++;

					into.voice = base::text ( base::writer ( ).add ( tag + name, length - name ).get ( ) );
				} else if ( first == 'c' && lone ) {
					for ( int32_t dot = 1; dot < length; dot++ ) {
						if ( tag [ dot ] != '.' )
							continue;

						int32_t stop = dot + 1;

						while ( stop < length && tag [ stop ] != '.' && tag [ stop ] != ' ' )
							stop++;

						into.colored = captions_color ( tag + dot + 1, stop - dot - 1, into.color ) || into.colored;
					}
				} else if ( length > 5 && base::equal_loose ( base::writer ( ).add ( tag, 4 ).get ( ), "font" ) ) {
					int32_t found = base::find_loose ( base::writer ( ).add ( tag, length ).get ( ), "color=" );

					if ( found >= 0 ) {
						int32_t from = found + 6;

						if ( from < length && ( tag [ from ] == '"' || tag [ from ] == '\'' ) )
							from++;

						int32_t stop = from;

						while ( stop < length && tag [ stop ] != '"' && tag [ stop ] != '\'' && tag [ stop ] != ' ' )
							stop++;

						into.colored = captions_color ( tag + from, stop - from, into.color ) || into.colored;
					}
				}
			}

			at = close + 1;

			continue;
		}

		if ( raw [ at ] == '{' && at + 1 < size && raw [ at + 1 ] == '\\' ) {
			int32_t close = at;

			while ( close < size && raw [ close ] != '}' )
				close++;

			if ( close - at >= 5 && raw [ at + 2 ] == 'a' && raw [ at + 3 ] == 'n' && raw [ at + 4 ] >= '1' && raw [ at + 4 ] <= '9' ) {
				int32_t spot = raw [ at + 4 ] - '1';
				const char* const sides [ 3 ] = { "left", "center", "right" };

				into.align = base::text ( sides [ spot % 3 ] );
				into.line = spot >= 6 ? 10.0f : spot >= 3 ? 50.0f : -1.0f;
			}

			at = close + 1;

			continue;
		}

		if ( raw [ at ] == '&' ) {
			const char* const names [ 8 ] = { "&amp;", "&lt;", "&gt;", "&quot;", "&apos;", "&nbsp;", "&lrm;", "&rlm;" };
			const char* const values [ 8 ] = { "&", "<", ">", "\"", "'", " ", "", "" };
			bool matched = false;

			for ( int32_t i = 0; i < 8 && !matched; i++ ) {
				if ( base::starts ( raw + at, names [ i ] ) ) {
					plain.add ( values [ i ] );
					at += base::length ( names [ i ] );
					matched = true;
				}
			}

			if ( matched )
				continue;
		}

		plain.letter ( raw [ at++ ] );
	}

	into.words = base::text ( plain.get ( ) );
}

bool media::captions_time ( const char* text, int32_t& at, int32_t end, double& out ) {
	double parts [ 3 ] = { };
	int32_t count = 0;
	double fraction = 0.0;
	double scale = 0.1;
	bool any = false;

	while ( at < end && ( text [ at ] == ' ' || text [ at ] == '\t' ) )
		at++;

	for ( ; at < end && count < 3; at++ ) {
		if ( text [ at ] >= '0' && text [ at ] <= '9' ) {
			parts [ count ] = parts [ count ] * 10.0 + static_cast < double > ( text [ at ] - '0' );
			any = true;
		} else if ( text [ at ] == ':' ) {
			count++;
		} else {
			break;
		}
	}

	if ( at < end && ( text [ at ] == ',' || text [ at ] == '.' ) )
		for ( at++; at < end && text [ at ] >= '0' && text [ at ] <= '9'; at++ ) {
			fraction += static_cast < double > ( text [ at ] - '0' ) * scale;
			scale *= 0.1;
		}

	if ( !any || count < 1 || count > 2 )
		return false;

	out = count == 2 ? parts [ 0 ] * 3600.0 + parts [ 1 ] * 60.0 + parts [ 2 ] + fraction : parts [ 0 ] * 60.0 + parts [ 1 ] + fraction;

	return true;
}

bool media::captions_read ( const uint8_t* data, int64_t size, base::list < cue >& out ) {
	const char* text = reinterpret_cast < const char* > ( data );
	int32_t length = static_cast < int32_t > ( base::least < int64_t > ( size, 0x7FFFFFF0 ) );
	int32_t at = length >= 3 && data [ 0 ] == 0xEF && data [ 1 ] == 0xBB && data [ 2 ] == 0xBF ? 3 : 0;
	cue* open = nullptr;
	base::writer words;

	out.clear ( );

	while ( at <= length ) {
		int32_t end = at;
		int32_t arrow = -1;

		while ( end < length && text [ end ] != '\n' && text [ end ] != '\r' )
			end++;

		for ( int32_t i = at; i + 2 < end; i++ )
			if ( text [ i ] == '-' && text [ i + 1 ] == '-' && text [ i + 2 ] == '>' )
				arrow = i;

		if ( arrow >= 0 ) {
			int32_t first = at;
			int32_t second = arrow + 3;
			double from = 0.0;
			double to = 0.0;

			if ( open )
				captions_style ( words.get ( ), *open );

			open = nullptr;
			words.clear ( );

			if ( captions_time ( text, first, arrow, from ) && captions_time ( text, second, end, to ) && to > from ) {
				open = &out.emplace ( );
				open->from = from;
				open->to = to;
				captions_settings ( text, second, end, *open );
			}
		} else if ( end == at ) {
			if ( open )
				captions_style ( words.get ( ), *open );

			open = nullptr;
			words.clear ( );
		} else if ( open ) {
			if ( words.size ( ) > 0 )
				words.add ( "\n" );

			words.add ( text + at, end - at );
		}

		at = end + ( end + 1 < length && text [ end ] == '\r' && text [ end + 1 ] == '\n' ? 2 : 1 );
	}

	if ( open )
		captions_style ( words.get ( ), *open );

	for ( int32_t i = out.count ( ) - 1; i >= 0; i-- )
		if ( out [ i ].words.empty ( ) )
			out.remove_at ( i );

	return !out.empty ( );
}

void media::captions_stamp ( double seconds, bool web, base::writer& out ) {
	int64_t thousandths = static_cast < int64_t > ( base::most ( seconds, 0.0 ) * 1000.0 + 0.5 );

	out.padded ( static_cast < int32_t > ( thousandths / 3600000 ), 2 ).add ( ":" ).padded ( static_cast < int32_t > ( thousandths / 60000 % 60 ), 2 ).add ( ":" ).padded ( static_cast < int32_t > ( thousandths / 1000 % 60 ), 2 ).add ( web ? "." : "," ).padded ( static_cast < int32_t > ( thousandths % 1000 ), 3 );
}

void media::captions_write ( const base::list < cue >& from, bool web, base::writer& out ) {
	if ( web )
		out.add ( "WEBVTT\n\n" );

	for ( int32_t i = 0; i < from.count ( ); i++ ) {
		if ( !web )
			out.number ( i + 1 ).add ( "\n" );

		const cue& each = from [ i ];
		const char* tint = nullptr;
		base::writer hex;

		captions_stamp ( each.from, web, out );
		out.add ( " --> " );
		captions_stamp ( each.to, web, out );

		if ( web && !each.align.empty ( ) && !each.align.is ( "center" ) )
			out.add ( " align:" ).add ( each.align.get ( ) );

		if ( web && each.line >= 0.0f )
			out.add ( " line:" ).number ( static_cast < int64_t > ( each.line + 0.5f ) ).add ( "%" );

		out.add ( "\n" );

		if ( !web && each.line >= 0.0f && each.line < 33.0f )
			out.add ( each.align.is ( "left" ) ? "{\\an7}" : each.align.is ( "right" ) ? "{\\an9}" : "{\\an8}" );

		if ( web && !each.voice.empty ( ) )
			out.add ( "<v " ).add ( each.voice.get ( ) ).add ( ">" );

		if ( each.colored ) {
			uint32_t rgb = static_cast < uint32_t > ( base::clamp ( each.color [ 0 ], 0.0f, 1.0f ) * 255.0f + 0.5f ) << 16 | static_cast < uint32_t > ( base::clamp ( each.color [ 1 ], 0.0f, 1.0f ) * 255.0f + 0.5f ) << 8 | static_cast < uint32_t > ( base::clamp ( each.color [ 2 ], 0.0f, 1.0f ) * 255.0f + 0.5f );

			for ( const caption_color& known : caption_colors )
				if ( known.rgb == rgb )
					tint = known.name;

			hex.add ( "#" ).hex ( rgb, 6 );

			if ( web && tint )
				out.add ( "<c." ).add ( tint ).add ( ">" );
			else if ( !web )
				out.add ( "<font color=\"" ).add ( hex.get ( ) ).add ( "\">" );
		}

		out.add ( each.bold ? "<b>" : "" ).add ( each.italic ? "<i>" : "" ).add ( each.underline ? "<u>" : "" );

		for ( int32_t c = 0; each.words.get ( ) [ c ]; c++ ) {
			char letter = each.words.get ( ) [ c ];

			if ( letter == '&' )
				out.add ( "&amp;" );
			else if ( letter == '<' )
				out.add ( "&lt;" );
			else if ( letter == '>' )
				out.add ( "&gt;" );
			else
				out.letter ( letter );
		}

		out.add ( each.underline ? "</u>" : "" ).add ( each.italic ? "</i>" : "" ).add ( each.bold ? "</b>" : "" );

		if ( each.colored && web && tint )
			out.add ( "</c>" );
		else if ( each.colored && !web )
			out.add ( "</font>" );

		if ( web && !each.voice.empty ( ) )
			out.add ( "</v>" );

		out.add ( "\n\n" );
	}
}