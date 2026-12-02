// Test only (lane bms-r13-clipboard): read or write one private named pasteboard.
//   pbtool get <name>            prints its plain text (exit 1 if none)
//   pbtool set <name> <text>     replaces its contents with <text>
//   pbtool release <name>        drops the pasteboard from the pasteboard server
//   pbtool generalcount          prints the general pasteboard's changeCount (read only; never its contents)
#import <AppKit/AppKit.h>
#include <stdio.h>
#include <string.h>

int main( int argc, char **argv )
{
	@autoreleasepool
	{
		if ( argc == 2 && !strcmp( argv[1], "generalcount" ) )
		{
			printf( "%ld\n", (long)[[NSPasteboard generalPasteboard] changeCount] );
			return 0;
		}
		if ( argc < 3 || strstr( argv[2], "com.apple." ) )
		{
			fprintf( stderr, "usage: pbtool get|set|release <private name> [text] | generalcount\n" );
			return 2;
		}
		NSPasteboard *pb = [NSPasteboard pasteboardWithName:[NSString stringWithUTF8String:argv[2]]];
		if ( [pb.name isEqualToString:NSPasteboardNameGeneral] )
			return 2;
		if ( !strcmp( argv[1], "get" ) && argc == 3 )
		{
			NSString *s = [pb stringForType:NSPasteboardTypeString];
			if ( !s )
				return 1;
			printf( "%s", s.UTF8String );
			return 0;
		}
		if ( !strcmp( argv[1], "set" ) && argc == 4 )
		{
			[pb clearContents];
			return [pb setString:[NSString stringWithUTF8String:argv[3]] forType:NSPasteboardTypeString] ? 0 : 1;
		}
		if ( !strcmp( argv[1], "release" ) && argc == 3 )
		{
			[pb releaseGlobally];
			return 0;
		}
	}
	return 2;
}
