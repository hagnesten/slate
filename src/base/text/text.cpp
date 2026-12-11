#include "base/text/text.h"
#include "base/memory/memory.h"
#include "base/strings/strings.h"

base::text::text ( const char* from ) {
	set ( from, length ( from ) );
}

base::text::text ( const char* from, int32_t count ) {
	set ( from, count );
}

base::text::text ( const text& other ) {
	set ( other.chars, other.size );
}

base::text::text ( text&& other ) noexcept {
	chars = other.chars;
	size = other.size;
	other.chars = nullptr;
	other.size = 0;
}

base::text::~text ( ) {
	release ( chars );
}

base::text& base::text::operator= ( const text& other ) {
	if ( this != &other )
		set ( other.chars, other.size );

	return *this;
}

base::text& base::text::operator= ( text&& other ) noexcept {
	if ( this != &other ) {
		release ( chars );
		chars = other.chars;
		size = other.size;
		other.chars = nullptr;
		other.size = 0;
	}

	return *this;
}

void base::text::set ( const char* from, int32_t count ) {
	char* made = nullptr;

	if ( from && count > 0 ) {
		made = static_cast < char* > ( allocate ( static_cast < size_t > ( count ) + 1 ) );
		copy ( made, from, static_cast < size_t > ( count ) );
		made [ count ] = 0;
	}

	release ( chars );
	chars = made;
	size = made ? count : 0;
}

const char* base::text::get ( ) const {
	return chars ? chars : "";
}

bool base::text::empty ( ) const {
	return size == 0;
}

bool base::text::is ( const char* other ) const {
	return equal ( get ( ), other ? other : "" );
}