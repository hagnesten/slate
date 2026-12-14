#pragma once

#include "base/memory/memory.h"

namespace base {
	template < typename type >
	struct list {
		type* items = nullptr;
		int32_t used = 0;
		int32_t room = 0;

		list ( ) = default;

		list ( const list& other ) {
			assign ( other );
		}

		list ( list&& other ) noexcept {
			items = other.items;
			used = other.used;
			room = other.room;
			other.items = nullptr;
			other.used = 0;
			other.room = 0;
		}

		~list ( ) {
			wipe ( );
		}

		list& operator= ( const list& other ) {
			if ( this != &other )
				assign ( other );

			return *this;
		}

		list& operator= ( list&& other ) noexcept {
			if ( this != &other ) {
				wipe ( );
				items = other.items;
				used = other.used;
				room = other.room;
				other.items = nullptr;
				other.used = 0;
				other.room = 0;
			}

			return *this;
		}

		void assign ( const list& other ) {
			clear ( );
			reserve ( other.used );

			for ( int32_t i = 0; i < other.used; i++ )
				new ( items + i ) type ( other.items [ i ] );

			used = other.used;
		}

		void wipe ( ) {
			clear ( );
			release ( items );
			items = nullptr;
			room = 0;
		}

		void clear ( ) {
			for ( int32_t i = 0; i < used; i++ )
				items [ i ].~type ( );

			used = 0;
		}

		void reserve ( int32_t wanted ) {
			if ( wanted <= room )
				return;

			int32_t grown = room ? room * 2 : 8;

			if ( grown < wanted )
				grown = wanted;

			type* moved = static_cast < type* > ( allocate ( static_cast < size_t > ( grown ) * sizeof ( type ) ) );

			for ( int32_t i = 0; i < used; i++ ) {
				new ( moved + i ) type ( static_cast < type&& > ( items [ i ] ) );
				items [ i ].~type ( );
			}

			release ( items );
			items = moved;
			room = grown;
		}

		type& push ( const type& value ) {
			reserve ( used + 1 );
			new ( items + used ) type ( value );

			return items [ used++ ];
		}

		type& emplace ( ) {
			reserve ( used + 1 );
			new ( items + used ) type ( );

			return items [ used++ ];
		}

		void resize ( int32_t wanted ) {
			reserve ( wanted );

			for ( int32_t i = wanted; i < used; i++ )
				items [ i ].~type ( );

			for ( int32_t i = used; i < wanted; i++ )
				new ( items + i ) type ( );

			used = wanted;
		}

		void resize_raw ( int32_t wanted ) {
			if ( !__is_trivial ( type ) ) {
				resize ( wanted );

				return;
			}

			reserve ( wanted );
			used = wanted;
		}

		void pop ( ) {
			if ( used > 0 )
				items [ --used ].~type ( );
		}

		void insert ( int32_t index, const type& value ) {
			if ( index < 0 || index > used )
				return;

			type held = value;

			reserve ( used + 1 );
			new ( items + used ) type ( );
			used++;

			for ( int32_t i = used - 1; i > index; i-- )
				items [ i ] = static_cast < type&& > ( items [ i - 1 ] );

			items [ index ] = static_cast < type&& > ( held );
		}

		void remove_at ( int32_t index ) {
			if ( index < 0 || index >= used )
				return;

			for ( int32_t i = index; i + 1 < used; i++ )
				items [ i ] = static_cast < type&& > ( items [ i + 1 ] );

			items [ --used ].~type ( );
		}

		void swap ( list& other ) {
			type* kept_items = items;
			int32_t kept_used = used;
			int32_t kept_room = room;

			items = other.items;
			used = other.used;
			room = other.room;
			other.items = kept_items;
			other.used = kept_used;
			other.room = kept_room;
		}

		int32_t count ( ) const { return used; }

		bool empty ( ) const { return used == 0; }

		type* data ( ) { return items; }

		const type* data ( ) const { return items; }

		type& operator[] ( int32_t index ) { return items [ index ]; }

		const type& operator[] ( int32_t index ) const { return items [ index ]; }

		type& back ( ) { return items [ used - 1 ]; }

		const type& back ( ) const { return items [ used - 1 ]; }

		type* begin ( ) { return items; }

		type* end ( ) { return items + used; }

		const type* begin ( ) const { return items; }

		const type* end ( ) const { return items + used; }
	};
}