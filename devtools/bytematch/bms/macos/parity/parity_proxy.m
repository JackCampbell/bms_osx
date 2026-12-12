// Test-harness proxy. Built as a stand-in for libSDL2-2.0.0.dylib in the harness's private work stage only:
// it re-exports the real SDL2, records one timestamp per presented frame, and can stop the shader clock and
// pin the particle random seed.
//
//   GL     SDL_GL_SwapWindow (ToGL presents through it)
//   Metal  -[CAMetalLayer nextDrawable] (one drawable per presented frame)
//
// and one per frame Metal actually showed: S, from tometal_shown_hook (a drawable's presented handler). A
// frame Metal renders but drops never gets one, so frame times cannot hide dropped frames. GL hands every
// swap to the window server, so its G lines are its frames shown.
//
// PARITY_FRAMES names the output file; without it nothing is recorded. Each line is
//   <G|M|S> <CLOCK_REALTIME ns> <CLOCK_UPTIME_RAW ns>
// REALTIME lines the frames up with screenshot file times; UPTIME_RAW gives the intervals.
//
// PARITY_SHADER_TIME, in seconds, fixes IShaderDynamicAPI::CurrentTime. Shaders read the wall clock through
// it (foliage sway, scrolling scan lines, noise), so those keep moving in a paused game and differ between
// runs. Only the two vtable slots of that method in shaderapidx9 (or shaderapimetal under -metal) are
// redirected; the engine's own clocks and the shader API's internal timing are untouched.
//
// PARITY_PARTICLE_SEED, an integer, becomes the seed of every particle system that does not ask for one.
// CParticleCollection::Init computes it as (int)this + Plat_MSTime(), which no console setting reaches, so
// smoke, sparks and trails never repeat. The proxy redirects client.dylib's Plat_MSTime import; only the
// one call inside Init (recognised by its return address, with "this" in x19) gets a different answer,
// seed - (int)this. Every other caller reaches the real function.
//
// PARITY_NO_SHAKE makes CViewEffects::ApplyShake do nothing (its vtable slot in client.dylib): screen shake
// offsets the camera by random amounts, so two runs never see an explosion from the same place.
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
// tometal (the -metal renderer) calls tometal_frame_hook once per IDirect3DDevice9::Present. With vsync off it
// drops a present instead of waiting when drawables are queued, so nextDrawable undercounts frames; once the
// hook has been called, frames are counted from it instead.
static int g_tometalHook;
__attribute__((visibility("default"))) void tometal_frame_hook(void) {
  g_tometalHook = 1;
  record('M');
}

// tometal calls this from each drawable's presented handler (any thread): a frame that reached the display.
__attribute__((visibility("default"))) void tometal_shown_hook(double presented_time) {
  (void)presented_time;
  record('S');
}

static id parity_nextDrawable(id self, SEL cmd) {
  id drawable = g_realNextDrawable(self, cmd);
  if (drawable && !g_tometalHook) record('M');
  return drawable;
}

// ---------------------------------------------------------------- Mach-O helpers

struct image {
  const struct mach_header_64 *header;
  intptr_t slide;
  const struct nlist_64 *symbols;
  uint32_t nsyms;
  const char *strings;
  const struct segment_command_64 *data[8];
  int ndata;
};

// Fills `out` if the image's file name is `leaf`.
static int open_image(const struct mach_header *header, intptr_t slide, const char *leaf, struct image *out) {
  Dl_info info;
  if (!dladdr(header, &info) || !info.dli_fname) return 0;
  const char *slash = strrchr(info.dli_fname, '/');
  if (!slash || strcmp(slash + 1, leaf) != 0) return 0;

  const struct mach_header_64 *mh = (const struct mach_header_64 *)header;
  const struct load_command *cmd = (const struct load_command *)(mh + 1);
  const struct symtab_command *symtab = NULL;
  const struct segment_command_64 *linkedit = NULL;
  memset(out, 0, sizeof(*out));
  out->header = mh;
  out->slide = slide;
  for (uint32_t i = 0; i < mh->ncmds; ++i, cmd = (const struct load_command *)((const char *)cmd + cmd->cmdsize)) {
    if (cmd->cmd == LC_SYMTAB) symtab = (const struct symtab_command *)cmd;
    if (cmd->cmd == LC_SEGMENT_64) {
      const struct segment_command_64 *seg = (const struct segment_command_64 *)cmd;
      if (strcmp(seg->segname, SEG_LINKEDIT) == 0) linkedit = seg;
      else if (strncmp(seg->segname, "__DATA", 6) == 0 && out->ndata < 8) out->data[out->ndata++] = seg;
    }
  }
  if (!symtab || !linkedit) return 0;
  const char *base = (const char *)(slide + linkedit->vmaddr - linkedit->fileoff);
  out->symbols = (const struct nlist_64 *)(base + symtab->symoff);
  out->nsyms = symtab->nsyms;
  out->strings = base + symtab->stroff;
  return 1;
}

// Replace every data pointer equal to `from` (non-zero) with `to`; returns the number of slots changed.
static int redirect(const struct image *im, uintptr_t from, uintptr_t to) {
  int changed = 0;
  for (int s = 0; from && s < im->ndata; ++s) {
    uintptr_t *slot = (uintptr_t *)(im->data[s]->vmaddr + im->slide);
    uintptr_t *end = slot + im->data[s]->vmsize / sizeof(uintptr_t);
    for (; slot < end; ++slot) {
      if (*slot != from) continue;
      vm_address_t page = (vm_address_t)slot & ~(vm_address_t)(vm_page_size - 1);
      if (vm_protect(mach_task_self(), page, vm_page_size, false, VM_PROT_READ | VM_PROT_WRITE | VM_PROT_COPY)) continue;
      *slot = to;
      ++changed;
    }
  }
  return changed;
}

// ---------------------------------------------------------------- shader clock

static double g_shaderTime;
static int g_fixShaderTime;
static double parity_currentTime(const void *self) { return g_shaderTime; }

// Redirect every data slot that points at CShaderAPIDx8::CurrentTime (the method and its thunk).
static void patch_shader_clock(const struct image *im) {
  uintptr_t targets[2] = {0, 0};
  for (uint32_t i = 0; i < im->nsyms; ++i) {
    if ((im->symbols[i].n_type & N_TYPE) != N_SECT) continue;
    const char *name = im->strings + im->symbols[i].n_un.n_strx;
    if (strcmp(name, "__ZNK13CShaderAPIDx811CurrentTimeEv") == 0) targets[0] = im->symbols[i].n_value + im->slide;
    else if (strncmp(name, "__ZThn", 6) == 0 && strstr(name, "_NK13CShaderAPIDx811CurrentTimeEv"))
      targets[1] = im->symbols[i].n_value + im->slide;
  }
  int patched = redirect(im, targets[0], (uintptr_t)&parity_currentTime) +
                redirect(im, targets[1], (uintptr_t)&parity_currentTime);
  fprintf(stderr, "[parity] shader clock fixed at %g s: %d vtable slots\n", g_shaderTime, patched);
}

// ---------------------------------------------------------------- particle seed

__attribute__((used, visibility("hidden"))) uintptr_t parity_seed_site;     // return address inside Init
__attribute__((used, visibility("hidden"))) uint32_t (*parity_real_mstime)(void);
__attribute__((used, visibility("hidden"))) uint32_t parity_seed;

#if defined(__arm64__)
__attribute__((naked)) static uint32_t parity_mstime(void) {
  __asm__("adrp x8, _parity_seed_site@PAGE\n"
          "ldr  x8, [x8, _parity_seed_site@PAGEOFF]\n"
          "cmp  x30, x8\n"
          "b.ne 1f\n"
          "adrp x8, _parity_seed@PAGE\n"
          "ldr  w0, [x8, _parity_seed@PAGEOFF]\n"
          "sub  w0, w0, w19\n"          // Init adds this to (int)this, which it keeps in x19
          "ret\n"
          "1:\n"
          "adrp x8, _parity_real_mstime@PAGE\n"
          "ldr  x8, [x8, _parity_real_mstime@PAGEOFF]\n"
          "br   x8\n");
}

static void patch_particle_seed(const struct image *im) {
  const uint32_t *code = NULL;
  for (uint32_t i = 0; i < im->nsyms; ++i) {
    if ((im->symbols[i].n_type & N_TYPE) != N_SECT) continue;
    if (strcmp(im->strings + im->symbols[i].n_un.n_strx,
               "__ZN19CParticleCollection4InitEP25CParticleSystemDefinitionfi") == 0)
      code = (const uint32_t *)(im->symbols[i].n_value + im->slide);
  }
  // The call is the only one in Init between "str w19, [x19, #seed]" and "ldr wN, [x19, #seed]".
  int sites = 0;
  for (int i = 1; code && i < 600; ++i) {
    uint32_t before = code[i - 1], call = code[i], after = code[i + 1];
    int storesThis = (before & 0xFFC003FF) == (0xB9000000 | (19 << 5) | 19);
    int isCall = (call & 0xFC000000) == 0x94000000;
    int loadsSeed = (after & 0xFFC003E0) == (0xB9400000 | (19 << 5)) && ((after ^ before) & 0x003FFC00) == 0;
    if (storesThis && isCall && loadsSeed) {
      parity_seed_site = (uintptr_t)&code[i + 1];
      ++sites;
    }
  }
  parity_real_mstime = (uint32_t (*)(void))dlsym(RTLD_DEFAULT, "Plat_MSTime");
  int patched = 0;
  if (sites == 1 && parity_real_mstime)
    patched = redirect(im, (uintptr_t)parity_real_mstime, (uintptr_t)&parity_mstime);
  fprintf(stderr, "[parity] particle seed %u: %d call site, %d imports redirected\n", parity_seed,
          patched ? sites : 0, patched);
}
#else
static void patch_particle_seed(const struct image *im) {
  fprintf(stderr, "[parity] particle seed: only implemented for arm64\n");
}
#endif

// ---------------------------------------------------------------- screen shake

static void parity_applyShake(void *self, void *origin, void *angles, float factor) {}

static void patch_shake(const struct image *im) {
  uintptr_t target = 0;
  for (uint32_t i = 0; i < im->nsyms; ++i) {
    if ((im->symbols[i].n_type & N_TYPE) != N_SECT) continue;
    if (strcmp(im->strings + im->symbols[i].n_un.n_strx, "__ZN12CViewEffects10ApplyShakeER6VectorR6QAnglef") == 0)
      target = im->symbols[i].n_value + im->slide;
  }
  fprintf(stderr, "[parity] screen shake off: %d vtable slots\n", redirect(im, target, (uintptr_t)&parity_applyShake));
}

static int g_fixSeed;
static int g_noShake;

static void on_image(const struct mach_header *header, intptr_t slide) {
  struct image im;
  // shaderapimetal (-metal) is the same CShaderAPIDx8 sources built over tometal: same symbols, same slots.
  if (g_fixShaderTime && (open_image(header, slide, "shaderapidx9.dylib", &im) ||
                          open_image(header, slide, "shaderapimetal.dylib", &im))) patch_shader_clock(&im);
  if ((g_fixSeed || g_noShake) && open_image(header, slide, "client.dylib", &im)) {
    if (g_fixSeed) patch_particle_seed(&im);
    if (g_noShake) patch_shake(&im);
  }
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
    g_fixShaderTime = 1;
  }
  const char *seed = getenv("PARITY_PARTICLE_SEED");
  if (seed && *seed) {
    parity_seed = (uint32_t)strtoul(seed, NULL, 0);
    g_fixSeed = 1;
  }
  const char *noShake = getenv("PARITY_NO_SHAKE");
  g_noShake = noShake && *noShake && strcmp(noShake, "0") != 0;
  if (g_fixShaderTime || g_fixSeed || g_noShake) _dyld_register_func_for_add_image(on_image);
  const char *path = getenv("PARITY_FRAMES");
  if (!path || !*path) return;
  g_out = fopen(path, "w");
  if (!g_out) { perror("[parity] PARITY_FRAMES"); return; }
  setvbuf(g_out, NULL, _IOFBF, 1 << 16);
  Method m = class_getInstanceMethod([CAMetalLayer class], @selector(nextDrawable));
  if (m) g_realNextDrawable = (id (*)(id, SEL))method_setImplementation(m, (IMP)parity_nextDrawable);
}
