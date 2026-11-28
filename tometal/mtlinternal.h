//========= Copyright Valve Corporation, All rights reserved. ============//
//
// mtlinternal.h: libtometal's Metal-side objects (Objective-C++, ARC). Not seen by shaderapimetal.
//
//==================================================================================================
#ifndef TOMETAL_MTLINTERNAL_H
#define TOMETAL_MTLINTERNAL_H

// Objective-C's BOOL is a 1-byte bool; Valve's (tier0/basetypes.h) is an int, and the D3D9 structs that
// shaderapimetal shares with this library (D3DPRESENT_PARAMETERS, CreateRenderTarget's Lockable, the bool
// constants...) use Valve's. So the Apple headers see their BOOL under another name, and every tometal file
// uses Valve's BOOL, as shaderapimetal does. YES / NO still convert.
#define BOOL TOMETAL_OBJC_BOOL
#define GL_SILENCE_DEPRECATION 1
#import <AppKit/AppKit.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <IOSurface/IOSurface.h>
#import <OpenGL/OpenGL.h>
#import <OpenGL/gl.h>
#import <OpenGL/glext.h>
#import <OpenGL/CGLIOSurface.h>
#include <dispatch/dispatch.h>
#undef BOOL

#include <atomic>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "togl/rendermechanism.h"
#include "tier1/convar.h"

// ------------------------------------------------------------------------------------------------
// Formats
// ------------------------------------------------------------------------------------------------

enum EMtlUploadConversion
{
	kMtlConvNone = 0,
	kMtlConvRGB8ToBGRA8,		// D3DFMT_R8G8B8 (BGR bytes) -> BGRA8, alpha 255
	kMtlConvV8U8,				// D3DFMT_V8U8 -> RG8Snorm (same bytes, as ToGL hands GL signed bytes)
	kMtlConvD24S8,				// D3DFMT_D24S8 / D24X8 / D32 locks: ToGL-style 24.8 integers <-> Depth32Float
	kMtlConvD16,
};

struct MtlFormatInfo
{
	D3DFORMAT			d3d;
	MTLPixelFormat		mtl;			// linear (sampled and rendered)
	MTLPixelFormat		mtlSRGB;		// sRGB view, or Invalid
	MTLTextureSwizzleChannels swizzle;	// sampling swizzle (L8, A8L8, X8R8G8B8 ...)
	bool				hasSwizzle;
	uint				blockDim;		// 1, or 4 for BC formats
	uint				bytesPerBlock;	// D3D-side bytes per texel (or per 4x4 block)
	uint				mtlBytesPerBlock;	// Metal-side bytes per texel/block after conversion
	EMtlUploadConversion conv;
	bool				isDepth;
	bool				hasStencil;
	bool				isFloat;		// float colour target (no [0,1] clamp before alpha test)
};

const MtlFormatInfo *MtlGetFormatInfo( D3DFORMAT format );
int MtlFenceMode();		// mtl_fence: 0 off, 1 wait before vertex work (default), 2 before fragment work

// ToGL's GL texture for this format has no alpha (GL_RGB8, GL_RGB5, ...): sampling reads alpha 1 and, as a
// render target, blending sees a destination alpha of 1.
inline bool MtlRgbOnly( const MtlFormatInfo *f ) { return f->hasSwizzle && f->swizzle.alpha == MTLTextureSwizzleOne; }

// ------------------------------------------------------------------------------------------------
// Resources
// ------------------------------------------------------------------------------------------------

struct CMtlDevice;

struct CMtlTex
{
	CMtlDevice				*m_dev = nullptr;
	const MtlFormatInfo		*m_fmt = nullptr;
	D3DRESOURCETYPE			m_rtype = D3DRTYPE_TEXTURE;
	uint					m_width = 0, m_height = 0, m_depth = 1;
	uint					m_levels = 1;
	uint					m_faces = 1;
	uint					m_samples = 1;
	DWORD					m_usage = 0;
	D3DPOOL					m_pool = D3DPOOL_DEFAULT;
	bool					m_bRenderTarget = false;
	bool					m_bDepth = false;
	bool					m_bSysmemOnly = false;	// offscreen plain sysmem surface: CPU memory, no Metal texture
	bool					m_bAutoMips = false;
	char					m_name[64] = {};

	id<MTLTexture>			m_tex = nil;			// linear-format texture (all faces/mips)
	id<MTLTexture>			m_texSRGB = nil;		// sRGB view (lazily created)
	id<MTLTexture>			m_texSampleView = nil;	// swizzled view for sampling (lazily created)
	id<MTLTexture>			m_texSampleViewSRGB = nil;
	id<MTLTexture>			m_resolve = nil;		// single-sample resolve target for an MSAA render target
	id<MTLTexture>			m_resolveSRGB = nil;	// its sRGB view: what an sRGB-writing pass resolves into

	// Shareable (Qt UI) texture: IOSurface shared with a GL rectangle texture.
	IOSurfaceRef			m_ioSurface = nullptr;
	GLMTexSharedHandle_t	*m_pSharedHandle = nullptr;
	id<MTLTexture>			m_uiSnapshot[3] = { nil, nil, nil };
	id<MTLTexture>			m_uiSnapshotSRGB[3] = { nil, nil, nil };	// sRGB views of the snapshots (what the engine samples)
	uint64					m_uiSnapshotSerial = 0;
	int						m_uiSnapshotIndex = 0;
	double					m_createdTime = 0;		// shareable UI texture: when it was made (coverage log)
	uint					m_uiChecks = 0;

	// CPU memory: sysmem surfaces, and the per-(face,mip) lock staging
	uint8					*m_sysmem = nullptr;
	uint					m_sysmemPitch = 0;
	struct LockState
	{
		uint8				*m_data = nullptr;
		uint				m_pitch = 0;
		uint				m_slicePitch = 0;
		uint				m_x = 0, m_y = 0, m_z = 0, m_w = 0, m_h = 0, m_d = 0;
		bool				m_readOnly = false;
		bool				m_gpuHasData = false;	// the texture holds texels for this slice (uploaded or generated)
		uint8				m_relocks = 0;			// locks that had to read the texels back (the copy had been freed)
		uint				m_bytes = 0;			// size of m_data
	};
	std::vector<LockState>	m_locks;			// faces * levels

	std::atomic<uint64>		m_lastUseSerial{ 0 };	// frame command buffer that last referenced it

	uint MipWidth( uint mip ) const { return MAX( 1u, m_width >> mip ); }
	uint MipHeight( uint mip ) const { return MAX( 1u, m_height >> mip ); }
	uint MipDepth( uint mip ) const { return MAX( 1u, m_depth >> mip ); }
	uint D3DPitch( uint mip ) const;
	uint D3DRows( uint mip ) const;			// rows of blocks

	id<MTLTexture> SampleTexture( bool srgb );		// view for sampling
	id<MTLTexture> RenderTexture( bool srgb );		// view for rendering
	id<MTLTexture> ResolveTexture( bool srgb );		// resolve target matching RenderTexture( srgb )

	~CMtlTex();
};

struct CMtlBuffer
{
	CMtlDevice				*m_dev = nullptr;
	id<MTLBuffer>			m_buf = nil;
	uint					m_size = 0;
	bool					m_bDynamic = false;
	bool					m_bIndex = false;
	MTLIndexType			m_indexType = MTLIndexTypeUInt16;
	std::atomic<uint64>		m_lastUseSerial{ 0 };
	uint					m_nRevision = 0;
	// lock state
	uint					m_lockOffset = 0, m_lockSize = 0;
	bool					m_bLocked = false;
	char					m_name[32] = {};

	uint8 *Contents() const { return (uint8 *)[m_buf contents]; }
};

// Shader metadata parsed from the translator's comments.
struct CMtlShader
{
	bool					m_bVertex = false;
	std::string				m_name;					// shader name from shaderapi
	std::string				m_label;				// debug label (static/dynamic combo)
	std::string				m_glsl;					// translator output
	std::string				m_msl;					// rewritten
	uint64					m_hash = 0;				// hash of m_msl
	uint64					m_serial = 0;			// creation order (from 1): its identity in pipeline keys
	id<MTLLibrary>			m_library = nil;
	NSString				*m_entry = @"togl_main";	// "togl_<hash>" in the shipped metallib
	bool					m_bShipped = false;
	id<MTLFunction>			m_fn = nil;
	id<MTLFunction>			m_fnAlphaTest = nil;	// PS variant with the D3D9 alpha test appended
	bool					m_bCompileFailed = false;
	dispatch_group_t		m_compileGroup = nullptr;	// left when the asynchronous compile finished

	// translator metadata
	uint					m_highWater = 0;
	uint					m_highWaterBone = 0;
	uint8					m_attribMap[16];		// usage<<4 | index, 0xBB = unused
	uint					m_samplerMask = 0;
	uint					m_samplerTypes = 0;
	uint					m_fragDataMask = 0;
	uint					m_centroidMask = 0;
	int						m_shadowSamplerMask = 0;
	uint					m_attribMask = 0;		// VS: which attribute indices are declared
	uint					m_outputMask = 0;		// VS: varyings written; PS: varyings read (see glsltomsl.h)
	bool					m_bWritesDepth = false;
	bool					m_bUsesClip = false;
	int						m_staticIndex = -1, m_dynamicIndex = -1;
};

// Queries
static const uint kMtlVisSlots = 4096;		// visibility results per buffer (m_visBuffer: 8 bytes each)

struct CMtlQuery
{
	D3DQUERYTYPE			m_type;
	// occlusion: one visibility slot per render pass the query spans
	std::vector<std::pair<uint64, uint>>	m_slots;	// (generation of the buffer, slot | buffer << 16)
	uint64					m_harvested = 0;		// counts taken from buffers before they were written again
	bool					m_bPending = false;		// in CMtlDevice::m_pendingOcclusion
	uint64					m_issueSerial = 0;		// frame serial at Issue(END)
	bool					m_bActive = false;		// between BEGIN and END
	bool					m_bDone = false;
	bool					m_bOverflow = false;	// ran out of visibility slots: reports D3DERR_NOTAVAILABLE
	uint64					m_result = 0;
	// ToGL's bookkeeping for GetData (IDirect3DQuery9::Issue): an occlusion query whose BEGIN and END saw
	// no draw or clear, spanned a Present, came from different threads or saw occlusion queries created
	// or deleted reports D3DERR_NOTAVAILABLE.
	ThreadId_t				m_startThread = 0, m_endThread = 0;
	uint					m_startDraws = 0, m_endDraws = 0;
	uint64					m_startFrame = 0, m_endFrame = 0;
	uint					m_startCreates = 0, m_endCreates = 0;
	static uint				s_occlusionCreatesOrDeletes;
};

// ------------------------------------------------------------------------------------------------
// The device
// ------------------------------------------------------------------------------------------------

// A shader's identity in pipeline keys (MtlPipelineKey::vs/ps): a serial number, never reused, where the
// pointer was (a new shader at a freed shader's address got the old shader's pipelines).
inline uint64 MtlShaderKeyId( const CMtlShader *sh ) { return sh ? sh->m_serial : 0; }

struct MtlPipelineKey
{
	uint64		vs, ps;			// shader identities (MtlShaderKeyId)
	uint32		declHash;
	uint16		strides[D3D_MAX_STREAMS];
	uint32		colorFormats[4];
	uint32		depthFormat;
	uint32		stencilFormat;
	uint8		samples;
	uint8		writeMask[4];
	uint8		blendEnable, srcRGB, dstRGB, opRGB, srcA, dstA, opA;
	uint8		alphaToCoverage;
	uint8		alphaTest;
	uint8		rgbOnly;		// bit i: colour target i has no alpha (MtlRgbOnly)

	bool operator==( const MtlPipelineKey &o ) const { return memcmp( this, &o, sizeof( *this ) ) == 0; }
};

struct MtlKeyHash
{
	template< typename T > size_t operator()( const T &k ) const
	{
		const uint8 *p = (const uint8 *)&k;
		uint64 h = 1469598103934665603ull;
		for ( size_t i = 0; i < sizeof( T ); i++ )
			h = ( h ^ p[i] ) * 1099511628211ull;
		return (size_t)h;
	}
};

struct MtlDepthStencilKey
{
	uint8	depthEnable, depthWrite, depthFunc;
	uint8	stencilEnable, twoSided;
	uint8	sfail, zfail, pass, func;
	uint8	ccwSfail, ccwZfail, ccwPass, ccwFunc;
	uint8	pad;
	uint32	readMask, writeMask;
	bool operator==( const MtlDepthStencilKey &o ) const { return memcmp( this, &o, sizeof( *this ) ) == 0; }
};

struct MtlSamplerKey
{
	uint8	addrU, addrV, addrW;
	uint8	minF, magF, mipF;
	uint8	aniso;
	uint8	compare;
	uint8	maxMip;
	uint8	border;
	uint16	pad;
	bool operator==( const MtlSamplerKey &o ) const { return memcmp( this, &o, sizeof( *this ) ) == 0; }
};

// Everything a render pipeline is made from, independent of object identities: the key of the persisted
// pipeline list (mtlpipelines.bin) and of the startup pre-build.
struct MtlPipelineRecipe
{
	uint64	vsHash, psHash;
	uint32	colorFormats[4];
	uint32	depthFormat, stencilFormat;
	uint32	attrFormat[16];
	uint16	attrOffset[16];
	uint8	attrBuffer[16];
	uint16	layoutStride[8];
	uint8	layoutStep[8];
	uint8	writeMask[4];
	uint8	alphaTest, samples, alphaToCoverage, blendEnable;
	uint8	srcRGB, dstRGB, opRGB, srcA, dstA, opA;
	uint8	rgbOnly;	// bit i: colour target i has no alpha (was padding: older lists read 0)
	uint8	pad;
	bool operator==( const MtlPipelineRecipe &o ) const { return memcmp( this, &o, sizeof( *this ) ) == 0; }
};

// Per-draw state block for the vertex stage (buffer(1)); must match glsltomsl.cpp's struct.
struct MtlVSState
{
	float	vcscreen[4];
	float	clip[2][4];
	int		vi[16][4];
	int		vb[16];
	uint32	clipMask;
	uint32	pad[3];
};

struct MtlPSState
{
	int		pi[16][4];
	int		pb[16];
	float	alphaRef;
	uint32	alphaFunc;		// D3DCMPFUNC
	uint32	alphaSaturate;
	uint32	pad;
};

enum
{
	kMtlBufVSConst = 0,
	kMtlBufVSState = 1,
	kMtlBufStream0 = 2,		// D3D streams 0..4
	kMtlBufZeroAttrib = 2 + D3D_MAX_STREAMS,
	kMtlBufPSConst = 0,
	kMtlBufPSState = 1,
};

// Per-frame upload ring
struct MtlRing
{
	id<MTLBuffer>	m_buf = nil;
	uint			m_size = 0;
	uint			m_offset = 0;
	uint64			m_serial = 0;	// frame that last used it
};

struct CMtlDevice
{
	IDirect3DDevice9			*m_d3d = nullptr;
	id<MTLDevice>				m_device = nil;
	id<MTLCommandQueue>			m_queue = nil;
	id<MTLCommandQueue>			m_uploadQueue = nil;	// UI snapshot copies
	CAMetalLayer				*m_layer = nil;
	void						*m_view = nullptr;		// NSView *

	// frame
	id<MTLCommandBuffer>		m_cmd = nil;
	id<MTLCommandBuffer>		m_uploadCmd = nil;		// blits committed before m_cmd
	id<MTLBlitCommandEncoder>	m_uploadBlit = nil;
	id<MTLRenderCommandEncoder>	m_enc = nil;
	uint64						m_frameSerial = 0;		// serial of m_cmd (0 = none open)
	uint64						m_nextSerial = 1;
	std::atomic<uint64>			m_completedSerial{ 0 };
	dispatch_semaphore_t		m_inflight = nullptr;
	int							m_maxInflight = 3;
	uint						m_nDrawsInPass = 0;

	// render pass targets as bound in the open encoder
	id<MTLTexture>				m_passColor[4] = { nil, nil, nil, nil };
	id<MTLTexture>				m_passColorResolve[4] = { nil, nil, nil, nil };
	id<MTLTexture>				m_passDepth = nil;
	bool						m_passHasStencil = false;
	uint						m_passWidth = 0, m_passHeight = 0;
	uint						m_passSamples = 1;
	uint8						m_passRgbOnly = 0;	// bit i: m_passColor[i] has no alpha (MtlRgbOnly)
	// pending load-action clear for the next pass
	bool						m_pendingClearColor = false, m_pendingClearDepth = false, m_pendingClearStencil = false;
	MTLClearColor				m_pendingClearColorValue;
	double						m_pendingClearDepthValue = 1.0;
	uint32						m_pendingClearStencilValue = 0;

	// encoder dynamic state cache (reset when a pass begins)
	id<MTLRenderPipelineState>	m_encPipeline = nil;
	id<MTLDepthStencilState>	m_encDepthStencil = nil;
	id<MTLTexture>				m_encTextures[GLM_SAMPLER_COUNT];
	id<MTLSamplerState>			m_encSamplers[GLM_SAMPLER_COUNT];
	bool						m_encFresh = true;

	// caches
	std::mutex					m_pipelineMutex;
	std::unordered_map<MtlPipelineKey, id<MTLRenderPipelineState>, MtlKeyHash>	m_pipelines;
	std::vector<uint64>			m_deadShaders;		// serials of destroyed shaders, purged from m_pipelines (guarded by m_pipelineMutex)
	void ForgetShader( const CMtlShader *sh );
	void PurgeDeadShaderPipelines();
	std::unordered_map<MtlDepthStencilKey, id<MTLDepthStencilState>, MtlKeyHash>	m_depthStencils;
	std::unordered_map<MtlSamplerKey, id<MTLSamplerState>, MtlKeyHash>			m_samplers;
	std::unordered_map<uint64, id<MTLRenderPipelineState>>						m_utilPipelines;	// clear / present / blit

	id<MTLLibrary>				m_utilLibrary = nil;
	// bin/tometal_shaders.<x>.metallib: shaders recorded ahead of time, sharded by the first hex digit of
	// their MSL hash (one library of all of them takes the linker over 15 GB), entry points togl_<hash>.
	std::vector<id<MTLLibrary>>	m_shippedLibraries;
	std::unordered_map<uint64, uint16>	m_shippedIndex;	// MSL hash -> m_shippedLibraries index
	id<MTLLibrary> ShippedLibrary( uint64 hash ) const
	{
		auto it = m_shippedIndex.find( hash );
		return it == m_shippedIndex.end() ? nil : m_shippedLibraries[it->second];
	}
	uint						m_shadersShipped = 0, m_shadersCompiled = 0;
	// Compiled pipelines, persisted in the game's write path (mtlpipelines/<xx>.metalarchive): 256 small
	// archives by recipe hash, each rewritten as a pipeline is added (ArchiveAdd), so a pipeline that makes
	// its shard unwritable is left out without losing the rest, and no save rewrites everything.
	struct ArchiveShard
	{
		id<MTLBinaryArchive>	archive = nil;
		NSURL					*url = nil;
		bool					opened = false;
	};
	ArchiveShard				m_shards[256];
	std::mutex					m_shardMutex;
	std::string					m_archiveDir;
	id<MTLBinaryArchive> ArchiveFor( const MtlPipelineRecipe &r );		// opens the recipe's shard; nil without a cache
	dispatch_queue_t			m_archiveQueue = nullptr;
	std::atomic<int>			m_archiveAdds{ 0 };
	std::atomic<uint>			m_archiveTotalAdds{ 0 };
	uint						m_archiveSavedAdds = 0;
	std::unordered_map<MtlPipelineRecipe, id<MTLRenderPipelineState>, MtlKeyHash>	m_recipePipelines;	// guarded by m_pipelineMutex
	std::vector<MtlPipelineRecipe>	m_recipes;				// the persisted list plus this session's new ones
	std::unordered_set<MtlPipelineRecipe, MtlKeyHash>	m_recipeSet;	// m_recipes, plus bin/tometal_pipelines.bin's
	bool						m_recipesDirty = false;
	std::atomic<int>			m_prebuildPending{ 0 };
	uint						m_prebuildDone = 0, m_prebuildFailed = 0;
	// Every block and completion handler of the startup pre-build is in this group; Shutdown stops the
	// loop and waits for the group before the device goes away.
	dispatch_group_t			m_prebuildGroup = nullptr;
	std::atomic<bool>			m_stopPrebuild{ false };
	int							m_preloadLinked = 0;		// pairs collected by StopShaderPreloadWorker, for the next Collect

	// shaderapi's background shader preload (ToGL's preload worker contract): pairs whose libraries
	// are still compiling on the Metal compiler service; collected once both are done.
	struct PreloadPair { IDirect3DVertexShader9 *vs; IDirect3DPixelShader9 *ps; };
	std::vector<PreloadPair>	m_preloadPending;
	bool						m_bPreloadWorker = false;
	uint						m_drawsOrClears = 0;		// ToGL's g_nTotalDrawsOrClears: DrawIndexedPrimitive + Clear calls this frame
	uint64						m_presents = 0;				// ToGL's GLMContext::m_nCurFrame
	uint64						m_shaderCreateUs = 0;		// this frame's shader translation time (render thread)
	uint						m_shaderCreates = 0;
	// Orders every encoder this device creates after the one before it. Render targets are written and read
	// through different texture objects (sRGB views and the base texture), and hazard tracking between a view
	// and its parent cannot be relied on: without this a copy or a pass sometimes started before the last
	// tiles of the pass it reads were stored (screenshots with a black or stale bottom-right region).
	id<MTLFence>				m_fence = nil;
	id<MTLBuffer>				m_zeroBuffer = nil;
	id<MTLBuffer>				m_defaultAttribBuffer = nil;	// (0,0,0,1): attributes missing from the declaration
	id<MTLTexture>				m_dummyTex2D = nil, m_dummyTexCube = nil, m_dummyTex3D = nil, m_dummyDepth = nil;

	// per-frame rings for constants and UP data
	std::vector<MtlRing>		m_rings;
	MtlRing						*m_curRing = nullptr;

	// deferred releases (objects referenced by in-flight frames)
	std::vector<std::pair<uint64, id>>	m_graveyard;

	// occlusion queries
	id<MTLBuffer>				m_visBuffer[4] = { nil, nil, nil, nil };
	uint64						m_visBufferSerial[4] = { 0, 0, 0, 0 };
	uint64						m_visBufferGen[4] = { 1, 1, 1, 1 };	// bumped each time a buffer is taken for a new frame
	std::vector<CMtlQuery *>	m_pendingOcclusion;		// ended occlusion queries whose counts are not read yet
	uint64						m_statOcclusionReads = 0, m_statOcclusionHarvested = 0, m_statOcclusionStale = 0;
	void NextVisBuffer();
	void ForgetQuery( CMtlQuery *q );
	int							m_visIndex = 0;
	uint						m_visNext = 0;		// next free slot in m_visBuffer[m_visIndex] (kMtlVisSlots per buffer)
	CMtlQuery					*m_activeOcclusion = nullptr;
	uint						m_activeOcclusionSlot = ~0u;

	// present
	uint						m_backbufferWidth = 0, m_backbufferHeight = 0;
	bool						m_vsync = false;
	std::atomic<int>			m_drawablesInFlight{ 0 };
	uint64						m_presentsDropped = 0;
	uint64						m_presentCount = 0;

	// statistics
	uint						m_statDraws = 0, m_statPasses = 0, m_statClears = 0, m_statFrames = 0, m_statNoPipeline = 0, m_statNoDrawable = 0;
	double						m_statLastPrint = 0;
	double						m_lastPresentTime = 0, m_lastCacheSave = 0;
	uint						m_hitches = 0;
	double						m_worstHitchMs = 0;
	uint						m_statPipelinesBuilt = 0;
	double						m_statPipelineMs = 0;
	double						m_statWorstPipelineMs = 0;

	// ---- methods (mtldevice.mm) ----
	bool Init( IDirect3DDevice9 *d3d, const D3DPRESENT_PARAMETERS *pp );
	void Shutdown();
	void BeginCommandBuffer();
	void EndPass();
	void EnsurePass();
	void Commit( bool bWait );
	void Present();
	void FlushDrawState();
	bool EncodeDraw( MTLPrimitiveType prim, uint vertexStart, uint vertexCount, id<MTLBuffer> indexBuf, uint indexOffset, MTLIndexType indexType, uint indexCount, int baseVertex );
	void Clear( DWORD Count, const D3DRECT *pRects, DWORD Flags, D3DCOLOR Color, float Z, DWORD Stencil );
	void *RingAlloc( uint size, uint align, id<MTLBuffer> *pBuf, uint *pOffset );
	void Retire( id obj );
	void ReapGraveyard();
	uint64 CompletedSerial() const { return m_completedSerial.load( std::memory_order_acquire ); }
	void WaitForSerial( uint64 serial );
	id<MTLBlitCommandEncoder> UploadBlit();		// blit encoder in the upload command buffer
	id<MTLBlitCommandEncoder> FrameBlit();		// blit encoder in the frame command buffer (ends the pass)
	void EndBlit( id<MTLBlitCommandEncoder> blit );	// ends a FrameBlit encoder (fence update, see m_fence)
	void TouchTexture( CMtlTex *tex );
	id<MTLRenderPipelineState> UtilPipeline( uint64 key, NSString *vs, NSString *fs, MTLRenderPipelineDescriptor *desc );

	// mtlshaders.mm
	void InitPipelineCache();
	void SavePipelineCache();
	void SavePipelineCacheAsync();
	void SaveRecipeList();
	id<MTLRenderPipelineState> GetPipeline( const MtlPipelineKey &key, CMtlShader *vs, CMtlShader *ps, IDirect3DVertexDeclaration9 *decl );
	id<MTLDepthStencilState> GetDepthStencil( const MtlDepthStencilKey &key );
	id<MTLSamplerState> GetSampler( const MtlSamplerKey &key );
};

// shader compile helpers (mtlshaders.mm)
bool MtlCompileShader( CMtlDevice *dev, CMtlShader *shader );

// IOSurface / GL interop (mtlinterop.mm)
bool MtlInteropInit();
bool MtlCreateSharedTexture( CMtlDevice *dev, CMtlTex *tex );
void MtlDestroySharedTexture( CMtlTex *tex );
id<MTLTexture> MtlSnapshotSharedTexture( CMtlDevice *dev, CMtlTex *tex, bool srgb );
void MtlRendererStarted();		// first frame presented: clears the launcher's Metal start mark
void MtlRendererDeviceReady();	// device and layer up: a normal quit from now on is not a failed start
extern std::atomic<int64> g_mtlLockCopyBytes;		// texture lock copies held (mtl_mem)
extern std::atomic<int64> g_mtlShaderTextBytes;		// shader source text freed after creation (mtl_mem)
void MtlTestPipelineKey( CMtlDevice *dev, IDirect3DDevice9 *d3d );	// -mtl_test_pipelinekey

// Logging
void MtlLog( const char *fmt, ... ) __attribute__( ( format( printf, 1, 2 ) ) );
extern ConVar mtl_debug;

#endif // TOMETAL_MTLINTERNAL_H
