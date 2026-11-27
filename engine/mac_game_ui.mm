#import <AppKit/AppKit.h>
#include <dlfcn.h>
#include "SDL.h"
#include "SDL_syswm.h"
#include "mac_game_ui.h"

@interface BMSDesktopActions : NSObject <NSMenuItemValidation>
{
@public
	SDL_Window *sdlWindow;
	NSWindow *window;
	int restoreWidth;
	int restoreHeight;
	int zoomWidth;
	int zoomHeight;
}
- (void)aboutGame:(id)sender;
- (void)quitGame:(id)sender;
- (void)minimizeGame:(id)sender;
- (void)zoomGame:(id)sender;
- (void)fullScreenGame:(id)sender;
- (void)greenButton:(id)sender;
- (BOOL)canChangeWindow;
- (void)configureTitleBar:(NSNotification *)notification;
@end

@implementation BMSDesktopActions
- (void)aboutGame:(id)sender
{
	[NSApp orderFrontStandardAboutPanelWithOptions:@{
		NSAboutPanelOptionApplicationName: @"Black Mesa"
	}];
}

- (void)quitGame:(id)sender
{
	SDL_Event event = {};
	event.type = SDL_QUIT;
	SDL_PushEvent( &event );
}

- (void)minimizeGame:(id)sender
{
	if ( [self canChangeWindow] )
		SDL_MinimizeWindow( sdlWindow );
}

- (void)zoomGame:(id)sender
{
	if ( ![self canChangeWindow] )
		return;

	NSScreen *screen = [window screen] ?: [NSScreen mainScreen];
	const NSRect available = [window contentRectForFrameRect:[screen visibleFrame]];
	MacGameZoom( NSWidth( available ), NSHeight( available ), restoreWidth, restoreHeight,
		zoomWidth, zoomHeight );
}

- (void)fullScreenGame:(id)sender
{
	MacGameToggleFullScreen();
}

- (void)greenButton:(id)sender
{
	if ( [NSEvent modifierFlags] & NSEventModifierFlagOption )
		[self zoomGame:sender];
	else
		[self fullScreenGame:sender];
}

- (BOOL)canChangeWindow
{
	return !( SDL_GetWindowFlags( sdlWindow ) & ( SDL_WINDOW_FULLSCREEN | SDL_WINDOW_BORDERLESS ) )
		&& ![window isMiniaturized];
}

- (BOOL)validateMenuItem:(NSMenuItem *)item
{
	if ( [item action] == @selector(minimizeGame:) || [item action] == @selector(zoomGame:) )
		return [self canChangeWindow];
	if ( [item action] == @selector(fullScreenGame:) )
	{
		[item setTitle:( SDL_GetWindowFlags( sdlWindow ) & SDL_WINDOW_FULLSCREEN )
			? @"Exit Full Screen" : @"Enter Full Screen"];
		return ![window isMiniaturized];
	}
	return YES;
}

- (void)configureTitleBar:(NSNotification *)notification
{
	// SDL manages its own fullscreen transitions and updates Cocoa's style.
	// Mark our fixed-size window as fullscreen-capable to enable the green
	// button, then intercept it so the engine changes mode first.
	if ( [window styleMask] & NSWindowStyleMaskFullScreen )
		return;
	NSButton *green = [window standardWindowButton:NSWindowZoomButton];
	if ( !green )
		return;
	const NSWindowCollectionBehavior behavior = [window collectionBehavior] &
		~( NSWindowCollectionBehaviorFullScreenNone | NSWindowCollectionBehaviorFullScreenAuxiliary |
			NSWindowCollectionBehaviorFullScreenAllowsTiling );
	[window setCollectionBehavior:behavior | NSWindowCollectionBehaviorFullScreenPrimary |
		NSWindowCollectionBehaviorFullScreenDisallowsTiling];
	[green setTarget:self];
	[green setAction:@selector(greenButton:)];
	[green setEnabled:YES];
}
@end

static BMSDesktopActions *s_actions;
static NSMenu *s_previousMainMenu;
static NSMenu *s_previousWindowsMenu;
static NSMenu *s_mainMenu;
static id s_gameActivity;

static void SetStandaloneDisplayName()
{
	if ( [[[NSBundle mainBundle] bundlePath] hasSuffix:@".app"] )
		return;

	// Launch Services may use the executable filename despite the embedded plist.
	// Update only our own running application. Keep the plist and menus as fallbacks
	// if these Launch Services symbols are unavailable.
	using GetCurrentApplication = CFTypeRef (*)();
	using SetApplicationInfo = OSStatus (*)( int, CFTypeRef, CFStringRef, CFTypeRef, CFDictionaryRef * );
	auto getCurrentApplication = reinterpret_cast<GetCurrentApplication>(
		dlsym( RTLD_DEFAULT, "_LSGetCurrentApplicationASN" ) );
	auto setApplicationInfo = reinterpret_cast<SetApplicationInfo>(
		dlsym( RTLD_DEFAULT, "_LSSetApplicationInformationItem" ) );
	auto displayNameKey = reinterpret_cast<const CFStringRef *>(
		dlsym( RTLD_DEFAULT, "_kLSDisplayNameKey" ) );
	if ( getCurrentApplication && setApplicationInfo && displayNameKey )
	{
		constexpr int kDefaultLaunchServicesSession = -2;
		if ( CFTypeRef application = getCurrentApplication() )
			setApplicationInfo( kDefaultLaunchServicesSession, application, *displayNameKey,
				CFSTR( "Black Mesa" ), nullptr );
	}
}

static NSMenuItem *AddMenuItem( NSMenu *menu, NSString *title, SEL action, NSString *key, id target )
{
	NSMenuItem *item = [menu addItemWithTitle:title action:action keyEquivalent:key];
	[item setTarget:target];
	return item;
}

void MacGameInstallDesktopUI( SDL_Window *sdlWindow, const void *iconBytes, size_t iconSize )
{
	if ( s_actions )
		return;

	SDL_SysWMinfo info = {};
	SDL_VERSION( &info.version );
	if ( !SDL_GetWindowWMInfo( sdlWindow, &info ) || info.subsystem != SDL_SYSWM_COCOA )
		return;

	@autoreleasepool
	{
		SetStandaloneDisplayName();
		if ( iconSize )
		{
			NSData *data = [NSData dataWithBytes:iconBytes length:iconSize];
			NSImage *icon = [[NSImage alloc] initWithData:data];
			if ( [icon isValid] )
				[NSApp setApplicationIconImage:icon];
			[icon release];
		}

		s_actions = [[BMSDesktopActions alloc] init];
		s_actions->sdlWindow = sdlWindow;
		s_actions->window = info.info.cocoa.window;
		[s_actions configureTitleBar:nil];
		[[NSNotificationCenter defaultCenter] addObserver:s_actions
			selector:@selector(configureTitleBar:) name:NSWindowDidExitFullScreenNotification
			object:s_actions->window];

		s_previousMainMenu = [[NSApp mainMenu] retain];
		s_previousWindowsMenu = [[NSApp windowsMenu] retain];
		s_mainMenu = [[NSMenu alloc] initWithTitle:@""];

		NSMenu *appMenu = [[NSMenu alloc] initWithTitle:@"Black Mesa"];
		[[s_mainMenu addItemWithTitle:@"Black Mesa" action:NULL keyEquivalent:@""] setSubmenu:appMenu];
		AddMenuItem( appMenu, @"About Black Mesa", @selector(aboutGame:), @"", s_actions );
		[appMenu addItem:[NSMenuItem separatorItem]];
		AddMenuItem( appMenu, @"Hide Black Mesa", @selector(hide:), @"h", NSApp );
		NSMenuItem *hideOthers = AddMenuItem( appMenu, @"Hide Others", @selector(hideOtherApplications:), @"h", NSApp );
		[hideOthers setKeyEquivalentModifierMask:NSEventModifierFlagCommand | NSEventModifierFlagOption];
		AddMenuItem( appMenu, @"Show All", @selector(unhideAllApplications:), @"", NSApp );
		[appMenu addItem:[NSMenuItem separatorItem]];
		AddMenuItem( appMenu, @"Quit Black Mesa", @selector(quitGame:), @"q", s_actions );

		NSMenu *windowMenu = [[NSMenu alloc] initWithTitle:@"Window"];
		[[s_mainMenu addItemWithTitle:@"Window" action:NULL keyEquivalent:@""] setSubmenu:windowMenu];
		AddMenuItem( windowMenu, @"Minimize", @selector(minimizeGame:), @"m", s_actions );
		AddMenuItem( windowMenu, @"Zoom", @selector(zoomGame:), @"", s_actions );
		NSMenuItem *fullScreen = AddMenuItem( windowMenu, @"Enter Full Screen", @selector(fullScreenGame:), @"f", s_actions );
		[fullScreen setKeyEquivalentModifierMask:NSEventModifierFlagCommand | NSEventModifierFlagControl];

		[NSApp setMainMenu:s_mainMenu];
		[NSApp setWindowsMenu:windowMenu];
		[windowMenu release];
		[appMenu release];

		s_gameActivity = [[[NSProcessInfo processInfo]
			beginActivityWithOptions:NSActivityUserInitiatedAllowingIdleSystemSleep
			reason:@"Black Mesa game session"] retain];
	}
}

void MacGameRemoveDesktopUI()
{
	if ( !s_actions )
		return;

	[[NSProcessInfo processInfo] endActivity:s_gameActivity];
	[s_gameActivity release];
	s_gameActivity = nil;

	[[NSNotificationCenter defaultCenter] removeObserver:s_actions];
	if ( [NSApp mainMenu] == s_mainMenu )
	{
		[NSApp setMainMenu:s_previousMainMenu];
		[NSApp setWindowsMenu:s_previousWindowsMenu];
	}
	[s_mainMenu release];
	[s_previousMainMenu release];
	[s_previousWindowsMenu release];
	[s_actions release];
	s_actions = nil;
}
