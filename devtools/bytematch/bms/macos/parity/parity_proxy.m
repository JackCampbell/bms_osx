// Test-harness proxy. Built as a stand-in for libSDL2-2.0.0.dylib in the harness's private work stage only:
// it re-exports the real SDL2, records one timestamp per presented frame and can stop the shader clock.
//
//   GL     SDL_GL_SwapWindow (ToGL presents through it)
//   Metal  -[CAMetalLayer nextDrawable] (one drawable per presented frame)
//
// PARITY_FRAMES names the output file; without it nothing is recorded. Each line is
//   <G|M> <CLOCK_REALTIME ns> <CLOCK_UPTIME_RAW ns>
// REALTIME lines the frames up with screenshot file times; UPTIME_RAW gives the intervals.
//
// PARITY_SHADER_TIME, in seconds, fixes IShaderDynamicAPI::CurrentTime. Shaders read the wall clock through
// it (foliage sway, scrolling scan lines, noise), so those keep moving in a paused game and differ between
// runs. Only the two vtable slots of that method in shaderapidx9 are redirected; the engine's own clocks and
// shaderapidx9's internal timing are untouched.
#import <Foundation/Foundation.h>
#import <QuartzCore/CAMetalLayer.h>
#import <objc/runtime.h>
#include <dlfcn.h>
#include <mach-o/dyld.h>
#include <mach-o/loader.h>
#include <mach-o/nlist.h>
#include <mach/mach.h>
#include <string.h>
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

static double g_shaderTime;
static double parity_currentTime(const void *self) { return g_shaderTime; }

// Redirect every data slot that points at CShaderAPIDx8::CurrentTime (the method and its thunk).
static void patch_shader_clock(const struct mach_header *header, intptr_t slide) {
  Dl_info info;
  if (!dladdr(header, &info) || !info.dli_fname) return;
  const char *leaf = strrchr(info.dli_fname, '/');
  if (!leaf || strcmp(leaf + 1, "shaderapidx9.dylib") != 0) return;

  const struct mach_header_64 *mh = (const struct mach_header_64 *)header;
  const struct load_command *cmd = (const struct load_command *)(mh + 1);
  const struct symtab_command *symtab = NULL;
  const struct segment_command_64 *linkedit = NULL, *data[8];
  int ndata = 0;
  for (uint32_t i = 0; i < mh->ncmds; ++i, cmd = (const struct load_command *)((const char *)cmd + cmd->cmdsize)) {
    if (cmd->cmd == LC_SYMTAB) symtab = (const struct symtab_command *)cmd;
    if (cmd->cmd == LC_SEGMENT_64) {
      const struct segment_command_64 *seg = (const struct segment_command_64 *)cmd;
      if (strcmp(seg->segname, SEG_LINKEDIT) == 0) linkedit = seg;
      else if (strncmp(seg->segname, "__DATA", 6) == 0 && ndata < 8) data[ndata++] = seg;
    }
  }
  if (!symtab || !linkedit) return;

  const char *base = (const char *)(slide + linkedit->vmaddr - linkedit->fileoff);
  const struct nlist_64 *symbols = (const struct nlist_64 *)(base + symtab->symoff);
  const char *strings = base + symtab->stroff;
  uintptr_t targets[2] = {0, 0};
  for (uint32_t i = 0; i < symtab->nsyms; ++i) {
    if ((symbols[i].n_type & N_TYPE) != N_SECT) continue;
    const char *name = strings + symbols[i].n_un.n_strx;
    if (strcmp(name, "__ZNK13CShaderAPIDx811CurrentTimeEv") == 0) targets[0] = symbols[i].n_value + slide;
    else if (strncmp(name, "__ZThn", 6) == 0 && strstr(name, "_NK13CShaderAPIDx811CurrentTimeEv"))
      targets[1] = symbols[i].n_value + slide;
  }

  int patched = 0;
  for (int s = 0; s < ndata; ++s) {
    uintptr_t *slot = (uintptr_t *)(data[s]->vmaddr + slide);
    uintptr_t *end = slot + data[s]->vmsize / sizeof(uintptr_t);
    for (; slot < end; ++slot) {
      if (!*slot || (*slot != targets[0] && *slot != targets[1])) continue;
      vm_address_t page = (vm_address_t)slot & ~(vm_address_t)(vm_page_size - 1);
      if (vm_protect(mach_task_self(), page, vm_page_size, false, VM_PROT_READ | VM_PROT_WRITE | VM_PROT_COPY)) continue;
      *slot = (uintptr_t)&parity_currentTime;
      ++patched;
    }
  }
  fprintf(stderr, "[parity] shader clock fixed at %g s: %d vtable slots\n", g_shaderTime, patched);
}

__attribute__((constructor)) static void parity_init(void) {
  void *real = dlopen("@loader_path/libSDL2-parityreal.dylib", RTLD_NOW | RTLD_LOCAL);
  if (real) g_realSwap = (void (*)(SDL_Window *))dlsym(real, "SDL_GL_SwapWindow");
  if (!g_realSwap) {
    fprintf(stderr, "[parity] cannot reach the real SDL2: %s\n", dlerror());
    abort();
  }
  const char *shaderTime = getenv("PARITY_SHADER_TIME");
  if (shaderTime && *shaderTime) {
    g_shaderTime = atof(shaderTime);
    _dyld_register_func_for_add_image(patch_shader_clock);
  }
  const char *path = getenv("PARITY_FRAMES");
  if (!path || !*path) return;
  g_out = fopen(path, "w");
  if (!g_out) { perror("[parity] PARITY_FRAMES"); return; }
  setvbuf(g_out, NULL, _IOFBF, 1 << 16);
  Method m = class_getInstanceMethod([CAMetalLayer class], @selector(nextDrawable));
  if (m) g_realNextDrawable = (id (*)(id, SEL))method_setImplementation(m, (IMP)parity_nextDrawable);
}
