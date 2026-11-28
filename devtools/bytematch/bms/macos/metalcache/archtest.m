// Lane bms-r11-metalcache control: an MTLBinaryArchive of MSL-source pipelines serialises on this GPU/OS.
// clang -fobjc-arc -o archtest archtest.m -framework Metal -framework Foundation; ./archtest <out.metallib>

#import <Metal/Metal.h>
int main(int argc, char **argv) {
  @autoreleasepool {
    id<MTLDevice> d = MTLCreateSystemDefaultDevice();
    NSError *e = nil;
    id<MTLLibrary> lib = [d newLibraryWithSource:@"#include <metal_stdlib>\nusing namespace metal;\nkernel void k(device float *a [[buffer(0)]], uint i [[thread_position_in_grid]]) { a[i] = a[i] * 2.0f + 1.0f; }\nvertex float4 v(uint i [[vertex_id]]) { return float4(i, 0, 0, 1); }\nfragment float4 f() { return float4(1, 0, 0, 1); }" options:nil error:&e];
    MTLBinaryArchiveDescriptor *ad = [MTLBinaryArchiveDescriptor new];
    id<MTLBinaryArchive> ar = [d newBinaryArchiveWithDescriptor:ad error:&e];
    MTLComputePipelineDescriptor *cd = [MTLComputePipelineDescriptor new];
    cd.computeFunction = [lib newFunctionWithName:@"k"];
    printf("add compute %d\n", [ar addComputePipelineFunctionsWithDescriptor:cd error:&e]);
    MTLRenderPipelineDescriptor *rd = [MTLRenderPipelineDescriptor new];
    rd.vertexFunction = [lib newFunctionWithName:@"v"]; rd.fragmentFunction = [lib newFunctionWithName:@"f"];
    rd.colorAttachments[0].pixelFormat = MTLPixelFormatBGRA8Unorm;
    printf("add render %d %s\n", [ar addRenderPipelineFunctionsWithDescriptor:rd error:&e], e ? e.description.UTF8String : "");
    e = nil;
    BOOL ok = [ar serializeToURL:[NSURL fileURLWithPath:[NSString stringWithUTF8String:argv[1]]] error:&e];
    printf("serialize %d %s\n", ok, e ? e.description.UTF8String : "");
  }
}
