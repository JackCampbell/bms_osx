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
#include <condition_variable>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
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
int MtlFenceMode();		// mtl_fence: 0 off, 1 per-texture dependency fences (default), 2 one fence ordering every encoder

// ToGL's GL texture for this format has no alpha (GL_RGB8, GL_RGB5, ...): sampling reads alpha 1 and, as a
// render target, blending sees a destination alpha of 1.
inline bool MtlRgbOnly( const MtlFormatInfo *f ) { return f->hasSwizzle && f->swizzle.alpha == MTLTextureSwizzleOne; }

// ------------------------------------------------------------------------------------------------
// Resources
// ------------------------------------------------------------------------------------------------

struct CMtlDevice;

// An encoder of the frame command buffer (or the upload command buffer's blit), for dependency tracking:
// its id and the frame serial of the command buffer that holds it. id 0 = none.
struct MtlEncRef
{
	uint64	id;
	uint64	serial;
};
static const uint64 kMtlUploadEnc = ~0ull;	// MtlEncRef::id of the upload blit (m_uploadFence)
static const uint kMtlFencePool = 1024;		// encoder fences, by encoder id modulo this
static const uint kMtlPreWaitFrames = 300;		// CMtlDevice::m_passPreWaits: frames an unused entry is kept
static const uint kMtlPreWaitMax = 64;

// The present thread's mailbox (vsync off, mtl_present_thread 1). Present copies the finished backbuffer into a
// free staging slot inside the frame command buffer. When that command buffer completes, the slot becomes the
// newest finished frame; one still waiting goes back to free (the newer frame replaces it). The present thread
// always takes the newest finished frame, so it never waits behind the frames still queued on the GPU, and the
// render thread never waits for it. Slots: one per frame command buffer in flight being written
// (CMtlDevice::m_maxInflight, 3), the frame waiting, and the one the thread's present command buffer draws from.
// Shared (std::shared_ptr) with the completion handlers, which can run after the device is deleted.
static const int kMtlPresentSlots = 5;
struct MtlPresentMailbox
{
	enum State { kFree, kWriting, kReady, kReading };
	std::mutex				mutex;
	std::condition_variable	cv;
	State					state[kMtlPresentSlots] = {};
	uint64					frame[kMtlPresentSlots] = {};	// Present number copied into the slot
	uint					gen[kMtlPresentSlots] = {};		// generation it was copied in
	id<MTLTexture>			tex[kMtlPresentSlots];			// replaced only by the render thread, while it writes the slot
	int						ready = -1;			// newest finished frame, waiting for the thread
	int						reading = -1;		// the slot of the thread's present command buffer in flight
	double					readingSince = 0;
	uint					generation = 0;		// DrainPresentThread: frames copied before it are not shown
	// DrainPresentThread gave up waiting for the present in flight: that command buffer may never complete, and every
	// one behind it on the thread's queue would wait for it. The thread replaces its queue before its next present
	// (lane bms-metal-rv3, item 4: clearing reading alone let the next present go onto the stalled queue).
	bool					replaceQueue = false;
	bool					quit = false;
	uint64					replaced = 0;		// finished frames a newer one replaced before the thread took them
	uint64					failedFrames = 0, failedPresents = 0, lostPresents = 0;

	void FrameDone( int slot, uint g, bool failed );	// a frame command buffer that copied into slot completed
	void PresentDone( int slot, bool failed );			// the thread's present command buffer completed
};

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

	// Dependency tracking (CMtlDevice::TrackRead / TrackWrite, render thread only): the encoder that last
	// wrote any view of this texture, and the encoders that read any view of it since, oldest first.
	MtlEncRef				m_writer = { 0, 0 };
	// Every reader since the last write whose command buffer has not completed: no fixed cap. With 16, a
	// texture read by most passes overflowed ~12,800 times a second while walking, and its next writer then
	// waited for every unfinished encoder since (lane bms-metal-rv2, S4).
	std::vector<MtlEncRef>	m_readers;

	// A draw that samples this texture while its pass renders to it samples this copy, made when the pass was
	// (re)started for that draw (CMtlDevice::RestartPassForFeedback); m_feedbackPass is that pass's encoder id.
	CMtlTex					*m_feedbackCopy = nullptr;
	uint64					m_feedbackPass = 0;
	bool					m_feedbackCopyFailed = false;	// MtlNewFeedbackCopy failed: sample the texture itself

	// Skipped draws (CMtlDevice::DrawRequired, lanes bms-metal-rv3 item 3 and bms-metal-required): whether the texture
	// was ever read back to the CPU (GetRenderTargetData; the backbuffer's readbacks are captured frames instead): what
	// is drawn into such a target is kept, so no draw into it is skipped from then on. And the frame
	// (CMtlDevice::m_presentCount) in which a draw into it was left out (a readback in that frame logs it).
	bool					m_readBack = false;
	// A target the game renders once and then reuses (mtl_render_once_targets, matched by name at its first pass: Black
	// Mesa's static shadow map, which each light's later shadow updates copy from): no draw into it is skipped either.
	int8					m_renderOnce = -1;		// -1 not looked at yet
	uint64					m_skipFrame = ~0ull;
	// A view the game renders and samples in the same frame (mtl_hold_targets, matched by name at its first pass: the
	// water and reflective glass views): m_holdCopy is the image of the last frame that left no draw out of it, copied
	// at Present (CMtlDevice::SaveHeldTargets). A frame that left a draw out of it samples that copy (HeldImage).
	int8					m_hold = -1;			// -1 not looked at yet
	uint64					m_holdDrawnFrame = ~0ull;	// the frame (CMtlDevice::m_presentCount) a pass last rendered into it
	uint64					m_holdCopyFrame = 0;	// the frame whose image m_holdCopy holds
	CMtlTex					*m_holdCopy = nullptr;

	// Lazy MSAA resolve (CMtlDevice::ResolveForRead, mtl_msaa_lazy_resolve): m_resolve is older than the samples (a pass
	// stored them without resolving); m_resolveSrgb is that pass's attachment view (an sRGB view resolves in linear
	// space), m_staleKeyPS its first draw's pixel shader; m_resolvedByLearnPS: resolved at a pass's end because that
	// pass was learned to be followed by a read (CMtlDevice::m_resolveLearn), not read since.
	bool					m_resolveStale = false;
	bool					m_resolveSrgb = false;
	const void				*m_staleKeyPS = nullptr;
	const void				*m_resolvedByLearnPS = nullptr;
	bool					m_resolvedByLearn = false;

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
// A shader is made in two steps: creation (on shaderapi's thread) takes a copy of the D3D9 tokens and queues
// the translation (ToGL's translator, the MSL rewrite, the library lookup or compile start) on tometal's
// translation workers, or finds it in the translation cache. Everything below "translator output" is valid
// once m_xlatState is kMtlXlatDone: the draw path makes sure of that (MtlShaderReady) before it reads any of it.
enum { kMtlXlatQueued = 0, kMtlXlatRunning = 1, kMtlXlatDone = 2, kMtlXlatCancelled = 3 };

struct CMtlShader
{
	bool					m_bVertex = false;
	std::atomic<int>		m_xlatState{ kMtlXlatDone };
	std::atomic<int>		m_refs{ 1 };			// the owner's, plus one while the translation queue holds it
	std::vector<uint32>		m_tokens;				// the D3D9 tokens until translated
	bool					m_bXlatFailed = false;	// translation or rewrite failed: its draws are skipped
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
uint MtlTestLogQueryBegin();
void MtlProbeLog( const char *fmt, ... );
struct CMtlDevice;
void MtlTestLogQueryVariants( CMtlDevice *m, uint id );		// mtl_test_log_queries: an id for a query to log, or 0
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
	// A draw between BEGIN and END was left out for want of a pipeline (lane bms-metal-required): the count would be
	// short, so the query reports D3DERR_NOTAVAILABLE and the material system keeps the query's last result.
	bool					m_bSkippedDraw = false;
	uint					m_logId = 0;			// mtl_test_log_queries: this query's draws and result are logged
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
	float	zfix[3];		// precise depth: A, B, tolerance (MtlPreciseDepthParams); A = 0 leaves z as the shader wrote it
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

// What the command-buffer completion and drawable presented handlers write. Those run on Metal's threads and
// can run after the device is deleted (Shutdown waits for the last frame's command buffer, not for its
// handlers, nor for the display to release the last drawable), so they hold this, never the device
// (lane bms-metal-rv2 S3, code review S9). The device reads it through the references below.
struct MtlHandlerState
{
	std::atomic<uint64>			completedSerial{ 0 };		// newest finished frame command buffer
	std::atomic<uint64>			uploadCompletedSerial{ 0 };	// frame serial of the newest finished upload command buffer
	std::atomic<uint64>			gpuUs{ 0 };					// mtl_stats: GPU time of the frame command buffers
	std::atomic<uint64>			hitchGpuUs{ 0 };			// the hitch line: GPU time of the frame command buffers finished since the last present
	std::atomic<uint64>			hitchGpuMaxUs{ 0 };			// and the longest of them
	std::atomic<int>			drawablesInFlight{ 0 };		// drawables presented whose presented handler has not run
};

struct CMtlDevice
{
	std::shared_ptr<MtlHandlerState>	m_handlerState = std::make_shared<MtlHandlerState>();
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
	std::atomic<uint64>			&m_completedSerial = m_handlerState->completedSerial;
	dispatch_semaphore_t		m_inflight = nullptr;
	int							m_maxInflight = 3;
	// Occlusion split (mtl_occlusion_commit): after a pass that ended occlusion queries, the open command buffer is
	// committed when the next pass starts, so the GPU runs the queries now rather than after Present. The committed part hands its frames-in-flight
	// slot on to the rest of the frame (m_cmdSlotHandedOn): only the frame's last command buffer gives the slot back.
	std::shared_ptr<std::atomic<bool>>	m_cmdSignals;		// m_cmd's completed handler gives the slot back
	bool						m_cmdSlotHandedOn = false;	// the next BeginCommandBuffer takes no slot
	bool						m_splitAfterPass = false;	// an occlusion query ended in the open pass
	uint64						m_statOcclusionSplits = 0;
	void CommitForOcclusion();
	uint						m_nDrawsInPass = 0;
	// -mtl_pass_labels: why the next pass starts, and the open pass's first pixel shader.
	const char					*m_passStartReason = "other", *m_openPassReason = "other";
	char						m_passFirstShader[48] = {};

	// render pass targets as bound in the open encoder
	id<MTLTexture>				m_passColor[4] = { nil, nil, nil, nil };
	id<MTLTexture>				m_passColorResolve[4] = { nil, nil, nil, nil };
	id<MTLTexture>				m_passDepth = nil;
	bool						m_passHasStencil = false;
	uint						m_passWidth = 0, m_passHeight = 0;
	uint						m_passSamples = 1;
	CMtlTex						*m_passTex[5] = {};		// the open pass's colour attachments (0-3) and depth (4)
	uint						m_statFeedback = 0;		// passes restarted to sample a copy of one of their targets
	uint						m_statFeedbackBypass = 0;	// draws that sampled their own pass's target without the copy
	uint64						m_statFeedbackBypassTotal = 0;
	size_t						m_statMaxReaders = 0;		// mtl_stats: the longest reader list this second, and its texture
	char						m_statMaxReadersName[64] = "-";
	uint8						m_passRgbOnly = 0;	// bit i: m_passColor[i] has no alpha (MtlRgbOnly)
	// pending load-action clear for the next pass
	bool						m_pendingClearColor = false, m_pendingClearDepth = false, m_pendingClearStencil = false;
	MTLClearColor				m_pendingClearColorValue;
	double						m_pendingClearDepthValue = 1.0;
	uint32						m_pendingClearStencilValue = 0;

	// encoder dynamic state cache (reset when a pass begins)
	id<MTLRenderPipelineState>	m_encPipeline = nil;
	id<MTLDepthStencilState>	m_encDepthStencil = nil;
	float						m_vsZFix[3] = { 0.0f, 0.0f, 0.0f };	// precise-depth parameters last sent in MtlVSState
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
	std::atomic<uint>			m_shadersShipped{ 0 }, m_shadersCompiled{ 0 };
	// Compiled pipelines, persisted in the game's write path (mtlpipelines/<xx>.metalarchive): 256 small
	// archives by recipe hash, each rewritten as a pipeline is added (ArchiveAdd), so a pipeline that makes
	// its shard unwritable is left out without losing the rest, and no save rewrites everything.
	struct ArchiveShard
	{
		id<MTLBinaryArchive>	archive = nil;
		NSURL					*url = nil;
		bool					opened = false;
		std::mutex				openMutex;		// one opener per shard: a second one waits for it and takes its archive
	};
	ArchiveShard				m_shards[256];
	std::mutex					m_shardMutex;
	std::string					m_archiveDir;
	std::string					m_archivePrivateDir;		// <m_archiveDir>/.open-<pid>: the clones Metal reads (MtlOpenShard)
	std::atomic<uint>			m_archiveOpenSeq{ 0 };
	std::string					m_archiveGameMarker;		// <m_archiveDir>/.game-<pid>, while this game runs
	bool						m_archiveShared = false;	// another live game has a marker (under the directory lock)
	double						m_archiveSharedCheck = -1e9;
	id<MTLBinaryArchive> ArchiveFor( const MtlPipelineRecipe &r );		// opens the recipe's shard; nil without a cache
	id<MTLBinaryArchive> ShardAt( uint index );						// opens shard index; nil without a cache
	// Opens every shard on a background queue when the archive is set up (lane bms-r12-coldhitch): see ShardAt.
	dispatch_group_t			m_shardPrefetchGroup = nullptr;
	dispatch_queue_t			m_archiveQueue = nullptr;
	std::atomic<int>			m_archiveAdds{ 0 };
	struct ArchivePending { MtlPipelineRecipe recipe; MTLRenderPipelineDescriptor *desc; std::string what; };
	std::vector<ArchivePending>	m_archivePending[256];		// additions waiting for their shard's drain (m_shardMutex)
	bool						m_archiveScheduled[256] = {};	// a drain of that shard is on the archive queue (m_shardMutex)
	std::atomic<uint>			m_archiveTotalAdds{ 0 };
	uint						m_archiveSavedAdds = 0;
	std::unordered_map<MtlPipelineRecipe, id<MTLRenderPipelineState>, MtlKeyHash>	m_recipePipelines;	// guarded by m_pipelineMutex
	std::vector<MtlPipelineRecipe>	m_recipes;				// the persisted list plus this session's new ones
	std::unordered_set<MtlPipelineRecipe, MtlKeyHash>	m_recipeSet;	// m_recipes, plus bin/tometal_pipelines.bin's
	bool						m_recipesDirty = false;		// m_recipes has recipes the file lacks (m_pipelineMutex)
	dispatch_queue_t			m_recipeSaveQueue = nullptr;	// SaveRecipeList's writes
	std::atomic<int>			m_prebuildPending{ 0 };
	uint						m_prebuildDone = 0, m_prebuildFailed = 0, m_prebuildCompiled = 0;
	// Every block and completion handler of the startup pre-build is in this group; Shutdown stops the
	// loop and waits for the group before the device goes away.
	dispatch_group_t			m_prebuildGroup = nullptr;
	std::atomic<bool>			m_stopPrebuild{ false };
	// Per-map recipe lists (bin/tometal_maprecipes.bin, recorded with the shipped corpus). When a map starts loading
	// (PrebuildMap, from the engine's loading plaque) the startup pre-build takes that map's recipes first, so its
	// pipelines are built during its loading screen rather than skipped (pop-in) in its first seconds.
	std::unordered_map<std::string, std::vector<MtlPipelineRecipe>>	m_mapRecipes;
	std::deque<MtlPipelineRecipe>	m_prebuildFront;		// guarded by m_pipelineMutex
	std::deque<MtlPipelineRecipe>	m_prebuildQueue;		// the recipe lists still to pre-build (m_pipelineMutex)
	bool						m_prebuildLoopDone = true;	// the pre-build loop has no list left (m_pipelineMutex)
	double						m_prebuildT0 = 0;			// when the running pre-build loop started (m_pipelineMutex)
	// MSAA: the shipped lists hold 2x, 4x and 8x copies of the recipes that draw into the backbuffer
	// (metal/msaa_variants.py). Only the backbuffer's own sample count is pre-built: its copies wait here until a
	// backbuffer of that count is made (SetBackbufferSamples), and no other count's are built, as nothing draws them.
	std::map<uint, std::vector<MtlPipelineRecipe>>	m_msaaRecipes;	// shipped, not queued yet, by sample count (m_pipelineMutex)
	std::unordered_set<MtlPipelineRecipe, MtlKeyHash>	m_msaaOriginals;	// the 1x recipes those are copies of
	uint						m_backSamples = 1;			// (m_pipelineMutex)
	void SetBackbufferSamples( uint samples );
	void StartPrebuildLocked();		// runs the loop over m_prebuildFront and m_prebuildQueue, unless it is running
	void StartPrebuildLoopLocked( bool siblingLoop );	// one of them (the lists', or the siblings' beside it)
	bool						m_sibLoopDone = true;		// the siblings' loop is not running (m_pipelineMutex)
	// The loading map's recorded recipes that were not built when its load began (m_pipelineMutex). Each named load
	// replaces the set (its generation, m_mapGen), so a late completion of another map's recipe only counts if this
	// map needs that recipe too; the log says ready only if every one of them was built.
	std::unordered_set<MtlPipelineRecipe, MtlKeyHash>	m_mapWaiting;
	std::string					m_mapPrebuildName;
	uint						m_mapGen = 0, m_mapTotal = 0, m_mapBuilt = 0, m_mapFailed = 0;
	double						m_mapPrebuildT0 = 0;
	void PrebuildMap( const char *map );
	void MapNoteLocked( const MtlPipelineRecipe &r, bool built );	// r is done (built, failed, or not buildable ahead)
	// Siblings (lane bms-r12-prebuild): the recorded lists hold the pipelines a test session met, but a pipeline's dynamic
	// shader combos also follow runtime state of the view or area (water fog, cascaded shadows, the light buffer's
	// quality, depth into dest alpha, the fast path: mtlsiblingaxes.h), and 62% of a player's misses were a recorded
	// recipe with one of those flipped. So the recorded recipes whose shaders the game made (the startup shader preload
	// makes nearly all of them; a map load the rest) also get their siblings along those axes pre-built, from the shipped
	// libraries, after the lists, at most mtl_prebuild_siblings_inflight at a time and up to mtl_prebuild_siblings_max a
	// session. A recipe a draw uses for the first time, or a loading map lists, has its siblings put first. Only shaders
	// the game made are used (the material system makes every dynamic combo of a static combo it loads). Siblings skip the
	// local archive: Apple's per-app Metal cache makes a repeat build cheap. mtl_prebuild_siblings 0 turns it off.
	struct SibShader { uint16 file; int32 statik, dyn; uint32 attribMask, fragDataMask; uint8 attribMap[16]; };
	std::mutex					m_sibMutex;				// the members below up to m_prebuildSiblings
	std::unordered_map<uint64, SibShader>	m_sibShaders;		// shipped shaders made so far, by MSL hash
	std::unordered_map<uint64, std::unordered_map<int32, uint64>>	m_sibStatics;	// (file << 32 | static) -> dynamic combo -> hash
	std::unordered_set<uint64>	m_sibDirty;				// static combos registered since the last scan
	bool						m_sibScanScheduled = false;
	bool						m_sibStopped = false;	// Shutdown: no more scans
	std::atomic<bool>			m_sibListsReady{ false };	// InitPipelineCache has read the lists
	std::vector<MtlPipelineRecipe>	m_sibSources;			// recipes known (lists, map lists, this session's), indexed below
	std::unordered_map<uint64, std::vector<uint32>>	m_sibByHash;	// shader hash -> m_sibSources indices
	std::unordered_set<MtlPipelineRecipe, MtlKeyHash>	m_sibSourceSet;
	bool						m_sibIndexed = false;
	std::unordered_set<MtlPipelineRecipe, MtlKeyHash>	m_sibQueued;	// siblings generated (each once)
	dispatch_queue_t			m_sibQueue = nullptr;
	std::deque<MtlPipelineRecipe>	m_prebuildSiblings;		// guarded by m_pipelineMutex: after the front and the lists
	uint						m_sibBuilt = 0, m_sibCompiled = 0, m_sibSkipped = 0, m_sibFailed = 0, m_sibTotal = 0;	// (m_pipelineMutex)
	uint						m_sibUsed = 0;			// siblings a draw then used (m_pipelineMutex)
	std::unordered_set<MtlPipelineRecipe, MtlKeyHash>	m_sibBuiltSet;	// built siblings not used by a draw yet (m_pipelineMutex)
	uint						m_sibPending = 0;		// queued or building, not done (m_pipelineMutex)
	double						m_sibT0 = 0;			// when the pending batch began (m_pipelineMutex)
	std::atomic<int>			m_sibInFlight{ 0 };		// siblings handed to the compiler
	void SiblingRegister( const CMtlShader *sh );			// a shipped shader's translation is done (any thread)
	void SiblingScan();										// on m_sibQueue
	void SiblingIndexLocked();								// m_sibSources and m_sibByHash from the lists, once (m_sibMutex held)
	void SiblingUseLocked( const MtlPipelineRecipe &r );	// first use by a draw, or listed for a loading map (m_pipelineMutex held)
	void SiblingFlushUses();								// Present: the uses collected go to the sibling queue
	std::vector<MtlPipelineRecipe>	m_sibUsePending;		// (m_pipelineMutex)
	std::unordered_set<MtlPipelineRecipe, MtlKeyHash>	m_sibUseSeen;	// (m_pipelineMutex)
	void SiblingGenerateLocked( const MtlPipelineRecipe &r, std::vector<MtlPipelineRecipe> *out );	// m_sibMutex held
	void SiblingQueue( std::vector<MtlPipelineRecipe> &list, const char *why );	// takes m_pipelineMutex
	void SiblingDoneLocked( bool built, bool compiled, bool buildable, bool ours, const MtlPipelineRecipe &r );	// m_pipelineMutex held
	void SiblingShutdown();									// before the pre-build group is waited for
	// Pipelines the render thread found missing are built off it (mtl_async_pipelines): the draws that need one
	// are skipped until it is ready, as GL drivers skip ahead of their own compiles, instead of the render thread
	// waiting tens to hundreds of ms for the compiler. m_pendingRecipes also holds the pre-build's pipelines in
	// flight, so neither builds what the other is building. Shutdown waits for m_asyncGroup.
	// Each recipe being built has one owner, the claim's token: only the owner submits it, publishes it and ends the
	// claim (lane bms-metal-rv3, item 5). The pre-build claims a recipe before its archive lookup and submits it to the
	// compiler later (after a free slot); until then a draw that needs it takes the claim over and builds it itself
	// (promotes it, item 9). A draw whose output must not be skipped (DrawRequired) waits for a submitted build.
	struct PendingBuild
	{
		uint64	token = 0;
		bool	submitted = false;	// handed to the Metal compiler
		bool	gaveUp = false;		// a draw waited 5 s for it: later draws are skipped until it is done, not waited for
		bool	urgent = false;		// a draw needs it (counted in m_urgentBuilds until the claim ends): the pre-build holds back
	};
	std::unordered_map<MtlPipelineRecipe, PendingBuild, MtlKeyHash>	m_pendingRecipes;	// guarded by m_pipelineMutex
	uint64						m_buildTokens = 0;			// (m_pipelineMutex)
	std::condition_variable		m_pipelineBuilt;			// a claim ended (m_pipelineMutex)
	uint64 ClaimLocked( const MtlPipelineRecipe &r );		// a new claim (r neither built nor claimed), its token
	bool OwnsLocked( const MtlPipelineRecipe &r, uint64 token ) const;
	// Ends the claim with a result: a pipeline is kept unless one is there already, a failure (nil) only if nothing is
	// (a failure never replaces a pipeline). Returns what r has now.
	id<MTLRenderPipelineState> PublishLocked( const MtlPipelineRecipe &r, id<MTLRenderPipelineState> pso, uint64 token, bool keepRecipe );
	void ReleaseLocked( const MtlPipelineRecipe &r, uint64 token );	// ends the claim without a result
	void MarkUrgentLocked( PendingBuild &b );		// a draw wants it first (once per claim)
	dispatch_group_t			m_asyncGroup = nullptr;
	std::atomic<int>			m_urgentBuilds{ 0 };		// claims a draw is waiting on (PendingBuild::urgent): the pre-build holds back
	bool						m_drawPipelinePending = false;	// set by GetPipeline: the draw's pipeline is still being built
	// What a draw does while its pipeline is missing (DrawRequired, lanes bms-metal-rv3 item 3 and bms-metal-required):
	// - built in the frame (kMtlWaitBlock): stencil writes, draws into a target that is read back or rendered once
	//   (mtl_render_once_targets), and every draw of a captured frame (the engine's screenshots, building_cubemaps);
	// - waited for within a per-frame budget, then skipped: occlusion-query draws (mtl_wait_query_ms; a query with a
	//   skipped draw reports "not available"), depth-only draws and draws into other off-screen targets
	//   (mtl_wait_offscreen_ms; these targets are drawn again on later frames), and opaque depth-writing colour draws
	//   into the backbuffer or the G-buffer, the walls, props and characters of the scene (mtl_wait_scene_ms, lane
	//   bms-r12-skyflash: one left out shows the sky drawn before it, or black, where a wall should be);
	// - skipped at once (no reason): the rest (blended and other draws), as before.
	enum { kReqQuery, kReqStencil, kReqDepth, kReqTarget, kReqCapture, kReqReadback, kReqScene, kReqCount };
	static constexpr double kMtlWaitBlock = -1.0;
	const char *DrawRequired( const DWORD *rs, const MtlPipelineKey &key, int *pWhy, double *pWaitMs );
	std::atomic<int>			m_captureFrames{ 0 };		// frames still to be drawn whole (CaptureFrame)
	bool						m_buildingCubemaps = false;	// the engine's building_cubemaps (read at each Present)
	bool						m_passOffscreen = false;	// the open pass renders to a target other than the backbuffer
	bool						m_passReadback = false;		// one of its targets is read back or rendered once (m_readBack, m_renderOnce)
	bool						m_passScene = false;		// it draws the scene: into the backbuffer or the G-buffer (_rt_gbDepthRT, _rt_gbNormal)
	int							m_drawReq = -1;				// the reason DrawRequired gave for the draw's pipeline
	double						m_frameWaitMs[3] = {};		// this frame's budgeted waits: [0] off-screen and depth, [1] queries, [2] scene
	static int BudgetSlot( int required ) { return required == kReqQuery ? 1 : required == kReqScene ? 2 : 0; }	// m_frameWaitMs index of a reason
	void ChargeBudgetWait( int required, double ms ) { m_frameWaitMs[BudgetSlot( required )] += ms; m_statBudgetMs += ms; }
	// A depth-only draw (or an off-screen draw that writes depth, such as a G-buffer draw) left out this frame: a later
	// draw of the same geometry against the same depth buffer that tests depth without writing it (or with D3DCMP_EQUAL)
	// would draw unmasked, so it is left out too (cleared at Present).
	struct SkippedDepthDraw { void *ib, *vb; uint vbOffset, indexOffset, indexCount; int baseVertex; void *depth; };
	std::vector<SkippedDepthDraw>	m_skippedDepthDraws;
	// -gl_trace_frames: the targets of this frame's skipped draws and why (a GL_SKIPTARGETS line at Present).
	struct FrameSkip { CMtlTex *tex; int why; uint count; };
	std::vector<FrameSkip>		m_frameSkips;
	uint64						m_statRequired[kReqCount] = {};	// draws built or waited for in the frame (kMtlWaitBlock), by reason
	uint64						m_statRequiredWaits = 0;	// of those, waits for a build already in flight
	double						m_statRequiredMs = 0;
	uint64						m_statBudgetHits[kReqCount] = {};	// budgeted draws whose pipeline was ready within the wait
	uint64						m_statBudgetSkips[kReqCount] = {};	// budgeted draws left out after it
	double						m_statBudgetMs = 0;			// time spent in those waits
	uint64						m_statQueriesNotAvailable = 0;	// queries that reported "not available" for a skipped draw
	uint64						m_statDependentSkips = 0;	// draws left out after their depth-only draw (m_skippedDepthDraws)
	uint64						m_statPromoted = 0;			// pre-build claims a draw took over
	uint64						m_statUrgent = 0;			// in-flight pre-build claims a draw asked for first
	uint64						m_statIncompleteReadbacks = 0;	// readbacks of a target that had a draw left out that frame
	std::vector<CMtlTex *>		m_holdTargets;				// mtl_hold_targets seen so far (SaveHeldTargets)
	uint64						m_statHeldFrames = 0, m_heldCountedFrame = ~0ull;	// frames that sampled a held image (HeldImage)
	uint						m_statAsyncBuilds = 0;		// mtl_stats: render-thread misses sent off the thread this second
	uint						m_statPendingSkips = 0;		// draws skipped this second because their pipeline was being built
	uint64						m_statPendingSkipsTotal = 0, m_statAsyncBuildsTotal = 0;
	uint						m_frameSkippedDraws = 0;	// draws left out this frame for want of a pipeline (-gl_trace_frames: GL_SKIPPED)
	uint64						m_framesWithSkips = 0, m_skippedDrawsTotal = 0;
	// bin/tometal_pipelines.metalarchive: the recorded pipelines compiled offline (metal-tt) for the Apple GPU
	// families, tried before the local archive; a miss (another GPU or OS compiler) falls back to the local
	// archive and then to a background build.
	id<MTLBinaryArchive>		m_shippedArchive = nil;
	std::atomic<uint>			m_statShippedHits{ 0 }, m_statShippedMisses{ 0 };
	id<MTLRenderPipelineState> NewPipelineFromArchives( MTLRenderPipelineDescriptor *desc, id<MTLBinaryArchive> local, bool *pShipped );
	int							m_preloadLinked = 0;		// pairs collected by StopShaderPreloadWorker, for the next Collect

	// shaderapi's background shader preload (ToGL's preload worker contract): pairs whose libraries
	// are still compiling on the Metal compiler service; collected once both are done.
	struct PreloadPair { IDirect3DVertexShader9 *vs; IDirect3DPixelShader9 *ps; };
	std::vector<PreloadPair>	m_preloadPending;
	bool						m_bPreloadWorker = false;
	uint						m_drawsOrClears = 0;		// ToGL's g_nTotalDrawsOrClears: DrawIndexedPrimitive + Clear calls this frame
	uint64						m_presents = 0;				// ToGL's GLMContext::m_nCurFrame
	uint64						m_shaderCreateUs = 0;		// this frame's shader creation time (shaderapi's thread)
	uint						m_shaderCreates = 0;
	// Ordering between encoders. Render targets are written and read through different texture objects (sRGB
	// views and the base texture), and Metal's hazard tracking between a view and its parent cannot be relied
	// on: without explicit ordering a copy or a pass sometimes started before the last tiles of the pass it
	// read were stored (screenshots with a black or stale bottom-right region).
	// mtl_fence 1 (default): every encoder gets an id and updates its own fence (m_encFences[id % pool]) when
	// it ends; each texture remembers its last writer and its readers since (CMtlTex::m_writer, m_readers),
	// whatever view they used. An encoder that reads a texture waits for its writer; one that writes it waits
	// for its writer and readers. Independent passes overlap.
	// mtl_fence 2: one fence (m_fence) orders every encoder after the one before it.
	id<MTLFence>				m_fence = nil;
	id<MTLFence>				m_encFences[kMtlFencePool];
	uint64						m_encFenceId[kMtlFencePool] = {};		// encoder id that last took the slot
	uint64						m_encFenceSerial[kMtlFencePool] = {};	// and its frame serial
	id<MTLFence>				m_uploadFence = nil;	// the upload blits, chained one after another
	std::atomic<uint64>			&m_uploadCompletedSerial = m_handlerState->uploadCompletedSerial;
	uint64						m_encCount = 0;			// encoder ids handed out
	uint64						m_curEnc = 0;			// the open frame encoder (0: none)
	int							m_curEncMode = 0;		// mtl_fence when it began
	id<MTLRenderCommandEncoder>	m_curRender = nil;		// it, if it is a render pass...
	id<MTLBlitCommandEncoder>	m_curBlit = nil;		// ...or a blit
	// The encoder (m_curEnc) or upload blit (m_uploadBlitSeq) that last waited for each fence slot (the upload
	// fence is slot kMtlFencePool): an encoder waits for a slot once, however many waits it asks for. The 32-entry
	// lists these replace stopped remembering past 32, so the same fence could be waited for again.
	uint64						m_slotWaitedBy[kMtlFencePool + 1] = {};
	uint64						m_slotUploadWaitedBy[kMtlFencePool + 1] = {};
	uint64						m_uploadBlitSeq = 0;
	int							m_uploadMode = 0;		// mtl_fence when m_uploadBlit began
	uint						m_statFenceWaits = 0;
	uint						m_statMidPassWaits = 0;		// waits encoded after a draw of the pass (mtl_fence_midpass 0)
	uint						m_statDepBreaks = 0;		// passes restarted to wait at their start (mtl_fence_midpass 1)
	// Learned start-of-pass waits (mtl_fence_prewait, with mtl_fence 1). A pass restarted for a dependency
	// (DrawNeedsNewPass) records the texture it waited for against the pass's first target and the pixel shader of
	// its first draw; a later pass with the same target and first pixel shader waits for the texture's writer at that
	// first draw, before anything is drawn, as the restarted pass would have, and is not broken. Black Mesa's light
	// buffer samples each light's shadow map and the composite samples the light buffer this way, several times a
	// frame. Waiting earlier only adds ordering (for encoders already encoded or committed, as WaitFor does); a
	// texture not learned yet still restarts the pass. An entry lapses kMtlPreWaitFrames frames after a pass last
	// sampled the texture it waited for. The shader is only a key, never dereferenced.
	struct PassPreWait { CMtlTex *target; const void *ps; CMtlTex *tex; uint64 lastUse; };
	std::vector<PassPreWait>	m_passPreWaits;
	const void					*m_passFirstPS = nullptr;	// the open pass's first draw's pixel shader (once it had one)
	bool						m_passPreWaitDone = false;	// the open pass's learned waits were looked up
	CMtlTex						*m_passPreWaited[8] = {};	// the open pass's learned waits (refreshed when sampled)
	bool						m_passPreWaitedEncoded[8] = {};	// ...and whether a fence wait was encoded for it
	int							m_nPassPreWaited = 0;
	uint						m_statPreWaits = 0;			// learned waits encoded at a pass's start
	uint						m_statPreWaitsSampled = 0;	// of those, for a texture the pass then sampled
	// mtl_stats: attachment bytes the open pass loads, stores and resolves (render area x samples x pixel size, before
	// the GPU's own compression), added to the second's totals when it ends; passes ended with no draw counted apart.
	// See m_passBox for the area.
	// Bytes per pixel of the render area; the area counted is the whole target for a pass that clears by load action,
	// else the box its draws covered (viewport and scissor): Apple GPUs skip the tiles no draw touches.
	uint64						m_passLoadBpp = 0, m_passStoreBpp = 0, m_passResolveBpp = 0;
	bool						m_passClears = false;		// the open pass clears an attachment (load action)
	int							m_passBox[4] = {};			// x0, y0, x1, y1 its draws covered (x1 <= x0: none)
	int							m_encScissor[4] = {};		// the encoder's scissor box (FlushDrawState)
	void AddPassBox( int x0, int y0, int x1, int y1 );
	uint64						m_statLoadBytes = 0, m_statStoreBytes = 0, m_statResolveBytes = 0;
	uint64						m_statEmptyPassBytes = 0;	// load + store of passes ended with no draw and no clear
	uint						m_statEmptyPasses = 0;
	// mtl_stats: why a pass started after another on the same colour textures: only another view of them (the sRGB
	// write state), another depth buffer, or the same attachments (a restart or a clear); the targets of the last pass.
	uint						m_statNewSrgbView = 0, m_statNewDepth = 0, m_statNewSame = 0;
	CMtlTex						*m_lastPassTex[5] = {};
	id<MTLTexture>				m_lastPassView[4] = {};
	// Lazy MSAA resolve (mtl_msaa_lazy_resolve 1): a pass stores multisampled colour without resolving it unless a read
	// of the resolved texture is known to follow (ResolveForRead before StretchRect, readbacks and Present ends the pass
	// with the resolve) or was learned to follow a pass of this target and first pixel shader; a read of a stale
	// resolve first resolves it in a pass of its own (load, store and resolve, nothing drawn) and learns that pass.
	// macOS's OpenGL resolves only when the game blits; resolving at every pass end cost about 4 ms a frame at 8x.
	struct ResolveLearn { CMtlTex *tex; const void *ps; uint64 lastUse; };
	std::vector<ResolveLearn>	m_resolveLearn;
	uint8						m_passLazyResolveMask = 0;	// the open pass's MSAA colour attachments (store action Unknown)
	uint8						m_passResolveHint = 0;		// of those, to resolve when it ends
	bool						m_passSrgb = false;			// the open pass's sRGB write state (its attachment views)
	uint						m_passResolveSampleBytes[4] = {};
	uint						m_statResolvesHint = 0, m_statResolvesLearned = 0, m_statResolvesSkipped = 0, m_statResolvesLate = 0;
	void ResolveForRead( CMtlTex *tex );
	bool ResolveLearned( CMtlTex *tex, const void *ps, bool refresh );
	void LearnPreWait( CMtlTex *tex );
	void PreWaitForPass( const void *ps );	// at the pass's first draw, before it is encoded
	void ForgetTexture( CMtlTex *tex );		// a texture is destroyed: drop it from the learned tables and the pass's targets
	std::atomic<uint64>			&m_statGpuUs = m_handlerState->gpuUs;
	uint64						m_statInflightWaitUs = 0;	// mtl_stats: render thread waiting for a free frame
	// The hitch line (mtl_hitch_ms): what the render thread waited for on the CPU since the last present (lane
	// bms-r12-playhitch). Free frame: a frame command buffer to finish (the GPU is behind); readbacks: a command
	// buffer committed and waited for (GetRenderTargetData, texture locks of render targets); serials: occlusion
	// query answers asked for with a flush.
	uint64						m_hitchInflightUs = 0, m_hitchReadbackUs = 0, m_hitchSerialUs = 0;
	uint						m_hitchReadbacks = 0, m_hitchSerialWaits = 0;
	double						m_presentReturnTime = 0;	// IDirect3DDevice9::Present returned (the hitch line: the job's work after it)
	uint64						m_hitchLookupUs = 0;		// GetPipeline's archive lookups (shard opens included) for new pipelines
	uint						m_hitchLookups = 0;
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
	// Visibility counting on the open encoder (lane bms-r12-proppop). setVisibilityResultMode:Disabled takes an offset, and
	// Apple GPUs (seen on an M5 Pro) write the pass's count for that offset when the pass ends: "Disabled offset:0" put a 0
	// over slot 0, the first occlusion query of the frame, whenever a later pass ended a query. The occlusion tracker then
	// hid whatever owned that slot (a prop or an NPC re-queried every frame stayed hidden). Counting is therefore turned off
	// at the offset the encoder last counted into, whose count it does not change (int35/vistest/vistest3.m).
	uint64						m_statSlotCounts[2][2] = {};	// mtl_queries: counts read from [slot 0, other slots][all, zero]
	void CountSlot( uint slot, uint64 count ) { m_statSlotCounts[slot ? 1 : 0][0]++; if ( !count ) m_statSlotCounts[slot ? 1 : 0][1]++; }
	uint						m_encVisOffset = ~0u;	// byte offset of the encoder's last Counting call; ~0u: none yet
	void SetVisCounting( uint slot );
	void SetVisDisabled();

	// present
	uint						m_backbufferWidth = 0, m_backbufferHeight = 0;
	bool						m_vsync = false;
	std::atomic<int>			&m_drawablesInFlight = m_handlerState->drawablesInFlight;
	uint64						m_presentsDropped = 0;
	uint64						m_statShownLast = 0, m_statOnScreenLast = 0;	// mtl_stats: MtlCountShown totals at the last print
	uint64						m_presentCount = 0;

	// The present thread (vsync off, mtl_present_thread 1), fed through a mailbox (MtlPresentMailbox).
	std::thread					m_presentThread;
	std::shared_ptr<MtlPresentMailbox>	m_mailbox;			// shared with the handlers, which can outlive the device
	id<MTLCommandQueue>			m_presentQueue = nil;		// the thread's own queue: a drawable the display still holds
															// never stalls the frames behind it
	id<MTLRenderPipelineState>	m_presentPipeline = nil;	// drawable blit, made on the render thread
	id<MTLSamplerState>			m_presentNearest = nil, m_presentLinear = nil;
	std::atomic<uint64>			m_presentThreadShown{ 0 }, m_presentThreadNoDrawable{ 0 }, m_presentThreadWaitUs{ 0 };
	std::atomic<uint64>			m_presentThreadStale{ 0 };	// frames whose drain came while the thread waited for a drawable
	uint64						m_statPresentReplacedLast = 0, m_statPresentFailedLast = 0;	// mtl_stats: mailbox totals at the last print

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
	// bForClear (Clear only): if the bound targets need a new pass, end the open one and note the new pass's targets
	// and size without opening it (m_enc nil, m_passDeferred), so a whole-target clear can open it with clear load
	// actions instead of after an empty pass that loads and stores them.
	void EnsurePass( bool bForClear = false );
	bool						m_passDeferred = false;
	void Commit( bool bWait );
	void Present();
	void EncodeDrawableBlit( id<MTLCommandBuffer> cmd, bool inFrame, CMtlTex *srcTex, id<MTLTexture> src, id<CAMetalDrawable> drawable, id<MTLRenderPipelineState> pso, id<MTLSamplerState> nearest, id<MTLSamplerState> linear );
	void StartPresentThread();
	void StopPresentThread();
	void PresentThreadMain();
	void DrainPresentThread();		// frames copied so far are not shown; waits for the thread's present in flight
	void FlushDrawState();
	bool EncodeDraw( MTLPrimitiveType prim, uint vertexStart, uint vertexCount, id<MTLBuffer> indexBuf, uint indexOffset, MTLIndexType indexType, uint indexCount, int baseVertex );
	void Clear( DWORD Count, const D3DRECT *pRects, DWORD Flags, D3DCOLOR Color, float Z, DWORD Stencil );
	void *RingAlloc( uint size, uint align, id<MTLBuffer> *pBuf, uint *pOffset );
	void Retire( id obj );
	void ReapGraveyard();
	uint64 CompletedSerial() const { return m_completedSerial.load( std::memory_order_acquire ); }
	void WaitForSerial( uint64 serial );
	id<MTLBlitCommandEncoder> UploadBlit();		// blit encoder in the upload command buffer
	id<MTLBlitCommandEncoder> UploadBlitFor( CMtlTex *tex );	// the same, ordered after what tex depends on (TrackUploadWrite)
	void EndUploadBlit();
	uint						m_uploadBlitOps = 0;	// copies in m_uploadBlit
	id<MTLBlitCommandEncoder> FrameBlit();		// blit encoder in the frame command buffer (ends the pass)
	void EndBlit( id<MTLBlitCommandEncoder> blit );	// ends a FrameBlit encoder (fence update, see m_fence)
	void TouchTexture( CMtlTex *tex );
	// Dependency tracking (see m_encFences)
	void BeginEncoder( id<MTLRenderCommandEncoder> render, id<MTLBlitCommandEncoder> blit );	// after creating a frame encoder
	void EndEncoder();				// before its endEncoding
	void TrackRead( CMtlTex *tex );		// the open frame encoder reads (samples, copies from) tex
	void TrackWrite( CMtlTex *tex );	// the open frame encoder writes (renders into, copies to) tex
	bool UploadNeedsFrame( CMtlTex *tex );	// an upload of tex cannot go into the upload command buffer
	void TrackUploadWrite( CMtlTex *tex );	// the upload blit writes tex
	void WaitFor( const MtlEncRef &ref, bool upload );
	void CountFeedbackBypass( CMtlTex *tex );
	void SaveHeldTargets();			// Present: copy the hold targets this frame rendered completely
	CMtlTex *HeldImage( CMtlTex *tex );	// what a draw samples for tex: its held copy if this frame left a draw out of it
	void WaitFence( id<MTLFence> fence, uint32 slot, bool upload );
	void AddReader( CMtlTex *tex );
	bool RefNeedsWait( const MtlEncRef &ref ) const;	// WaitFor would encode a wait in the open render pass
	bool DrawNeedsNewPass();		// the next draw samples a texture whose writer the open pass did not wait for at its start
	bool IsPassTarget( const CMtlTex *tex ) const;
	bool DrawSamplesPassTarget();	// the next draw samples a texture the open pass renders to, without a copy for this pass
	void RestartPassForFeedback();	// copy those textures as they are now and restart the pass, which samples the copies
	id<MTLRenderPipelineState> UtilPipeline( uint64 key, NSString *vs, NSString *fs, MTLRenderPipelineDescriptor *desc );

	// mtlshaders.mm
	void LogSession();
	void InitPipelineCache();
	void SavePipelineCache();
	void SavePipelineCacheAsync();
	void SaveRecipeList( bool wait );
	// The pipeline for a draw; nil while it is built in the background (the draw is skipped). required >= 0 (DrawRequired's
	// reason): waitMs kMtlWaitBlock builds it here (or waits for its build in flight); waitMs >= 0 sends it to the
	// background first and waits that long at most for it (or for its build in flight), then skips the draw.
	id<MTLRenderPipelineState> GetPipeline( const MtlPipelineKey &key, CMtlShader *vs, CMtlShader *ps, IDirect3DVertexDeclaration9 *decl, int required = -1, double waitMs = 0 );
	id<MTLDepthStencilState> GetDepthStencil( const MtlDepthStencilKey &key );
	id<MTLSamplerState> GetSampler( const MtlSamplerKey &key );
};

// shader compile helpers (mtlshaders.mm)
bool MtlCompileShader( CMtlDevice *dev, CMtlShader *shader );
bool MtlShaderCompileDone( CMtlShader *shader );		// no wait: false while its library is still compiling
void MtlShaderWaitReady( CMtlShader *shader );			// translates it here if no worker has started it, else waits
inline void MtlShaderReady( CMtlShader *shader )		// before anything reads the translator's output
{
	if ( shader && shader->m_xlatState.load( std::memory_order_acquire ) != kMtlXlatDone )
		MtlShaderWaitReady( shader );
}
void MtlReleaseShader( CMtlShader *shader );			// the owner's reference (a queued translation is cancelled)
void MtlShaderCacheInit( CMtlDevice *dev );				// the translation cache and workers (InitPipelineCache)
void MtlShaderCacheSave( bool wait );					// append this session's new translations to the cache file
void MtlShaderWorkersStop();							// Shutdown: workers finish their shader and exit
void MtlRemoveTree( const char *dir );						// mtlshaders.mm
void MtlShaderCacheShutdown();							// Shutdown, after the last save: the cache's work is done, its state cleared
void MtlShaderTakeStats( uint64 *waitUs, uint *waits, uint *inline_ );	// this frame's draw-path waits for translations
void MtlShaderStatsLine( char *buf, int len );			// mtl_stats: translations so far
CMtlTex *MtlNewFeedbackCopy( CMtlTex *tex, const char *name = "feedback copy" );	// mtlresources.mm: a sampled-only texture tex can be copied into

// IOSurface / GL interop (mtlinterop.mm)
bool MtlInteropInit();
bool MtlCreateSharedTexture( CMtlDevice *dev, CMtlTex *tex );
void MtlDestroySharedTexture( CMtlTex *tex );
id<MTLTexture> MtlSnapshotSharedTexture( CMtlDevice *dev, CMtlTex *tex, bool srgb );	// the caller waits for the upload fence
bool MtlUISnapshotOnQueue();	// mtl_ui_snapshot: 1 copies in the upload command buffer, 0 on its own queue with a CPU wait
void MtlCountShown( double presentedTime );	// a drawable was presented (its presented handler)
void MtlRendererStarted();		// first frame presented: clears the launcher's Metal start mark
void MtlRendererDeviceReady();	// device and layer up: a normal quit from now on is not a failed start
extern std::atomic<int64> g_mtlLockCopyBytes;		// texture lock copies held (mtl_mem)
extern std::atomic<int64> g_mtlShaderTextBytes;		// shader source text freed after creation (mtl_mem)
void MtlTestPipelineKey( CMtlDevice *dev, IDirect3DDevice9 *d3d );	// -mtl_test_pipelinekey

// Logging
void MtlLog( const char *fmt, ... ) __attribute__( ( format( printf, 1, 2 ) ) );
void MtlLogQuiet( const char *fmt, ... ) __attribute__( ( format( printf, 1, 2 ) ) );	// stdout only unless mtl_log_console / mtl_debug
extern ConVar mtl_debug;

#endif // TOMETAL_MTLINTERNAL_H
