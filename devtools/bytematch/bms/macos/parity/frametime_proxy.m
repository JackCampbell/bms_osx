// Test-harness frame-time recorder. Built as a stand-in for libSDL2-2.0.0.dylib in the harness's private
// work stage only: it re-exports the real SDL2 and records one timestamp per presented frame.
//
//   GL     SDL_GL_SwapWindow (ToGL presents through it)
//   Metal  -[CAMetalLayer nextDrawable] (one drawable per presented frame)
//
// PARITY_FRAMES names the output file; without it nothing is recorded. Each line is
//   <G|M> <CLOCK_REALTIME ns> <CLOCK_UPTIME_RAW ns>
// REALTIME lines the frames up with screenshot file times; UPTIME_RAW gives the intervals.
#import <Foundation/Foundation.h>
#import <QuartzCore/CAMetalLayer.h>
#import <objc/runtime.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef struct SDL_Window SDL_Window;

static FILE *g_out;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static void (*g_realSwap)(SDL_Window *);
static unsigned g_pending;

static void record(char kind) {
  if (!g_out) return;
  struct timespec real, up;
  clock_gettime(CLOCK_REALTIME, &real);
  clock_gettime(CLOCK_UPTIME_RAW, &up);
  pthread_mutex_lock(&g_lock);
  fprintf(g_out, "%c %lld %lld\n", kind,
          (long long)real.tv_sec * 1000000000LL + real.tv_nsec,
          (long long)up.tv_sec * 1000000000LL + up.tv_nsec);
  // The launcher leaves through _exit, so flush as we go instead of relying on atexit.
  if (++g_pending >= 32) { g_pending = 0; fflush(g_out); }
  pthread_mutex_unlock(&g_lock);
}

__attribute__((visibility("default"))) void SDL_GL_SwapWindow(SDL_Window *window) {
  g_realSwap(window);
  record('G');
}

static id (*g_realNextDrawable)(id, SEL);
static id parity_nextDrawable(id self, SEL cmd) {
  id drawable = g_realNextDrawable(self, cmd);
  if (drawable) record('M');
  return drawable;
}

__attribute__((constructor)) static void parity_init(void) {
  void *real = dlopen("@loader_path/libSDL2-parityreal.dylib", RTLD_NOW | RTLD_LOCAL);
  if (real) g_realSwap = (void (*)(SDL_Window *))dlsym(real, "SDL_GL_SwapWindow");
  if (!g_realSwap) {
    fprintf(stderr, "[parity] cannot reach the real SDL2: %s\n", dlerror());
    abort();
  }
  const char *path = getenv("PARITY_FRAMES");
  if (!path || !*path) return;
  g_out = fopen(path, "w");
  if (!g_out) { perror("[parity] PARITY_FRAMES"); return; }
  setvbuf(g_out, NULL, _IOFBF, 1 << 16);
  Method m = class_getInstanceMethod([CAMetalLayer class], @selector(nextDrawable));
  if (m) g_realNextDrawable = (id (*)(id, SEL))method_setImplementation(m, (IMP)parity_nextDrawable);
}
