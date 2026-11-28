// Lane bms-r11-metalcache: lists _MTLFunctionInternal ivars/methods (how Apple GL hands Metal its AIR).
// clang -fno-objc-arc -o fnintro fnintro.m -framework Foundation -framework Metal

#import <Foundation/Foundation.h>
#include <objc/runtime.h>
int main() {
  @autoreleasepool {
    [NSBundle bundleWithPath:@"/System/Library/Frameworks/Metal.framework"];
    Class c = objc_getClass("_MTLFunctionInternal");
    for (Class k = c; k && k != [NSObject class]; k = class_getSuperclass(k)) {
      unsigned n; Ivar *iv = class_copyIvarList(k, &n);
      for (unsigned i = 0; i < n; i++) printf("ivar %s %s %s\n", class_getName(k), ivar_getName(iv[i]), ivar_getTypeEncoding(iv[i]));
      Method *ms = class_copyMethodList(k, &n);
      for (unsigned i = 0; i < n; i++) printf("method %s %s\n", class_getName(k), sel_getName(method_getName(ms[i])));
    }
  }
}
