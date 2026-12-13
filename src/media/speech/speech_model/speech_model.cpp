#include "media/speech/speech_model/speech_model.h"
#include "media/speech/speech_tensor/speech_tensor.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool media::speech_read_json ( const char* folder, const char* name, base::json& out ) {
	base::writer path;
	base::list < uint8_t > bytes;

	path.add ( folder ).letter ( '/' ).add ( name );

	if ( !host::read_file ( path.get ( ), bytes ) )
		return false;

	return base::json_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out );
}

const float* media::speech_tensor ( const speech_model& model, const base::json& header, const char* name, int64_t count, bool& fine ) {
	const base::json* entry = base::json_find ( header, name );

	if ( !entry ) {
		fine = false;

		return nullptr;
	}

	const base::json* offsets = base::json_find ( *entry, "data_offsets" );
	const char* type = base::json_text ( *entry, "dtype", "" );

	if ( !offsets || offsets->items.count ( ) != 2 || !base::equal ( type, "F32" ) ) {
		fine = false;

		return nullptr;
	}

	int64_t from = static_cast < int64_t > ( offsets->items [ 0 ].number );
	int64_t to = static_cast < int64_t > ( offsets->items [ 1 ].number );

	if ( to - from != count * 4 || model.data_at + to > model.file.count ( ) ) {
		fine = false;

		return nullptr;
	}

	return reinterpret_cast < const float* > ( model.file.data ( ) + model.data_at + from );
}

void media::speech_linear_load ( const speech_model& model, const base::json& header, const char* name, bool biased, speech_linear& into, bool& fine ) {
	base::writer weight;
	base::writer bias;
	int32_t rows = 0;
	int32_t cols = 0;

	weight.add ( name ).add ( ".weight" );
	bias.add ( name ).add ( ".bias" );

	const base::json* entry = base::json_find ( header, weight.get ( ) );
	const base::json* shape = entry ? base::json_find ( *entry, "shape" ) : nullptr;

	if ( !shape || shape->items.count ( ) != 2 ) {
		fine = false;

		return;
	}

	rows = static_cast < int32_t > ( shape->items [ 0 ].number );
	cols = static_cast < int32_t > ( shape->items [ 1 ].number );

	const float* data = speech_tensor ( model, header, weight.get ( ), static_cast < int64_t > ( rows ) * cols, fine );

	if ( !fine )
		return;

	speech_transpose ( data, rows, cols, into.transposed );
	into.bias = biased ? speech_tensor ( model, header, bias.get ( ), rows, fine ) : nullptr;
}

void media::speech_norm_load ( const speech_model& model, const base::json& header, const char* name, speech_norm& into, bool& fine ) {
	base::writer weight;
	base::writer bias;

	weight.add ( name ).add ( ".weight" );
	bias.add ( name ).add ( ".bias" );
	into.weight = speech_tensor ( model, header, weight.get ( ), model.width, fine );
	into.bias = speech_tensor ( model, header, bias.get ( ), model.width, fine );
}

void media::speech_attention_load ( const speech_model& model, const base::json& header, const char* name, speech_attention& into, bool& fine ) {
	const char* parts [ 4 ] = { "q_proj", "k_proj", "v_proj", "out_proj" };
	speech_linear* targets [ 4 ] = { &into.query, &into.key, &into.value, &into.out };

	for ( int32_t i = 0; i < 4; i++ ) {
		base::writer path;

		path.add ( name ).letter ( '.' ).add ( parts [ i ] );
		speech_linear_load ( model, header, path.get ( ), i != 1, *targets [ i ], fine );
	}
}

void media::speech_byte_table ( int16_t* byte_of ) {
	int32_t extra = 0;

	for ( int32_t i = 0; i < 512; i++ )
		byte_of [ i ] = -1;

	for ( int32_t b = 0; b < 256; b++ ) {
		bool plain = ( b >= '!' && b <= '~' ) || ( b >= 0xA1 && b <= 0xAC ) || ( b >= 0xAE && b <= 0xFF );

		if ( plain )
			byte_of [ b ] = static_cast < int16_t > ( b );
		else
			byte_of [ 256 + extra++ ] = static_cast < int16_t > ( b );
	}
}

bool media::speech_vocabulary ( speech_model& model, const char* folder ) {
	base::json vocab;
	base::json added;
	int16_t byte_of [ 512 ] = { };

	if ( !speech_read_json ( folder, "vocab.json", vocab ) )
		return false;

	speech_read_json ( folder, "added_tokens.json", added );
	speech_byte_table ( byte_of );
	model.pieces.clear ( );
	model.pieces.resize ( model.vocabulary );

	for ( int32_t i = 0; i < vocab.keys.count ( ); i++ ) {
		int32_t id = static_cast < int32_t > ( vocab.items [ i ].number );
		const char* name = vocab.keys [ i ].get ( );
		base::writer bytes;

		if ( id < 0 || id >= model.vocabulary )
			continue;

		for ( int32_t at = 0; name [ at ]; ) {
			uint32_t code = 0;
			int32_t used = base::next_code ( name + at, code );

			at += used > 0 ? used : 1;

			if ( code < 512 && byte_of [ code ] >= 0 )
				bytes.letter ( static_cast < char > ( byte_of [ code ] ) );
		}

		model.pieces [ id ] = base::text ( bytes.get ( ), bytes.size ( ) );
	}

	for ( int32_t i = 0; i < added.keys.count ( ); i++ ) {
		int32_t id = static_cast < int32_t > ( added.items [ i ].number );
		const char* name = added.keys [ i ].get ( );

		if ( id >= 0 && id < model.vocabulary )
			model.pieces [ id ] = base::text ( name );

		if ( base::equal ( name, "<|en|>" ) )
			model.special.english = id;

		if ( base::equal ( name, "<|transcribe|>" ) )
			model.special.transcribe = id;

		if ( base::equal ( name, "<|notimestamps|>" ) ) {
			model.special.no_timestamps = id;
			model.special.timestamp_begin = id + 1;
		}

		if ( base::equal ( name, "<|nocaptions|>" ) || base::equal ( name, "<|nospeech|>" ) )
			model.special.no_speech = id;

		if ( base::equal ( name, "<|startoftranscript|>" ) )
			model.special.start = id;
	}

	return true;
}

double media::speech_hertz_to_mel ( double hertz ) {
	if ( hertz < 1000.0 )
		return 3.0 * hertz / 200.0;

	return 15.0 + base::logarithm_wide ( hertz / 1000.0 ) / ( base::logarithm_wide ( 6.4 ) / 27.0 );
}

double media::speech_mel_to_hertz ( double mel ) {
	if ( mel < 15.0 )
		return 200.0 * mel / 3.0;

	return 1000.0 * base::exponent_wide ( ( base::logarithm_wide ( 6.4 ) / 27.0 ) * ( mel - 15.0 ) );
}

void media::speech_filter_bank ( speech_model& model ) {
	int32_t mels = model.mels;
	double low = speech_hertz_to_mel ( 0.0 );
	double high = speech_hertz_to_mel ( speech_rate / 2.0 );
	double points [ 130 ] = { };

	for ( int32_t i = 0; i < mels + 2; i++ )
		points [ i ] = speech_mel_to_hertz ( low + ( high - low ) * i / ( mels + 1 ) );

	for ( int32_t m = 0; m < mels; m++ ) {
		double area = 2.0 / ( points [ m + 2 ] - points [ m ] );

		for ( int32_t b = 0; b < speech_bins; b++ ) {
			double hertz = ( speech_rate / 2.0 ) * b / ( speech_bins - 1 );
			double rising = ( hertz - points [ m ] ) / ( points [ m + 1 ] - points [ m ] );
			double falling = ( points [ m + 2 ] - hertz ) / ( points [ m + 2 ] - points [ m + 1 ] );

			model.filters [ m * speech_bins + b ] = static_cast < float > ( base::most ( 0.0, base::least ( rising, falling ) ) * area );
		}
	}
}

bool media::speech_load ( speech_model& model, const char* folder, base::writer& error ) {
	base::json config;
	base::json generation;
	base::writer path;
	bool fine = true;

	speech_unload ( model );

	if ( !speech_read_json ( folder, "config.json", config ) ) {
		error.add ( "the speech model folder has no readable config.json: " ).add ( folder );

		return false;
	}

	speech_read_json ( folder, "generation_config.json", generation );
	model.width = static_cast < int32_t > ( base::json_number ( config, "d_model", 0.0 ) );
	model.heads = static_cast < int32_t > ( base::json_number ( config, "encoder_attention_heads", 0.0 ) );
	model.encoder_layers = static_cast < int32_t > ( base::json_number ( config, "encoder_layers", 0.0 ) );
	model.decoder_layers = static_cast < int32_t > ( base::json_number ( config, "decoder_layers", 0.0 ) );
	model.mels = static_cast < int32_t > ( base::json_number ( config, "num_mel_bins", 80.0 ) );
	model.vocabulary = static_cast < int32_t > ( base::json_number ( config, "vocab_size", 0.0 ) );
	model.context = static_cast < int32_t > ( base::json_number ( config, "max_target_positions", 448.0 ) );
	model.special.end = static_cast < int32_t > ( base::json_number ( config, "eos_token_id", 50256.0 ) );
	model.special.start = static_cast < int32_t > ( base::json_number ( config, "decoder_start_token_id", 50257.0 ) );
	model.multilingual = base::json_flag ( generation, "is_multilingual", model.vocabulary >= 51865 );

	if ( model.width <= 0 || model.heads <= 0 || model.width % model.heads != 0 || model.encoder_layers <= 0 || model.decoder_layers <= 0 || model.vocabulary <= 0 || ( model.mels != 80 && model.mels != 128 ) ) {
		error.add ( "config.json does not describe a Whisper model Slate can run" );

		return false;
	}

	path.add ( folder ).add ( "/model.safetensors" );

	if ( !host::read_file ( path.get ( ), model.file ) || model.file.count ( ) < 16 ) {
		error.add ( "could not read " ).add ( path.get ( ) );

		return false;
	}

	uint64_t header_size = 0;

	for ( int32_t i = 0; i < 8; i++ )
		header_size |= static_cast < uint64_t > ( model.file [ i ] ) << ( 8 * i );

	base::json header;

	if ( header_size > static_cast < uint64_t > ( model.file.count ( ) - 8 ) || !base::json_parse ( reinterpret_cast < const char* > ( model.file.data ( ) + 8 ), static_cast < int32_t > ( header_size ), header ) ) {
		error.add ( "model.safetensors has a broken header" );

		return false;
	}

	model.data_at = 8 + static_cast < int64_t > ( header_size );

	int32_t width = model.width;
	int32_t frames = static_cast < int32_t > ( base::json_number ( config, "max_source_positions", 1500.0 ) );

	const float* conv1 = speech_tensor ( model, header, "model.encoder.conv1.weight", static_cast < int64_t > ( width ) * model.mels * 3, fine );
	const float* conv2 = speech_tensor ( model, header, "model.encoder.conv2.weight", static_cast < int64_t > ( width ) * width * 3, fine );

	model.conv1.bias = speech_tensor ( model, header, "model.encoder.conv1.bias", width, fine );
	model.conv2.bias = speech_tensor ( model, header, "model.encoder.conv2.bias", width, fine );
	model.positions = frames;

	if ( fine ) {
		speech_transpose ( conv1, width, model.mels * 3, model.conv1.transposed );
		speech_transpose ( conv2, width, width * 3, model.conv2.transposed );
	}
	model.encoder_positions = speech_tensor ( model, header, "model.encoder.embed_positions.weight", static_cast < int64_t > ( frames ) * width, fine );
	model.decoder_positions = speech_tensor ( model, header, "model.decoder.embed_positions.weight", static_cast < int64_t > ( model.context ) * width, fine );
	model.embedding = speech_tensor ( model, header, "model.decoder.embed_tokens.weight", static_cast < int64_t > ( model.vocabulary ) * width, fine );
	speech_norm_load ( model, header, "model.encoder.layer_norm", model.encoder_norm, fine );
	speech_norm_load ( model, header, "model.decoder.layer_norm", model.decoder_norm, fine );
	model.encoder.resize ( model.encoder_layers );
	model.decoder.resize ( model.decoder_layers );

	for ( int32_t side = 0; side < 2 && fine; side++ ) {
		base::list < speech_layer >& layers = side == 0 ? model.encoder : model.decoder;

		for ( int32_t l = 0; l < layers.count ( ) && fine; l++ ) {
			base::writer base_name;
			speech_layer& layer = layers [ l ];

			base_name.add ( side == 0 ? "model.encoder.layers." : "model.decoder.layers." ).number ( l );

			base::writer name;

			name.add ( base_name.get ( ) ).add ( ".self_attn" );
			speech_attention_load ( model, header, name.get ( ), layer.self, fine );
			name.clear ( );
			name.add ( base_name.get ( ) ).add ( ".self_attn_layer_norm" );
			speech_norm_load ( model, header, name.get ( ), layer.self.norm, fine );

			if ( side == 1 ) {
				name.clear ( );
				name.add ( base_name.get ( ) ).add ( ".encoder_attn" );
				speech_attention_load ( model, header, name.get ( ), layer.cross, fine );
				name.clear ( );
				name.add ( base_name.get ( ) ).add ( ".encoder_attn_layer_norm" );
				speech_norm_load ( model, header, name.get ( ), layer.cross.norm, fine );
			}

			name.clear ( );
			name.add ( base_name.get ( ) ).add ( ".final_layer_norm" );
			speech_norm_load ( model, header, name.get ( ), layer.feed_norm, fine );
			name.clear ( );
			name.add ( base_name.get ( ) ).add ( ".fc1" );
			speech_linear_load ( model, header, name.get ( ), true, layer.up, fine );
			name.clear ( );
			name.add ( base_name.get ( ) ).add ( ".fc2" );
			speech_linear_load ( model, header, name.get ( ), true, layer.down, fine );
		}
	}

	if ( !fine ) {
		error.add ( "model.safetensors is missing Whisper weights or holds them in a form Slate does not read (32-bit float is needed)" );
		speech_unload ( model );

		return false;
	}

	if ( !speech_vocabulary ( model, folder ) ) {
		error.add ( "the speech model folder has no readable vocab.json" );
		speech_unload ( model );

		return false;
	}

	const base::json* suppress = base::json_find ( generation, "suppress_tokens" );
	const base::json* begin = base::json_find ( generation, "begin_suppress_tokens" );
	const base::json* heads = base::json_find ( generation, "alignment_heads" );

	for ( int32_t i = 0; suppress && i < suppress->items.count ( ); i++ )
		model.suppress.push ( static_cast < int32_t > ( suppress->items [ i ].number ) );

	for ( int32_t i = 0; begin && i < begin->items.count ( ); i++ )
		model.begin_suppress.push ( static_cast < int32_t > ( begin->items [ i ].number ) );

	for ( int32_t i = 0; heads && i < heads->items.count ( ); i++ ) {
		const base::json& pair = heads->items [ i ];

		if ( pair.items.count ( ) == 2 && pair.items [ 0 ].number < model.decoder_layers && pair.items [ 1 ].number < model.heads ) {
			model.alignment.push ( static_cast < int32_t > ( pair.items [ 0 ].number ) );
			model.alignment.push ( static_cast < int32_t > ( pair.items [ 1 ].number ) );
		}
	}

	if ( model.alignment.empty ( ) ) {
		for ( int32_t l = model.decoder_layers / 2; l < model.decoder_layers; l++ ) {
			for ( int32_t h = 0; h < model.heads; h++ ) {
				model.alignment.push ( l );
				model.alignment.push ( h );
			}
		}
	}

	speech_filter_bank ( model );
	model.folder = base::text ( folder );
	model.loaded = true;

	return true;
}

void media::speech_unload ( speech_model& model ) {
	model.loaded = false;
	model.file.wipe ( );
	model.encoder.clear ( );
	model.decoder.clear ( );
	model.pieces.clear ( );
	model.suppress.clear ( );
	model.begin_suppress.clear ( );
	model.alignment.clear ( );
}

void media::speech_token_text ( const speech_model& model, int32_t token, base::writer& out ) {
	if ( token < 0 || token >= model.pieces.count ( ) || token >= model.special.end )
		return;

	const base::text& piece = model.pieces [ token ];

	out.add ( piece.get ( ), piece.size );
}

media::speech_model media::speech_kept;

media::speech_model* media::speech_shared ( const char* folder, base::writer& error ) {
	if ( !folder || !folder [ 0 ] ) {
		error.add ( "no speech model folder was given; point model at a folder holding a Whisper model.safetensors, config.json, generation_config.json, vocab.json and added_tokens.json" );

		return nullptr;
	}

	if ( speech_kept.loaded && speech_kept.folder.is ( folder ) )
		return &speech_kept;

	speech_unload ( speech_kept );

	if ( !speech_load ( speech_kept, folder, error ) ) {
		speech_unload ( speech_kept );

		return nullptr;
	}

	return &speech_kept;
}