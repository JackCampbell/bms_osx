// Does a later render pass on the same visibility result buffer change the counts an earlier pass wrote?
#import <Metal/Metal.h>
#import <Foundation/Foundation.h>
static const char *src =
"#include <metal_stdlib>\n using namespace metal;\n"
"vertex float4 vs(uint v [[vertex_id]], constant float4 *p [[buffer(0)]]) { return p[v]; }\n"
"fragment float4 fs() { return float4(1); }\n";
int main(int argc, char **argv) { @autoreleasepool {
	id<MTLDevice> dev = MTLCreateSystemDefaultDevice();
	NSError *err = nil;
	id<MTLLibrary> lib = [dev newLibraryWithSource:@(src) options:nil error:&err];
	if (!lib) { NSLog(@"%@", err); return 1; }
	MTLRenderPipelineDescriptor *pd = [MTLRenderPipelineDescriptor new];
	pd.vertexFunction = [lib newFunctionWithName:@"vs"];
	pd.fragmentFunction = [lib newFunctionWithName:@"fs"];
	pd.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA8Unorm;
	pd.colorAttachments[0].writeMask = MTLColorWriteMaskNone;
	id<MTLRenderPipelineState> pso = [dev newRenderPipelineStateWithDescriptor:pd error:&err];
	MTLTextureDescriptor *td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:256 height:256 mipmapped:NO];
	td.usage = MTLTextureUsageRenderTarget; td.storageMode = MTLStorageModePrivate;
	id<MTLTexture> a = [dev newTextureWithDescriptor:td], b = [dev newTextureWithDescriptor:td];
	id<MTLBuffer> vis = [dev newBufferWithLength:8 * 4096 options:MTLResourceStorageModeShared];
	float quad[] = { -1,-1,0,1, 1,-1,0,1, -1,1,0,1, 1,1,0,1 };
	id<MTLCommandQueue> q = [dev newCommandQueue];
	// mode: which slots pass B counts into (A always uses slot 0, B uses slots 1..n)
	for (int scenario = 0; scenario < 4; scenario++) {
		memset(vis.contents, 0xAB, vis.length);
		id<MTLCommandBuffer> cb = [q commandBuffer];
		MTLRenderPassDescriptor *rp = [MTLRenderPassDescriptor renderPassDescriptor];
		rp.colorAttachments[0].texture = a; rp.colorAttachments[0].loadAction = MTLLoadActionClear; rp.colorAttachments[0].storeAction = MTLStoreActionStore;
		rp.visibilityResultBuffer = vis;
		id<MTLRenderCommandEncoder> e = [cb renderCommandEncoderWithDescriptor:rp];
		[e setRenderPipelineState:pso];
		[e setVertexBytes:quad length:sizeof(quad) atIndex:0];
		[e setVisibilityResultMode:MTLVisibilityResultModeCounting offset:0];
		[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
		[e setVisibilityResultMode:MTLVisibilityResultModeDisabled offset:0];
		[e endEncoding];
		MTLRenderPassDescriptor *rp2 = [MTLRenderPassDescriptor renderPassDescriptor];
		rp2.colorAttachments[0].texture = b; rp2.colorAttachments[0].loadAction = MTLLoadActionClear; rp2.colorAttachments[0].storeAction = MTLStoreActionStore;
		rp2.visibilityResultBuffer = vis;
		id<MTLRenderCommandEncoder> e2 = [cb renderCommandEncoderWithDescriptor:rp2];
		[e2 setRenderPipelineState:pso];
		[e2 setVertexBytes:quad length:sizeof(quad) atIndex:0];
		if (scenario == 1) { [e2 setVisibilityResultMode:MTLVisibilityResultModeCounting offset:8]; [e2 drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4]; }
		if (scenario == 2) { [e2 setVisibilityResultMode:MTLVisibilityResultModeCounting offset:8 * 100]; [e2 drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4]; }
		if (scenario == 3) { [e2 drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4]; }
		[e2 setVisibilityResultMode:MTLVisibilityResultModeDisabled offset:0];
		[e2 endEncoding];
		[cb commit]; [cb waitUntilCompleted];
		const uint64_t *c = (const uint64_t *)vis.contents;
		printf("scenario %d (B: %s): slot0 %llu slot1 %llu slot2 %llu slot99 %llu slot100 %llu slot101 %llu\n", scenario,
			scenario == 0 ? "no draw" : scenario == 1 ? "counts into slot 1" : scenario == 2 ? "counts into slot 100" : "draws, no counting",
			c[0], c[1], c[2], c[99], c[100], c[101]);
	}
	printf("device %s\n", dev.name.UTF8String);
}}
