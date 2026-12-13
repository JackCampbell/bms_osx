#import <AppKit/AppKit.h>
#include "SDL.h"
#include "SDL_syswm.h"

bool MacSDLWindowIsVisible( SDL_Window *pWindow, bool bFullscreen )
{
	SDL_SysWMinfo info = {};
	SDL_VERSION( &info.version );
	if ( !SDL_GetWindowWMInfo( pWindow, &info ) || info.subsystem != SDL_SYSWM_COCOA )
		return false;

	NSWindow *pNative = info.info.cocoa.window;
	NSScreen *pScreen = [pNative screen];
	if ( ![pNative isVisible] || !pScreen )
		return false;

	// Cocoa can reject a Space transition even after SDL accepts the request.
	// With Spaces disabled, SDL uses a window that covers the entire display.
	return !bFullscreen || ( [pNative isOnActiveSpace] &&
		( ( [pNative styleMask] & NSWindowStyleMaskFullScreen ) ||
		  NSEqualRects( [pNative frame], [pScreen frame] ) ) );
}

// Height of the window's title bar in points, from its style (valid while hidden, unlike SDL3's border query).
int MacSDLWindowTitleBarHeight( SDL_Window *pWindow )
{
	SDL_SysWMinfo info = {};
	SDL_VERSION( &info.version );
	if ( !pWindow || !SDL_GetWindowWMInfo( pWindow, &info ) || info.subsystem != SDL_SYSWM_COCOA )
		return 0;

	NSWindow *pNative = info.info.cocoa.window;
	const NSWindowStyleMask style = [pNative styleMask] & ~NSWindowStyleMaskFullScreen;
	if ( !( style & NSWindowStyleMaskTitled ) )
		return 0;
	const NSRect content = NSMakeRect( 0, 0, 100, 100 );
	return (int)ceil( NSHeight( [NSWindow frameRectForContentRect:content styleMask:style] ) - NSHeight( content ) );
}
