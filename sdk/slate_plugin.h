#ifndef SLATE_PLUGIN_H
#define SLATE_PLUGIN_H

#define SLATE_PLUGIN_VERSION 2

#define SLATE_PLUGIN_OLDEST 1

#if defined ( _WIN32 )
#define SLATE_EXPORT __declspec ( dllexport )
#else
#define SLATE_EXPORT __attribute__ ( ( visibility ( "default" ) ) )
#endif

#ifdef __cplusplus
extern "C" {
#endif

#if defined ( _WIN32 ) && !defined ( SLATE_HOST )
__declspec ( selectany ) int _fltused = 1;
#endif

enum slate_param_kind {
	SLATE_NUMBER = 1,
	SLATE_COLOR = 2,
	SLATE_POINT = 3,
	SLATE_CHECKBOX = 4,
	SLATE_ANGLE = 5
};

typedef struct slate_image {
	float* pixels;
	int width;
	int height;
} slate_image;

typedef struct slate_param {
	const char* name;
	const char* about;
	int kind;
	float start [ 4 ];
	float least;
	float most;
} slate_param;

typedef struct slate_frame {
	const slate_image* source;
	slate_image* target;
	const float ( *values ) [ 4 ];
	int value_count;
	double time;
	double rate;
	double length;
	int frame;
	float scale;
	unsigned int seed;
	void* host_data;
} slate_frame;

typedef void ( *slate_work ) ( void* user, int first, int last );

typedef struct slate_host {
	int version;
	void ( *parallel ) ( slate_work work, void* user, int total );
	void ( *log ) ( const char* text );
	float ( *loudness ) ( const slate_frame* frame, double from, double to );
	int ( *call ) ( const char* action, const char* arguments_json, char* result, int room );
	void* ( *memory ) ( unsigned long long bytes );
	void ( *release ) ( void* block );
	const char* ( *option ) ( const char* name );
} slate_host;

enum slate_command_flag {
	SLATE_PLUGIN_UNLOAD = 1,
	SLATE_PLUGIN_HIDE = 2,
	SLATE_PLUGIN_STARTUP = 4,
	SLATE_PLUGIN_FIX = 8,
	SLATE_PLUGIN_NEEDS_COMP = 16
};

enum slate_command_answer {
	SLATE_PLUGIN_SKIP = 0,
	SLATE_PLUGIN_OK = 1,
	SLATE_PLUGIN_KEEP = 2
};

typedef struct slate_descriptor {
	int version;
	int flags;
	int ( *init ) ( const slate_host* host );
	int ( *run ) ( const slate_host* host, const char* argument );
	void ( *term ) ( const slate_host* host );
	const char* comment;
	const char* help;
	const char* name;
	const char* hotkey;
} slate_descriptor;

typedef struct slate_effect {
	const char* name;
	const char* title;
	const char* group;
	const char* about;
	const slate_param* params;
	int param_count;
	int ( *render ) ( const slate_host* host, const slate_frame* frame );
	const char* shade;
} slate_effect;

typedef struct slate_argument {
	const char* name;
	const char* about;
	int required;
} slate_argument;

typedef struct slate_action {
	const char* name;
	const char* title;
	const char* about;
	const slate_argument* arguments;
	int argument_count;
	int changes;
	int ( *run ) ( const slate_host* host, const char* arguments_json, char* result, int room );
} slate_action;

typedef struct slate_importer {
	const char* name;
	const char* about;
	const char* endings;
	int ( *probe ) ( const slate_host* host, const unsigned char* data, long long size );
	int ( *measure ) ( const slate_host* host, const unsigned char* data, long long size, int* width, int* height );
	int ( *decode ) ( const slate_host* host, const unsigned char* data, long long size, slate_image* target );
} slate_importer;

typedef struct slate_movie_importer {
	const char* name;
	const char* about;
	const char* endings;
	int ( *probe ) ( const slate_host* host, const unsigned char* data, long long size );
	int ( *measure ) ( const slate_host* host, const unsigned char* data, long long size, int* width, int* height, double* rate, int* frames );
	int ( *decode ) ( const slate_host* host, const unsigned char* data, long long size, int index, slate_image* target );
} slate_movie_importer;

typedef struct slate_ui slate_ui;

typedef struct slate_ui_calls {
	void ( *heading ) ( slate_ui* ui, const char* text );
	void ( *text ) ( slate_ui* ui, const char* text );
	int ( *button ) ( slate_ui* ui, const char* label );
	int ( *toggle ) ( slate_ui* ui, const char* label, int on );
	float ( *slider ) ( slate_ui* ui, const char* label, float value, float least, float most );
	void ( *columns ) ( slate_ui* ui, int count );
} slate_ui_calls;

typedef struct slate_panel {
	const char* name;
	const char* title;
	const char* about;
	void ( *draw ) ( const slate_host* host, const slate_ui_calls* calls, slate_ui* ui );
} slate_panel;

typedef struct slate_menu_item {
	const char* name;
	const char* menu;
	const char* group;
	const char* title;
	const char* action;
	const char* arguments;
} slate_menu_item;

enum slate_tool_step {
	SLATE_TOOL_PRESS = 1,
	SLATE_TOOL_DRAG = 2,
	SLATE_TOOL_RELEASE = 3
};

typedef struct slate_tool_event {
	int step;
	float x;
	float y;
	float start_x;
	float start_y;
	double time;
	int shift;
	int width;
	int height;
} slate_tool_event;

typedef struct slate_tool {
	const char* name;
	const char* title;
	const char* about;
	int ( *use ) ( const slate_host* host, const slate_tool_event* event );
} slate_tool;

typedef struct slate_layer_type {
	const char* name;
	const char* title;
	const char* about;
	const char* effect;
	const char* settings;
} slate_layer_type;

typedef struct slate_export {
	void* sink;
	int ( *write ) ( void* sink, const void* bytes, long long size );
	int width;
	int height;
	double rate;
	int frames;
	void* user;
} slate_export;

typedef struct slate_exporter {
	const char* name;
	const char* about;
	const char* ending;
	int ( *begin ) ( const slate_host* host, slate_export* out );
	int ( *frame ) ( const slate_host* host, slate_export* out, const slate_image* picture, int index );
	int ( *finish ) ( const slate_host* host, slate_export* out );
} slate_exporter;

typedef struct slate_plugin {
	int version;
	const char* name;
	const char* about;
	const slate_effect* effects;
	int effect_count;
	const slate_action* actions;
	int action_count;
	const slate_importer* importers;
	int importer_count;
	const slate_panel* panels;
	int panel_count;
	const slate_menu_item* menu_items;
	int menu_item_count;
	const slate_tool* tools;
	int tool_count;
	const slate_layer_type* layer_types;
	int layer_type_count;
	const slate_exporter* exporters;
	int exporter_count;
	const slate_movie_importer* movie_importers;
	int movie_importer_count;
	const slate_descriptor* descriptor;
} slate_plugin;

typedef const slate_plugin* ( *slate_plugin_main_type ) ( const slate_host* host );

SLATE_EXPORT const slate_plugin* slate_plugin_main ( const slate_host* host );

SLATE_EXPORT extern const slate_descriptor slate_plugin_descriptor;

#ifdef __cplusplus
}
#endif

#endif