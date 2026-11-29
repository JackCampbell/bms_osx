// Probe (lane bms-metal-vmode): what a fullscreen or borderless switch does to tometal's layer, without going
// fullscreen. An SDL Metal window like tometal's (SDL_WINDOW_METAL | ALLOW_HIGHDPI + SDL_Metal_CreateView) with a
// present thread like tometal's (nextDrawable, blit-sized clear, present on its own queue, never waiting on the main
// thread), while the main thread changes the window the way SDLMgr's fullscreen/borderless paths do: the window
// resized to the display's size (what desktop fullscreen does to the content view), the border removed and restored,
// and windowed sizes. Per step: how long the layer's drawableSize takes to follow, and the drawable sizes the present
// thread got. Run it only through the no-focus shim (invisible, no activation): DYLD_INSERT_LIBRARIES=libnofocus.dylib.
// usage: resizeprobe [rounds]
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <AppKit/AppKit.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_metal.h>
#include <atomic>
#include <mutex>
#include <set>
#include <thread>
#include <stdio.h>
#include <unistd.h>
#include <mach/mach_time.h>
static double now_ms() { static mach_timebase_info_data_t tb; if (!tb.denom) mach_timebase_info(&tb); return mach_absolute_time() * (double)tb.numer / tb.denom / 1e6; }

static std::atomic<bool> g_quit{false};
static std::atomic<int> g_presented{0}, g_nil{0}, g_mismatch{0};
static std::mutex g_sizesLock;
static std::set<std::pair<int, int>> g_sizes;

int main(int argc, char **argv) { @autoreleasepool {
  int rounds = argc > 1 ? atoi(argv[1]) : 5;
  SDL_Init(SDL_INIT_VIDEO);
  SDL_Window *w = SDL_CreateWindow("resizeprobe", 1700, 1050, 1280, 720, SDL_WINDOW_METAL | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_HIDDEN);
  SDL_MetalView v = SDL_Metal_CreateView(w);
  CAMetalLayer *layer = (__bridge CAMetalLayer *)SDL_Metal_GetLayer(v);
  id<MTLDevice> dev = MTLCreateSystemDefaultDevice();
  layer.device = dev; layer.pixelFormat = MTLPixelFormatBGRA8Unorm; layer.framebufferOnly = YES;
  layer.displaySyncEnabled = NO; layer.maximumDrawableCount = 3; layer.allowsNextDrawableTimeout = YES;
  SDL_ShowWindow(w);
  SDL_Rect bounds; SDL_GetDisplayBounds(SDL_GetWindowDisplayIndex(w), &bounds);
  printf("pid %d display %dx%d points, drawable %.0fx%.0f\n", getpid(), bounds.w, bounds.h, layer.drawableSize.width, layer.drawableSize.height);
  fflush(stdout);

  std::thread presenter([&] {
    id<MTLCommandQueue> q = [dev newCommandQueue];
    while (!g_quit) @autoreleasepool {
      CGSize asked = layer.drawableSize;
      id<CAMetalDrawable> d = [layer nextDrawable];
      if (!d) { g_nil++; continue; }
      id<MTLTexture> t = d.texture;
      if (t.width != (NSUInteger)asked.width || t.height != (NSUInteger)asked.height) g_mismatch++;   // resized in between
      { std::lock_guard<std::mutex> l(g_sizesLock); g_sizes.insert({(int)t.width, (int)t.height}); }
      MTLRenderPassDescriptor *rp = [MTLRenderPassDescriptor renderPassDescriptor];
      rp.colorAttachments[0].texture = t; rp.colorAttachments[0].loadAction = MTLLoadActionClear;
      rp.colorAttachments[0].clearColor = MTLClearColorMake(0.1, 0.2, 0.4, 1); rp.colorAttachments[0].storeAction = MTLStoreActionStore;
      id<MTLCommandBuffer> cb = [q commandBuffer];
      [[cb renderCommandEncoderWithDescriptor:rp] endEncoding];
      [cb presentDrawable:d]; [cb commit];
      g_presented++;
    }
  });

  auto pump = [](double ms) { double t = now_ms(); while (now_ms() - t < ms) { SDL_Event e; while (SDL_PollEvent(&e)) {} usleep(2000); } };
  auto step = [&](const char *what, int pw, int ph, bool bordered) {
    { std::lock_guard<std::mutex> l(g_sizesLock); g_sizes.clear(); }
    int before = g_presented;
    double t0 = now_ms();
    SDL_SetWindowBordered(w, bordered ? SDL_TRUE : SDL_FALSE);
    SDL_SetWindowSize(w, pw, ph);
    int dw = 0, dh = 0, ww = 0, wh = 0;
    double followed = -1;
    while (now_ms() - t0 < 1000) {
      SDL_Event e; while (SDL_PollEvent(&e)) {}
      SDL_Metal_GetDrawableSize(w, &dw, &dh);
      if (followed < 0 && (int)layer.drawableSize.width == dw && (int)layer.drawableSize.height == dh && dw > 0) followed = now_ms() - t0;
      usleep(2000);
    }
    SDL_GetWindowSize(w, &ww, &wh);
    std::string sizes;
    { std::lock_guard<std::mutex> l(g_sizesLock); for (auto &s : g_sizes) sizes += " " + std::to_string(s.first) + "x" + std::to_string(s.second); }
    printf("%-26s window %dx%d pts, pixels %dx%d, layer %.0fx%.0f (matched after %.1f ms), presents %d, drawable sizes:%s\n",
      what, ww, wh, dw, dh, layer.drawableSize.width, layer.drawableSize.height, followed, g_presented - before, sizes.c_str());
    fflush(stdout);
  };
  pump(500);
  for (int r = 0; r < rounds; r++) {
    step("display-sized (fullscreen)", bounds.w, bounds.h, true);
    step("display-sized borderless", bounds.w, bounds.h, false);
    step("borderless 1280x720", 1280, 720, false);
    step("windowed 1600x1000", 1600, 1000, true);
    step("windowed 800x600", 800, 600, true);
    step("windowed 1280x720", 1280, 720, true);
  }
  g_quit = true; presenter.join();
  printf("presented %d, nil drawables %d, drawables of a size other than the layer's when asked %d\n", (int)g_presented, (int)g_nil, (int)g_mismatch);
  SDL_Metal_DestroyView(v); SDL_DestroyWindow(w); SDL_Quit();
  return 0;
}}
