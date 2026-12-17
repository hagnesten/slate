#pragma once

#include "base/types/types.h"

#if defined ( _WIN32 )

namespace win32 {
	using handle = void*;

	constexpr uint32_t generic_read = 0x80000000u;
	constexpr uint32_t generic_write = 0x40000000u;
	constexpr uint32_t share_read = 1;
	constexpr uint32_t open_existing = 3;
	constexpr uint32_t create_always = 2;
	constexpr uint32_t attribute_normal = 0x80;
	constexpr uint32_t no_attributes = 0xFFFFFFFFu;
	constexpr uint32_t already_exists = 183;
	constexpr uint32_t standard_output = 0xFFFFFFF5u;
	constexpr uint32_t standard_error = 0xFFFFFFF4u;
	constexpr uint32_t standard_input = 0xFFFFFFF6u;
	constexpr uint32_t heap_zeroed = 8;

	constexpr uint32_t attribute_folder = 0x10;

	struct find_data {
		uint32_t attributes = 0;
		uint32_t times [ 6 ] = { };
		uint32_t size_high = 0;
		uint32_t size_low = 0;
		uint32_t reserved [ 2 ] = { };
		wchar_t name [ 260 ] = { };
		wchar_t short_name [ 14 ] = { };
	};

	struct security_attributes {
		uint32_t size = sizeof ( security_attributes );
		void* descriptor = nullptr;
		int32_t inherit = 1;
	};

	struct startup_info {
		uint32_t size = sizeof ( startup_info );
		wchar_t* reserved = nullptr;
		wchar_t* desktop = nullptr;
		wchar_t* title = nullptr;
		uint32_t x = 0;
		uint32_t y = 0;
		uint32_t width = 0;
		uint32_t height = 0;
		uint32_t columns = 0;
		uint32_t rows = 0;
		uint32_t fill = 0;
		uint32_t flags = 0;
		uint16_t show = 0;
		uint16_t reserved_size = 0;
		uint8_t* reserved_data = nullptr;
		void* input = nullptr;
		void* output = nullptr;
		void* error = nullptr;
	};

	struct process_information {
		void* process = nullptr;
		void* thread = nullptr;
		uint32_t process_id = 0;
		uint32_t thread_id = 0;
	};

	struct zone_information {
		int32_t bias = 0;
		wchar_t standard_name [ 32 ] = { };
		uint16_t standard_date [ 8 ] = { };
		int32_t standard_bias = 0;
		wchar_t daylight_name [ 32 ] = { };
		uint16_t daylight_date [ 8 ] = { };
		int32_t daylight_bias = 0;
	};

	inline handle bad_handle ( ) { return reinterpret_cast < handle > ( static_cast < intptr_t > ( -1 ) ); }
}

extern "C" {
	__declspec ( dllimport ) void* HeapAlloc ( void* heap, uint32_t flags, size_t bytes );
	__declspec ( dllimport ) void* HeapReAlloc ( void* heap, uint32_t flags, void* block, size_t bytes );
	__declspec ( dllimport ) int32_t HeapFree ( void* heap, uint32_t flags, void* block );
	__declspec ( dllimport ) void* GetProcessHeap ( );
	__declspec ( dllimport ) void* LoadLibraryW ( const wchar_t* name );
	__declspec ( dllimport ) void* LoadLibraryExW ( const wchar_t* name, void* file, uint32_t flags );
	__declspec ( dllimport ) void* AddDllDirectory ( const wchar_t* folder );
	__declspec ( dllimport ) void* GetProcAddress ( void* module, const char* name );
	__declspec ( dllimport ) int32_t FreeLibrary ( void* module );
	__declspec ( dllimport ) void* CreateFileW ( const wchar_t* path, uint32_t access, uint32_t share, void* security, uint32_t creation, uint32_t flags, void* pattern );
	__declspec ( dllimport ) int32_t ReadFile ( void* file, void* data, uint32_t bytes, uint32_t* got, void* overlapped );
	__declspec ( dllimport ) int32_t WriteFile ( void* file, const void* data, uint32_t bytes, uint32_t* put, void* overlapped );
	__declspec ( dllimport ) int32_t CloseHandle ( void* object );
	__declspec ( dllimport ) int32_t PeekNamedPipe ( void* pipe, void* data, uint32_t room, uint32_t* got, uint32_t* waiting, uint32_t* left );
	__declspec ( dllimport ) int32_t GetFileSizeEx ( void* file, int64_t* size );
	__declspec ( dllimport ) int32_t SetFilePointerEx ( void* file, int64_t distance, int64_t* moved, uint32_t method );
	__declspec ( dllimport ) uint32_t GetFileAttributesW ( const wchar_t* path );
	__declspec ( dllimport ) int32_t GetFileAttributesExW ( const wchar_t* path, int32_t level, void* out );
	__declspec ( dllimport ) int32_t DeleteFileW ( const wchar_t* path );
	__declspec ( dllimport ) int32_t CreateDirectoryW ( const wchar_t* path, void* security );
	__declspec ( dllimport ) void* FindFirstFileW ( const wchar_t* pattern, win32::find_data* found );
	__declspec ( dllimport ) int32_t FindNextFileW ( void* search, win32::find_data* found );
	__declspec ( dllimport ) int32_t FindClose ( void* search );
	__declspec ( dllimport ) uint32_t GetLastError ( );
	__declspec ( dllimport ) void* GetStdHandle ( uint32_t which );
	__declspec ( dllimport ) int32_t QueryPerformanceCounter ( int64_t* ticks );
	__declspec ( dllimport ) int32_t QueryPerformanceFrequency ( int64_t* rate );
	__declspec ( dllimport ) void GetSystemTimeAsFileTime ( uint64_t* time );
	__declspec ( dllimport ) void GetSystemTimePreciseAsFileTime ( uint64_t* time );
	__declspec ( dllimport ) int32_t FileTimeToSystemTime ( const uint64_t* time, uint16_t* out );
	__declspec ( dllimport ) int32_t SystemTimeToFileTime ( const uint16_t* time, uint64_t* out );
	__declspec ( dllimport ) int32_t SystemTimeToTzSpecificLocalTime ( const void* zone, const uint16_t* universal, uint16_t* local );
	__declspec ( dllimport ) uint32_t GetCurrentDirectoryW ( uint32_t room, wchar_t* out );
	__declspec ( dllimport ) int32_t SetCurrentDirectoryW ( const wchar_t* path );
	__declspec ( dllimport ) int32_t MoveFileExW ( const wchar_t* from, const wchar_t* to, uint32_t flags );
	__declspec ( dllimport ) int32_t RemoveDirectoryW ( const wchar_t* path );
	__declspec ( dllimport ) uint32_t GetCurrentProcessId ( );
	__declspec ( dllimport ) wchar_t* GetEnvironmentStringsW ( );
	__declspec ( dllimport ) int32_t FreeEnvironmentStringsW ( wchar_t* block );
	__declspec ( dllimport ) uint32_t GetTimeZoneInformation ( win32::zone_information* zone );
	__declspec ( dllimport ) void Sleep ( uint32_t milliseconds );
	__declspec ( dllimport ) __declspec ( noreturn ) void ExitProcess ( uint32_t code );
	__declspec ( dllimport ) const wchar_t* GetCommandLineW ( );
	__declspec ( dllimport ) uint32_t GetEnvironmentVariableW ( const wchar_t* name, wchar_t* out, uint32_t room );
	__declspec ( dllimport ) void* CreateThread ( void* security, size_t stack, uint32_t ( *start ) ( void* ), void* argument, uint32_t flags, uint32_t* id );
	__declspec ( dllimport ) void* CreateSemaphoreW ( void* security, int32_t initial, int32_t most, const wchar_t* name );
	__declspec ( dllimport ) int32_t ReleaseSemaphore ( void* semaphore, int32_t count, int32_t* before );
	__declspec ( dllimport ) uint32_t WaitForSingleObject ( void* object, uint32_t milliseconds );
	__declspec ( dllimport ) int32_t CreatePipe ( void** read, void** write, void* security, uint32_t size );
	__declspec ( dllimport ) int32_t SetHandleInformation ( void* object, uint32_t mask, uint32_t flags );
	__declspec ( dllimport ) int32_t CreateProcessW ( const wchar_t* application, wchar_t* command, void* process_security, void* thread_security, int32_t inherit, uint32_t flags, void* environment, const wchar_t* folder, void* startup, void* information );
	__declspec ( dllimport ) int32_t GetExitCodeProcess ( void* process, uint32_t* code );
	__declspec ( dllimport ) int32_t TerminateProcess ( void* process, uint32_t code );
	__declspec ( dllimport ) uint32_t GetModuleFileNameW ( void* module, wchar_t* out, uint32_t room );
	__declspec ( dllimport ) void* CreateWaitableTimerExW ( void* security, const wchar_t* name, uint32_t flags, uint32_t access );
	__declspec ( dllimport ) int32_t SetWaitableTimer ( void* timer, const int64_t* due, int32_t period, void* routine, void* argument, int32_t resume );
	__declspec ( dllimport ) uint32_t GetActiveProcessorCount ( uint16_t group );
	__declspec ( dllimport ) int32_t SwitchToThread ( );
	__declspec ( dllimport ) void* VirtualAlloc ( void* at, size_t size, uint32_t kind, uint32_t protect );
	__declspec ( dllimport ) int32_t VirtualFree ( void* at, size_t size, uint32_t kind );
	__declspec ( dllimport ) int32_t FlushInstructionCache ( void* process, const void* at, size_t size );
	__declspec ( dllimport ) void* GetCurrentProcess ( );
	__declspec ( dllimport ) uint32_t GetCurrentThreadId ( );
	__declspec ( dllimport ) void RtlCaptureContext ( void* context );
	__declspec ( dllimport ) void* AddVectoredExceptionHandler ( uint32_t first, long ( *handler ) ( void* pointers ) );
}

#endif