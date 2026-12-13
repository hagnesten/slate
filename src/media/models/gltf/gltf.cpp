#include "media/models/gltf/gltf.h"
#include "host/files/files.h"
#include "base/base64/base64.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/memory/memory.h"
#include "base/math/math.h"

void media::gltf_multiply ( const float* a, const float* b, float* out ) {
	float made [ 16 ];

	for ( int32_t c = 0; c < 4; c++ )
		for ( int32_t r = 0; r < 4; r++ )
			made [ c * 4 + r ] = a [ r ] * b [ c * 4 ] + a [ 4 + r ] * b [ c * 4 + 1 ] + a [ 8 + r ] * b [ c * 4 + 2 ] + a [ 12 + r ] * b [ c * 4 + 3 ];

	for ( int32_t i = 0; i < 16; i++ )
		out [ i ] = made [ i ];
}

void media::gltf_node_matrix ( const base::json& node, float* out ) {
	const base::json* matrix = base::json_find ( node, "matrix" );
	const base::json* move = base::json_find ( node, "translation" );
	const base::json* turn = base::json_find ( node, "rotation" );
	const base::json* size = base::json_find ( node, "scale" );
	float t [ 3 ] = { };
	float q [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	float s [ 3 ] = { 1.0f, 1.0f, 1.0f };

	if ( matrix && matrix->items.count ( ) == 16 ) {
		for ( int32_t i = 0; i < 16; i++ )
			out [ i ] = static_cast < float > ( matrix->items [ i ].number );

		return;
	}

	for ( int32_t i = 0; move && i < 3 && i < move->items.count ( ); i++ )
		t [ i ] = static_cast < float > ( move->items [ i ].number );

	for ( int32_t i = 0; turn && i < 4 && i < turn->items.count ( ); i++ )
		q [ i ] = static_cast < float > ( turn->items [ i ].number );

	for ( int32_t i = 0; size && i < 3 && i < size->items.count ( ); i++ )
		s [ i ] = static_cast < float > ( size->items [ i ].number );

	float x = q [ 0 ];
	float y = q [ 1 ];
	float z = q [ 2 ];
	float w = q [ 3 ];
	float rotation [ 9 ] = { 1.0f - 2.0f * ( y * y + z * z ), 2.0f * ( x * y + z * w ), 2.0f * ( x * z - y * w ), 2.0f * ( x * y - z * w ), 1.0f - 2.0f * ( x * x + z * z ), 2.0f * ( y * z + x * w ), 2.0f * ( x * z + y * w ), 2.0f * ( y * z - x * w ), 1.0f - 2.0f * ( x * x + y * y ) };

	for ( int32_t c = 0; c < 3; c++ ) {
		for ( int32_t r = 0; r < 3; r++ )
			out [ c * 4 + r ] = rotation [ c * 3 + r ] * s [ c ];

		out [ c * 4 + 3 ] = 0.0f;
	}

	out [ 12 ] = t [ 0 ];
	out [ 13 ] = t [ 1 ];
	out [ 14 ] = t [ 2 ];
	out [ 15 ] = 1.0f;
}

bool media::gltf_accessor ( const gltf_file& file, int32_t index, int32_t parts, base::list < float >& out ) {
	const base::json* accessors = base::json_find ( file.document, "accessors" );
	const base::json* views = base::json_find ( file.document, "bufferViews" );

	out.clear ( );

	if ( !accessors || !views || index < 0 || index >= accessors->items.count ( ) )
		return false;

	const base::json& accessor = accessors->items [ index ];
	int32_t view_index = static_cast < int32_t > ( base::json_number ( accessor, "bufferView", -1.0 ) );
	int32_t count = static_cast < int32_t > ( base::json_number ( accessor, "count", 0.0 ) );

	if ( static_cast < int32_t > ( base::json_number ( accessor, "componentType", 0.0 ) ) != 5126 || view_index < 0 || view_index >= views->items.count ( ) || count < 0 )
		return false;

	const base::json& view = views->items [ view_index ];
	int32_t buffer = static_cast < int32_t > ( base::json_number ( view, "buffer", 0.0 ) );
	int64_t start = static_cast < int64_t > ( base::json_number ( view, "byteOffset", 0.0 ) + base::json_number ( accessor, "byteOffset", 0.0 ) );
	int64_t stride = static_cast < int64_t > ( base::json_number ( view, "byteStride", 0.0 ) );

	if ( buffer < 0 || buffer >= file.buffers.count ( ) )
		return false;

	stride = stride > 0 ? stride : parts * 4;

	const base::list < uint8_t >& bytes = file.buffers [ buffer ];

	if ( count > 0 && start + ( count - 1 ) * stride + parts * 4 > bytes.count ( ) )
		return false;

	out.resize ( count * parts );

	for ( int32_t i = 0; i < count; i++ )
		base::copy ( out.data ( ) + i * parts, bytes.data ( ) + start + i * stride, static_cast < size_t > ( parts * 4 ) );

	return true;
}

bool media::gltf_indices ( const gltf_file& file, int32_t index, base::list < uint32_t >& out ) {
	const base::json* accessors = base::json_find ( file.document, "accessors" );
	const base::json* views = base::json_find ( file.document, "bufferViews" );

	out.clear ( );

	if ( !accessors || !views || index < 0 || index >= accessors->items.count ( ) )
		return false;

	const base::json& accessor = accessors->items [ index ];
	int32_t kind = static_cast < int32_t > ( base::json_number ( accessor, "componentType", 0.0 ) );
	int32_t width = kind == 5121 ? 1 : kind == 5123 ? 2 : kind == 5125 ? 4 : 0;
	int32_t view_index = static_cast < int32_t > ( base::json_number ( accessor, "bufferView", -1.0 ) );
	int32_t count = static_cast < int32_t > ( base::json_number ( accessor, "count", 0.0 ) );

	if ( width == 0 || view_index < 0 || view_index >= views->items.count ( ) || count < 0 )
		return false;

	const base::json& view = views->items [ view_index ];
	int32_t buffer = static_cast < int32_t > ( base::json_number ( view, "buffer", 0.0 ) );
	int64_t start = static_cast < int64_t > ( base::json_number ( view, "byteOffset", 0.0 ) + base::json_number ( accessor, "byteOffset", 0.0 ) );

	if ( buffer < 0 || buffer >= file.buffers.count ( ) || start + static_cast < int64_t > ( count ) * width > file.buffers [ buffer ].count ( ) )
		return false;

	const uint8_t* at = file.buffers [ buffer ].data ( ) + start;

	out.resize ( count );

	for ( int32_t i = 0; i < count; i++ ) {
		uint32_t value = 0;

		for ( int32_t b = 0; b < width; b++ )
			value |= static_cast < uint32_t > ( at [ i * width + b ] ) << ( 8 * b );

		out [ i ] = value;
	}

	return true;
}

void media::gltf_mesh ( const gltf_file& file, int32_t index, const float* matrix, mesh_model& out ) {
	const base::json* meshes = base::json_find ( file.document, "meshes" );
	const base::json* materials = base::json_find ( file.document, "materials" );

	if ( !meshes || index < 0 || index >= meshes->items.count ( ) )
		return;

	const base::json* primitives = base::json_find ( meshes->items [ index ], "primitives" );

	for ( int32_t p = 0; primitives && p < primitives->items.count ( ); p++ ) {
		const base::json& primitive = primitives->items [ p ];
		const base::json* attributes = base::json_find ( primitive, "attributes" );
		base::list < float > points;
		base::list < uint32_t > order;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		int32_t material = static_cast < int32_t > ( base::json_number ( primitive, "material", -1.0 ) );

		if ( !attributes || base::json_number ( primitive, "mode", 4.0 ) != 4.0 )
			continue;

		if ( !gltf_accessor ( file, static_cast < int32_t > ( base::json_number ( *attributes, "POSITION", -1.0 ) ), 3, points ) )
			continue;

		if ( base::json_find ( primitive, "indices" ) ) {
			if ( !gltf_indices ( file, static_cast < int32_t > ( base::json_number ( primitive, "indices", -1.0 ) ), order ) )
				continue;
		}
		else {
			order.resize ( points.count ( ) / 3 );

			for ( int32_t i = 0; i < order.count ( ); i++ )
				order [ i ] = static_cast < uint32_t > ( i );
		}

		if ( materials && material >= 0 && material < materials->items.count ( ) ) {
			const base::json* metal = base::json_find ( materials->items [ material ], "pbrMetallicRoughness" );
			const base::json* factor = metal ? base::json_find ( *metal, "baseColorFactor" ) : nullptr;

			for ( int32_t c = 0; factor && c < 4 && c < factor->items.count ( ); c++ )
				color [ c ] = static_cast < float > ( factor->items [ c ].number );
		}

		int32_t vertices = points.count ( ) / 3;

		for ( int32_t t = 0; t + 2 < order.count ( ); t += 3 ) {
			if ( order [ t ] >= static_cast < uint32_t > ( vertices ) || order [ t + 1 ] >= static_cast < uint32_t > ( vertices ) || order [ t + 2 ] >= static_cast < uint32_t > ( vertices ) )
				continue;

			for ( int32_t k = 0; k < 3; k++ ) {
				const float* v = points.data ( ) + order [ t + k ] * 3;

				for ( int32_t r = 0; r < 3; r++ )
					out.points.push ( matrix [ r ] * v [ 0 ] + matrix [ 4 + r ] * v [ 1 ] + matrix [ 8 + r ] * v [ 2 ] + matrix [ 12 + r ] );
			}

			for ( int32_t c = 0; c < 4; c++ )
				out.colors.push ( color [ c ] );
		}
	}
}

void media::gltf_node ( const gltf_file& file, int32_t index, const float* parent, int32_t depth, mesh_model& out ) {
	const base::json* nodes = base::json_find ( file.document, "nodes" );

	if ( !nodes || index < 0 || index >= nodes->items.count ( ) || depth > 64 )
		return;

	const base::json& node = nodes->items [ index ];
	float local [ 16 ];
	float whole [ 16 ];

	gltf_node_matrix ( node, local );
	gltf_multiply ( parent, local, whole );

	if ( base::json_find ( node, "mesh" ) )
		gltf_mesh ( file, static_cast < int32_t > ( base::json_number ( node, "mesh", -1.0 ) ), whole, out );

	const base::json* children = base::json_find ( node, "children" );

	for ( int32_t i = 0; children && i < children->items.count ( ); i++ )
		gltf_node ( file, static_cast < int32_t > ( children->items [ i ].number ), whole, depth + 1, out );
}

bool media::gltf_is ( const uint8_t* data, int64_t size ) {
	if ( size >= 12 && data [ 0 ] == 'g' && data [ 1 ] == 'l' && data [ 2 ] == 'T' && data [ 3 ] == 'F' )
		return true;

	for ( int64_t i = 0; i < size && i < 4096; i++ ) {
		if ( data [ i ] == ' ' || data [ i ] == '\n' || data [ i ] == '\r' || data [ i ] == '\t' )
			continue;

		if ( data [ i ] != '{' )
			return false;

		for ( int64_t k = i; k + 7 < size && k < 4096; k++ )
			if ( base::starts ( reinterpret_cast < const char* > ( data + k ), "\"asset\"" ) )
				return true;

		return false;
	}

	return false;
}

bool media::gltf_read ( const uint8_t* data, int64_t size, const char* folder, mesh_model& out ) {
	gltf_file file;
	const char* text = reinterpret_cast < const char* > ( data );
	int64_t text_size = size;
	base::list < uint8_t > binary;

	out = mesh_model { };

	if ( size >= 20 && data [ 0 ] == 'g' && data [ 1 ] == 'l' && data [ 2 ] == 'T' && data [ 3 ] == 'F' ) {
		uint32_t json_size = 0;
		uint32_t json_kind = 0;

		base::copy ( &json_size, data + 12, 4 );
		base::copy ( &json_kind, data + 16, 4 );

		if ( json_kind != 0x4E4F534Au || 20 + static_cast < int64_t > ( json_size ) > size )
			return false;

		text = reinterpret_cast < const char* > ( data + 20 );
		text_size = json_size;

		int64_t next = 20 + json_size;

		if ( next + 8 <= size ) {
			uint32_t bin_size = 0;
			uint32_t bin_kind = 0;

			base::copy ( &bin_size, data + next, 4 );
			base::copy ( &bin_kind, data + next + 4, 4 );

			if ( bin_kind == 0x004E4942u && next + 8 + static_cast < int64_t > ( bin_size ) <= size ) {
				binary.resize ( static_cast < int32_t > ( bin_size ) );
				base::copy ( binary.data ( ), data + next + 8, bin_size );
			}
		}
	}

	if ( !base::json_parse ( text, static_cast < int32_t > ( text_size ), file.document ) )
		return false;

	const base::json* buffers = base::json_find ( file.document, "buffers" );

	for ( int32_t i = 0; buffers && i < buffers->items.count ( ); i++ ) {
		const char* uri = base::json_text ( buffers->items [ i ], "uri", "" );
		base::list < uint8_t >& held = file.buffers.emplace ( );

		if ( !uri [ 0 ] ) {
			held = binary;

			continue;
		}

		if ( base::starts ( uri, "data:" ) ) {
			int32_t comma = base::find ( uri, "," );

			if ( comma < 0 || !base::base64_read ( uri + comma + 1, held ) )
				return false;

			continue;
		}

		base::writer path;

		path.add ( folder && folder [ 0 ] ? folder : "." ).letter ( '/' ).add ( uri );

		if ( !host::read_file ( path.get ( ), held ) )
			return false;
	}

	const float identity [ 16 ] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
	const base::json* scenes = base::json_find ( file.document, "scenes" );
	const base::json* nodes = base::json_find ( file.document, "nodes" );
	int32_t chosen = static_cast < int32_t > ( base::json_number ( file.document, "scene", 0.0 ) );
	const base::json* roots = scenes && chosen >= 0 && chosen < scenes->items.count ( ) ? base::json_find ( scenes->items [ chosen ], "nodes" ) : nullptr;

	if ( roots ) {
		for ( int32_t i = 0; i < roots->items.count ( ); i++ )
			gltf_node ( file, static_cast < int32_t > ( roots->items [ i ].number ), identity, 0, out );
	}
	else {
		for ( int32_t i = 0; nodes && i < nodes->items.count ( ); i++ ) {
			bool child = false;

			for ( int32_t k = 0; k < nodes->items.count ( ) && !child; k++ ) {
				const base::json* children = base::json_find ( nodes->items [ k ], "children" );

				for ( int32_t c = 0; children && c < children->items.count ( ) && !child; c++ )
					child = static_cast < int32_t > ( children->items [ c ].number ) == i;
			}

			if ( !child )
				gltf_node ( file, i, identity, 0, out );
		}
	}

	for ( int32_t c = 0; c < 3; c++ ) {
		out.low [ c ] = 1.0e30f;
		out.high [ c ] = -1.0e30f;
	}

	for ( int32_t i = 0; i + 2 < out.points.count ( ); i += 3 ) {
		for ( int32_t c = 0; c < 3; c++ ) {
			out.low [ c ] = base::least ( out.low [ c ], out.points [ i + c ] );
			out.high [ c ] = base::most ( out.high [ c ], out.points [ i + c ] );
		}
	}

	return !out.points.empty ( );
}