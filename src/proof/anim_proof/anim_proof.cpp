#include "proof/anim_proof/anim_proof.h"
#include "anim/expressions/run/run.h"
#include "anim/expressions/faults/faults.h"
#include "actions/property_actions/property_actions.h"
#include "workbench/views/timeline_lines/timeline_lines.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "actions/script/script.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool proof::expression_value ( const char* layer, const char* property, const char* source, double time, float* out ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	comp::layer* on = open ? comp::composition_find ( *open, layer ) : nullptr;
	comp::property* which = on ? comp::layer_property ( *on, property ) : nullptr;
	base::text error;

	return which && anim::expression_try ( *open, *on, *which, source, time, out, error );
}

bool proof::auto_orient_follows_the_path ( ) {
	base::writer out;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Road width=400 height=400 rate=30 duration=2\nlayer_add_solid name=Car color=#ff0000 width=40 height=20\nproperty_set property=rotation value=10\nkey_add property=position time=0 value=100,100\nkey_add property=position time=1 value=300,100\nkey_add property=position time=2 value=300,300", out ) == 0;
	comp::composition* road = comp::project_find ( "Road" );
	comp::layer* car = road ? comp::composition_find ( *road, "Car" ) : nullptr;

	if ( !built || !car )
		return false;

	draw::affine plain = comp::layer_place ( *road, *car, 0.5 );
	bool unturned = base::absolute ( base::angle_of ( plain.b, plain.a ) * 180.0f / base::pi - 10.0f ) < 0.5f;

	actions::script_run ( "layer_set layer=Car auto_orient=true", out );
	car = comp::composition_find ( *road, "Car" );

	draw::affine across = comp::layer_place ( *road, *car, 0.5 );
	draw::affine down = comp::layer_place ( *road, *car, 1.5 );
	bool along = base::absolute ( base::angle_of ( across.b, across.a ) * 180.0f / base::pi - 10.0f ) < 2.0f && base::absolute ( base::angle_of ( down.b, down.a ) * 180.0f / base::pi - 100.0f ) < 2.0f;
	base::json saved;
	comp::layer again;

	comp::layer_write ( *car, saved );

	bool kept = comp::layer_read ( saved, again ) && again.oriented;

	comp::project_reset ( );

	return unturned && along && kept;
}

bool proof::expression_controls_feed_expressions ( ) {
	base::writer out;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Rig width=100 height=100 rate=10 duration=1\nlayer_add_solid name=Panel color=#ffffff width=100 height=100\neffect_add effect=slider_control\neffect_set effect=slider_control slider=42\neffect_add effect=3d_point_control\neffect_set effect=3d_point_control 3d_point=1,2,30\neffect_add effect=checkbox_control\neffect_set effect=checkbox_control checkbox=1\nexpression_set property=opacity expression=\"effect('Slider Control')('Slider')\"\nexpression_set property=rotation expression=\"effect('3D Point Control')('3D Point')[2] + effect('checkbox_control')('Checkbox')\"", out ) == 0;
	comp::composition* rig = comp::project_find ( "Rig" );
	comp::layer* panel = rig ? comp::composition_find ( *rig, "Panel" ) : nullptr;
	float opacity [ 4 ] = { };
	float rotation [ 4 ] = { };
	draw::canvas frame;

	if ( !built || !panel || !comp::layer_property ( *panel, "opacity" ) || !comp::layer_property ( *panel, "rotation" ) )
		return false;

	anim::property_value ( *rig, *panel, *comp::layer_property ( *panel, "opacity" ), 0.0, opacity );
	anim::property_value ( *rig, *panel, *comp::layer_property ( *panel, "rotation" ), 0.0, rotation );
	comp::layer_picture ( *rig, *panel, 0.0, frame, 0 );

	bool read = base::absolute ( opacity [ 0 ] - 42.0f ) < 0.01f && base::absolute ( rotation [ 0 ] - 31.0f ) < 0.01f;
	bool untouched = frame.width == 100 && frame.rgba [ ( 50 * 100 + 50 ) * 4 ] > 0.99f;

	comp::project_reset ( );

	return read && untouched;
}

bool proof::expressions_parse_and_reject ( ) {
	const char* good [ 6 ] = { "1 + 2 * 3", "var a = 4; a * 2", "x = [1, 2]\nx[0] + x[1]", "if (time > 1) { 5 } else { 6 }", "for (var i = 0, s = 0; i < 4; i++) { s += i }\ns", "/* note */ 7 // tail" };
	const char* bad [ 7 ] = { "", "1 +", "(2", "[1, 2", "3 = 4", "a ? 1", "function f( { 1 }" };
	base::text error;

	for ( int32_t i = 0; i < 6; i++ )
		if ( !anim::expression_check ( good [ i ], error ) )
			return false;

	for ( int32_t i = 0; i < 7; i++ )
		if ( anim::expression_check ( bad [ i ], error ) || error.empty ( ) )
			return false;

	return true;
}

bool proof::expressions_define_functions_and_objects ( ) {
	base::writer out;
	float v [ 4 ] = { };
	draw::canvas frame;

	comp::project_reset ( );
	actions::script_run ( "comp_create name=F width=400 height=200 rate=20 duration=4\nlayer_add_solid name=A width=100 height=100\nproperty_set property=position value=100,50\nlayer_add_solid name=B\nfx_gaussian_blur\nlayer_add_text text=Words name=Label size=40", out );

	bool defined = expression_value ( "A", "opacity", "function twice(x) { return x * 2 }\ntwice(21)", 0.0, v ) && v [ 0 ] == 42.0f;
	bool recursed = expression_value ( "A", "opacity", "function fact(n) { if (n <= 1) { return 1 } return n * fact(n - 1) }\nfact(5)", 0.0, v ) && v [ 0 ] == 120.0f;
	bool anonymous = expression_value ( "A", "opacity", "var add = function(a, b) { return a + b }\nadd(3, 4)", 0.0, v ) && v [ 0 ] == 7.0f;
	bool early = expression_value ( "A", "opacity", "function pick(t) { for (var i = 0; i < 10; i++) { if (i == t) { return i * 10 } } return -1 }\npick(3)", 0.0, v ) && v [ 0 ] == 30.0f;
	bool objects = expression_value ( "A", "position", "var o = {x: 5, y: 7, scale: 2}\no.y += 1\no.z = 3\n[o.x * o.scale, o.y + o.z]", 0.0, v ) && v [ 0 ] == 10.0f && v [ 1 ] == 11.0f;
	bool spaced = expression_value ( "B", "position", "thisComp.layer(\"A\").toComp([0, 0])", 0.0, v ) && base::absolute ( v [ 0 ] - 50.0f ) < 0.01f && base::absolute ( v [ 1 ] ) < 0.01f && expression_value ( "B", "position", "thisComp.layer(\"A\").fromComp([100, 50])", 0.0, v ) && base::absolute ( v [ 0 ] - 50.0f ) < 0.01f && base::absolute ( v [ 1 ] - 50.0f ) < 0.01f;
	bool deep = !expression_value ( "A", "opacity", "function f(n) { return f(n + 1) }\nf(0)", 0.0, v );
	bool effected = actions::script_run ( "expression_set layer=B property=fx1.radius expression=\"time * 10\"\nexpression_set layer=Label property=text expression=\"'Frame ' + Math.round(time * 20)\"", out ) == 0;
	comp::composition* f = comp::project_find ( "F" );
	comp::layer* label = f ? comp::composition_find ( *f, "Label" ) : nullptr;
	base::text shown;
	base::text error;

	bool texted = effected && label && anim::expression_text ( *f, *label, label->words_expression.get ( ), 1.5, shown, error ) && shown.is ( "Frame 30" );
	comp::layer* b = f ? comp::composition_find ( *f, "B" ) : nullptr;
	comp::layer baked;

	if ( !b )
		return false;

	baked = *b;
	comp::layer_bake_inner ( *f, baked, 2.0, 0 );

	float radius [ 4 ] = { };

	comp::property_at ( *comp::layer_property ( baked, "fx1.radius" ), 2.0, radius );

	bool inner = radius [ 0 ] == 20.0f;

	comp::project_reset ( );

	return defined && recursed && anonymous && early && objects && spaced && deep && texted && inner;
}

bool proof::expressions_do_arithmetic ( ) {
	base::writer out;
	float v [ 4 ] = { };

	comp::project_reset ( );
	actions::script_run ( "comp_create name=X width=400 height=200 rate=20 duration=4\nlayer_add_solid name=A\nproperty_set property=opacity value=40", out );

	bool sums = expression_value ( "A", "opacity", "1 + 2 * 3 - 4 / 2", 0.0, v ) && v [ 0 ] == 5.0f;
	bool grouped = expression_value ( "A", "opacity", "(1 + 2) * -3 % 5", 0.0, v ) && v [ 0 ] == -4.0f;
	bool vectors = expression_value ( "A", "position", "[10, 20] + [1, 2] * 3", 0.0, v ) && v [ 0 ] == 13.0f && v [ 1 ] == 26.0f;
	bool indexed = expression_value ( "A", "opacity", "var p = [3, 4]; p[1] = p[1] * 2; length(p) + p.length", 0.0, v ) && base::absolute ( v [ 0 ] - 10.544f ) < 0.001f;
	bool chosen = expression_value ( "A", "opacity", "time > 1 && value == 40 ? 10 : 20", 2.0, v ) && v [ 0 ] == 10.0f && expression_value ( "A", "opacity", "!(3 < 2) || 0", 0.0, v ) && v [ 0 ] == 1.0f;
	bool looped = expression_value ( "A", "opacity", "var s = 0\nfor (var i = 1; i <= 10; i++) { s += i }\ns", 0.0, v ) && v [ 0 ] == 55.0f;
	bool branched = expression_value ( "A", "opacity", "var r = 1\nif (time >= 2) { r = 7 } else { r = 9 }\nr", 3.0, v ) && v [ 0 ] == 7.0f;
	bool spread = expression_value ( "A", "position", "value + [5, 5]", 0.0, v ) && v [ 0 ] == 205.0f && v [ 1 ] == 105.0f && expression_value ( "A", "position", "value * 2", 0.0, v ) && v [ 0 ] == 400.0f && v [ 1 ] == 200.0f;
	bool lined = expression_value ( "A", "position", "s = 7 * 2\n[s, s + 1]", 0.0, v ) && v [ 0 ] == 14.0f && v [ 1 ] == 15.0f && expression_value ( "A", "opacity", "a = 3\n(a + 1) * 2", 0.0, v ) && v [ 0 ] == 8.0f;
	bool endless = lined &&!expression_value ( "A", "opacity", "while (true) { 1 }", 0.0, v );
	bool sized = !expression_value ( "A", "opacity", "[1, 2, 3]", 0.0, v ) && !expression_value ( "A", "opacity", "nothingHere + 1", 0.0, v );

	comp::project_reset ( );

	return sums && grouped && vectors && indexed && chosen && looped && branched && spread && endless && sized;
}

bool proof::expressions_know_the_vocabulary ( ) {
	base::writer out;
	float v [ 4 ] = { };

	comp::project_reset ( );
	actions::script_run ( "comp_create name=V width=400 height=200 rate=20 duration=4\nlayer_add_solid name=A\nlayer_add_solid name=B\nlayer_set layer=B in=1 out=3", out );

	bool timed = expression_value ( "A", "opacity", "time * 10", 2.5, v ) && v [ 0 ] == 25.0f;
	bool comped = expression_value ( "A", "position", "[thisComp.width, thisComp.height] / 2", 0.0, v ) && v [ 0 ] == 200.0f && v [ 1 ] == 100.0f && expression_value ( "A", "opacity", "thisComp.duration + thisComp.frameDuration * 20 + thisComp.numLayers", 0.0, v ) && v [ 0 ] == 7.0f;
	bool layered = expression_value ( "B", "opacity", "index * 10 + inPoint + outPoint", 0.0, v ) && v [ 0 ] == 14.0f && expression_value ( "A", "opacity", "thisLayer.index + thisLayer.width", 0.0, v ) && v [ 0 ] == 402.0f;
	bool mathed = expression_value ( "A", "opacity", "Math.round(Math.sin(Math.PI / 2) * 100) + Math.max(1, 7, 3) + Math.abs(-2) + Math.floor(2.9) + Math.pow(2, 3) + Math.sqrt(16)", 0.0, v ) && v [ 0 ] == 123.0f;
	bool arc = expression_value ( "A", "opacity", "radiansToDegrees(Math.atan2(1, 1))", 0.0, v ) && base::absolute ( v [ 0 ] - 45.0f ) < 0.01f;
	bool mapped = expression_value ( "A", "opacity", "linear(time, 0, 4, 0, 100)", 1.0, v ) && v [ 0 ] == 25.0f && expression_value ( "A", "opacity", "linear(time, 0, 4, 0, 100)", 9.0, v ) && v [ 0 ] == 100.0f && expression_value ( "A", "position", "linear(0.5, [0, 0], [100, 50])", 0.0, v ) && v [ 0 ] == 50.0f && v [ 1 ] == 25.0f;
	bool eased = expression_value ( "A", "opacity", "ease(time, 0, 4, 0, 100)", 1.0, v ) && v [ 0 ] > 14.0f && v [ 0 ] < 17.0f && expression_value ( "A", "opacity", "clamp(250, 0, 100) + clamp(-5, 0, 100)", 0.0, v ) && v [ 0 ] == 100.0f;
	bool framed = expression_value ( "A", "opacity", "timeToFrames(time) + framesToTime(40)", 1.5, v ) && v [ 0 ] == 32.0f;
	bool noisy = expression_value ( "A", "opacity", "seedRandom(4, true); random(10, 20)", 0.0, v ) && v [ 0 ] >= 10.0f && v [ 0 ] < 20.0f;
	float first = v [ 0 ];
	bool steady = expression_value ( "A", "opacity", "seedRandom(4, true); random(10, 20)", 3.0, v ) && v [ 0 ] == first;
	bool worded = expression_value ( "A", "opacity", "name == \"A\" ? 1 : 2", 0.0, v ) && v [ 0 ] == 1.0f && expression_value ( "A", "opacity", "(\"ab\" + \"c\").length", 0.0, v ) && v [ 0 ] == 3.0f;

	comp::project_reset ( );

	return timed && comped && layered && mathed && arc && mapped && eased && framed && noisy && steady && worded;
}

bool proof::expressions_format_text ( ) {
	base::writer out;
	base::text shown;
	base::text error;
	float v [ 4 ] = { };

	comp::project_reset ( );
	actions::script_run ( "comp_create name=T width=400 height=200 rate=20 duration=4\nlayer_add_text text=Words name=Label size=40", out );

	comp::composition* t = comp::project_find ( "T" );
	comp::layer* label = t ? comp::composition_find ( *t, "Label" ) : nullptr;

	if ( !label )
		return false;

	bool fixed = anim::expression_text ( *t, *label, "time.toFixed(2) + ' s'", 1.5, shown, error ) && shown.is ( "1.50 s" );
	bool precise = anim::expression_text ( *t, *label, "(2.345).toFixed(1) + '|' + (1234.5678).toPrecision(6) + '|' + (0.5).toFixed(0)", 0.0, shown, error ) && shown.is ( "2.3|1234.57|1" );
	bool padded = anim::expression_text ( *t, *label, "('' + 7).padStart(3, '0') + ('ab').padEnd(4, '.') + ('x').repeat(3)", 0.0, shown, error ) && shown.is ( "007ab..xxx" );
	bool cased = anim::expression_text ( *t, *label, "'Hello'.toUpperCase() + 'WORLD'.toLowerCase() + '  in  '.trim()", 0.0, shown, error ) && shown.is ( "HELLOworldin" );
	bool cut = anim::expression_text ( *t, *label, "'a-b-c'.replace('-', '+') + 'abc'.slice(-2) + 'abcdef'.substring(4, 1) + 'xyz'.charAt(1) + 'hello'.substr(1, 3)", 0.0, shown, error ) && shown.is ( "a+b-cbcbcdyell" );
	bool searched = expression_value ( "Label", "opacity", "'hello'.indexOf('l') * 10 + 'hello'.lastIndexOf('l') + ('hello'.includes('ell') ? 100 : 0) + ('hello'.startsWith('he') ? 1000 : 0)", 0.0, v ) && v [ 0 ] == 1123.0f;
	bool refused = !anim::expression_text ( *t, *label, "(1).toFixed(200)", 0.0, shown, error ) && base::find ( error.get ( ), "toFixed()" ) >= 0;

	comp::project_reset ( );

	return fixed && precise && padded && cased && cut && searched && refused;
}

bool proof::expression_errors_are_listed ( ) {
	base::writer out;
	base::writer error;
	base::json args;
	base::json result;
	draw::canvas frame;

	comp::project_reset ( );
	anim::fault_reset ( );
	actions::script_run ( "comp_create name=E width=200 height=100 rate=10 duration=2\nlayer_add_solid name=Gone\nlayer_add_text text=Words name=Label size=20\nexpression_set layer=Label property=text expression=\"thisComp.layer('Gone').name\"\nlayer_remove layer=Gone", out );

	comp::composition* e = comp::project_find ( "E" );
	comp::layer* label = e ? comp::composition_find ( *e, "Label" ) : nullptr;

	if ( !label )
		return false;

	uint64_t id = label->id;

	comp::compose_frame ( *e, 0.5, frame );

	bool noted = anim::fault_find ( id, "text" ) != nullptr;
	bool listed = actions::expression_errors ( args, result, error ) && base::json_number ( result, "count", 0.0 ) == 1.0;

	actions::script_run ( "layer_add_solid name=Gone", out );
	e = comp::project_find ( "E" );
	comp::compose_frame ( *e, 0.5, frame );

	bool cleared = anim::fault_find ( id, "text" ) == nullptr;

	comp::project_reset ( );
	anim::fault_reset ( );

	return noted && listed && cleared;
}

bool proof::expression_pick_whip_links ( ) {
	base::writer out;

	comp::project_reset ( );
	actions::script_run ( "comp_create name=W width=200 height=100 rate=10 duration=2\nlayer_add_solid name=Driver\nproperty_set property=opacity value=40\nlayer_add_solid name=Follower\nexpression_set layer=Follower property=opacity expression=\"100\"", out );

	comp::composition* w = comp::project_find ( "W" );
	comp::layer* driver = w ? comp::composition_find ( *w, "Driver" ) : nullptr;
	comp::layer* follower = w ? comp::composition_find ( *w, "Follower" ) : nullptr;
	const comp::property* source = driver ? anim::run_property ( *driver, "opacity" ) : nullptr;

	if ( !source || !follower )
		return false;

	workbench::timeline_line line;
	base::writer reference;
	uint64_t id = follower->id;

	line.group = workbench::timeline_group_transform;
	workbench::timeline_express_reference ( *driver, line, *source, reference );

	bool written = base::equal ( reference.get ( ), "thisComp.layer(\"Driver\").transform.opacity" );
	bool linked = workbench::timeline_express_link ( *w, id, "opacity", reference.get ( ) );
	bool refused = !workbench::timeline_express_link ( *w, id, "opacity", "thisComp.layer(\"Nobody\").transform.opacity" );

	follower = comp::composition_find ( *w, "Follower" );

	const comp::property* driven = follower ? anim::run_property ( *follower, "opacity" ) : nullptr;
	float value [ 4 ] = { };

	if ( driven )
		anim::property_value ( *w, *follower, *driven, 0.5, value );

	bool followed = driven && driven->expression.is ( reference.get ( ) ) && value [ 0 ] == 40.0f;

	comp::project_reset ( );

	return written && linked && refused && followed;
}

bool proof::expressions_link_layers ( ) {
	base::writer out;
	float v [ 4 ] = { };

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=L width=400 height=200 rate=20 duration=4\nlayer_add_solid name=Lead\nkey_add layer=Lead property=position time=0 value=0,100\nkey_add layer=Lead property=position time=4 value=400,100\nfx_gaussian_blur radius=12\nlayer_add_null name=Rig\nlayer_add_solid name=Tail\nlayer_set layer=Tail parent=Rig\ncomp_create name=Other width=640 height=360", out );

	comp::project_now.active = comp::project_find ( "L" )->id;

	bool followed = failed == 0 && expression_value ( "Tail", "position", "thisComp.layer(\"Lead\").transform.position + [0, 50]", 1.0, v ) && v [ 0 ] == 100.0f && v [ 1 ] == 150.0f;
	bool delayed = expression_value ( "Tail", "position", "thisComp.layer(\"Lead\").position.valueAtTime(time - 1)", 3.0, v ) && v [ 0 ] == 200.0f;
	bool numbered = expression_value ( "Tail", "opacity", "thisComp.layer(3).position[0] + thisComp.layer(index + 1).name.length", 2.0, v ) && v [ 0 ] == 203.0f;
	bool keyed = expression_value ( "Lead", "position", "[key(2).time, numKeys] * 10 + key(1).value", 0.0, v ) && v [ 0 ] == 40.0f && v [ 1 ] == 120.0f;
	bool affected = expression_value ( "Lead", "opacity", "effect(\"Gaussian blur\")(\"radius\") + effect(1)(\"radius\")", 0.0, v ) && v [ 0 ] == 24.0f;
	bool parented = expression_value ( "Tail", "opacity", "hasParent ? parent.name.length : 0", 0.0, v ) && v [ 0 ] == 3.0f && expression_value ( "Lead", "opacity", "hasParent ? 1 : 0", 0.0, v ) && v [ 0 ] == 0.0f;
	bool across = expression_value ( "Tail", "opacity", "comp(\"Other\").width", 0.0, v ) && v [ 0 ] == 640.0f;
	bool missing = !expression_value ( "Tail", "opacity", "thisComp.layer(\"Ghost\").opacity", 0.0, v ) && !expression_value ( "Tail", "opacity", "effect(\"Glow\")(\"radius\")", 0.0, v ) && !expression_value ( "Tail", "opacity", "comp(\"Nowhere\").width", 0.0, v );

	failed = actions::script_run ( "expression_set layer=Lead property=opacity expression=\"thisComp.layer('Tail').opacity\"", out );

	bool circular = failed == 0 && !expression_value ( "Tail", "opacity", "thisComp.layer(\"Lead\").opacity", 0.0, v ) && actions::script_run ( "expression_set layer=Tail property=opacity expression=\"thisComp.layer('Lead').opacity\"", out ) == 1;

	comp::project_reset ( );

	return followed && delayed && numbered && keyed && affected && parented && across && missing && circular;
}

bool proof::expressions_loop_and_wiggle ( ) {
	base::writer out;
	float v [ 4 ] = { };
	float w [ 4 ] = { };

	comp::project_reset ( );
	actions::script_run ( "comp_create name=W width=400 height=200 rate=20 duration=20\nlayer_add_solid name=A\nkey_add property=rotation time=1 value=0\nkey_add property=rotation time=3 value=90", out );

	bool inside = expression_value ( "A", "rotation", "loopOut()", 2.0, v ) && v [ 0 ] == 45.0f;
	bool cycled = expression_value ( "A", "rotation", "loopOut(\"cycle\")", 4.0, v ) && base::absolute ( v [ 0 ] - 45.0f ) < 0.01f && expression_value ( "A", "rotation", "loopOut()", 7.5, v ) && base::absolute ( v [ 0 ] - 22.5f ) < 0.01f;
	bool bounced = expression_value ( "A", "rotation", "loopOut(\"pingpong\")", 3.5, v ) && base::absolute ( v [ 0 ] - 67.5f ) < 0.01f && expression_value ( "A", "rotation", "loopOut(\"pingpong\")", 5.5, v ) && base::absolute ( v [ 0 ] - 22.5f ) < 0.01f;
	bool offset = expression_value ( "A", "rotation", "loopOut(\"offset\")", 4.0, v ) && base::absolute ( v [ 0 ] - 135.0f ) < 0.01f;
	bool carried = expression_value ( "A", "rotation", "loopOut(\"continue\")", 5.0, v ) && base::absolute ( v [ 0 ] - 180.0f ) < 0.5f;
	bool before = expression_value ( "A", "rotation", "loopIn()", 0.0, v ) && base::absolute ( v [ 0 ] - 45.0f ) < 0.01f;
	bool shaken = expression_value ( "A", "position", "wiggle(3, 20)", 1.3, v ) && expression_value ( "A", "position", "wiggle(3, 20)", 1.3, w ) && v [ 0 ] == w [ 0 ] && v [ 1 ] == w [ 1 ] && base::absolute ( v [ 0 ] - 200.0f ) <= 20.0f && base::absolute ( v [ 1 ] - 100.0f ) <= 20.0f && v [ 0 ] - 200.0f != v [ 1 ] - 100.0f;
	float most = 0.0f;
	float jump = 0.0f;
	float last = 0.0f;

	for ( int32_t i = 0; i < 200; i++ ) {
		expression_value ( "A", "opacity", "wiggle(2, 30)", static_cast < double > ( i ) * 0.05, v );
		most = base::most ( most, base::absolute ( v [ 0 ] - 100.0f ) );
		jump = i > 0 ? base::most ( jump, base::absolute ( v [ 0 ] - last ) ) : 0.0f;
		last = v [ 0 ];
	}

	comp::project_reset ( );

	return inside && cycled && bounced && offset && carried && before && shaken && most > 12.0f && most <= 30.0f && jump < 12.0f;
}

bool proof::expressions_drive_the_frame ( ) {
	base::writer out;
	draw::canvas frame;
	base::json first;
	base::json second;
	base::writer text;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=D width=400 height=200 rate=20 duration=4\nlayer_add_solid name=Dot color=#ff0000 width=20 height=20\nexpression_set property=position expression=\"[time * 100, 100]\"\nlayer_add_solid name=Echo color=#00ff00 width=20 height=20\nexpression_set property=position expression=\"thisComp.layer('Dot').position + [0, 60]\"\nexpression_set property=opacity expression=\"time < 1 ? 0 : 100\"", out );
	comp::composition* d = comp::project_find ( "D" );

	if ( failed != 0 || !d )
		return false;

	comp::compose_frame ( *d, 2.0, frame );

	bool moved = draw::canvas_pixel ( frame, 200, 100 ) == 0xFFFF0000u && draw::canvas_pixel ( frame, 200, 160 ) == 0xFF00FF00u && draw::canvas_pixel ( frame, 100, 100 ) == 0xFF000000u;

	comp::compose_frame ( *d, 0.5, frame );

	bool hidden = draw::canvas_pixel ( frame, 50, 100 ) == 0xFFFF0000u && draw::canvas_pixel ( frame, 50, 160 ) == 0xFF000000u;

	comp::project_write ( first );
	base::json_write ( first, text );
	comp::project_reset ( );

	bool kept = base::json_parse ( text.get ( ), text.size ( ), second ) && comp::project_read ( second ) && comp::layer_property ( comp::project_find ( "D" )->layers [ 0 ], "opacity" )->expression.is ( "time < 1 ? 0 : 100" );

	comp::project_reset ( );

	return moved && hidden && kept;
}

bool proof::expression_actions_check_first ( ) {
	base::writer out;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=C width=400 height=200\nlayer_add_solid name=A\nexpression_set property=rotation expression=\"time * 90\"\ncomp_time time=2\nproperty_get property=rotation\nexpression_eval property=opacity expression=\"value / 2\"\nexpression_list", out );
	bool listed = failed == 0 && base::find ( out.get ( ), "\"value\":[180]" ) >= 0 && base::find ( out.get ( ), "\"value\":[50]" ) >= 0 && base::find ( out.get ( ), "\"expression\":\"time * 90\"" ) >= 0;
	int32_t steps = comp::history_now.past.count ( );
	int32_t refused = actions::script_run ( "expression_set property=rotation expression=\"time *\"\nexpression_set property=rotation expression=\"[1, 2, 3]\"\nexpression_set property=rotation expression=\"thisComp.layer('Ghost').rotation\"\nexpression_set property=spin expression=\"1\"", out );
	bool worded = base::find ( out.get ( ), "the expression does not work" ) >= 0 && base::find ( out.get ( ), "there is no layer 'Ghost'" ) >= 0;
	comp::composition* c = comp::project_find ( "C" );
	bool untouched = c && comp::layer_property ( c->layers [ 0 ], "rotation" )->expression.is ( "time * 90" ) && comp::history_now.past.count ( ) == steps;

	failed = actions::script_run ( "expression_clear property=rotation\nedit_undo", out );
	c = comp::project_find ( "C" );

	bool undone = failed == 0 && c && comp::layer_property ( c->layers [ 0 ], "rotation" )->expression.is ( "time * 90" );

	comp::project_reset ( );

	return listed && refused == 4 && worded && untouched && undone;
}