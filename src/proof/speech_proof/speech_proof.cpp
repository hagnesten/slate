#include "proof/speech_proof/speech_proof.h"
#include "media/speech/speech_model/speech_model.h"
#include "media/speech/speech_mel/speech_mel.h"
#include "media/speech/speech_transcribe/speech_transcribe.h"
#include "media/speech/speech_words/speech_words.h"
#include "media/sound/wav/wav.h"
#include "actions/script/script.h"
#include "comp/project/project.h"
#include "host/files/files.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool proof::speech_parts_behave ( ) {
	float cost [ 12 ] = { 0, 5, 5, 5, 5, 0, 0, 5, 5, 5, 5, 0 };
	base::list < int32_t > text_at;
	base::list < int32_t > time_at;
	float row [ 9 ] = { 1, 1, 9, 1, 1, 1, 7, 1, 1 };
	base::list < media::speech_piece > words;

	media::speech_dtw ( cost, 3, 4, text_at, time_at );

	if ( text_at.count ( ) != 4 || text_at [ 0 ] != 0 || time_at [ 0 ] != 0 || text_at [ 1 ] != 1 || time_at [ 1 ] != 1 || text_at [ 2 ] != 1 || time_at [ 2 ] != 2 || text_at [ 3 ] != 2 || time_at [ 3 ] != 3 )
		return false;

	media::speech_median_filter ( row, 9, 3 );

	for ( int32_t i = 0; i < 9; i++ )
		if ( row [ i ] != 1.0f )
			return false;

	if ( !media::speech_whole_text ( "ab", 2 ) || media::speech_whole_text ( "a\xc3", 2 ) || !media::speech_whole_text ( "a\xc3\xa9", 3 ) || media::speech_whole_text ( "\xe2\x80", 2 ) )
		return false;

	if ( !media::speech_punctuation ( " ,", 2 ) || media::speech_punctuation ( " ok", 3 ) )
		return false;

	const char* texts [ 5 ] = { " \"", "Hello", ",", " world", "." };

	for ( int32_t i = 0; i < 5; i++ ) {
		media::speech_piece& word = words.emplace ( );

		word.text = base::text ( texts [ i ] );
		word.tokens.push ( i );
	}

	media::speech_merge_punctuation ( words );

	if ( words.count ( ) != 2 || !words [ 0 ].text.is ( " \"Hello," ) || !words [ 1 ].text.is ( " world." ) || words [ 0 ].tokens.count ( ) != 3 )
		return false;

	media::speech_model model;
	base::list < int32_t > sampled;
	base::list < float > logits;

	model.vocabulary = 51864;
	logits.resize ( model.vocabulary );

	for ( int32_t t = 0; t < model.vocabulary; t++ )
		logits [ t ] = 0.0f;

	logits [ 100 ] = 50.0f;
	media::speech_rules ( model, logits.data ( ), sampled );

	float probability = 0.0f;
	double chance = 0.0;
	int32_t first = media::speech_pick ( logits.data ( ), model.vocabulary, probability, chance );

	if ( first < model.special.timestamp_begin || first > model.special.timestamp_begin + 50 )
		return false;

	sampled.push ( model.special.timestamp_begin + 10 );
	sampled.push ( 100 );

	for ( int32_t t = 0; t < model.vocabulary; t++ )
		logits [ t ] = 0.0f;

	logits [ model.special.timestamp_begin + 3 ] = 50.0f;
	media::speech_rules ( model, logits.data ( ), sampled );

	if ( logits [ model.special.timestamp_begin + 3 ] > -1.0e30f || logits [ model.special.timestamp_begin + 10 ] > -1.0e30f || logits [ model.special.timestamp_begin + 11 ] != 0.0f )
		return false;

	base::writer out;
	int32_t refused = actions::script_run ( "comp_create name=Mute width=64 height=64\nspeech_transcribe model=nowhere\ncaption_transcribe model=nowhere\ncaption_transcribe per=0", out );

	comp::project_reset ( );

	return refused == 3;
}

bool proof::speech_report ( const media::speech_result& result ) {
	for ( const media::speech_segment& segment : result.segments ) {
		base::writer line;

		line.add ( "[" ).fixed ( segment.from, 2 ).add ( " - " ).fixed ( segment.to, 2 ).add ( "]" ).add ( segment.text.get ( ), segment.text.size ).add ( "\n" );
		host::print ( line.get ( ) );

		for ( const media::speech_word& word : segment.words ) {
			base::writer said;

			said.add ( "  " ).fixed ( word.from, 2 ).add ( " " ).fixed ( word.to, 2 ).add ( " " ).fixed ( word.probability, 3 ).add ( word.text.get ( ), word.text.size ).add ( "\n" );
			host::print ( said.get ( ) );
		}
	}

	return true;
}

bool proof::speech_transcribes_like_whisper ( ) {
	char folder [ 512 ] = { };

	if ( !host::environment_read ( "SLATE_WHISPER_DIR", folder, 512 ) || !folder [ 0 ] )
		return true;

	media::speech_model model;
	base::writer error;

	if ( !media::speech_load ( model, folder, error ) ) {
		error.add ( "\n" );
		host::print ( error.get ( ) );

		return false;
	}

	base::writer path;
	base::list < uint8_t > bytes;
	media::sound clip;
	base::list < float > samples;
	media::speech_result result;

	path.add ( folder ).add ( "/jfk.wav" );

	if ( !host::read_file ( path.get ( ), bytes ) || !media::wav_read ( bytes.data ( ), bytes.count ( ), clip ) )
		return false;

	media::speech_mono ( clip, samples );

	if ( !media::speech_transcribe ( model, samples, true, result ) )
		return false;

	speech_report ( result );

	const char* texts [ 2 ] = { " And so my fellow Americans ask not what your country can do for you", " ask what you can do for your country" };
	const char* words [ 22 ] = { " And", " so", " my", " fellow", " Americans", " ask", " not", " what", " your", " country", " can", " do", " for", " you", " ask", " what", " you", " can", " do", " for", " your", " country" };
	double times [ 44 ] = { 0.00, 0.76, 0.76, 1.06, 1.06, 1.46, 1.46, 1.76, 1.76, 2.26, 2.26, 3.88, 3.88, 4.52, 4.52, 5.70, 5.70, 6.02, 6.02, 6.36, 6.36, 6.76, 6.76, 7.02, 7.02, 7.26, 7.26, 8.06, 8.06, 8.66, 8.66, 8.94, 8.94, 9.28, 9.28, 9.50, 9.50, 9.72, 9.72, 9.92, 9.92, 10.22, 10.22, 10.50 };
	float chances [ 22 ] = { 0.692f, 0.973f, 0.571f, 0.999f, 0.878f, 0.648f, 0.844f, 0.889f, 0.986f, 0.997f, 0.995f, 0.998f, 0.990f, 0.991f, 0.291f, 0.988f, 0.993f, 0.996f, 0.998f, 0.998f, 0.994f, 0.999f };
	int32_t at = 0;
	bool fine = result.segments.count ( ) == 2;

	for ( int32_t s = 0; fine && s < 2; s++ ) {
		const media::speech_segment& segment = result.segments [ s ];

		fine = segment.text.is ( texts [ s ] );

		for ( int32_t w = 0; fine && w < segment.words.count ( ); w++, at++ ) {
			const media::speech_word& word = segment.words [ w ];

			fine = at < 22 && word.text.is ( words [ at ] ) && base::absolute ( static_cast < float > ( word.from - times [ at * 2 ] ) ) < 0.011f && base::absolute ( static_cast < float > ( word.to - times [ at * 2 + 1 ] ) ) < 0.011f && base::absolute ( word.probability - chances [ at ] ) < 0.02f;
		}
	}

	media::speech_unload ( model );

	base::writer script;
	base::writer out;

	script.add ( "comp_create name=Speech width=320 height=180 duration=11\nfootage_import path=\"" ).add ( path.get ( ) ).add ( "\"\nlayer_add_footage footage=jfk.wav\ncaption_transcribe per=6 model=\"" ).add ( folder ).add ( "\"" );

	bool captioned = actions::script_run ( script.get ( ), out ) == 0 && base::find ( out.get ( ), "\"captions\":5" ) >= 0 && base::find ( out.get ( ), "\"text\":\"ask not what your country\"" ) >= 0;

	comp::project_reset ( );
	media::speech_unload ( media::speech_kept );

	return fine && captioned && at == 22 && base::absolute ( static_cast < float > ( result.segments [ 1 ].to - 10.5 ) ) < 0.011f;
}