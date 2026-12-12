// Rules of visibility-result clobbering between render passes sharing one buffer.
#import <Metal/Metal.h>
#import <Foundation/Foundation.h>
static const char *src =
"#include <metal_stdlib>\n using namespace metal;\n"
"vertex float4 vs(uint v [[vertex_id]], constant float4 *p [[buffer(0)]]) { return p[v]; }\n"
"fragment float4 fs() { return float4(1); }\n";
static id<MTLDevice> dev; static id<MTLRenderPipelineState> pso; static id<MTLTexture> tex; static id<MTLCommandQueue> q;
static float quad[] = { -1,-1,0,1, 1,-1,0,1, -1,1,0,1, 1,1,0,1 };
// a pass that counts one draw into each listed slot
static int g_disableMode; // 0: Disabled offset 0, 1: Disabled at the last counting offset, 2: no Disabled call
static void pass(id<MTLCommandBuffer> cb, id<MTLBuffer> vis, const int *slots, int n) {
	MTLRenderPassDescriptor *rp = [MTLRenderPassDescriptor renderPassDescriptor];
	rp.colorAttachments[0].texture = tex; rp.colorAttachments[0].loadAction = MTLLoadActionClear; rp.colorAttachments[0].storeAction = MTLStoreActionStore;
	rp.visibilityResultBuffer = vis;
	id<MTLRenderCommandEncoder> e = [cb renderCommandEncoderWithDescriptor:rp];
	[e setRenderPipelineState:pso]; [e setVertexBytes:quad length:sizeof(quad) atIndex:0];
	for (int i = 0; i < n; i++) { [e setVisibilityResultMode:MTLVisibilityResultModeCounting offset:slots[i] * 8]; [e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4]; }
	if (g_disableMode == 0) [e setVisibilityResultMode:MTLVisibilityResultModeDisabled offset:0];
	if (g_disableMode == 1 && n) [e setVisibilityResultMode:MTLVisibilityResultModeDisabled offset:slots[n-1] * 8];
	[e endEncoding];
}
static void run(const char *name, const int *a, int na, const int *b, int nb, bool split, const int *show, int ns) {
	id<MTLBuffer> vis = [dev newBufferWithLength:8 * 4096 options:MTLResourceStorageModeShared];
	memset(vis.contents, 0xAB, vis.length);
	id<MTLCommandBuffer> cb = [q commandBuffer];
	pass(cb, vis, a, na);
	if (split) { [cb commit]; [cb waitUntilCompleted]; cb = [q commandBuffer]; }
	pass(cb, vis, b, nb);
	[cb commit]; [cb waitUntilCompleted];
	const uint64_t *c = (const uint64_t *)vis.contents;
	printf("%-48s", name);
	for (int i = 0; i < ns; i++) printf(" s%d=%s", show[i], c[show[i]] == 0xABABABABABABABABull ? "untouched" : [[NSString stringWithFormat:@"%llu", c[show[i]]] UTF8String]);
	printf("\n");
}
int main() { @autoreleasepool {
	dev = MTLCreateSystemDefaultDevice(); NSError *err;
	id<MTLLibrary> lib = [dev newLibraryWithSource:@(src) options:nil error:&err];
	MTLRenderPipelineDescriptor *pd = [MTLRenderPipelineDescriptor new];
	pd.vertexFunction = [lib newFunctionWithName:@"vs"]; pd.fragmentFunction = [lib newFunctionWithName:@"fs"];
	pd.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA8Unorm; pd.colorAttachments[0].writeMask = MTLColorWriteMaskNone;
	pso = [dev newRenderPipelineStateWithDescriptor:pd error:&err];
	MTLTextureDescriptor *td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:64 height:64 mipmapped:NO];
	td.usage = MTLTextureUsageRenderTarget; td.storageMode = MTLStorageModePrivate; tex = [dev newTextureWithDescriptor:td];
	q = [dev newCommandQueue];
	for (g_disableMode = 0; g_disableMode < 3; g_disableMode++) {
	printf("--- disable mode %d (%s)\n", g_disableMode, g_disableMode == 0 ? "Disabled offset:0" : g_disableMode == 1 ? "Disabled offset:last" : "never Disabled");
	int s0[] = {0}, s5[] = {5}, s100[] = {100}, s3[] = {3}, s05[] = {0, 5}, s012[] = {0,1,2}, s34[] = {3,4}, s7[] = {7}, s200[]={200};
	int show[] = {0, 1, 2, 3, 4, 5, 7, 100, 200};
	run("A{0} B{100} same cb", s0, 1, s100, 1, false, show, 9);
	run("A{5} B{100} same cb", s5, 1, s100, 1, false, show, 9);
	run("A{5} B{3} same cb", s5, 1, s3, 1, false, show, 9);
	run("A{0,5} B{100} same cb", s05, 2, s100, 1, false, show, 9);
	run("A{0,1,2} B{3,4} same cb", s012, 3, s34, 2, false, show, 9);
	run("A{100} B{0} same cb", s100, 1, s0, 1, false, show, 9);
	run("A{5} B{7} same cb", s5, 1, s7, 1, false, show, 9);
	run("A{5} B{200} same cb", s5, 1, s200, 1, false, show, 9);
	run("A{0} B{100} separate cbs (A done first)", s0, 1, s100, 1, true, show, 9);
	run("A{5} B{100} separate cbs (A done first)", s5, 1, s100, 1, true, show, 9);
	int s4[]={4}; run("A{0,1,2} B{4} same cb", s012, 3, s4, 1, false, show, 9);
	}
	printf("device %s\n", dev.name.UTF8String);
}}
