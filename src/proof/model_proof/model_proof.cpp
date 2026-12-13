#include "proof/model_proof/model_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "media/models/gltf/gltf.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "actions/script/script.h"
#include "host/files/files.h"
#include "base/base64/base64.h"
#include "base/strings/strings.h"
#include "base/memory/memory.h"
#include "base/math/math.h"

void proof::model_square ( base::list < uint8_t >& buffer ) {
	const float corners [ 12 ] = { -1.0f, -1.0f, 0.0f, 1.0f, -1.0f, 0.0f, 1.0f, 1.0f, 0.0f, -1.0f, 1.0f, 0.0f };
	const uint16_t order [ 6 ] = { 0, 1, 2, 0, 2, 3 };

	buffer.resize ( 60 );
	base::copy ( buffer.data ( ), corners, 48 );
	base::copy ( buffer.data ( ) + 48, order, 12 );
}

bool proof::models_load_and_draw_in_depth ( ) {
	base::list < uint8_t > buffer;
	base::writer encoded;
	base::writer text;
	base::writer gltf_path;
	base::writer glb_path;
	media::mesh_model model;

	model_square ( buffer );
	base::base64_write ( buffer.data ( ), buffer.count ( ), encoded );

	const char* head = "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0,\"scale\":[1,1,1]}],\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0},\"indices\":1,\"material\":0}]}],\"materials\":[{\"pbrMetallicRoughness\":{\"baseColorFactor\":[1,0,0,1]}}],\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":4,\"type\":\"VEC3\"},{\"bufferView\":1,\"componentType\":5123,\"count\":6,\"type\":\"SCALAR\"}],\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":48},{\"buffer\":0,\"byteOffset\":48,\"byteLength\":12}],\"buffers\":[{\"byteLength\":60";

	text.add ( head ).add ( ",\"uri\":\"data:application/octet-stream;base64," ).add ( encoded.get ( ) ).add ( "\"}]}" );

	bool parsed = media::gltf_read ( reinterpret_cast < const uint8_t* > ( text.get ( ) ), text.size ( ), ".", model ) && model.points.count ( ) == 18 && model.colors [ 0 ] == 1.0f && model.colors [ 1 ] == 0.0f && model.high [ 0 ] == 1.0f && model.low [ 1 ] == -1.0f;
	base::writer json;
	base::list < uint8_t > glb;

	json.add ( head ).add ( "}]}" );

	while ( json.size ( ) % 4 )
		json.letter ( ' ' );

	uint32_t header [ 5 ] = { 0x46546C67u, 2, static_cast < uint32_t > ( 12 + 8 + json.size ( ) + 8 + 60 ), static_cast < uint32_t > ( json.size ( ) ), 0x4E4F534Au };
	uint32_t chunk [ 2 ] = { 60, 0x004E4942u };

	glb.resize ( static_cast < int32_t > ( header [ 2 ] ) );
	base::copy ( glb.data ( ), header, 20 );
	base::copy ( glb.data ( ) + 20, json.get ( ), static_cast < size_t > ( json.size ( ) ) );
	base::copy ( glb.data ( ) + 20 + json.size ( ), chunk, 8 );
	base::copy ( glb.data ( ) + 28 + json.size ( ), buffer.data ( ), 60 );
	temp_path ( "slate_proof_square.gltf", gltf_path );
	temp_path ( "slate_proof_square.glb", glb_path );

	bool binary = media::gltf_is ( glb.data ( ), glb.count ( ) ) && media::gltf_read ( glb.data ( ), glb.count ( ), ".", model ) && model.points.count ( ) == 18;

	if ( !host::write_file ( gltf_path.get ( ), text.get ( ), text.size ( ) ) || !host::write_file ( glb_path.get ( ), glb.data ( ), glb.count ( ) ) )
		return false;

	base::writer script;
	base::writer out;

	comp::project_reset ( );
	script.add ( "comp_create name=Model width=200 height=200 duration=1\ncomp_set background=#000000\nfootage_import path=\"" ).add ( gltf_path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_square.gltf name=Square\nfootage_import path=\"" ).add ( glb_path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_square.glb name=Second\nproperty_set property=position value=100,100,400\nlayer_add_solid name=Cover color=#0000ff width=60 height=60\nlayer_3d\nproperty_set property=position value=130,100,-50" );

	bool built = actions::script_run ( script.get ( ), out ) == 0;
	comp::composition* in = comp::project_find ( "Model" );
	draw::canvas frame;
	bool drawn = false;

	if ( built && in ) {
		comp::compose_frame ( *in, 0.0, frame );

		const float* middle = frame.rgba.data ( ) + ( 100 * 200 + 90 ) * 4;
		const float* covered = frame.rgba.data ( ) + ( 100 * 200 + 130 ) * 4;
		const float* corner = frame.rgba.data ( ) + ( 10 * 200 + 10 ) * 4;

		drawn = middle [ 0 ] > 0.9f && middle [ 2 ] < 0.05f && covered [ 2 ] > 0.9f && covered [ 0 ] < 0.05f && corner [ 0 ] < 0.01f && corner [ 3 ] > 0.99f;
	}

	host::remove_file ( gltf_path.get ( ) );
	host::remove_file ( glb_path.get ( ) );
	comp::project_reset ( );

	return parsed && binary && built && drawn;
}