#include "draw/affine/affine.h"
#include "base/math/math.h"

draw::affine draw::affine_move ( float x, float y ) {
	affine made;

	made.x = x;
	made.y = y;

	return made;
}

draw::affine draw::affine_scale ( float x, float y ) {
	affine made;

	made.a = x;
	made.d = y;

	return made;
}

draw::affine draw::affine_turn ( float degrees ) {
	affine made;
	float angle = degrees * base::pi / 180.0f;

	made.a = base::cosine ( angle );
	made.b = base::sine ( angle );
	made.c = -made.b;
	made.d = made.a;

	return made;
}

draw::affine draw::affine_join ( const affine& outer, const affine& inner ) {
	affine made;

	made.a = outer.a * inner.a + outer.c * inner.b;
	made.b = outer.b * inner.a + outer.d * inner.b;
	made.c = outer.a * inner.c + outer.c * inner.d;
	made.d = outer.b * inner.c + outer.d * inner.d;
	made.x = outer.a * inner.x + outer.c * inner.y + outer.x;
	made.y = outer.b * inner.x + outer.d * inner.y + outer.y;

	return made;
}

bool draw::affine_invert ( const affine& from, affine& out ) {
	float turn = from.a * from.d - from.b * from.c;

	if ( base::absolute ( turn ) < 1.0e-12f )
		return false;

	float inv = 1.0f / turn;

	out.a = from.d * inv;
	out.b = -from.b * inv;
	out.c = -from.c * inv;
	out.d = from.a * inv;
	out.x = -( out.a * from.x + out.c * from.y );
	out.y = -( out.b * from.x + out.d * from.y );

	return true;
}

void draw::affine_apply ( const affine& by, float px, float py, float& out_x, float& out_y ) {
	out_x = by.a * px + by.c * py + by.x;
	out_y = by.b * px + by.d * py + by.y;
}