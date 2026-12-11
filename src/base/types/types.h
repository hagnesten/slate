#pragma once

using int8_t = signed char;
using uint8_t = unsigned char;
using int16_t = short;
using uint16_t = unsigned short;
using int32_t = int;
using uint32_t = unsigned int;
using int64_t = long long;
using uint64_t = unsigned long long;
using size_t = decltype ( sizeof ( 0 ) );
using intptr_t = decltype ( static_cast < char* > ( nullptr ) - static_cast < char* > ( nullptr ) );
using uintptr_t = size_t;

namespace base {
	constexpr int32_t no_index = -1;

	struct span {
		const uint8_t* data = nullptr;
		int64_t size = 0;
	};
}