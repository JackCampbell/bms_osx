// Probe: an SDL Metal window like tometal's (SDL_WINDOW_METAL + SDL_Metal_CreateView), presenting
// frames through CAMetalLayer, to check the no-focus shim keeps it invisible and that nextDrawable
// does not stall while the window is hidden by the shim. Prints per-frame acquire times.
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <AppKit/AppKit.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_metal.h>
#include <stdio.h>
#include <unistd.h>
#include <mach/mach_time.h>
static double now_ms() { static mach_timebase_info_data_t tb; if (!tb.denom) mach_timebase_info(&tb); return mach_absolute_time() * (double)tb.numer / tb.denom / 1e6; }
int main(int argc, char **argv) { @autoreleasepool {
  int frames = argc > 1 ? atoi(argv[1]) : 300;
  SDL_Init(SDL_INIT_VIDEO);
  SDL_Window *w = SDL_CreateWindow("metalprobe", 1700, 1050, 640, 360, SDL_WINDOW_METAL | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_HIDDEN);
  SDL_MetalView v = SDL_Metal_CreateView(w);
  CAMetalLayer *layer = (__bridge CAMetalLayer *)SDL_Metal_GetLayer(v);
  id<MTLDevice> dev = MTLCreateSystemDefaultDevice();
  layer.device = dev; layer.pixelFormat = MTLPixelFormatBGRA8Unorm; layer.displaySyncEnabled = NO; layer.maximumDrawableCount = 3;
  id<MTLCommandQueue> q = [dev newCommandQueue];
  SDL_ShowWindow(w);
  printf("pid %d drawable %.0fx%.0f\n", getpid(), layer.drawableSize.width, layer.drawableSize.height); fflush(stdout);
  double worst = 0, total = 0; int nil_count = 0;
  for (int i = 0; i < frames; i++) {
    SDL_Event e; while (SDL_PollEvent(&e)) {}
    double t0 = now_ms();
    id<CAMetalDrawable> d = [layer nextDrawable];
    double dt = now_ms() - t0; total += dt; if (dt > worst) worst = dt;
    if (!d) { nil_count++; continue; }
    MTLRenderPassDescriptor *rp = [MTLRenderPassDescriptor renderPassDescriptor];
    rp.colorAttachments[0].texture = d.texture; rp.colorAttachments[0].loadAction = MTLLoadActionClear;
    rp.colorAttachments[0].clearColor = MTLClearColorMake((i % 60) / 60.0, 0.2, 0.4, 1); rp.colorAttachments[0].storeAction = MTLStoreActionStore;
    id<MTLCommandBuffer> cb = [q commandBuffer];
    [[cb renderCommandEncoderWithDescriptor:rp] endEncoding];
    [cb presentDrawable:d]; [cb commit];
    if (i == frames / 2) { printf("half: pid %d window alpha %.2f\n", getpid(), [[NSApp windows].firstObject alphaValue]); fflush(stdout); }
    usleep(8000);
  }
  printf("frames %d nextDrawable avg %.2f ms worst %.2f ms nil %d\n", frames, total / frames, worst, nil_count);
  SDL_Metal_DestroyView(v); SDL_DestroyWindow(w); SDL_Quit();
} return 0; }
