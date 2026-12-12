#ifndef HK_BASE_STRING_H
#define HK_BASE_STRING_H

#if defined( __linux__ ) && defined( __i386__ ) && __GNUC__ == 4 && __GNUC_MINOR__ == 8
#include <string.h>
#define BMS_SCOUT_HK_STRING
#endif

class hk_String {
public:
	static int strcmp( const char *, const char * );
#ifdef BMS_SCOUT_HK_STRING
	static void strcpy( char *a, const char *b ) { ::strcpy( a, b ); }
#else
	static void strcpy(char *, const char *);
#endif
	static void memcpy(void *dest, const void *source, int size);

};
typedef hk_String hkString;

#endif /* HK_BASE_STRING_H */

