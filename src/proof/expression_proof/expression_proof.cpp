#include "proof/expression_proof/expression_proof.h"
#include "proof/anim_proof/anim_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "anim/expressions/run/run.h"
#include "anim/expressions/language/language.h"
#include "studio/expression_actions/expression_actions.h"
#include "studio/widgets/popup/popup.h"
#include "workbench/views/inspector/inspector.h"
#include "workbench/views/viewer/viewer.h"
#include "anim/expressions/faults/faults.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "actions/script/script.h"
#include "draw/canvas/canvas.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool proof::expression_near ( const char* layer, const char* property, const char* source, double time, float wanted ) {
	float v [ 4 ] = { };

	return expression_value ( layer, property, source, time, v ) && base::absolute ( v [ 0 ] - wanted ) < 0.001f;
}

bool proof::expression_fails_with ( const char* layer, const char* property, const char* source, const char* words ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	comp::layer* on = open ? comp::composition_find ( *open, layer ) : nullptr;
	comp::property* which = on ? comp::layer_property ( *on, property ) : nullptr;
	base::text error;
	float v [ 4 ] = { };

	return which && !anim::expression_try ( *open, *on, *which, source, 0.0, v, error ) && base::find ( error.get ( ), words ) >= 0;
}

bool proof::expressions_run_full_javascript ( ) {
	base::writer out;
	float v [ 4 ] = { };

	comp::project_reset ( );
	actions::script_run ( "comp_create name=X width=400 height=200 rate=20 duration=4\nlayer_add_solid name=A width=100 height=100\nproperty_set property=position value=100,50\nlayer_add_solid name=B", out );

	bool classes = expression_near ( "A", "opacity", "class V { constructor(x) { this.x = x } twice() { return this.x * 2 } }\nnew V(21).twice()", 0.0, 42.0f );
	bool collections = expression_near ( "A", "opacity", "const m = new Map([[1, 'a'], [2, 'bb']]); m.get(2).length + [...m.keys()].reduce((a, b) => a + b, 0)", 0.0, 5.0f ) && expression_near ( "A", "opacity", "new Set([1, 1, 2, 3]).size", 0.0, 3.0f );
	bool patterns = expression_near ( "A", "opacity", "'2024-03-05'.match(/(\\d+)-(\\d+)-(\\d+)/)[3] * 10", 0.0, 50.0f );
	bool dates = expression_near ( "A", "opacity", "new Date(Date.UTC(2020, 1, 29)).getUTCDate()", 0.0, 29.0f );
	bool arrays = expression_near ( "A", "opacity", "[5, 1, 4].sort((a, b) => a - b).map(x => x * 2).join('').length + JSON.parse('{\"k\": 7}').k", 0.0, 11.0f ) && expression_near ( "A", "opacity", "Array.from({length: 3}, (_, i) => i * i).reduce((a, b) => a + b)", 0.0, 5.0f ) && expression_near ( "A", "opacity", "Math.max(...[3, 9, 2])", 0.0, 9.0f );
	bool generators = expression_near ( "A", "opacity", "function* g() { yield 1; yield 2; yield 3 }\n[...g()].reduce((a, b) => a + b)", 0.0, 6.0f );
	bool destructured = expression_near ( "A", "opacity", "const {x, y = 5} = {x: 2}; x * y", 0.0, 10.0f ) && expression_near ( "A", "opacity", "`${1 + 1}px`.length", 0.0, 3.0f );
	bool caught = expression_near ( "A", "opacity", "try { null.x } catch (e) { e instanceof TypeError ? 7 : 0 }", 0.0, 7.0f );
	bool closures = expression_near ( "A", "opacity", "const add = a => b => a + b; add(2)(3)", 0.0, 5.0f ) && expression_near ( "A", "opacity", "({a: {b: 4}}).a?.b ?? 9", 0.0, 4.0f ) && expression_near ( "A", "opacity", "({}).a?.b ?? 9", 0.0, 9.0f );
	bool texts = expression_near ( "A", "opacity", "'abc'.toUpperCase().charCodeAt(0)", 0.0, 65.0f ) && expression_near ( "A", "opacity", "(3.14159).toFixed(2) * 100", 0.0, 314.0f );
	bool loops = expression_near ( "A", "opacity", "let n = 0; outer: for (let i = 0; i < 5; i++) { for (let j = 0; j < 5; j++) { if (j > i) continue outer; n++ } } n", 0.0, 15.0f );
	bool objects = expression_near ( "A", "opacity", "const o = { get twice() { return 21 * 2 } }; o.twice", 0.0, 42.0f ) && expression_near ( "A", "opacity", "new Proxy({}, { get: (t, k) => k.length })['abcd']", 0.0, 4.0f );
	bool numbers = expression_near ( "A", "opacity", "Number(2n ** 64n % 1000n)", 0.0, 616.0f ) && expression_near ( "A", "opacity", "new Intl.NumberFormat('en-US').format(1234.5).length", 0.0, 7.0f ) && expression_near ( "A", "opacity", "Promise.resolve(1) instanceof Promise ? 1 : 0", 0.0, 1.0f );
	bool linked = expression_value ( "B", "position", "thisComp.layer('A').position + [0, 10]", 0.0, v ) && v [ 0 ] == 100.0f && v [ 1 ] == 60.0f;
	bool lined = expression_value ( "A", "position", "x = 3\n[x, x * 2]", 0.0, v ) && v [ 0 ] == 3.0f && v [ 1 ] == 6.0f;
	bool scaled = expression_value ( "A", "position", "-value * 2", 0.0, v ) && v [ 0 ] == -200.0f && v [ 1 ] == -100.0f;
	bool sealed = expression_near ( "A", "opacity", "leak = 5; leak", 0.0, 5.0f ) && expression_near ( "A", "opacity", "typeof leak === 'undefined' ? 1 : 2", 0.0, 1.0f ) && expression_near ( "A", "opacity", "length = 4; length", 0.0, 4.0f ) && expression_near ( "A", "opacity", "length([3, 4])", 0.0, 5.0f ) && expression_near ( "A", "opacity", "time = 2; time", 0.5, 2.0f ) && expression_near ( "A", "opacity", "time", 0.5, 0.5f );
	bool errors = expression_fails_with ( "A", "opacity", "nope + 1", "line 1: ReferenceError: nope is not defined" ) && expression_fails_with ( "A", "opacity", "1 +", "SyntaxError" ) && expression_fails_with ( "A", "opacity", "\n\nthrow new RangeError('bad')", "line 3: RangeError: bad" ) && expression_fails_with ( "A", "opacity", "thisComp.layer('Ghost')", "there is no layer 'Ghost'" ) && expression_fails_with ( "A", "opacity", "null.x", "TypeError: Cannot read properties of null" ) && expression_fails_with ( "A", "opacity", "[1, 2, 3]", "gives 3 numbers but opacity needs 1" ) && expression_fails_with ( "A", "opacity", "'abc'", "gives text" ) && expression_fails_with ( "A", "opacity", "1 / 0", "invalid number" ) && expression_fails_with ( "A", "opacity", "while (true) { }", "runs for too long" );

	comp::project_reset ( );

	return classes && collections && patterns && dates && arrays && generators && destructured && caught && closures && texts && loops && objects && numbers && linked && lined && scaled && sealed && errors;
}

bool proof::expressions_collect_their_memory ( ) {
	base::writer out;
	float v [ 4 ] = { };
	bool counted = true;

	comp::project_reset ( );
	actions::script_run ( "comp_create name=M width=200 height=100 rate=10 duration=2\nlayer_add_solid name=A", out );

	int64_t before = anim::engine_now.collections;

	for ( int32_t i = 0; i < 1500 && counted; i++ )
		counted = expression_value ( "A", "opacity", "Array.from({length: 200}, (_, i) => ({ i, twice: [i, i] })).length / 2", 0.0, v ) && v [ 0 ] == 100.0f;

	bool collected = anim::engine_now.collections > before;
	bool bounded = anim::engine_now.memory.all.count ( ) < 400000;
	bool alive = expression_near ( "A", "opacity", "new Map([[1, 2]]).get(1) + linear(0.5, 0, 10)", 0.0, 7.0f );

	comp::project_reset ( );

	return counted && collected && bounded && alive;
}

bool proof::expression_menu_fixture ( ) {
	base::writer out;
	base::writer picture;
	base::writer sound;
	base::writer script;

	comp::project_reset ( );
	temp_path ( "dot.png", picture );
	temp_path ( "hum.wav", sound );
	script.add ( "comp_create name=Inner width=320 height=180 rate=30 duration=4\n" );
	script.add ( "comp_create name=Menu width=640 height=360 rate=30 duration=10\n" );
	script.add ( "layer_add_solid name=Back color=#336699\n" );
	script.add ( "render_frame comp=Menu path=\"" ).add ( picture.get ( ) ).add ( "\"\n" );
	script.add ( "audio_export comp=Menu path=\"" ).add ( sound.get ( ) ).add ( "\" to=1\n" );
	script.add ( "footage_import path=\"" ).add ( picture.get ( ) ).add ( "\"\n" );
	script.add ( "footage_import path=\"" ).add ( sound.get ( ) ).add ( "\"\n" );
	script.add ( "layer_add_footage footage=dot.png name=Picture\n" );
	script.add ( "layer_add_comp comp=Menu source=Inner name=Nested\n" );
	script.add ( "layer_remap layer=Nested on=true\n" );
	script.add ( "layer_add_footage footage=hum.wav name=Sound\n" );
	script.add ( "layer_add_shape name=Box width=120 height=80\n" );
	script.add ( "key_add layer=Box property=position time=0 value=100,100\n" );
	script.add ( "key_add layer=Box property=position time=2 value=300,100\n" );
	script.add ( "layer_add_camera name=Camera\n" );
	script.add ( "camera_focus layer=Camera on=true distance=600 aperture=25\n" );
	script.add ( "layer_add_light name=Lamp\n" );
	script.add ( "light_set layer=Lamp kind=spot cone_angle=60 cone_feather=40\n" );
	script.add ( "marker_add comp=Menu time=1 text=Start\n" );
	script.add ( "layer_add_text text=Hello name=Title size=40\n" );
	script.add ( "key_add layer=Title property=opacity time=0 value=0\n" );
	script.add ( "key_add layer=Title property=opacity time=2 value=100\n" );
	script.add ( "effect_add layer=Title effect=slider_control\n" );
	script.add ( "effect_set layer=Title effect=slider_control slider=5\n" );
	script.add ( "mask_add layer=Title name=\"Mask 1\" shape=rectangle x=0 y=0 width=200 height=100\n" );
	script.add ( "layer_set layer=Picture parent=Title\n" );

	if ( actions::script_run ( script.get ( ), out ) == 0 )
		return true;

	out.add ( "\n" );
	host::print ( out.get ( ) );

	return false;
}

bool proof::expression_language_menu_works ( ) {
	base::json args;
	base::json result;
	base::writer error;
	int32_t failed = 0;
	base::text first;

	if ( !expression_menu_fixture ( ) )
		return false;

	comp::project_now.active = comp::project_find ( "Menu" )->id;

	for ( int32_t i = 0; i < anim::language_item_count; i++ ) {
		float v [ 4 ] = { };
		comp::composition* open = comp::project_find ( "Menu" );
		comp::layer* on = comp::composition_find ( *open, "Title" );
		base::text problem;

		if ( !anim::expression_try ( *open, *on, *comp::layer_property ( *on, "opacity" ), anim::language_items [ i ].example, 1.0, v, problem ) ) {
			if ( failed++ == 0 ) {
				base::writer said;

				said.add ( anim::language_items [ i ].example ).add ( " -> " ).add ( problem.get ( ) );
				first = base::text ( said.get ( ) );
			}
		}
	}

	if ( failed > 0 ) {
		base::writer said;

		said.add ( "language item failed: " ).add ( first.get ( ) ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	bool listed = studio::expression_language_list ( args, result, error ) && base::json_number ( result, "count", 0.0 ) == static_cast < double > ( anim::language_item_count );

	base::json_put ( args, "group", "Interpolation" );

	bool grouped = studio::expression_language_list ( args, result, error ) && base::json_number ( result, "count", 0.0 ) == 8.0;
	base::json insert;
	base::json inserted;

	base::json_put ( insert, "layer", "Title" );
	base::json_put ( insert, "property", "opacity" );
	base::json_put ( insert, "item", "wiggle(freq, amp, octaves = 1, amp_mult = 0.5, t = time)" );

	bool typed = studio::expression_insert ( insert, inserted, error ) && base::equal ( base::json_text ( inserted, "expression", "" ), "wiggle(freq, amp, octaves = 1, amp_mult = 0.5, t = time)" );
	base::json menu;
	base::json opened;

	base::json_put ( menu, "group", "Text Style" );

	bool shown = studio::expression_language_menu ( menu, opened, error ) && studio::popup_now.open && studio::popup_now.groups.count ( ) == anim::language_group_count && studio::popup_now.items.count ( ) == anim::language_item_count && studio::popup_now.group == anim::language_group_find ( "Text Style" );

	studio::popup_close ( );
	workbench::inspector_now.editing = 0;
	comp::project_reset ( );

	return failed == 0 && listed && grouped && typed && shown;
}

bool proof::expressions_know_every_method ( ) {
	float v [ 4 ] = { };
	base::writer out;

	if ( !expression_menu_fixture ( ) )
		return false;

	comp::project_now.active = comp::project_find ( "Menu" )->id;

	bool keys = expression_near ( "Title", "opacity", "valueAtTime(1.5) + key(2).value + nearestKey(1.9).index", 0.0, 177.0f ) && expression_near ( "Title", "opacity", "velocityAtTime(1)", 0.0, 50.0f );
	bool loops = expression_near ( "Title", "opacity", "loopOut('cycle')", 3.0, 50.0f ) && expression_near ( "Title", "opacity", "loopOut('offset')", 3.0, 150.0f ) && expression_near ( "Title", "opacity", "loopInDuration('pingpong', 2)", -0.5, 25.0f );
	bool markers = expression_near ( "Title", "opacity", "thisComp.marker.key('Start').time * 10 + thisComp.marker.nearestKey(5).index", 0.0, 11.0f );
	bool effects = expression_near ( "Title", "opacity", "effect('Slider Control')('Slider') * 10 + effect(1).param(1)", 0.0, 55.0f );
	bool masks = expression_near ( "Title", "opacity", "mask('Mask 1').maskPath.points().length * 10 + mask(1).maskPath.pointOnPath(0)[0]", 0.0, -60.0f );
	bool spaces = expression_value ( "Box", "position", "fromComp(toComp([10, 20]))", 0.0, v ) && base::absolute ( v [ 0 ] - 10.0f ) < 0.01f && base::absolute ( v [ 1 ] - 20.0f ) < 0.01f;
	bool rect = expression_value ( "Box", "position", "const r = sourceRectAtTime(); [r.width, r.height]", 0.0, v ) && base::absolute ( v [ 0 ] - 120.0f ) < 0.5f && base::absolute ( v [ 1 ] - 80.0f ) < 0.5f;
	bool sampled = expression_value ( "Box", "position", "const c = thisComp.layer('Back').sampleImage([320, 180], [4, 4]); [c[3], c[0] < c[2] ? 1 : 0]", 0.0, v ) && base::absolute ( v [ 0 ] - 1.0f ) < 0.01f && v [ 1 ] == 1.0f;
	bool speed = expression_near ( "Box", "opacity", "position.speedAtTime(1)", 0.0, 100.0f );
	bool shaken = expression_value ( "Box", "position", "wiggle(2, [10, 0])", 0.7, v ) && v [ 1 ] == 100.0f && v [ 0 ] != 0.0f;
	bool timed = expression_near ( "Title", "opacity", "timeToTimecode(3725.5, 30) === '01:02:05:15' && timeToNTSCTimecode(60, true) === '00:00:59;28' && timeToNTSCTimecode(60.07, true) === '00:01:00;02' && timeToFeetAndFrames(2, 24) === '3+00' ? 1 : 0", 0.0, 1.0f );
	bool colors = expression_near ( "Title", "opacity", "hslToRgb(rgbToHsl([0.2, 0.4, 0.6, 1]))[2] * 100 + hexToRgb('80FF00')[0] * 100", 0.0, 110.19608f );
	bool posterized = expression_near ( "Title", "opacity", "posterizeTime(2); time * 100 + value", 0.8, 75.0f );
	bool source = expression_near ( "Title", "opacity", "thisComp.layer('Picture').source.width + thisComp.layer('Picture').parent.index * 0", 0.0, 640.0f );
	bool texts = expression_near ( "Title", "opacity", "text.sourceText.style.setFontSize(64).fontSize + text.sourceText.length", 0.0, 69.0f );
	bool camera = expression_near ( "Title", "opacity", "thisComp.layer('Camera').focusDistance + thisComp.layer('Lamp').coneAngle + thisComp.activeCamera.index * 0", 0.0, 660.0f );
	bool smooth = expression_near ( "Title", "opacity", "smooth(0.2, 5)", 1.0, 50.0f );
	const bool checks [ 17 ] = { keys, loops, markers, effects, masks, spaces, rect, sampled, speed, shaken, timed, colors, posterized, source, texts, camera, smooth };
	const char* names [ 17 ] = { "keys", "loops", "markers", "effects", "masks", "spaces", "rect", "sampled", "speed", "shaken", "timed", "colors", "posterized", "source", "texts", "camera", "smooth" };
	bool all = true;

	for ( int32_t i = 0; i < 17; i++ ) {
		if ( checks [ i ] )
			continue;

		base::writer said;

		said.add ( "expression method check failed: " ).add ( names [ i ] ).add ( "\n" );
		host::print ( said.get ( ) );
		all = false;
	}

	comp::project_reset ( );

	return all;
}

bool proof::expression_error_bar_steps ( ) {
	base::writer out;
	base::json args;
	base::json result;
	base::writer error;
	draw::canvas frame;

	comp::project_reset ( );
	anim::fault_reset ( );

	bool built = actions::script_run ( "comp_create name=E width=200 height=100 rate=10 duration=2\nlayer_add_solid name=Gone\nlayer_add_solid name=First\nfx_gaussian_blur\nexpression_set layer=First property=fx1.radius expression=\"thisComp.layer('Gone').opacity / 10\"\nlayer_add_solid name=Second\nexpression_set layer=Second property=opacity expression=\"thisComp.layer('Gone').opacity\"\nlayer_remove layer=Gone", out ) == 0;
	comp::composition* e = comp::project_find ( "E" );

	if ( !built || !e )
		return false;

	comp::project_now.active = e->id;
	comp::compose_frame ( *e, 0.5, frame );

	comp::layer* first = comp::composition_find ( *e, "First" );
	comp::layer* second = comp::composition_find ( *e, "Second" );
	bool keyed = first && second && anim::fault_find ( first->id, "fx1.radius" ) && anim::fault_find ( second->id, "opacity" );

	base::json_put ( args, "index", 2.0 );

	bool shown = studio::expression_error_show ( args, result, error ) && base::json_number ( result, "count", 0.0 ) == 2.0 && workbench::viewer_now.fault_index == 1;
	const comp::layer* owner = nullptr;
	const anim::expression_fault* picked = workbench::viewer_fault_at ( *e, 1, owner );
	bool revealed = shown && picked && owner && comp::project_now.selected == owner->id && workbench::inspector_now.editing == workbench::inspector_property_id ( *owner, picked->property.get ( ) ) && workbench::inspector_now.note.is ( picked->message.get ( ) ) && base::find ( picked->message.get ( ), "there is no layer 'Gone'" ) >= 0;
	base::json beyond;
	base::json other;

	base::json_put ( beyond, "index", 3.0 );

	bool refused = !studio::expression_error_show ( beyond, other, error );

	workbench::inspector_now.editing = 0;
	workbench::viewer_now.fault_index = 0;
	comp::project_reset ( );
	anim::fault_reset ( );

	return keyed && revealed && refused;
}

bool proof::expressions_style_text ( ) {
	base::writer out;
	base::text words;
	comp::letters_style style;
	draw::canvas frame;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=S width=400 height=200 rate=10 duration=2\nlayer_add_text text=quiet name=Line size=40\nexpression_set layer=Line property=text expression=\"text.sourceText.style.setFontSize(80).setFillColor([1, 0, 0]).setAllCaps(true).setText('loud')\"", out ) == 0;
	comp::composition* in = comp::project_find ( "S" );
	comp::layer* line = in ? comp::composition_find ( *in, "Line" ) : nullptr;

	if ( !built || !line ) {
		out.add ( "\n" );
		host::print ( out.get ( ) );

		return false;
	}

	comp::text_words ( *in, *line, 0.0, words );
	comp::text_style ( *in, *line, 0.0, style );
	comp::compose_frame ( *in, 0.0, frame );

	int32_t red = 0;

	for ( int32_t i = 0; i < frame.width * frame.height; i++ ) {
		const float* pixel = frame.rgba.data ( ) + i * 4;

		if ( pixel [ 0 ] > 0.5f && pixel [ 1 ] < 0.1f && pixel [ 2 ] < 0.1f )
			red++;
	}

	bool styled = words.is ( "LOUD" ) && style.size == 80.0f && red > 200;
	bool plain = actions::script_run ( "expression_set layer=Line property=text expression=\"text.sourceText.toUpperCase() + ' ' + text.sourceText.style.fontSize\"", out ) == 0;

	line = comp::composition_find ( *in, "Line" );
	comp::text_words ( *in, *line, 0.0, words );

	bool read = plain && words.is ( "QUIET 40" );

	if ( !styled || !read ) {
		base::writer said;

		said.add ( "styled text: size " ).number ( static_cast < int64_t > ( style.size ) ).add ( " red " ).number ( red ).add ( " words '" ).add ( words.get ( ) ? words.get ( ) : "" ).add ( "'\n" ).add ( out.get ( ) ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	comp::project_reset ( );

	return styled && read;
}