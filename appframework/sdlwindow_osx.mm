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
