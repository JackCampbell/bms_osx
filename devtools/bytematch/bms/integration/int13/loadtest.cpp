// Loads one module with every symbol bound and prints its registered CreateInterface names.
//   usage: loadtest <module> <address of InterfaceReg::s_pInterfaceRegs, hex, or 0>
// The address is the symbol's link-time value (nm); the image slide is added at run time.
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#include <limits.h>
#else
#include <link.h>
#endif

struct InterfaceReg
{
	void *(*m_CreateFn)();
	const char *m_pName;
	InterfaceReg *m_pNext;
};

int main( int argc, char **argv )
{
	if ( argc != 3 )
		return 2;
	void *h = dlopen( argv[1], RTLD_NOW | RTLD_LOCAL );
	if ( !h )
	{
		printf( "LOAD-FAIL %s\n", dlerror() );
		return 1;
	}
	printf( "LOADED\n" );
	unsigned long address = strtoul( argv[2], 0, 16 );
	if ( !address )
		return 0;
	char *slide = 0;
#ifdef __APPLE__
	char want[PATH_MAX], have[PATH_MAX];
	realpath( argv[1], want );
	for ( uint32_t i = 0; i < _dyld_image_count(); i++ )
		if ( realpath( _dyld_get_image_name( i ), have ) && !strcmp( want, have ) )
			slide = (char *)_dyld_get_image_vmaddr_slide( i );
#else
	struct link_map *map = 0;
	dlinfo( h, RTLD_DI_LINKMAP, &map );
	slide = (char *)map->l_addr;
#endif
	for ( InterfaceReg *p = *(InterfaceReg **)( slide + address ); p; p = p->m_pNext )
		printf( "INTERFACE %s\n", p->m_pName );
	fflush( stdout );
	_Exit( 0 ); // module destructors are not part of this check
}
