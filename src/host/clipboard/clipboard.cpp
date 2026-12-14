#include "host/clipboard/clipboard.h"
#include "host/win32_desktop/win32_desktop.h"
#include "host/heap/heap.h"
#include "base/strings/strings.h"

host::clipboard_state host::clipboard_now;

void host::clipboard_put ( const char* text ) {
	clipboard_now.kept.clear ( );
	clipboard_now.kept.add ( text ? text : "" );

#if defined ( _WIN32 )
	base::writer lines;

	for ( int32_t i = 0; text && text [ i ]; i++ ) {
		if ( text [ i ] == '\n' && ( i == 0 || text [ i - 1 ] != '\r' ) )
			lines.letter ( '\r' );

		lines.letter ( text [ i ] );
	}

	int32_t room = lines.size ( ) + 2;
	void* block = GlobalAlloc ( 2, static_cast < size_t > ( room ) * sizeof ( wchar_t ) );

	if ( !block )
		return;

	wchar_t* wide = static_cast < wchar_t* > ( GlobalLock ( block ) );

	if ( !wide ) {
		GlobalFree ( block );

		return;
	}

	base::widen ( lines.size ( ) ? lines.get ( ) : "", wide, room );
	GlobalUnlock ( block );

	if ( !OpenClipboard ( nullptr ) ) {
		GlobalFree ( block );

		return;
	}

	EmptyClipboard ( );

	if ( !SetClipboardData ( 13, block ) )
		GlobalFree ( block );

	CloseClipboard ( );
#endif
}

void host::clipboard_take ( base::writer& out ) {
#if defined ( _WIN32 )
	if ( OpenClipboard ( nullptr ) ) {
		void* block = GetClipboardData ( 13 );
		const wchar_t* wide = block ? static_cast < const wchar_t* > ( GlobalLock ( block ) ) : nullptr;

		if ( wide ) {
			int32_t size = 0;

			while ( wide [ size ] )
				size++;

			int32_t room = size * 3 + 8;
			char* packed = static_cast < char* > ( heap_take ( static_cast < size_t > ( room ) ) );

			if ( packed ) {
				int32_t used = base::narrow ( wide, packed, room );

				for ( int32_t i = 0; i < used; i++ )
					if ( packed [ i ] != '\r' )
						out.letter ( packed [ i ] );

				heap_give ( packed );
			}

			GlobalUnlock ( block );
			CloseClipboard ( );

			return;
		}

		CloseClipboard ( );
	}
#endif

	out.add ( clipboard_now.kept.size ( ) ? clipboard_now.kept.get ( ) : "", clipboard_now.kept.size ( ) );
}