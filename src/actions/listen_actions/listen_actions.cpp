#include "actions/listen_actions/listen_actions.h"
#include "actions/caption_actions/caption_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/mix/mix.h"
#include "media/speech/speech_model/speech_model.h"
#include "media/speech/speech_mel/speech_mel.h"
#include "media/speech/speech_transcribe/speech_transcribe.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool actions::listen_spans ( const base::json& args, comp::composition*& in, base::list < media::span >& out, base::writer& error ) {
	media::sound mixed;
	double gap = base::json_number ( args, "gap", 0.35 );
	double shortest = base::json_number ( args, "shortest", 0.25 );

	in = args_comp ( args, error );

	if ( !in )
		return false;

	if ( gap < 0.02 || gap > 10.0 || shortest < 0.02 || shortest > 60.0 ) {
		error.add ( "gap must be 0.02 to 10 seconds and shortest 0.02 to 60 seconds" );

		return false;
	}

	if ( !comp::mix_heard ( *in ) ) {
		error.add ( "'" ).add ( in->name.get ( ) ).add ( "' has no sound to listen to; add a layer with audio first" );

		return false;
	}

	comp::mix_range ( *in, 0.0, in->duration, mixed );
	media::speech_spans ( mixed, gap, shortest, out );

	return true;
}

void actions::listen_mark ( comp::composition& in, double time, const char* text ) {
	int32_t at = 0;

	for ( int32_t i = in.markers.count ( ) - 1; i >= 0; i-- )
		if ( base::absolute ( static_cast < float > ( in.markers [ i ].time - time ) ) < 0.0005f )
			in.markers.remove_at ( i );

	while ( at < in.markers.count ( ) && in.markers [ at ].time < time )
		at++;

	in.markers.emplace ( );

	for ( int32_t i = in.markers.count ( ) - 1; i > at; i-- )
		in.markers [ i ] = in.markers [ i - 1 ];

	in.markers [ at ].time = time;
	in.markers [ at ].words = base::text ( text );
}

bool actions::speech_find ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	base::list < media::span > spans;
	double spoken = 0.0;

	if ( !listen_spans ( args, in, spans, error ) )
		return false;

	base::json list;

	list.kind = base::json_kind::ARRAY;

	for ( const media::span& each : spans ) {
		base::json made;

		made.kind = base::json_kind::OBJECT;
		base::json_put ( made, "from", each.from );
		base::json_put ( made, "to", each.to );
		base::json_add ( list ) = made;
		spoken += each.to - each.from;
	}

	base::json_put ( result, "comp", in->name.get ( ) );
	base::json_put ( result, "count", static_cast < double > ( spans.count ( ) ) );
	base::json_put ( result, "spoken_seconds", spoken );
	base::json_put ( result, "silent_seconds", base::most ( in->duration - spoken, 0.0 ) );
	base::json_set ( result, "spans" ) = list;

	return true;
}

bool actions::caption_detect ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	base::list < media::span > spans;
	base::list < base::text > words;
	const char* given = base::json_text ( args, "words", "" );
	int32_t per = static_cast < int32_t > ( base::json_number ( args, "per", 7.0 ) );
	double longest = base::json_number ( args, "longest", 6.0 );
	float fill [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	int32_t count = 0;
	int32_t placed = 0;
	int32_t used = 0;
	double total = 0.0;

	if ( !listen_spans ( args, in, spans, error ) )
		return false;

	float size = static_cast < float > ( base::json_number ( args, "size", static_cast < double > ( in->height ) / 18.0 ) );

	if ( per < 1 || per > 40 || longest < 0.5 || !args_values ( base::json_text ( args, "color", "#ffffff" ), fill, count ) || count < 3 || size < 1.0f || size > 4000.0f ) {
		error.add ( "per must be 1 to 40 words, longest at least 0.5 seconds, color like #ffffff and size 1 to 4000" );

		return false;
	}

	if ( spans.empty ( ) ) {
		error.add ( "no speech was found in '" ).add ( in->name.get ( ) ).add ( "'; the sound may be too quiet or too even" );

		return false;
	}

	for ( int32_t i = 0; given [ i ]; ) {
		int32_t start = i;

		while ( given [ i ] && given [ i ] != ' ' && given [ i ] != '\n' && given [ i ] != '\t' )
			i++;

		if ( i > start )
			words.push ( base::text ( given + start, i - start ) );

		while ( given [ i ] == ' ' || given [ i ] == '\n' || given [ i ] == '\t' )
			i++;
	}

	for ( const media::span& each : spans )
		total += each.to - each.from;

	for ( int32_t s = 0; s < spans.count ( ); s++ ) {
		const media::span& each = spans [ s ];
		double length = each.to - each.from;
		int32_t share = static_cast < int32_t > ( static_cast < double > ( words.count ( ) ) * length / total + 0.5 );

		if ( s == spans.count ( ) - 1 )
			share = words.count ( ) - used;

		share = base::clamp ( share, words.count ( ) > used ? 1 : 0, words.count ( ) - used );

		if ( !words.empty ( ) && share == 0 )
			continue;

		int32_t parts = words.empty ( ) ? static_cast < int32_t > ( length / longest ) + 1 : ( share + per - 1 ) / per;
		double at = each.from;

		for ( int32_t part = 0; part < parts; part++ ) {
			int32_t taken = words.empty ( ) ? 0 : base::least ( per, share - part * per );
			double slice = words.empty ( ) ? length / parts : length * taken / share;
			media::cue made;
			base::writer line;

			for ( int32_t i = 0; i < taken; i++ )
				line.add ( i > 0 ? " " : "" ).add ( words [ used + i ].get ( ) );

			if ( words.empty ( ) )
				line.add ( "Caption " ).number ( placed + 1 );

			made.from = at;
			made.to = at + slice;
			made.words = base::text ( line.get ( ) );
			caption_place ( *in, made, size, fill );
			at += slice;
			used += taken;
			placed++;
		}
	}

	base::json_put ( result, "comp", in->name.get ( ) );
	base::json_put ( result, "captions", static_cast < double > ( placed ) );
	base::json_put ( result, "spans", static_cast < double > ( spans.count ( ) ) );
	base::json_put ( result, "words", static_cast < double > ( used ) );

	return true;
}

bool actions::listen_transcript ( const base::json& args, comp::composition*& in, media::speech_result& out, base::writer& error ) {
	media::sound mixed;
	base::list < float > samples;
	char kept [ 512 ] = { };
	const char* folder = base::json_text ( args, "model", "" );

	in = args_comp ( args, error );

	if ( !in )
		return false;

	if ( !folder [ 0 ] && media::speech_kept.loaded )
		folder = media::speech_kept.folder.get ( );

	if ( !folder [ 0 ] && host::environment_read ( "SLATE_SPEECH_MODEL", kept, 512 ) )
		folder = kept;

	media::speech_model* model = media::speech_shared ( folder, error );

	if ( !model )
		return false;

	if ( !comp::mix_heard ( *in ) ) {
		error.add ( "'" ).add ( in->name.get ( ) ).add ( "' has no sound to listen to; add a layer with audio first" );

		return false;
	}

	comp::mix_range ( *in, 0.0, in->duration, mixed );
	media::speech_mono ( mixed, samples );

	if ( !media::speech_transcribe ( *model, samples, true, out ) ) {
		error.add ( "the speech model could not read this sound" );

		return false;
	}

	return true;
}

void actions::listen_cues ( const media::speech_result& said, int32_t per, double longest, base::list < media::cue >& out ) {
	base::writer line;
	int32_t held = 0;
	double from = 0.0;
	double to = 0.0;

	out.clear ( );

	for ( const media::speech_segment& segment : said.segments ) {
		int32_t total = segment.words.count ( );
		int32_t groups = ( total + per - 1 ) / base::most ( per, 1 );
		int32_t group = 0;
		int32_t ends = groups > 0 ? ( total + groups - 1 ) / groups : total;

		for ( int32_t w = 0; w < total; w++ ) {
			const media::speech_word& word = segment.words [ w ];
			const char* text = word.text.get ( );

			while ( *text == ' ' )
				text++;

			if ( !*text )
				continue;

			bool apart = held > 0 && ( w >= ends || held >= per || word.to - from > longest || word.from - to > 0.6 );

			if ( apart ) {
				media::cue& made = out.emplace ( );

				made.from = from;
				made.to = to;
				made.words = base::text ( line.get ( ) );
				line.clear ( );
				held = 0;

				if ( w >= ends ) {
					group++;
					ends = w + ( total - w + ( groups - group ) - 1 ) / base::most ( groups - group, 1 );
				}
			}

			if ( held == 0 )
				from = word.from;

			line.add ( held > 0 ? " " : "" ).add ( text );
			to = base::most ( word.to, from + 0.05 );
			held++;
		}

		if ( held > 0 ) {
			media::cue& made = out.emplace ( );

			made.from = from;
			made.to = to;
			made.words = base::text ( line.get ( ) );
			line.clear ( );
			held = 0;
		}
	}
}

bool actions::transcribe_speech ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	media::speech_result said;
	base::writer whole;
	base::json list;
	int32_t words = 0;

	if ( !listen_transcript ( args, in, said, error ) )
		return false;

	list.kind = base::json_kind::ARRAY;

	for ( const media::speech_segment& segment : said.segments ) {
		base::json made;
		base::json spoken;

		made.kind = base::json_kind::OBJECT;
		spoken.kind = base::json_kind::ARRAY;
		base::json_put ( made, "from", segment.from );
		base::json_put ( made, "to", segment.to );
		base::json_put ( made, "text", segment.text.get ( ) );

		for ( const media::speech_word& word : segment.words ) {
			base::json one;
			const char* text = word.text.get ( );

			while ( *text == ' ' )
				text++;

			one.kind = base::json_kind::OBJECT;
			base::json_put ( one, "word", text );
			base::json_put ( one, "from", word.from );
			base::json_put ( one, "to", word.to );
			base::json_put ( one, "probability", static_cast < double > ( word.probability ) );
			base::json_add ( spoken ) = one;
			words++;
		}

		base::json_set ( made, "words" ) = spoken;
		base::json_add ( list ) = made;
		whole.add ( segment.text.get ( ), segment.text.size );
	}

	const char* text = whole.size ( ) > 0 ? whole.get ( ) : "";

	while ( *text == ' ' )
		text++;

	base::json_put ( result, "comp", in->name.get ( ) );
	base::json_put ( result, "text", text );
	base::json_put ( result, "words", static_cast < double > ( words ) );
	base::json_put ( result, "seconds", said.seconds );
	base::json_set ( result, "segments" ) = list;

	return true;
}

bool actions::caption_transcribe ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	media::speech_result said;
	base::list < media::cue > cues;
	int32_t per = static_cast < int32_t > ( base::json_number ( args, "per", 7.0 ) );
	double longest = base::json_number ( args, "longest", 6.0 );
	float fill [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	int32_t count = 0;
	int32_t words = 0;

	if ( per < 1 || per > 40 || longest < 0.5 || longest > 60.0 || !args_values ( base::json_text ( args, "color", "#ffffff" ), fill, count ) || count < 3 ) {
		error.add ( "per must be 1 to 40 words, longest 0.5 to 60 seconds and color like #ffffff" );

		return false;
	}

	if ( !listen_transcript ( args, in, said, error ) )
		return false;

	float size = static_cast < float > ( base::json_number ( args, "size", static_cast < double > ( in->height ) / 18.0 ) );

	if ( size < 1.0f || size > 4000.0f ) {
		error.add ( "size must be 1 to 4000" );

		return false;
	}

	listen_cues ( said, per, longest, cues );

	if ( cues.empty ( ) ) {
		error.add ( "no words were heard in '" ).add ( in->name.get ( ) ).add ( "'" );

		return false;
	}

	for ( const media::speech_segment& segment : said.segments )
		words += segment.words.count ( );

	base::json list;

	list.kind = base::json_kind::ARRAY;

	for ( const media::cue& each : cues ) {
		base::json made;

		caption_place ( *in, each, size, fill );
		made.kind = base::json_kind::OBJECT;
		base::json_put ( made, "from", each.from );
		base::json_put ( made, "to", each.to );
		base::json_put ( made, "text", each.words.get ( ) );
		base::json_add ( list ) = made;
	}

	base::json_put ( result, "comp", in->name.get ( ) );
	base::json_put ( result, "captions", static_cast < double > ( cues.count ( ) ) );
	base::json_put ( result, "words", static_cast < double > ( words ) );
	base::json_set ( result, "cues" ) = list;

	return true;
}

bool actions::beat_markers ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	media::sound mixed;
	base::list < double > beats;
	double sensitivity = base::json_number ( args, "sensitivity", 50.0 );
	const char* text = base::json_text ( args, "text", "Beat" );

	if ( !in )
		return false;

	if ( sensitivity < 0.0 || sensitivity > 100.0 ) {
		error.add ( "sensitivity must be 0 to 100" );

		return false;
	}

	if ( !comp::mix_heard ( *in ) ) {
		error.add ( "'" ).add ( in->name.get ( ) ).add ( "' has no sound to listen to; add a layer with audio first" );

		return false;
	}

	comp::mix_range ( *in, 0.0, in->duration, mixed );
	media::beat_times ( mixed, sensitivity, beats );

	if ( base::json_flag ( args, "clear", false ) )
		in->markers.clear ( );

	for ( double each : beats )
		if ( each <= in->duration )
			listen_mark ( *in, each, text );

	base::json_put ( result, "comp", in->name.get ( ) );
	base::json_put ( result, "beats", static_cast < double > ( beats.count ( ) ) );
	base::json_put ( result, "markers", static_cast < double > ( in->markers.count ( ) ) );

	if ( beats.count ( ) > 1 )
		base::json_put ( result, "per_minute", 60.0 * static_cast < double > ( beats.count ( ) - 1 ) / ( beats.back ( ) - beats [ 0 ] ) );

	return true;
}

bool actions::silence_remove ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = nullptr;
	base::list < media::span > spans;
	base::list < comp::layer > rebuilt;
	double pad = base::json_number ( args, "padding", 0.05 );
	double cursor = 0.0;
	int32_t pieces = 0;

	if ( !listen_spans ( args, in, spans, error ) )
		return false;

	comp::layer* which = args_layer ( *in, args, error );

	if ( !which )
		return false;

	if ( which->stretch != 100.0 || which->reversed || comp::layer_property ( *which, "time_remap" ) || pad < 0.0 || pad > 5.0 ) {
		error.add ( "the layer must play at normal speed, forward and without time remapping, and padding must be 0 to 5 seconds" );

		return false;
	}

	if ( spans.empty ( ) ) {
		error.add ( "no speech was found in '" ).add ( in->name.get ( ) ).add ( "', so nothing was cut" );

		return false;
	}

	uint64_t target = which->id;
	double before = which->out_point - which->in_point;

	for ( const comp::layer& each : in->layers ) {
		if ( each.id != target ) {
			rebuilt.push ( each );

			continue;
		}

		cursor = each.in_point;

		for ( const media::span& said : spans ) {
			double from = base::most ( said.from - pad, each.in_point );
			double to = base::least ( said.to + pad, each.out_point );

			if ( to - from < 1.0 / in->rate )
				continue;

			comp::layer& piece = rebuilt.push ( each );

			if ( pieces > 0 ) {
				base::writer name;

				name.add ( each.name.get ( ) ).add ( " " ).number ( pieces + 1 );
				piece.id = comp::project_id ( );
				piece.name = base::text ( name.get ( ) );
			}

			piece.start = each.start - ( from - cursor );
			piece.in_point = cursor;
			piece.out_point = cursor + ( to - from );
			cursor = piece.out_point;
			pieces++;
		}
	}

	if ( pieces == 0 ) {
		error.add ( "the layer does not overlap any speech, so nothing was cut" );

		return false;
	}

	in->layers = rebuilt;
	base::json_put ( result, "comp", in->name.get ( ) );
	base::json_put ( result, "pieces", static_cast < double > ( pieces ) );
	base::json_put ( result, "removed_seconds", base::most ( before - ( cursor - comp::composition_layer ( *in, target )->in_point ), 0.0 ) );
	base::json_put ( result, "ends_at", cursor );

	return true;
}

void actions::listen_actions_add ( ) {
	action& quiet = registry_add ( "silence_remove", "Remove silence", "Layer", "Cuts the quiet stretches out of a layer and closes the gaps, leaving one piece for each stretch of speech.", silence_remove, true );

	with_text ( quiet, "comp", false, "Composition name; the open one when left out" );
	with_text ( quiet, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_number ( quiet, "padding", false, "Seconds kept before and after each stretch of speech; 0.05 when left out" );
	with_number ( quiet, "gap", false, "Pauses shorter than this are kept, in seconds; 0.35 when left out" );
	with_number ( quiet, "shortest", false, "Sounds shorter than this are treated as silence, in seconds; 0.25 when left out" );

	action& find = registry_add ( "speech_find", "Find speech", "Composition", "Listens to the composition and reports where someone is talking and where it is quiet.", speech_find, false );

	with_text ( find, "comp", false, "Composition name; the open one when left out" );
	with_number ( find, "gap", false, "Pauses shorter than this stay inside one stretch, in seconds; 0.35 when left out" );
	with_number ( find, "shortest", false, "Sounds shorter than this are ignored, in seconds; 0.25 when left out" );

	action& detect = registry_add ( "caption_detect", "Captions from speech", "Layer", "Listens for speech and adds a caption for each stretch of it. Give the words and they are spread over the speech in order; without words each caption is a placeholder to type into.", caption_detect, true );

	with_text ( detect, "comp", false, "Composition name; the open one when left out" );
	with_text ( detect, "words", false, "Everything that is said, in order" );
	with_number ( detect, "per", false, "Most words in one caption; 7 when left out" );
	with_number ( detect, "longest", false, "Longest placeholder caption in seconds when no words are given; 6 when left out" );
	with_number ( detect, "gap", false, "Pauses shorter than this stay inside one caption stretch, in seconds" );
	with_number ( detect, "shortest", false, "Sounds shorter than this are ignored, in seconds" );
	with_number ( detect, "size", false, "Font size in pixels" );
	with_text ( detect, "color", false, "Text color, for example #ffffff" );

	action& heard = registry_add ( "speech_transcribe", "Transcribe speech", "Composition", "Runs the built-in speech recognizer over the composition's sound and returns what is said, sentence by sentence, with the start and end of every word.", transcribe_speech, false );

	with_text ( heard, "comp", false, "Composition name; the open one when left out" );
	with_text ( heard, "model", false, "Folder holding a Whisper model in safetensors form; SLATE_SPEECH_MODEL when left out" );

	action& written = registry_add ( "caption_transcribe", "Captions from transcript", "Layer", "Transcribes the composition's speech with the built-in recognizer and adds word-timed captions that follow what is said.", caption_transcribe, true );

	with_text ( written, "comp", false, "Composition name; the open one when left out" );
	with_text ( written, "model", false, "Folder holding a Whisper model in safetensors form; SLATE_SPEECH_MODEL when left out" );
	with_number ( written, "per", false, "Most words in one caption; 7 when left out" );
	with_number ( written, "longest", false, "Longest caption in seconds; 6 when left out" );
	with_number ( written, "size", false, "Font size in pixels" );
	with_text ( written, "color", false, "Text color, for example #ffffff" );

	action& beat = registry_add ( "beat_markers", "Markers on beats", "Composition", "Listens for beats and sharp hits in the sound and puts a marker on each one.", beat_markers, true );

	with_text ( beat, "comp", false, "Composition name; the open one when left out" );
	with_number ( beat, "sensitivity", false, "0 marks only the hardest hits, 100 marks soft ones too; 50 when left out" );
	with_flag ( beat, "clear", false, "true removes the markers that were there first" );
	with_text ( beat, "text", false, "Note for each marker; Beat when left out" );
}