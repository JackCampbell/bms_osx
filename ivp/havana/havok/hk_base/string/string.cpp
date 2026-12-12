#include <hk_base/base.h>
#include <string.h>

int hk_String::strcmp( const char* a, const char* b )
{
	return ::strcmp(a,b);
}

#ifndef BMS_SCOUT_HK_STRING
void hk_String::strcpy( char* a, const char* b )
{
	::strcpy(a,b);
}
#endif

void hk_String::memcpy( void* a, const void* b, int size )
{
	::memcpy(a,b,size);
}

