// Lane bms-r11-metalcache: a diagnostic DYLD_INSERT_LIBRARIES dylib that logs the public Metal calls Apple's
// OpenGL-on-Metal renderer makes in this process, and (MTLSPY_ARCHIVE) a prototype MTLBinaryArchive cache.
// Mac test runs only; nothing in the game links it.
//
// Logging (stderr, one line per call, "MTLSPY <kind> t=<Plat_FloatTime or CLOCK_MONOTONIC s> ms=<call time>
// tid=<thread id> ..."):
//   lib-src / lib-data / lib-url / lib-other  MTLDevice library creation, with the input's size, FNV-1a hash and
//                                             magic (MSL text, 'MTLB' metallib, LLVM bitcode)
//   fn                                        MTLLibrary newFunction*: name, constants
//   rps / rps-async                           newRenderPipelineState*: vertex/fragment function names, colour
//                                             formats, blend state, depth/stencil formats, vertex descriptor
//                                             hash, archives attached, the call time
//   cps                                       compute pipelines
// MTLSPY_DUMP=<dir>: write the first 64 library inputs there (lib-<hash>.<ext>).
// MTLSPY_QUIET=1: no per-call lines, only the summary at exit.
// MTLSPY_PROPS=1: also every scalar descriptor property per render pipeline call (see log_props).
//
// Binary archive prototype, MTLSPY_ARCHIVE=<path>:
//   at the first pipeline call, load <path> as an MTLBinaryArchive if it exists (else create an empty one);
//   every render pipeline descriptor gets it in binaryArchives (so the AGX backend can find the compiled
//   variants there instead of compiling); MTLSPY_ARCHIVE_RECORD=1 also adds each descriptor to a second,
//   recording archive (addRenderPipelineFunctionsWithDescriptor) that is serialised to <path> at exit.
//   MTLSPY_ARCHIVE_FAIL=1 sets MTLPipelineOptionFailOnBinaryArchiveMiss, to count misses (the call then fails,
//   so only for diagnostics: the result is retried without the flag).
// Build: clang -O2 -fno-objc-arc -dynamiclib -o libmtlspy.dylib mtlspy.m -framework Metal -framework Foundation
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <dlfcn.h>
#include <mach/mach_time.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <time.h>

static double (*plat_time)(void);
static mach_timebase_info_data_t timebase;
static int quiet;
static const char *dump_dir;
static atomic_int dumped;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static id<MTLBinaryArchive> lookup_archive, record_archive;
static NSString *archive_path;
static int archive_fail;
static atomic_int archive_ready;

static struct {
	long calls, slow;
	double ms, worst;
} totals[8];
enum { T_LIB, T_FN, T_RPS, T_RPS_ASYNC, T_CPS, T_ADD, T_MISS, T_COUNT };
static const char *total_names[T_COUNT] = { "library", "function", "render-pipeline", "render-pipeline-async",
	"compute-pipeline", "archive-add", "archive-miss" };

static double stamp(void)
{
	if (!plat_time)
		plat_time = (double (*)(void))dlsym(RTLD_DEFAULT, "Plat_FloatTime");
	if (plat_time)
		return plat_time();
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec + t.tv_nsec / 1e9;
}

static double ms_since(uint64_t start)
{
	return (mach_absolute_time() - start) * (double)timebase.numer / timebase.denom / 1e6;
}

static void count(int kind, double ms)
{
	pthread_mutex_lock(&lock);
	totals[kind].calls++;
	totals[kind].ms += ms;
	if (ms > totals[kind].worst)
		totals[kind].worst = ms;
	if (ms >= 5)
		totals[kind].slow++;
	pthread_mutex_unlock(&lock);
}

static uint64_t fnv(const void *data, size_t size)
{
	const unsigned char *p = data;
	uint64_t h = 1469598103934665603ull;
	for (size_t i = 0; i < size; i++)
		h = (h ^ p[i]) * 1099511628211ull;
	return h;
}

static unsigned long long tid(void)
{
	uint64_t t;
	pthread_threadid_np(NULL, &t);
	return t;
}

static const char *thread_name(void)
{
	static __thread char name[64];
	pthread_getname_np(pthread_self(), name, sizeof name);
	for (char *c = name; *c; c++)
		if (*c == ' ')
			*c = '_';
	return name[0] ? name : "-";
}

static void dump(const void *bytes, size_t size, uint64_t hash, const char *ext)
{
	if (!dump_dir || atomic_fetch_add(&dumped, 1) >= 64)
		return;
	char path[1024];
	snprintf(path, sizeof path, "%s/lib-%016llx.%s", dump_dir, (unsigned long long)hash, ext);
	FILE *f = fopen(path, "wb");
	if (f) {
		fwrite(bytes, 1, size, f);
		fclose(f);
	}
}

static const char *magic(const unsigned char *p, size_t size)
{
	if (size >= 4 && !memcmp(p, "MTLB", 4))
		return "metallib";
	if (size >= 4 && p[0] == 'B' && p[1] == 'C' && p[2] == 0xC0 && p[3] == 0xDE)
		return "llvm-bitcode";
	if (size >= 4 && p[0] == 0xDE && p[1] == 0xC0 && p[2] == 0x17 && p[3] == 0x0B)
		return "llvm-bitcode-wrapper";
	return "other";
}

// Library hash and function name, remembered so pipeline lines can name the GL program's functions.
static const void *k_hash = &k_hash;
static char k_size;
static void tag(id object, uint64_t hash)
{
	if (object)
		objc_setAssociatedObject(object, k_hash, [NSNumber numberWithUnsignedLongLong:hash],
		                         OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
static uint64_t tagged(id object)
{
	NSNumber *n = object ? objc_getAssociatedObject(object, k_hash) : nil;
	return n ? n.unsignedLongLongValue : 0;
}

static void describe_function(char *out, size_t cap, id<MTLFunction> f)
{
	if (!f) {
		snprintf(out, cap, "-");
		return;
	}
	// Apple's GL renderer makes _MTLFunctionInternal objects straight from the AIR bitcode its GLSL front end
	// produced (no MTLLibrary call); hash that bitcode so a pipeline line names the GL stage it came from.
	uint64_t hash = tagged(f);
	size_t size = 0;
	if (!hash && [(id)f respondsToSelector:@selector(bitcodeData)]) {
		dispatch_data_t code = ((dispatch_data_t (*)(id, SEL))objc_msgSend)((id)f, @selector(bitcodeData));
		if (code) {
			const void *bytes = NULL;
			dispatch_data_t flat = dispatch_data_create_map(code, &bytes, &size);
			hash = fnv(bytes, size);
			dump(bytes, size, hash, "air.bc");
			dispatch_release(flat);
			tag(f, hash);
			objc_setAssociatedObject(f, &k_size, [NSNumber numberWithUnsignedLong:size], OBJC_ASSOCIATION_RETAIN_NONATOMIC);
		}
	}
	NSNumber *n = objc_getAssociatedObject(f, &k_size);
	snprintf(out, cap, "%s@%016llx/%lu", f.name.UTF8String ?: "?", (unsigned long long)hash, n ? n.unsignedLongValue : 0ul);
}

static uint64_t vertex_descriptor_hash(MTLVertexDescriptor *vd)
{
	if (!vd)
		return 0;
	uint64_t h = 1469598103934665603ull;
	for (int i = 0; i < 31; i++) {
		MTLVertexAttributeDescriptor *a = vd.attributes[i];
		uint64_t v[3] = { a.format, a.offset, a.bufferIndex };
		if (a.format != MTLVertexFormatInvalid)
			h = (h ^ fnv(v, sizeof v)) * 1099511628211ull ^ i;
	}
	for (int i = 0; i < 31; i++) {
		MTLVertexBufferLayoutDescriptor *l = vd.layouts[i];
		uint64_t v[3] = { l.stride, l.stepFunction, l.stepRate };
		if (l.stride)
			h = (h ^ fnv(v, sizeof v)) * 1099511628211ull ^ (i << 8);
	}
	return h;
}

static void describe_rps(char *out, size_t cap, MTLRenderPipelineDescriptor *d)
{
	char vs[160], fs[160];
	describe_function(vs, sizeof vs, d.vertexFunction);
	describe_function(fs, sizeof fs, d.fragmentFunction);
	size_t len = snprintf(out, cap, "vs=%s fs=%s", vs, fs);
	for (int i = 0; i < 8 && len < cap; i++) {
		MTLRenderPipelineColorAttachmentDescriptor *c = d.colorAttachments[i];
		if (c.pixelFormat == MTLPixelFormatInvalid)
			continue;
		len += snprintf(out + len, cap - len, " c%d=%lu", i, (unsigned long)c.pixelFormat);
		if (c.blendingEnabled)
			len += snprintf(out + len, cap - len, "/b%lu.%lu.%lu.%lu.%lu.%lu", (unsigned long)c.sourceRGBBlendFactor,
			                (unsigned long)c.destinationRGBBlendFactor, (unsigned long)c.rgbBlendOperation,
			                (unsigned long)c.sourceAlphaBlendFactor, (unsigned long)c.destinationAlphaBlendFactor,
			                (unsigned long)c.alphaBlendOperation);
		if (c.writeMask != MTLColorWriteMaskAll)
			len += snprintf(out + len, cap - len, "/m%lu", (unsigned long)c.writeMask);
	}
	if (len < cap)
		len += snprintf(out + len, cap - len, " depth=%lu stencil=%lu samples=%lu a2c=%d vd=%016llx archives=%lu",
		                (unsigned long)d.depthAttachmentPixelFormat, (unsigned long)d.stencilAttachmentPixelFormat,
		                (unsigned long)d.rasterSampleCount, d.alphaToCoverageEnabled,
		                (unsigned long long)vertex_descriptor_hash(d.vertexDescriptor),
		                (unsigned long)d.binaryArchives.count);
}


// MTLSPY_PROPS=1: after each render pipeline call, one "MTLSPY props" line with every scalar ObjC property
// (public and SPI) of the descriptor and of its first four colour attachments, to find pipeline key fields
// that describe_rps does not print (lane bms-r11-warmvariants).
static int props_enabled;
static void append_props(NSMutableString *out, id obj, const char *prefix)
{
	static const char *skip[] = { "description", "debugDescription", "hash", "superclass", "label", NULL };
	for (Class c = object_getClass(obj); c && c != [NSObject class]; c = class_getSuperclass(c)) {
		unsigned n = 0;
		objc_property_t *list = class_copyPropertyList(c, &n);
		for (unsigned i = 0; i < n; i++) {
			const char *name = property_getName(list[i]);
			const char *attr = property_getAttributes(list[i]);
			int skipped = 0;
			for (int k = 0; skip[k]; k++)
				skipped |= !strcmp(name, skip[k]);
			// scalars only: T followed by a C type code
			if (skipped || !attr || attr[0] != 'T' || !strchr("cislqCISLQfdB", attr[1]))
				continue;
			@try {
				id v = [obj valueForKey:[NSString stringWithUTF8String:name]];
				[out appendFormat:@" %s%s=%@", prefix, name, v];
			} @catch (id e) {
			}
		}
		free(list);
	}
}

// Every property of a function object, as a hash of its value (NSData: its bytes; else its description).
static void append_function_props(NSMutableString *out, id f, const char *prefix)
{
	if (!f)
		return;
	static const char *skip[] = { "debugDescription", "hash", "superclass", "label", "device", "functionHandle", NULL };
	for (Class c = object_getClass(f); c && c != [NSObject class]; c = class_getSuperclass(c)) {
		unsigned n = 0;
		objc_property_t *list = class_copyPropertyList(c, &n);
		for (unsigned i = 0; i < n; i++) {
			const char *name = property_getName(list[i]);
			int skipped = 0;
			for (int k = 0; skip[k]; k++)
				skipped |= !strcmp(name, skip[k]);
			if (skipped)
				continue;
			@try {
				id v = [f valueForKey:[NSString stringWithUTF8String:name]];
				uint64_t h = 0;
				unsigned long len = 0;
				if ([v isKindOfClass:[NSData class]]) {
					len = [(NSData *)v length];
					h = fnv([(NSData *)v bytes], len);
					if (props_enabled > 1 && !strcmp(name, "pluginData")) {
						// MTLSPY_PROPS=2: the bytes too
						const unsigned char *b = [(NSData *)v bytes];
						[out appendFormat:@" %s%s.hex=", prefix, name];
						for (unsigned long j = 0; j < len; j++)
							[out appendFormat:@"%02x", b[j]];
					}
				} else if (v) {
					const char *text = [[v description] UTF8String];
					len = strlen(text);
					h = fnv(text, len);
				}
				[out appendFormat:@" %s%s=%016llx/%lu", prefix, name, (unsigned long long)h, len];
			} @catch (id e) {
			}
		}
		free(list);
	}
}

static void log_props(MTLRenderPipelineDescriptor *d)
{
	if (!props_enabled)
		return;
	@autoreleasepool {
		char vs[160], fs[160];
		describe_function(vs, sizeof vs, d.vertexFunction);
		describe_function(fs, sizeof fs, d.fragmentFunction);
		NSMutableString *out = [NSMutableString string];
		append_props(out, d, "");
		for (int i = 0; i < 4; i++)
			append_props(out, d.colorAttachments[i], [NSString stringWithFormat:@"c%d.", i].UTF8String);
		append_function_props(out, d.vertexFunction, "vf.");
		append_function_props(out, d.fragmentFunction, "ff.");
		if (d.vertexDescriptor) {
			const char *text = [[d.vertexDescriptor description] UTF8String];
			[out appendFormat:@" vdesc=%016llx", (unsigned long long)fnv(text, strlen(text))];
		}
		fprintf(stderr, "MTLSPY props t=%.6f vs=%s fs=%s%s\n", stamp(), vs, fs, out.UTF8String);
	}
}

#define LOG(...)                                                                                                   \
	do {                                                                                                           \
		if (!quiet)                                                                                                \
			fprintf(stderr, __VA_ARGS__);                                                                          \
	} while (0)

// ---- archive prototype ----
static void archive_save(void);
static void archive_setup(id<MTLDevice> device)
{
	int expected = 0;
	if (!archive_path || !atomic_compare_exchange_strong(&archive_ready, &expected, 1))
		return;
	NSError *error = nil;
	MTLBinaryArchiveDescriptor *desc = [[MTLBinaryArchiveDescriptor alloc] init];
	if ([[NSFileManager defaultManager] fileExistsAtPath:archive_path]) {
		desc.url = [NSURL fileURLWithPath:archive_path];
		uint64_t start = mach_absolute_time();
		lookup_archive = [device newBinaryArchiveWithDescriptor:desc error:&error];
		fprintf(stderr, "MTLSPY archive-load path=%s ok=%d ms=%.3f error=%s\n", archive_path.UTF8String,
		        lookup_archive != nil, ms_since(start), error ? error.description.UTF8String : "-");
	}
	if (getenv("MTLSPY_ARCHIVE_RECORD")) {
		desc.url = nil;
		error = nil;
		record_archive = [device newBinaryArchiveWithDescriptor:desc error:&error];
		fprintf(stderr, "MTLSPY archive-record ok=%d error=%s\n", record_archive != nil,
		        error ? error.description.UTF8String : "-");
	}
	[desc release];
	// Registered now, after Metal's own exit handlers, so it runs before they remove the archiver's
	// temporary directory (atexit is last in, first out).
	atexit(archive_save);
	atomic_store(&archive_ready, 2);
}

static void archive_attach(MTLRenderPipelineDescriptor *d)
{
	if (lookup_archive && atomic_load(&archive_ready) == 2)
		d.binaryArchives = @[ lookup_archive ];
}

static void archive_record(MTLRenderPipelineDescriptor *d)
{
	if (!record_archive)
		return;
	NSArray *saved = [d.binaryArchives retain];
	d.binaryArchives = nil;
	NSError *error = nil;
	uint64_t start = mach_absolute_time();
	BOOL ok = [record_archive addRenderPipelineFunctionsWithDescriptor:d error:&error];
	double ms = ms_since(start);
	count(T_ADD, ms);
	if (!ok)
		fprintf(stderr, "MTLSPY archive-add-failed %s\n", error.description.UTF8String);
	d.binaryArchives = saved;
	[saved release];
}

// ---- hooks ----
typedef id (*rps_opts_fn)(id, SEL, MTLRenderPipelineDescriptor *, MTLPipelineOption, MTLAutoreleasedRenderPipelineReflection *, NSError **);
typedef id (*rps_fn)(id, SEL, MTLRenderPipelineDescriptor *, NSError **);
typedef void (*rps_async_fn)(id, SEL, MTLRenderPipelineDescriptor *, id);
typedef void (*rps_async_opts_fn)(id, SEL, MTLRenderPipelineDescriptor *, MTLPipelineOption, id);
typedef id (*lib_src_fn)(id, SEL, NSString *, MTLCompileOptions *, NSError **);
typedef void (*lib_src_async_fn)(id, SEL, NSString *, MTLCompileOptions *, id);
typedef id (*lib_data_fn)(id, SEL, dispatch_data_t, NSError **);
typedef id (*lib_url_fn)(id, SEL, NSURL *, NSError **);
typedef id (*fn_name_fn)(id, SEL, NSString *);
typedef id (*fn_const_fn)(id, SEL, NSString *, MTLFunctionConstantValues *, NSError **);
typedef id (*fn_desc_fn)(id, SEL, MTLFunctionDescriptor *, NSError **);
typedef id (*cps_fn)(id, SEL, id, NSError **);

static rps_opts_fn o_rps_opts;
static rps_fn o_rps;
static rps_async_fn o_rps_async;
static rps_async_opts_fn o_rps_async_opts;
static lib_src_fn o_lib_src;
static lib_src_async_fn o_lib_src_async;
static lib_data_fn o_lib_data;
static lib_url_fn o_lib_url;
static fn_name_fn o_fn_name;
static fn_const_fn o_fn_const;
static fn_desc_fn o_fn_desc;
static cps_fn o_cps;

static id h_rps_opts(id self, SEL sel, MTLRenderPipelineDescriptor *d, MTLPipelineOption options,
                     MTLAutoreleasedRenderPipelineReflection *reflection, NSError **error)
{
	archive_setup(self);
	archive_record(d);
	archive_attach(d);
	char info[1024];
	describe_rps(info, sizeof info, d);
	if (archive_fail && lookup_archive) {
		NSError *miss = nil;
		uint64_t s0 = mach_absolute_time();
		id r = o_rps_opts(self, sel, d, options | MTLPipelineOptionFailOnBinaryArchiveMiss, reflection, &miss);
		double ms0 = ms_since(s0);
		if (r) {
			count(T_RPS, ms0);
			LOG("MTLSPY rps t=%.6f ms=%.3f tid=%llu thread=%s hit=1 opts=%lx %s\n", stamp(), ms0, tid(), thread_name(),
			    (unsigned long)options, info);
			return r;
		}
		count(T_MISS, ms0);
	}
	uint64_t start = mach_absolute_time();
	id r = o_rps_opts(self, sel, d, options, reflection, error);
	double ms = ms_since(start);
	count(T_RPS, ms);
	LOG("MTLSPY rps t=%.6f ms=%.3f tid=%llu thread=%s ok=%d opts=%lx %s\n", stamp(), ms, tid(), thread_name(), r != nil,
	    (unsigned long)options, info);
	log_props(d);
	return r;
}

static id h_rps(id self, SEL sel, MTLRenderPipelineDescriptor *d, NSError **error)
{
	archive_setup(self);
	archive_record(d);
	archive_attach(d);
	char info[1024];
	describe_rps(info, sizeof info, d);
	uint64_t start = mach_absolute_time();
	id r = o_rps(self, sel, d, error);
	double ms = ms_since(start);
	count(T_RPS, ms);
	LOG("MTLSPY rps t=%.6f ms=%.3f tid=%llu thread=%s ok=%d plain %s\n", stamp(), ms, tid(), thread_name(), r != nil, info);
	log_props(d);
	return r;
}

static void h_rps_async(id self, SEL sel, MTLRenderPipelineDescriptor *d, id handler)
{
	char info[1024];
	describe_rps(info, sizeof info, d);
	count(T_RPS_ASYNC, 0);
	LOG("MTLSPY rps-async t=%.6f tid=%llu thread=%s %s\n", stamp(), tid(), thread_name(), info);
	o_rps_async(self, sel, d, handler);
}

static void h_rps_async_opts(id self, SEL sel, MTLRenderPipelineDescriptor *d, MTLPipelineOption options, id handler)
{
	char info[1024];
	describe_rps(info, sizeof info, d);
	count(T_RPS_ASYNC, 0);
	LOG("MTLSPY rps-async t=%.6f tid=%llu thread=%s opts=%lx %s\n", stamp(), tid(), thread_name(), (unsigned long)options,
	    info);
	o_rps_async_opts(self, sel, d, options, handler);
}

static id h_lib_src(id self, SEL sel, NSString *source, MTLCompileOptions *options, NSError **error)
{
	const char *text = source.UTF8String ?: "";
	size_t size = strlen(text);
	uint64_t hash = fnv(text, size);
	dump(text, size, hash, "metal");
	uint64_t start = mach_absolute_time();
	id r = o_lib_src(self, sel, source, options, error);
	double ms = ms_since(start);
	count(T_LIB, ms);
	tag(r, hash);
	LOG("MTLSPY lib-src t=%.6f ms=%.3f tid=%llu thread=%s bytes=%zu hash=%016llx mathmode=%d\n", stamp(), ms, tid(),
	    thread_name(), size, (unsigned long long)hash, options ? (int)options.mathMode : -1);
	return r;
}

static void h_lib_src_async(id self, SEL sel, NSString *source, MTLCompileOptions *options, id handler)
{
	const char *text = source.UTF8String ?: "";
	count(T_LIB, 0);
	LOG("MTLSPY lib-src-async t=%.6f tid=%llu bytes=%zu hash=%016llx\n", stamp(), tid(), strlen(text),
	    (unsigned long long)fnv(text, strlen(text)));
	o_lib_src_async(self, sel, source, options, handler);
}

static id h_lib_data(id self, SEL sel, dispatch_data_t data, NSError **error)
{
	const void *bytes = NULL;
	size_t size = 0;
	dispatch_data_t flat = dispatch_data_create_map(data, &bytes, &size);
	uint64_t hash = fnv(bytes, size);
	const char *kind = magic(bytes, size);
	dump(bytes, size, hash, kind[0] == 'm' ? "metallib" : "bin");
	dispatch_release(flat);
	uint64_t start = mach_absolute_time();
	id r = o_lib_data(self, sel, data, error);
	double ms = ms_since(start);
	count(T_LIB, ms);
	tag(r, hash);
	LOG("MTLSPY lib-data t=%.6f ms=%.3f tid=%llu thread=%s bytes=%zu hash=%016llx magic=%s\n", stamp(), ms, tid(),
	    thread_name(), size, (unsigned long long)hash, kind);
	return r;
}

static id h_lib_url(id self, SEL sel, NSURL *url, NSError **error)
{
	uint64_t start = mach_absolute_time();
	id r = o_lib_url(self, sel, url, error);
	double ms = ms_since(start);
	count(T_LIB, ms);
	uint64_t hash = fnv(url.path.UTF8String ?: "", strlen(url.path.UTF8String ?: ""));
	tag(r, hash);
	LOG("MTLSPY lib-url t=%.6f ms=%.3f tid=%llu path=%s\n", stamp(), ms, tid(), url.path.UTF8String);
	return r;
}

static id h_fn_name(id self, SEL sel, NSString *name)
{
	uint64_t start = mach_absolute_time();
	id r = o_fn_name(self, sel, name);
	double ms = ms_since(start);
	count(T_FN, ms);
	tag(r, tagged(self));
	LOG("MTLSPY fn t=%.6f ms=%.3f tid=%llu lib=%016llx name=%s\n", stamp(), ms, tid(),
	    (unsigned long long)tagged(self), name.UTF8String);
	return r;
}

static id h_fn_const(id self, SEL sel, NSString *name, MTLFunctionConstantValues *values, NSError **error)
{
	uint64_t start = mach_absolute_time();
	id r = o_fn_const(self, sel, name, values, error);
	double ms = ms_since(start);
	count(T_FN, ms);
	tag(r, tagged(self));
	LOG("MTLSPY fn t=%.6f ms=%.3f tid=%llu lib=%016llx name=%s constants=1\n", stamp(), ms, tid(),
	    (unsigned long long)tagged(self), name.UTF8String);
	return r;
}

static id h_fn_desc(id self, SEL sel, MTLFunctionDescriptor *d, NSError **error)
{
	uint64_t start = mach_absolute_time();
	id r = o_fn_desc(self, sel, d, error);
	double ms = ms_since(start);
	count(T_FN, ms);
	tag(r, tagged(self));
	LOG("MTLSPY fn t=%.6f ms=%.3f tid=%llu lib=%016llx name=%s descriptor=1 constants=%d\n", stamp(), ms, tid(),
	    (unsigned long long)tagged(self), d.name.UTF8String, d.constantValues != nil);
	return r;
}

static id h_cps(id self, SEL sel, id function, NSError **error)
{
	uint64_t start = mach_absolute_time();
	id r = o_cps(self, sel, function, error);
	double ms = ms_since(start);
	count(T_CPS, ms);
	LOG("MTLSPY cps t=%.6f ms=%.3f tid=%llu\n", stamp(), ms, tid());
	return r;
}

// Private library constructors, found with MTLSPY_METHODS=1; signatures (id, SEL, id[, id], NSError **).
typedef id (*generic1_fn)(id, SEL, id, NSError **);
typedef id (*generic2_fn)(id, SEL, id, id, NSError **);
static const char *generic1_names[] = { "newLibraryWithFunctionArray:error:", "newLibraryWithDescriptor:error:",
	"newLibraryWithDescriptorSPI:error:", "newLibraryWithStitchedDescriptor:error:",
	"newLibraryWithStitchedDescriptorSPI:error:", "newDynamicLibrary:error:" };
static const char *generic2_names[] = { "newLibraryWithDAG:functions:error:" };
static generic1_fn o_generic1[6];
static generic2_fn o_generic2[1];

static void describe_arg(char *out, size_t cap, id a)
{
	if (!a) {
		snprintf(out, cap, "nil");
		return;
	}
	const char *cls = object_getClassName(a);
	if ([a isKindOfClass:[NSArray class]])
		snprintf(out, cap, "%s[%lu]", cls, (unsigned long)[(NSArray *)a count]);
	else if ([a isKindOfClass:[NSString class]]) {
		const char *t = [(NSString *)a UTF8String] ?: "";
		snprintf(out, cap, "%s(%zu bytes, %016llx)", cls, strlen(t), (unsigned long long)fnv(t, strlen(t)));
	} else
		snprintf(out, cap, "%s", cls);
}

#define GENERIC1(i)                                                                                                \
	static id h_generic1_##i(id self, SEL sel, id a, NSError **error)                                              \
	{                                                                                                              \
		char da[256];                                                                                              \
		describe_arg(da, sizeof da, a);                                                                            \
		uint64_t start = mach_absolute_time();                                                                     \
		id r = o_generic1[i](self, sel, a, error);                                                                 \
		double ms = ms_since(start);                                                                               \
		count(T_LIB, ms);                                                                                          \
		LOG("MTLSPY lib-other t=%.6f ms=%.3f tid=%llu %s arg=%s result=%s\n", stamp(), ms, tid(), sel_getName(sel), \
		    da, r ? object_getClassName(r) : "nil");                                                               \
		return r;                                                                                                  \
	}
GENERIC1(0) GENERIC1(1) GENERIC1(2) GENERIC1(3) GENERIC1(4) GENERIC1(5)
static IMP generic1_imps[] = { (IMP)h_generic1_0, (IMP)h_generic1_1, (IMP)h_generic1_2, (IMP)h_generic1_3,
	(IMP)h_generic1_4, (IMP)h_generic1_5 };

static id h_generic2_0(id self, SEL sel, id a, id b, NSError **error)
{
	char da[256], db[256];
	describe_arg(da, sizeof da, a);
	describe_arg(db, sizeof db, b);
	uint64_t start = mach_absolute_time();
	id r = o_generic2[0](self, sel, a, b, error);
	double ms = ms_since(start);
	count(T_LIB, ms);
	uint64_t hash = 0;
	if ([a isKindOfClass:[NSString class]]) {
		const char *t = [(NSString *)a UTF8String] ?: "";
		hash = fnv(t, strlen(t));
		dump(t, strlen(t), hash, "dag.txt");
	}
	tag(r, hash);
	LOG("MTLSPY lib-dag t=%.6f ms=%.3f tid=%llu thread=%s dag=%s functions=%s result=%s\n", stamp(), ms, tid(),
	    thread_name(), da, db, r ? object_getClassName(r) : "nil");
	return r;
}

static void hook(Class c, const char *name, IMP replacement, IMP *original)
{
	SEL sel = sel_registerName(name);
	Method m = class_getInstanceMethod(c, sel);
	if (!m) {
		fprintf(stderr, "MTLSPY no-method %s %s\n", class_getName(c), name);
		return;
	}
	// Add an override on the concrete class so a superclass implementation is not changed for others.
	IMP old = method_getImplementation(m);
	if (!class_addMethod(c, sel, replacement, method_getTypeEncoding(m)))
		old = method_setImplementation(m, replacement);
	*original = old;
}

static void list_methods(Class c)
{
	if (!getenv("MTLSPY_METHODS"))
		return;
	for (Class k = c; k; k = class_getSuperclass(k)) {
		unsigned n = 0;
		Method *ms = class_copyMethodList(k, &n);
		for (unsigned i = 0; i < n; i++) {
			const char *s = sel_getName(method_getName(ms[i]));
			if (strstr(s, "ipeline") || strstr(s, "ibrary") || strstr(s, "rchive"))
				fprintf(stderr, "MTLSPY method %s %s\n", class_getName(k), s);
		}
		free(ms);
	}
}

static void archive_save(void)
{
	if (record_archive && archive_path) {
		NSError *error = nil;
		uint64_t start = mach_absolute_time();
		BOOL ok = [record_archive serializeToURL:[NSURL fileURLWithPath:archive_path] error:&error];
		fprintf(stderr, "MTLSPY archive-save path=%s ok=%d ms=%.3f error=%s\n", archive_path.UTF8String, ok,
		        ms_since(start), error ? error.description.UTF8String : "-");
		if (!ok && getenv("MTLSPY_ARCHIVE_CONTROL")) {
			// Control: a pipeline from MSL source, in this process, serialised the same way.
			id<MTLDevice> device = record_archive.device;
			MTLBinaryArchiveDescriptor *ad = [[MTLBinaryArchiveDescriptor alloc] init];
			id<MTLBinaryArchive> control = [device newBinaryArchiveWithDescriptor:ad error:&error];
			id<MTLLibrary> lib = [device newLibraryWithSource:@"vertex float4 v(uint i [[vertex_id]]) { return float4(i, 0, 0, 1); }\n"
			                                                  @"fragment float4 f() { return float4(1, 0, 0, 1); }"
			                                         options:nil error:&error];
			MTLRenderPipelineDescriptor *rd = [[MTLRenderPipelineDescriptor alloc] init];
			rd.vertexFunction = [[lib newFunctionWithName:@"v"] autorelease];
			rd.fragmentFunction = [[lib newFunctionWithName:@"f"] autorelease];
			rd.colorAttachments[0].pixelFormat = MTLPixelFormatBGRA8Unorm;
			BOOL added = [control addRenderPipelineFunctionsWithDescriptor:rd error:&error];
			error = nil;
			NSString *path = [archive_path stringByAppendingString:@".control"];
			ok = [control serializeToURL:[NSURL fileURLWithPath:path] error:&error];
			fprintf(stderr, "MTLSPY archive-control added=%d saved=%d error=%s\n", added, ok,
			        error ? error.description.UTF8String : "-");
		}
	}
}

static void summary(void)
{
	for (int k = 0; k < T_COUNT; k++)
		if (totals[k].calls)
			fprintf(stderr, "MTLSPY total %s calls=%ld ms=%.1f worst=%.3f over5ms=%ld\n", total_names[k],
			        totals[k].calls, totals[k].ms, totals[k].worst, totals[k].slow);
}

__attribute__((constructor)) static void mtlspy_init(void)
{
	mach_timebase_info(&timebase);
	quiet = getenv("MTLSPY_QUIET") != NULL;
	props_enabled = getenv("MTLSPY_PROPS") ? atoi(getenv("MTLSPY_PROPS")) : 0;
	dump_dir = getenv("MTLSPY_DUMP");
	archive_fail = getenv("MTLSPY_ARCHIVE_FAIL") != NULL;
	if (getenv("MTLSPY_ARCHIVE"))
		archive_path = [[NSString alloc] initWithUTF8String:getenv("MTLSPY_ARCHIVE")];
	@autoreleasepool {
		id<MTLDevice> device = MTLCreateSystemDefaultDevice();
		if (!device) {
			fprintf(stderr, "MTLSPY no device\n");
			return;
		}
		Class dc = object_getClass(device);
		fprintf(stderr, "MTLSPY device %s class=%s\n", device.name.UTF8String, class_getName(dc));
		list_methods(dc);
		hook(dc, "newRenderPipelineStateWithDescriptor:options:reflection:error:", (IMP)h_rps_opts, (IMP *)&o_rps_opts);
		hook(dc, "newRenderPipelineStateWithDescriptor:error:", (IMP)h_rps, (IMP *)&o_rps);
		hook(dc, "newRenderPipelineStateWithDescriptor:completionHandler:", (IMP)h_rps_async, (IMP *)&o_rps_async);
		hook(dc, "newRenderPipelineStateWithDescriptor:options:completionHandler:", (IMP)h_rps_async_opts,
		     (IMP *)&o_rps_async_opts);
		hook(dc, "newLibraryWithSource:options:error:", (IMP)h_lib_src, (IMP *)&o_lib_src);
		hook(dc, "newLibraryWithSource:options:completionHandler:", (IMP)h_lib_src_async, (IMP *)&o_lib_src_async);
		hook(dc, "newLibraryWithData:error:", (IMP)h_lib_data, (IMP *)&o_lib_data);
		hook(dc, "newLibraryWithURL:error:", (IMP)h_lib_url, (IMP *)&o_lib_url);
		hook(dc, "newComputePipelineStateWithFunction:error:", (IMP)h_cps, (IMP *)&o_cps);
		for (int i = 0; i < 6; i++)
			hook(dc, generic1_names[i], generic1_imps[i], (IMP *)&o_generic1[i]);
		hook(dc, generic2_names[0], (IMP)h_generic2_0, (IMP *)&o_generic2[0]);
		// MTLLibrary: the class a source-built library has on this device.
		NSError *error = nil;
		id<MTLLibrary> lib = [device newLibraryWithSource:@"kernel void k() {}" options:nil error:&error];
		if (lib) {
			Class lc = object_getClass(lib);
			fprintf(stderr, "MTLSPY library-class %s\n", class_getName(lc));
			list_methods(lc);
			hook(lc, "newFunctionWithName:", (IMP)h_fn_name, (IMP *)&o_fn_name);
			hook(lc, "newFunctionWithName:constantValues:error:", (IMP)h_fn_const, (IMP *)&o_fn_const);
			hook(lc, "newFunctionWithDescriptor:error:", (IMP)h_fn_desc, (IMP *)&o_fn_desc);
			[lib release];
		}
		[device release];
	}
	atexit(summary);
}
