#include "fx/controls/controls.h"

void fx::control_none ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
}

fx::kind& fx::control_add ( const char* name, const char* title, const char* about ) {
	return with_shade ( catalog_add ( name, title, "Expression Controls", about, control_none ), "out = under;" );
}

void fx::controls_add ( ) {
	const float origin [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	with_number ( control_add ( "slider_control", "Slider Control", "Holds a number for expressions to read, as effect(\"Slider Control\")(\"Slider\"); it leaves the picture alone." ), "slider", 0.0f, -1000000.0f, 1000000.0f, "The number expressions read" );
	with_number ( control_add ( "angle_control", "Angle Control", "Holds an angle in degrees for expressions to read, as effect(\"Angle Control\")(\"Angle\"); it leaves the picture alone." ), "angle", 0.0f, -36000.0f, 36000.0f, "The angle in degrees" );
	with_number ( control_add ( "checkbox_control", "Checkbox Control", "Holds an on or off switch for expressions to read, as effect(\"Checkbox Control\")(\"Checkbox\"), 1 when on; it leaves the picture alone." ), "checkbox", 0.0f, 0.0f, 1.0f, "1 is on, 0 is off" );
	with_color ( control_add ( "color_control", "Color Control", "Holds a color for expressions to read, as effect(\"Color Control\")(\"Color\"); it leaves the picture alone." ), "color", 0xE6C34A, "The color expressions read" );
	with_point ( control_add ( "point_control", "Point Control", "Holds a point for expressions to read, as effect(\"Point Control\")(\"Point\"); it leaves the picture alone." ), "point", 0.0f, 0.0f, "The point in composition pixels" );
	with_values ( control_add ( "3d_point_control", "3D Point Control", "Holds a point in depth for expressions to read, as effect(\"3D Point Control\")(\"3D Point\"); it leaves the picture alone." ), "3d_point", origin, -1000000.0f, 1000000.0f, "x, y and z in composition pixels" );
	with_number ( control_add ( "dropdown_control", "Dropdown Menu Control", "Holds the number of a chosen menu item, counting from 1, for expressions to read, as effect(\"Dropdown Menu Control\")(\"Menu\"); it leaves the picture alone." ), "menu", 1.0f, 1.0f, 100.0f, "The chosen item, counting from 1" );
	with_number ( control_add ( "layer_control", "Layer Control", "Holds a layer id, as layer_list reports it, for expressions to read, as effect(\"Layer Control\")(\"Layer\"); 0 means none; it leaves the picture alone." ), "layer", 0.0f, 0.0f, 1000000000.0f, "The layer's id, 0 for none" );
}