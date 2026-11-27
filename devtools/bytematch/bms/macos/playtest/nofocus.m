// Test-harness shim (DYLD_INSERT_LIBRARIES): the game process can never activate or take key focus.
#import <Cocoa/Cocoa.h>
#import <objc/runtime.h>
#import <Carbon/Carbon.h>
static void swz(Class c, SEL s, IMP imp) { Method m = class_getInstanceMethod(c, s); if (m) method_setImplementation(m, imp); }
static void noop_bool(id self, SEL _cmd, BOOL b) {}
static void noop(id self, SEL _cmd) {}
static BOOL no_opts(id self, SEL _cmd, NSUInteger o) { return NO; }
static BOOL set_policy(id self, SEL _cmd, NSInteger p) {
  static BOOL (*orig)(id, SEL, NSInteger);
  if (!orig) orig = (BOOL (*)(id, SEL, NSInteger))class_getMethodImplementation(objc_getMetaClass("NSObject"), @selector(description)); // unused
  return YES; // keep the default (non-regular) policy: no Dock icon, no activation
}
static void order_back(id self, SEL _cmd, id sender) { [(NSWindow *)self orderBack:sender]; }
static BOOL can_key(id self, SEL _cmd) { return NO; }

// Modal dialogs (engine Error(), asserts, SDL message boxes) activate the app. Tests log them and continue.
static NSModalResponse alert_runmodal(id self, SEL _cmd) {
  NSAlert *a = (NSAlert *)self;
  fprintf(stderr, "[nofocus] suppressed NSAlert: %s | %s\n", [[a messageText] UTF8String] ?: "", [[a informativeText] UTF8String] ?: "");
  return NSAlertFirstButtonReturn;
}
static NSModalResponse app_runmodal(id self, SEL _cmd, id window) {
  fprintf(stderr, "[nofocus] suppressed runModalForWindow\n");
  return NSModalResponseAbort;
}
__attribute__((constructor)) static void nofocus_init(void) {
  swz([NSApplication class], @selector(activateIgnoringOtherApps:), (IMP)noop_bool);
  swz([NSApplication class], @selector(activate), (IMP)noop);
  swz([NSApplication class], @selector(setActivationPolicy:), (IMP)set_policy);
  swz([NSApplication class], @selector(unhide:), (IMP)order_back);
  swz([NSRunningApplication class], @selector(activateWithOptions:), (IMP)no_opts);
  swz([NSWindow class], @selector(makeKeyAndOrderFront:), (IMP)order_back);
  swz([NSWindow class], @selector(orderFront:), (IMP)order_back);
  swz([NSWindow class], @selector(orderFrontRegardless), (IMP)noop);
  swz([NSWindow class], @selector(makeKeyWindow), (IMP)noop);
  swz([NSWindow class], @selector(makeMainWindow), (IMP)noop);
  swz([NSWindow class], @selector(canBecomeKeyWindow), (IMP)can_key);
  swz([NSWindow class], @selector(canBecomeMainWindow), (IMP)can_key);
  swz([NSAlert class], @selector(runModal), (IMP)alert_runmodal);
  swz([NSApplication class], @selector(runModalForWindow:), (IMP)app_runmodal);
}
// Carbon: plain executables call TransformProcessType to become foreground apps.
OSStatus my_TransformProcessType(const ProcessSerialNumber *psn, ProcessApplicationTransformState s) { return noErr; }
OSErr my_SetFrontProcess(const ProcessSerialNumber *psn) { return noErr; }
OSErr my_SetFrontProcessWithOptions(const ProcessSerialNumber *psn, OptionBits o) { return noErr; }
#define INTERPOSE(r, o) __attribute__((used)) static struct { const void *a, *b; } _ip_##o __attribute__((section("__DATA,__interpose"))) = { (const void *)r, (const void *)o };
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
INTERPOSE(my_TransformProcessType, TransformProcessType)
INTERPOSE(my_SetFrontProcess, SetFrontProcess)
INTERPOSE(my_SetFrontProcessWithOptions, SetFrontProcessWithOptions)

SInt32 my_CFUserNotificationDisplayAlert(CFTimeInterval t, CFOptionFlags f, CFURLRef i, CFURLRef s, CFURLRef l, CFStringRef h, CFStringRef m, CFStringRef d, CFStringRef a, CFStringRef o, CFOptionFlags *r) {
  char hb[512] = "", mb[1024] = "";
  if (h) CFStringGetCString(h, hb, sizeof(hb), kCFStringEncodingUTF8);
  if (m) CFStringGetCString(m, mb, sizeof(mb), kCFStringEncodingUTF8);
  fprintf(stderr, "[nofocus] suppressed CFUserNotification: %s | %s\n", hb, mb);
  if (r) *r = kCFUserNotificationDefaultResponse;
  return 0;
}
SInt32 my_CFUserNotificationDisplayNotice(CFTimeInterval t, CFOptionFlags f, CFURLRef i, CFURLRef s, CFURLRef l, CFStringRef h, CFStringRef m, CFStringRef d) {
  return my_CFUserNotificationDisplayAlert(t, f, i, s, l, h, m, d, NULL, NULL, NULL);
}
INTERPOSE(my_CFUserNotificationDisplayAlert, CFUserNotificationDisplayAlert)
INTERPOSE(my_CFUserNotificationDisplayNotice, CFUserNotificationDisplayNotice)
