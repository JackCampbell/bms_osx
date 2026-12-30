//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Hardware occlusion queries for bounding boxes, issued with a unit cube proxy mesh. viewrender.cpp
//			asks IsBoxVisible before it draws an opaque model and skips the model when its box was hidden.
//			The answer comes from an earlier frame.
//
//=============================================================================//

#include "cbase.h"
#include "clienteffectprecachesystem.h"
#include "appframework/IAppSystem.h"
#include "materialsystem/imesh.h"
#include "materialsystem/imaterial.h"
#include "mathlib/vplane.h"
#include "mathlib/vmatrix.h"
#include "tier1/utlhashtable.h"
#include "vstdlib/random.h"
#ifdef OSX
#include "view.h"
#else
#line 15
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define OCCLUSIONTRACKER_INTERFACE_VERSION "OcclusionTracker001"

#ifdef _MSC_VER
class __declspec(novtable) IOcclusionTracker : public IAppSystem
#else
abstract_class IOcclusionTracker : public IAppSystem
#endif
{
public:
	virtual ~IOcclusionTracker() {}

	virtual void LevelInit() = 0;
	virtual void LevelShutdown() = 0;
	virtual void BeginView( short nViewType, int nViewId, const VPlane &plane, bool bAllowNewQueries ) = 0;
	virtual void EndView() = 0;
	virtual bool IsBoxVisible( short nType, int nId, const Vector &mins, const Vector &maxs ) = 0;
};

CLIENTEFFECT_REGISTER_BEGIN( PrecacheOcclusionTracker )
CLIENTEFFECT_MATERIAL( "engine/occlusionproxy" )
CLIENTEFFECT_MATERIAL( "engine/occlusionproxy_countdraw" )
CLIENTEFFECT_REGISTER_END()

#ifdef OSX
// Off by default on the Mac. The tracker hides a model after its proxy box has been blocked
// from view for a while and shows it again only when a later GPU query, issued at least one frame earlier, counts
// pixels for it: a model stepped out to, or turned towards, stays missing for 2-4 frames. On Apple GPUs turning it
// off costs no frame rate (back-to-back on/off pairs: tracker off 0-7% faster, worst frames no worse), so nothing
// pops in. 1 turns it on.
ConVar r_occlusion_tracker_enabled( "r_occlusion_tracker_enabled", "0", FCVAR_ARCHIVE );
#else
#line 43
ConVar r_occlusion_tracker_enabled( "r_occlusion_tracker_enabled", "1", FCVAR_ARCHIVE );
#line 43
#endif

unsigned int HashFNV1a( const void *pData, unsigned int nLength );

struct OcclusionKey_t
{
	OcclusionKey_t() {}
	short	m_nViewType;								// 0 main, 1 reflection, 2 refraction, 3 sun shadow, 4 light shadow
	short	m_nType;									// 0 = opaque model, 3 = static prop
	int		m_nViewId;
	int		m_nId;
};

struct OcclusionKeyHash
{
	OcclusionKeyHash() {}
	unsigned int operator()( const OcclusionKey_t &key ) const { return HashFNV1a( &key, sizeof( key ) ); }
};

struct OcclusionKeyEqual
{
	bool operator()( const OcclusionKey_t &a, const OcclusionKey_t &b ) const
	{
		return a.m_nViewType == b.m_nViewType && a.m_nType == b.m_nType && a.m_nViewId == b.m_nViewId && a.m_nId == b.m_nId;
	}
};

struct OcclusionEntry_t
{
	OcclusionEntry_t() :
		m_hQuery( INVALID_OCCLUSION_QUERY_OBJECT_HANDLE ),
		m_nIssuedFrame( -1 ),
		m_nResultFrame( -1 ),
		m_nPixels( -1 ),
		m_nVisibleFrames( 0 ),
		m_nHiddenFrames( 0 ),
		m_bHasResult( false ),
		m_bVisible( true )
	{
	}

	OcclusionQueryObjectHandle_t	m_hQuery;
	int								m_nIssuedFrame;
	int								m_nResultFrame;
	int								m_nPixels;
	unsigned char					m_nVisibleFrames;
	unsigned char					m_nHiddenFrames;
	bool							m_bHasResult;
	bool							m_bVisible;
};

struct PendingOcclusionDraw_t
{
	PendingOcclusionDraw_t() {}
	OcclusionKey_t	m_Key;
	Vector			m_vecCenter;
	Vector			m_vecExtents;
};

class COcclusionTracker : public IOcclusionTracker
{
public:
	COcclusionTracker();
	virtual ~COcclusionTracker();

	virtual bool Connect( CreateInterfaceFn factory );
	virtual void Disconnect();
	virtual void *QueryInterface( const char *pInterfaceName );
	virtual InitReturnVal_t Init();
	virtual void Shutdown();
	virtual const AppSystemInfo_t *GetDependencies();
	virtual AppSystemTier_t GetTier();
	virtual void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName );

	virtual void LevelInit();
	virtual void LevelShutdown();
	virtual void BeginView( short nViewType, int nViewId, const VPlane &plane, bool bAllowNewQueries );
	virtual void EndView();
	virtual bool IsBoxVisible( short nType, int nId, const Vector &mins, const Vector &maxs );

private:
	void UpdateQuery( OcclusionEntry_t *pEntry );
	bool IsVisible( OcclusionEntry_t *pEntry );
	void IssueQuery( IMatRenderContext *pRenderContext, OcclusionEntry_t *pEntry, const Vector &vecCenter, const Vector &vecExtents );
	void FreeQuery( OcclusionEntry_t *pEntry );
	OcclusionEntry_t *GetEntry( const OcclusionKey_t &key );

	bool			m_bEnabled;
	bool			m_bActive;
	bool			m_bAllowNewQueries;
	int				m_nLastCleanupFrame;
	unsigned short	m_nViewType;
	int				m_nViewId;
	VPlane			m_Plane;
	IMaterial		*m_pMaterial;
	IMesh			*m_pMesh;
	CUtlHashtable< OcclusionKey_t, OcclusionEntry_t, OcclusionKeyHash, OcclusionKeyEqual > m_Entries;
	CUtlVector< PendingOcclusionDraw_t > m_PendingDraws;
	CUtlVector< OcclusionQueryObjectHandle_t > m_FreeQueries;
	CUniformRandomStream m_Random;
};

static COcclusionTracker g_OcclusionTracker;

#ifdef OSX
//-----------------------------------------------------------------------------
// Test trace (macOS only, off by default): one record per IsBoxVisible call that reaches a
// tracker entry, kept in memory and written out by r_occlusion_tracker_trace_dump <file>. Changes nothing the
// tracker decides.
//-----------------------------------------------------------------------------
static ConVar r_occlusion_tracker_trace( "r_occlusion_tracker_trace", "0", FCVAR_HIDDEN, "Record occlusion tracker reads (test only)" );

struct OcclusionTraceRecord_t
{
	int		m_nFrame;
	float	m_flTime;
	short	m_nViewType;
	short	m_nType;
	int		m_nViewId;
	int		m_nId;
	float	m_vecCenter[3];
	float	m_flRadius;
	float	m_vecEye[3];
	int		m_nIssued;
	int		m_nPixels;
	unsigned char m_nRead;		// 0 no read this call, 1 read a result, 2 read "no result yet"
	unsigned char m_nHidden;
	bool	m_bVisible;
};

static CUtlVector< OcclusionTraceRecord_t > s_OcclusionTrace;
static const int kOcclusionTraceMax = 3000000;

static inline bool OcclusionTrace_Enabled()
{
	return r_occlusion_tracker_trace.GetBool() && s_OcclusionTrace.Count() < kOcclusionTraceMax;
}

static void OcclusionTrace_Add( const OcclusionKey_t &key, const Vector &vecCenter, float flRadius, int nRead, int nIssued,
	int nPixels, int nHidden, bool bVisible )
{
	OcclusionTraceRecord_t &r = s_OcclusionTrace[ s_OcclusionTrace.AddToTail() ];
	r.m_nFrame = gpGlobals->framecount;
	r.m_flTime = (float)( Plat_FloatTime() * 1000.0 );
	r.m_nViewType = key.m_nViewType;
	r.m_nType = key.m_nType;
	r.m_nViewId = key.m_nViewId;
	r.m_nId = key.m_nId;
	r.m_vecCenter[0] = vecCenter.x;
	r.m_vecCenter[1] = vecCenter.y;
	r.m_vecCenter[2] = vecCenter.z;
	r.m_flRadius = flRadius;
	const Vector &vecEye = MainViewOrigin();
	r.m_vecEye[0] = vecEye.x;
	r.m_vecEye[1] = vecEye.y;
	r.m_vecEye[2] = vecEye.z;
	r.m_nIssued = nIssued;
	r.m_nPixels = nPixels;
	r.m_nRead = (unsigned char)nRead;
	r.m_nHidden = (unsigned char)nHidden;
	r.m_bVisible = bVisible;
}

CON_COMMAND_F( r_occlusion_tracker_trace_dump, "Write the occlusion tracker trace to a file and clear it (test only)", FCVAR_HIDDEN )
{
	const char *pszFile = args.ArgC() > 1 ? args[1] : "occlusion_trace.txt";
	FILE *fp = fopen( pszFile, "w" );
	if ( !fp )
	{
		Warning( "r_occlusion_tracker_trace_dump: can't write %s\n", pszFile );
		return;
	}
	fprintf( fp, "frame ms viewtype viewid type id cx cy cz radius read issued pixels hidden visible ex ey ez\n" );
	FOR_EACH_VEC( s_OcclusionTrace, i )
	{
		const OcclusionTraceRecord_t &r = s_OcclusionTrace[i];
		fprintf( fp, "%d %.3f %d %d %d %d %.1f %.1f %.1f %.1f %d %d %d %d %d %.1f %.1f %.1f\n", r.m_nFrame, r.m_flTime, r.m_nViewType, r.m_nViewId,
			r.m_nType, r.m_nId, r.m_vecCenter[0], r.m_vecCenter[1], r.m_vecCenter[2], r.m_flRadius, r.m_nRead, r.m_nIssued,
			r.m_nPixels, r.m_nHidden, r.m_bVisible ? 1 : 0, r.m_vecEye[0], r.m_vecEye[1], r.m_vecEye[2] );
	}
	fclose( fp );
	Msg( "r_occlusion_tracker_trace_dump: %d records to %s\n", s_OcclusionTrace.Count(), pszFile );
	s_OcclusionTrace.Purge();
}
#else
#line 145
#endif

bool COcclusionTracker::Connect( CreateInterfaceFn factory )
{
	return true;
}

void COcclusionTracker::Disconnect()
{
}

InitReturnVal_t COcclusionTracker::Init()
{
	return INIT_OK;
}

void COcclusionTracker::Shutdown()
{
}

const AppSystemInfo_t *COcclusionTracker::GetDependencies()
{
	return NULL;
}

AppSystemTier_t COcclusionTracker::GetTier()
{
	return APP_SYSTEM_TIER_OTHER;
}

void COcclusionTracker::Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )
{
}

EXPOSE_SINGLE_INTERFACE_GLOBALVAR( COcclusionTracker, IOcclusionTracker, OCCLUSIONTRACKER_INTERFACE_VERSION, g_OcclusionTracker );

void *COcclusionTracker::QueryInterface( const char *pInterfaceName )
{
	if ( !V_strncmp( pInterfaceName, OCCLUSIONTRACKER_INTERFACE_VERSION, V_strlen( OCCLUSIONTRACKER_INTERFACE_VERSION ) + 1 ) )
		return this;

	return NULL;
}

void COcclusionTracker::BeginView( short nViewType, int nViewId, const VPlane &plane, bool bAllowNewQueries )
{
	if ( !m_bEnabled )
		return;
	if ( !r_occlusion_tracker_enabled.GetBool() )
		return;

	m_bActive = true;
	m_bAllowNewQueries = bAllowNewQueries;
	m_nViewType = nViewType;
	m_nViewId = nViewId;
	m_Plane = plane;
}

COcclusionTracker::~COcclusionTracker()
{
}

unsigned int HashFNV1a( const void *pData, unsigned int nLength )
{
	const unsigned char *pBytes = (const unsigned char *)pData;
	unsigned int nHash = 2166136261u;
	for ( unsigned int i = 0; i < nLength; i++ )
	{
		nHash = ( nHash ^ pBytes[i] ) * 16777619u;
	}
	return nHash;
}

void COcclusionTracker::UpdateQuery( OcclusionEntry_t *pEntry )
{
	if ( pEntry->m_hQuery == INVALID_OCCLUSION_QUERY_OBJECT_HANDLE )
		return;

	if ( pEntry->m_nIssuedFrame < 0 || pEntry->m_nIssuedFrame >= gpGlobals->framecount || pEntry->m_nResultFrame >= pEntry->m_nIssuedFrame )
		return;

	CMatRenderContextPtr pRenderContext( materials );

	int nPixels = pRenderContext->OcclusionQuery_GetNumPixelsRendered( pEntry->m_hQuery );
	pEntry->m_bHasResult = false;
	pEntry->m_bVisible = true;
	if ( nPixels < 0 )
		return;

	pEntry->m_nPixels = nPixels;
	pEntry->m_nResultFrame = gpGlobals->framecount;
	pEntry->m_bHasResult = true;

	if ( nPixels > 0 )
	{
		if ( pEntry->m_nVisibleFrames < 255 )
		{
			pEntry->m_nVisibleFrames++;
		}
		pEntry->m_nHiddenFrames = 0;

		if ( pEntry->m_nVisibleFrames > 0 )
		{
			pEntry->m_bVisible = true;
		}
	}
	else
	{
		if ( pEntry->m_nHiddenFrames < 255 )
		{
			pEntry->m_nHiddenFrames++;
		}
		pEntry->m_nVisibleFrames = 0;

		// Hidden only after 11 results in a row without a pixel; one visible pixel brings it back.
		if ( pEntry->m_nHiddenFrames > 10 )
		{
			pEntry->m_bVisible = false;
		}
	}
}

bool COcclusionTracker::IsVisible( OcclusionEntry_t *pEntry )
{
	if ( !pEntry->m_bHasResult )
		return true;

	return pEntry->m_bVisible;
}

void COcclusionTracker::IssueQuery( IMatRenderContext *pRenderContext, OcclusionEntry_t *pEntry, const Vector &vecCenter, const Vector &vecExtents )
{
	if ( pEntry->m_hQuery == INVALID_OCCLUSION_QUERY_OBJECT_HANDLE || !m_pMaterial || pEntry->m_nIssuedFrame >= gpGlobals->framecount )
		return;

	VMatrix matProxy(
		vecExtents.x, 0.0f, 0.0f, vecCenter.x,
		0.0f, vecExtents.y, 0.0f, vecCenter.y,
		0.0f, 0.0f, vecExtents.z, vecCenter.z,
		0.0f, 0.0f, 0.0f, 1.0f );

	pRenderContext->BeginOcclusionQueryDrawing( pEntry->m_hQuery );
	pRenderContext->MatrixMode( MATERIAL_MODEL );
	pRenderContext->PushMatrix();
	pRenderContext->LoadMatrix( matProxy );
	m_pMesh->Draw();
	pRenderContext->PopMatrix();
	pRenderContext->EndOcclusionQueryDrawing( pEntry->m_hQuery );

	pEntry->m_nIssuedFrame = gpGlobals->framecount;
}

IOcclusionTracker *OcclusionTracker()
{
	return &g_OcclusionTracker;
}

COcclusionTracker::COcclusionTracker() :
	m_bEnabled( false ),
	m_bActive( false ),
	m_bAllowNewQueries( false ),
	m_nLastCleanupFrame( -1 ),
	m_nViewType( -1 ),
	m_nViewId( 0 ),
	m_Plane( Vector( 0.0f, 0.0f, 1.0f ), 0.0f ),
	m_pMaterial( NULL ),
	m_pMesh( NULL ),
	m_Entries( 1024 ),
	m_PendingDraws( 8, 1024 ),
	m_FreeQueries( 8, 1024 )
{
}

void COcclusionTracker::FreeQuery( OcclusionEntry_t *pEntry )
{
	if ( pEntry->m_hQuery != INVALID_OCCLUSION_QUERY_OBJECT_HANDLE )
	{
		CMatRenderContextPtr pRenderContext( materials );
		pRenderContext->ResetOcclusionQueryObject( pEntry->m_hQuery );
		m_FreeQueries.AddToTail( pEntry->m_hQuery );
	}

	*pEntry = OcclusionEntry_t();
}

void COcclusionTracker::LevelShutdown()
{
	CMatRenderContextPtr pRenderContext( materials );

	FOR_EACH_HASHTABLE( m_Entries, i )
	{
		FreeQuery( &m_Entries.Element( i ) );
	}

	for ( int i = m_FreeQueries.Count() - 1; i >= 0; i-- )
	{
		pRenderContext->DestroyOcclusionQueryObject( m_FreeQueries[i] );
	}

	m_FreeQueries.Purge();
	m_PendingDraws.Purge();
	m_Entries.Purge();

	if ( m_pMesh )
	{
		pRenderContext->DestroyStaticMesh( m_pMesh );
		m_pMesh = NULL;
	}

	if ( m_pMaterial )
	{
		m_pMaterial->DecrementReferenceCount();
		m_pMaterial = NULL;
	}

	m_Plane.Init( Vector( 0.0f, 0.0f, 1.0f ), 0.0f );
	m_nViewId = 0;
	m_nViewType = -1;
	m_nLastCleanupFrame = -1;
	m_bAllowNewQueries = false;
	m_bActive = false;
	m_bEnabled = false;
}

OcclusionEntry_t *COcclusionTracker::GetEntry( const OcclusionKey_t &key )
{
	UtlHashHandle_t hEntry = m_Entries.Find( key );
	if ( m_Entries.IsValidHandle( hEntry ) )
		return &m_Entries.Element( hEntry );

	CMatRenderContextPtr pRenderContext( materials );

	OcclusionEntry_t entry;
	if ( m_FreeQueries.IsEmpty() )
	{
		entry.m_hQuery = pRenderContext->CreateOcclusionQueryObject();
	}
	else
	{
		entry.m_hQuery = m_FreeQueries.Tail();
		m_FreeQueries.Remove( m_FreeQueries.Count() - 1 );
	}

	hEntry = m_Entries.Insert( key, entry );
	return &m_Entries.Element( hEntry );
}

void COcclusionTracker::LevelInit()
{
	CMatRenderContextPtr pRenderContext( materials );

	m_bEnabled = false;
	m_bActive = false;
	m_bAllowNewQueries = false;
	m_nLastCleanupFrame = -1;
	m_nViewType = -1;
	m_nViewId = 0;
	m_Plane.Init( Vector( 0.0f, 0.0f, 1.0f ), 0.0f );

	OcclusionQueryObjectHandle_t hTestQuery = pRenderContext->CreateOcclusionQueryObject();
	if ( hTestQuery != INVALID_OCCLUSION_QUERY_OBJECT_HANDLE )
	{
		pRenderContext->DestroyOcclusionQueryObject( hTestQuery );
		m_bEnabled = true;
	}

	if ( !m_bEnabled )
	{
		LevelShutdown();
		return;
	}

	m_pMaterial = materials->FindMaterial( "engine/occlusionproxy", TEXTURE_GROUP_CLIENT_EFFECTS, false );
	if ( !m_pMaterial || m_pMaterial->IsErrorMaterial() )
	{
		m_pMaterial = NULL;
		LevelShutdown();
		return;
	}

	m_pMaterial->IncrementReferenceCount();

	for ( int i = 0; i < 1024; i++ )
	{
		m_FreeQueries.AddToTail( pRenderContext->CreateOcclusionQueryObject() );
	}

	m_pMesh = pRenderContext->CreateStaticMesh( VERTEX_POSITION | VERTEX_TEXCOORD_SIZE( 0, 2 ), TEXTURE_GROUP_CLIENT_EFFECTS, m_pMaterial );
	if ( !m_pMesh )
	{
		LevelShutdown();
		return;
	}

	static const Vector s_vecCubeVerts[8] =
	{
		Vector( 1.0f, -1.0f, 1.0f ),
		Vector( 1.0f, -1.0f, -1.0f ),
		Vector( -1.0f, -1.0f, 1.0f ),
		Vector( -1.0f, -1.0f, -1.0f ),
		Vector( 1.0f, 1.0f, 1.0f ),
		Vector( 1.0f, 1.0f, -1.0f ),
		Vector( -1.0f, 1.0f, 1.0f ),
		Vector( -1.0f, 1.0f, -1.0f ),
	};

	static const unsigned short s_nCubeIndices[36] =
	{
		0, 2, 4, 3, 7, 2, 7, 5, 6, 5, 7, 1, 1, 3, 0, 5, 1, 4,
		2, 6, 4, 7, 6, 2, 5, 4, 6, 7, 3, 1, 3, 2, 0, 1, 0, 4,
	};

	CMeshBuilder meshBuilder;
	meshBuilder.Begin( m_pMesh, MATERIAL_TRIANGLES, ARRAYSIZE( s_vecCubeVerts ), ARRAYSIZE( s_nCubeIndices ) );
	meshBuilder.SetCompressionType( VERTEX_COMPRESSION_NONE );

	for ( const Vector &v : s_vecCubeVerts )
	{
		meshBuilder.Position3fv( v.Base() );
		meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
		meshBuilder.AdvanceVertex();
	}

	for ( unsigned short nIndex : s_nCubeIndices )
	{
		meshBuilder.Index( nIndex );
		meshBuilder.AdvanceIndex();
	}

	meshBuilder.End();

	m_Random.SetSeed( RandomInt( INT_MIN, INT_MAX ) );
}

void COcclusionTracker::EndView()
{
	if ( !m_bEnabled || !m_bActive )
		return;

	CMatRenderContextPtr pRenderContext( materials );

	pRenderContext->Bind( m_pMaterial );
	MaterialHeightClipMode_t nHeightClipMode = pRenderContext->GetHeightClipMode();
	pRenderContext->SetHeightClipMode( MATERIAL_HEIGHTCLIPMODE_DISABLE );
	bool bClipping = pRenderContext->EnableClipping( false );

	for ( int i = m_PendingDraws.Count() - 1; i >= 0; i-- )
	{
		PendingOcclusionDraw_t &draw = m_PendingDraws[i];
		UtlHashHandle_t hEntry = m_Entries.Find( draw.m_Key );
		if ( m_Entries.IsValidHandle( hEntry ) )
		{
			IssueQuery( pRenderContext, &m_Entries.Element( hEntry ), draw.m_vecCenter, draw.m_vecExtents );
		}
		m_PendingDraws.Remove( i );
	}

	pRenderContext->EnableClipping( bClipping );
	pRenderContext->SetHeightClipMode( nHeightClipMode );

	if ( m_nLastCleanupFrame < gpGlobals->framecount )
	{
		if ( m_Random.RandomFloat( 0.0f, 1.0f ) < 0.125f )
		{
			m_nLastCleanupFrame = gpGlobals->framecount;

			UtlHashHandle_t i = m_Entries.FirstHandle();
			while ( i != m_Entries.InvalidHandle() )
			{
				OcclusionEntry_t &entry = m_Entries.Element( i );
				if ( entry.m_nResultFrame < 0 )
				{
					i = m_Entries.NextHandle( i );
					continue;
				}
				// Forget boxes that had no new result for 240 frames.
				if ( gpGlobals->framecount - entry.m_nResultFrame > 240 )
				{
					FreeQuery( &entry );
					i = m_Entries.RemoveAndAdvance( i );
				}
				else
				{
					i = m_Entries.NextHandle( i );
				}
			}
		}
	}

	m_Plane.Init( Vector( 0.0f, 0.0f, 1.0f ), 0.0f );
	m_nViewId = 0;
	m_nViewType = -1;
	m_nLastCleanupFrame = -1;
	m_bAllowNewQueries = false;
	m_bActive = false;
}

bool COcclusionTracker::IsBoxVisible( short nType, int nId, const Vector &mins, const Vector &maxs )
{
	static ConVarRef cl_csm_optimize_static_props( "cl_csm_optimize_static_props" );

	if ( !m_bEnabled )
		return true;

	if ( !m_bActive )
		return true;

	// Everything below that returns early counts as visible.
	if ( m_nViewType == 3 && nType == 3 && cl_csm_optimize_static_props.GetBool() )
		return true;

	if ( nId == 0xFFFF )
		return true;

	Vector vecExtents = ( maxs - mins ) * 0.5f;
	Vector vecCenter = ( mins + maxs ) * 0.5f;
	float flRadius = FastSqrt( vecExtents.Dot( vecExtents ) );
	// Units. Very small and very large boxes are not worth a query.
	if ( flRadius < 16.0f || flRadius > 4096.0f )
		return true;

	// The box may cut the near plane.
	if ( fabs( m_Plane.DistTo( vecCenter ) ) + 1.5f < flRadius )
		return true;

	OcclusionKey_t key;
	key.m_nViewType = m_nViewType;
	key.m_nType = nType;
	key.m_nViewId = m_nViewId;
	key.m_nId = nId;

	OcclusionEntry_t *pEntry = GetEntry( key );
#ifdef OSX
	// Same guard as UpdateQuery: does this call read a result?
	const bool bTraceReads = pEntry->m_hQuery != INVALID_OCCLUSION_QUERY_OBJECT_HANDLE && pEntry->m_nIssuedFrame >= 0 &&
		pEntry->m_nIssuedFrame < gpGlobals->framecount && pEntry->m_nResultFrame < pEntry->m_nIssuedFrame;
	const int nTraceIssued = pEntry->m_nIssuedFrame;
#else
#line 571
#endif
	UpdateQuery( pEntry );
	bool bVisible = IsVisible( pEntry );
#ifdef OSX
	if ( OcclusionTrace_Enabled() )
	{
		OcclusionTrace_Add( key, vecCenter, flRadius, bTraceReads ? ( pEntry->m_nResultFrame == gpGlobals->framecount ? 1 : 2 ) : 0,
			nTraceIssued, pEntry->m_nPixels, pEntry->m_nHiddenFrames, bVisible );
	}
#else
#line 573
#endif

	int nFPS = RoundFloatToInt( 1.0f / Max( 1.0f / 16384.0f, gpGlobals->frametime ) );
	// Visible boxes are tested again after a random number of frames, from 5 up to half a second's worth
	// (at least 30); boxes without pixels every frame.
	bool bQueriedRecently = ( pEntry->m_nPixels > 0 && pEntry->m_nIssuedFrame >= gpGlobals->framecount - m_Random.RandomInt( 5, Max( 30, nFPS / 2 ) ) );

	if ( m_bAllowNewQueries && pEntry->m_nIssuedFrame < gpGlobals->framecount && !bQueriedRecently )
	{
		PendingOcclusionDraw_t draw;
		draw.m_Key = key;
		draw.m_vecCenter = vecCenter;
		draw.m_vecExtents = vecExtents + Vector( 0.75f, 0.75f, 0.75f );
		m_PendingDraws.AddToTail( draw );
	}

	return bVisible;
}
