#pragma once

#include "base/types/types.h"

namespace base {
	struct text {
		char* chars = nullptr;
		int32_t size = 0;

		text ( ) = default;

		text ( const char* from );

		text ( const char* from, int32_t count );

		text ( const text& other );

		text ( text&& other ) noexcept;

		~text ( );

		text& operator= ( const text& other );

		text& operator= ( text&& other ) noexcept;

		void set ( const char* from, int32_t count );

		const char* get ( ) const;

		bool empty ( ) const;

		bool is ( const char* other ) const;
	};
}