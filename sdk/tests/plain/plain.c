#if defined ( _WIN32 )
#define PLAIN_EXPORT __declspec ( dllexport )
#else
#define PLAIN_EXPORT __attribute__ ( ( visibility ( "default" ) ) )
#endif

PLAIN_EXPORT int plain_add ( int a, int b ) {
	return a + b;
}