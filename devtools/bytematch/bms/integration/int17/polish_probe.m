// Integration 17 test library, loaded by lldb into the test's own background game (probe.py's
// `polish` scenario). It never runs in the shipped game. Without -DPOLISH_QUIT it prints the
// application name, icon, menus and window chrome that AppKit holds; with it, it sends the
// application menu's Quit item to its own target, as Cmd-Q does.
//   clang -arch arm64 -dynamiclib -fobjc-arc polish_probe.m -framework AppKit -o polish_dump.dylib
#import <AppKit/AppKit.h>
#include <dlfcn.h>
#include <stdio.h>

static void dump(void)
{
	NSRunningApplication *app = [NSRunningApplication currentApplication];
	NSImage *icon = [NSApp applicationIconImage];
	NSBitmapImageRep *bitmap = [NSBitmapImageRep imageRepWithData:[icon TIFFRepresentation]];
	fprintf(stderr, "POLISH name=%s bundleName=%s policy=%ld active=%d icon=%.0fx%.0f pixels=%ldx%ld\n",
		app.localizedName.UTF8String,
		[[[NSBundle mainBundle] objectForInfoDictionaryKey:@"CFBundleName"] UTF8String] ?: "(none)",
		(long)NSApp.activationPolicy, NSApp.active, icon.size.width, icon.size.height,
		(long)bitmap.pixelsWide, (long)bitmap.pixelsHigh);
	Dl_info info;
	if (dladdr((void *)dump, &info)) {
		NSString *dir = [[NSString stringWithUTF8String:info.dli_fname] stringByDeletingLastPathComponent];
		[[bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}]
			writeToFile:[dir stringByAppendingPathComponent:@"polish_icon.png"] atomically:NO];
	}
	for (NSMenuItem *top in NSApp.mainMenu.itemArray) {
		[top.submenu update];
		fprintf(stderr, "POLISH menu '%s' (%ld items)\n", top.submenu.title.UTF8String,
			(long)top.submenu.numberOfItems);
		for (NSMenuItem *item in top.submenu.itemArray)
			if (!item.separatorItem)
				fprintf(stderr, "POLISH   item '%s' action=%s target=%s key='%s' mask=0x%lx enabled=%d hidden=%d alternate=%d\n",
					item.title.UTF8String, item.action ? sel_getName(item.action) : "-",
					item.target ? [NSStringFromClass([item.target class]) UTF8String] : "-",
					item.keyEquivalent.UTF8String, (unsigned long)item.keyEquivalentModifierMask,
					item.enabled, item.hidden, item.alternate);
	}
	fprintf(stderr, "POLISH windowsMenu='%s'\n", NSApp.windowsMenu.title.UTF8String ?: "(none)");
	for (NSWindow *window in NSApp.windows) {
		NSButton *green = [window standardWindowButton:NSWindowZoomButton];
		NSButton *yellow = [window standardWindowButton:NSWindowMiniaturizeButton];
		if (!green)
			continue;
		fprintf(stderr, "POLISH window title='%s' visible=%d green=%d/%s yellow=%d\n", window.title.UTF8String,
			window.visible, green.enabled, green.action ? sel_getName(green.action) : "-", yellow.enabled);
	}
	fprintf(stderr, "POLISH dump done\n");
}

__attribute__((constructor)) static void polish_load(void)
{
	dispatch_async(dispatch_get_main_queue(), ^{
#ifdef POLISH_QUIT
		NSMenu *menu = [NSApp.mainMenu itemAtIndex:0].submenu;
		NSMenuItem *quit = [menu itemWithTitle:@"Quit Black Mesa"];
		fprintf(stderr, "POLISH quit item=%d\n", quit != nil);
		if (quit)
			fprintf(stderr, "POLISH quit sent=%d\n", [NSApp sendAction:quit.action to:quit.target from:quit]);
		fflush(stderr);
#else
		dump();
#endif
	});
}
