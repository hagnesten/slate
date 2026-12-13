#pragma once

#include "comp/composition/composition.h"
#include "base/writer/writer.h"

namespace comp {
	enum class node_kind : int32_t {
		OUTPUT,
		LAYER,
		FOOTAGE,
		NESTED
	};

	enum class link_kind : int32_t {
		FEEDS,
		SOURCE,
		MATTE,
		PARENT
	};

	struct node_item {
		node_kind kind = node_kind::LAYER;
		base::text name;
		base::text detail;
		uint64_t id = 0;
		int32_t column = 0;
		int32_t row = 0;
	};

	struct node_link {
		int32_t from = 0;
		int32_t to = 0;
		link_kind kind = link_kind::FEEDS;
	};

	struct node_graph {
		base::list < node_item > items;
		base::list < node_link > links;
		int32_t rows = 0;
	};

	extern const char* const node_kind_names [ 4 ];

	extern const char* const link_kind_names [ 4 ];

	int32_t node_find ( const node_graph& graph, node_kind kind, uint64_t id );

	void node_detail ( const layer& each, base::writer& out );

	void node_build ( const composition& in, node_graph& out );
}