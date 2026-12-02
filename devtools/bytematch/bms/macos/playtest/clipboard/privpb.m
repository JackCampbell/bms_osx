// Test only (lane bms-r13-clipboard): send every clipboard a test game opens to a private named pasteboard.
//
// Inserted with DYLD_INSERT_LIBRARIES next to libnofocus.dylib (launch.sh: BMS_EXTRA_INSERT_LIBRARIES). The game must
// never read or write the user's general pasteboard during automated runs. Three APIs reach it:
//   - Carbon Pasteboard Manager: Qt 5.15's cocoa clipboard (QMacPasteboard) and vgui2's OSX path call
//     PasteboardCreate( kPasteboardClipboard ) -> interposed;
//   - AppKit: SDL's clipboard and anything else use +[NSPasteboard generalPasteboard] or
//     +pasteboardWithName:NSPasteboardNameGeneral -> swizzled.
// The private name comes from BMS_TEST_PASTEBOARD; without it the process exits rather than touch the general one.
#import <AppKit/AppKit.h>
#import <ApplicationServices/ApplicationServices.h>
#import <objc/runtime.h>
#include <stdio.h>
#include <stdlib.h>

static CFStringRef PrivateName( void )
{
	static CFStringRef s_name;
	if ( !s_name )
	{
		const char *pName = getenv( "BMS_TEST_PASTEBOARD" );
		if ( !pName || !*pName || strstr( pName, "com.apple." ) )
		{
			fprintf( stderr, "[privpb] BMS_TEST_PASTEBOARD is not a private name: refusing to run\n" );
			_exit( 97 );
		}
		s_name = CFStringCreateWithCString( NULL, pName, kCFStringEncodingUTF8 );
	}
	return s_name;
}

static bool IsGeneral( CFStringRef name )
{
	return name && ( CFEqual( name, kPasteboardClipboard ) || CFEqual( name, (__bridge CFStringRef)NSPasteboardNameGeneral ) );
}

static OSStatus privpb_PasteboardCreate( CFStringRef name, PasteboardRef *pOut )
{
	if ( IsGeneral( name ) )
	{
		fprintf( stderr, "[privpb] PasteboardCreate(general) -> %s\n", getenv( "BMS_TEST_PASTEBOARD" ) );
		name = PrivateName();
	}
	else
	{
		char szName[256] = "(unique)";
		if ( name )
			CFStringGetCString( name, szName, sizeof( szName ), kCFStringEncodingUTF8 );
		fprintf( stderr, "[privpb] PasteboardCreate(%s) left as is\n", szName );
	}
	return PasteboardCreate( name, pOut );
}

// Every write logs the pasteboard's name, so a run's stderr shows each pasteboard the game wrote.
static void LogWrite( const char *pWhat, CFStringRef name )
{
	char szName[256] = "?";
	if ( name )
		CFStringGetCString( name, szName, sizeof( szName ), kCFStringEncodingUTF8 );
	bool bGeneral = IsGeneral( name );
	fprintf( stderr, "[privpb] %s %s%s\n", pWhat, szName, bGeneral ? " GENERAL PASTEBOARD WRITTEN" : "" );
}

static OSStatus privpb_PasteboardClear( PasteboardRef pb )
{
	CFStringRef name = NULL;
	PasteboardCopyName( pb, &name );
	LogWrite( "write PasteboardClear", name );
	if ( name )
		CFRelease( name );
	return PasteboardClear( pb );
}

__attribute__(( used, section( "__DATA,__interpose" ) )) static const struct { const void *replacement, *original; }
	s_interpose[] = { { (const void *)privpb_PasteboardCreate, (const void *)PasteboardCreate },
	                  { (const void *)privpb_PasteboardClear, (const void *)PasteboardClear } };

static IMP s_withName;

static NSPasteboard *privpb_general( id self, SEL _cmd )
{
	fprintf( stderr, "[privpb] +generalPasteboard -> private\n" );
	return ((NSPasteboard *(*)( id, SEL, NSString * ))s_withName)( self, @selector( pasteboardWithName: ), (__bridge NSString *)PrivateName() );
}

static NSPasteboard *privpb_withName( id self, SEL _cmd, NSString *name )
{
	if ( IsGeneral( (__bridge CFStringRef)name ) )
	{
		fprintf( stderr, "[privpb] +pasteboardWithName:general -> private\n" );
		name = (__bridge NSString *)PrivateName();
	}
	return ((NSPasteboard *(*)( id, SEL, NSString * ))s_withName)( self, _cmd, name );
}

static IMP s_clearContents, s_declareTypes;

static NSInteger privpb_clearContents( NSPasteboard *self, SEL _cmd )
{
	LogWrite( "write -clearContents", (__bridge CFStringRef)self.name );
	return ((NSInteger (*)( id, SEL ))s_clearContents)( self, _cmd );
}

static NSInteger privpb_declareTypes( NSPasteboard *self, SEL _cmd, NSArray *types, id owner )
{
	LogWrite( "write -declareTypes:owner:", (__bridge CFStringRef)self.name );
	return ((NSInteger (*)( id, SEL, NSArray *, id ))s_declareTypes)( self, _cmd, types, owner );
}

__attribute__(( constructor )) static void privpb_init( void )
{
	PrivateName();
	Class meta = object_getClass( [NSPasteboard class] );
	Method withName = class_getClassMethod( [NSPasteboard class], @selector( pasteboardWithName: ) );
	Method general = class_getClassMethod( [NSPasteboard class], @selector( generalPasteboard ) );
	if ( !meta || !withName || !general )
	{
		fprintf( stderr, "[privpb] NSPasteboard methods not found: refusing to run\n" );
		_exit( 97 );
	}
	s_withName = method_setImplementation( withName, (IMP)privpb_withName );
	method_setImplementation( general, (IMP)privpb_general );
	s_clearContents = method_setImplementation( class_getInstanceMethod( [NSPasteboard class], @selector( clearContents ) ), (IMP)privpb_clearContents );
	s_declareTypes = method_setImplementation( class_getInstanceMethod( [NSPasteboard class], @selector( declareTypes:owner: ) ), (IMP)privpb_declareTypes );
	fprintf( stderr, "[privpb] clipboard redirected to %s\n", getenv( "BMS_TEST_PASTEBOARD" ) );
}
