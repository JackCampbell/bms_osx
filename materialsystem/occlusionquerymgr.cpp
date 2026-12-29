//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================

#include "pch_materialsystem.h"

#define MATSYS_INTERNAL

#include "occlusionquerymgr.h"
#include "imaterialsysteminternal.h"
#include "imatrendercontextinternal.h"

// NOTE: This must be the last file included!!!
#include "tier0/memdbgon.h"


//-----------------------------------------------------------------------------
// Singleton
//-----------------------------------------------------------------------------
static COcclusionQueryMgr s_OcclusionQueryMgr;
COcclusionQueryMgr *g_pOcclusionQueryMgr = &s_OcclusionQueryMgr;


//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
COcclusionQueryMgr::COcclusionQueryMgr()
{
	m_nFrameCount = 0;
}


//-----------------------------------------------------------------------------
// Allocate and delete query objects.
//-----------------------------------------------------------------------------
#ifdef OSX
static bool RaceTestEnabled();
static const int kRaceGrowSize = 4096;

#else
#line 37
#endif
OcclusionQueryObjectHandle_t COcclusionQueryMgr::CreateOcclusionQueryObject( )
{
	m_Mutex.Lock();
#ifdef OSX
	// -mat_test_occrace: blocks of kRaceGrowSize objects (see RaceTestFrame). Set before the first object exists
	// (SetGrowSize empties the list).
	static bool s_bRaceTestChecked = false;
	if ( !s_bRaceTestChecked )
	{
		s_bRaceTestChecked = true;
		if ( RaceTestEnabled() )
		{
			if ( m_OcclusionQueryObjects.Count() == 0 )
			{
				m_OcclusionQueryObjects.SetGrowSize( kRaceGrowSize );
				Msg( "[occrace] grow size %d: the block table grows one entry per %d objects\n", kRaceGrowSize, kRaceGrowSize );
			}
			else
			{
				Warning( "[occrace] %d objects exist already: grow size unchanged\n", m_OcclusionQueryObjects.Count() );
			}
		}
	}
#else
#line 40
#endif
	int h = m_OcclusionQueryObjects.AddToTail();
	m_Mutex.Unlock();
	return (OcclusionQueryObjectHandle_t)h;
}

static int OcclusionQueryIndex( OcclusionQueryObjectHandle_t handle )
{
#ifdef PLATFORM_64BITS
	return static_cast<int>(reinterpret_cast<intptr_t>(handle));
#else
	return (int)handle;
#endif
}

#ifdef PLATFORM_64BITS
//-----------------------------------------------------------------------------
// Lookups under m_Mutex.
//
// With 64-bit pointers an index is not the element's address: CUtlFixedMemory finds the element through a table of its
// blocks, which Grow reallocates and extends (public/tier1/utlfixedmemory.h). In the queued modes the main thread
// creates objects (CMatQueuedRenderContext::CreateOcclusionQueryObject calls CreateOcclusionQueryObject directly, and
// a create that needs a new block grows the table) while the queue thread looks handles up for the queued begin/end,
// result, reset and destroy calls. A lookup that reads the table while Grow replaces it can find a null block and crash
// (in EndOcclusionQueryDrawing, say). On i386 the index is the element's address, so these lookups
// never read the table.
//
// Every lookup takes m_Mutex, which guards every change to the list (create and remove). Elements never move, so the
// object's pointer stays good after the lock is released: callers use it across shader-API calls and the result
// wait in BeginOcclusionQueryDrawing without holding the lock, so the main thread never waits on the GPU here.
//-----------------------------------------------------------------------------
COcclusionQueryMgr::OcclusionQueryObject_t *COcclusionQueryMgr::FindObject( OcclusionQueryObjectHandle_t hOcclusionQuery )
{
	const int h = OcclusionQueryIndex( hOcclusionQuery );
	m_Mutex.Lock();
	OcclusionQueryObject_t *pObject = m_OcclusionQueryObjects.IsValidIndex( h ) ? &m_OcclusionQueryObjects[h] : NULL;
	m_Mutex.Unlock();
	return pObject;
}

void COcclusionQueryMgr::GetAllObjects( CUtlVector<OcclusionQueryObject_t *> &objects )
{
	m_Mutex.Lock();
	objects.EnsureCapacity( m_OcclusionQueryObjects.Count() );
	FOR_EACH_LL( m_OcclusionQueryObjects, iterator )
	{
		objects.AddToTail( &m_OcclusionQueryObjects[iterator] );
	}
	m_Mutex.Unlock();
}

#else
#line 54
#endif
void COcclusionQueryMgr::OnCreateOcclusionQueryObject( OcclusionQueryObjectHandle_t h )
{
#ifdef PLATFORM_64BITS
	OcclusionQueryObject_t *pObject = FindObject( h );
	Assert( pObject );
	if ( !pObject )
		return;
	for ( int i = 0; i < COUNT_OCCLUSION_QUERY_STACK; i++)
	{
		pObject->m_QueryHandle[i] = g_pShaderAPI->CreateOcclusionQueryObject( );
	}
#else
#line 57
	for ( int i = 0; i < COUNT_OCCLUSION_QUERY_STACK; i++)
	{
		m_OcclusionQueryObjects[OcclusionQueryIndex( h )].m_QueryHandle[i] = g_pShaderAPI->CreateOcclusionQueryObject( );
	}
#line 60
#endif
}

// Flushes an outstanding query
// HEY - Be very careful using this method - it causes a full pipeline flush/stall!
void COcclusionQueryMgr::FlushQuery( OcclusionQueryObjectHandle_t hOcclusionQuery, int nIndex )
{
	// Flush out any previous queries
#ifdef PLATFORM_64BITS
	OcclusionQueryObject_t *pObject = FindObject( hOcclusionQuery );
	if ( pObject && pObject->m_bHasBeenIssued[nIndex] )
	{
		ShaderAPIOcclusionQuery_t hQuery = pObject->m_QueryHandle[nIndex];

		while ( OCCLUSION_QUERY_RESULT_PENDING == g_pShaderAPI->OcclusionQuery_GetNumPixelsRendered( hQuery, true ) )
			continue;
	}
#else
#line 68
	int h = OcclusionQueryIndex( hOcclusionQuery );
	if ( m_OcclusionQueryObjects[h].m_bHasBeenIssued[nIndex] )
	{
		ShaderAPIOcclusionQuery_t hQuery = m_OcclusionQueryObjects[h].m_QueryHandle[nIndex];
		
		while ( OCCLUSION_QUERY_RESULT_PENDING == g_pShaderAPI->OcclusionQuery_GetNumPixelsRendered( hQuery, true ) )
			continue;
	}
#line 75
#endif
}

void COcclusionQueryMgr::DestroyOcclusionQueryObject( OcclusionQueryObjectHandle_t hOcclusionQuery )
{
#ifdef PLATFORM_64BITS
	OcclusionQueryObject_t *pObject = FindObject( hOcclusionQuery );
	Assert( pObject );
	if ( pObject )
	{
		for ( int i = 0; i < COUNT_OCCLUSION_QUERY_STACK; i++)
		{
			if ( pObject->m_QueryHandle[i] != INVALID_SHADERAPI_OCCLUSION_QUERY_HANDLE )
			{
				g_pShaderAPI->DestroyOcclusionQueryObject( pObject->m_QueryHandle[i] );
			}
		}
		m_Mutex.Lock();
		m_OcclusionQueryObjects.Remove( OcclusionQueryIndex( hOcclusionQuery ) );
		m_Mutex.Unlock();
	}
#else
#line 80
	int h = OcclusionQueryIndex( hOcclusionQuery );
	Assert( m_OcclusionQueryObjects.IsValidIndex( h ) );
	if ( m_OcclusionQueryObjects.IsValidIndex( h ) )
	{
		for ( int i = 0; i < COUNT_OCCLUSION_QUERY_STACK; i++)
		{
			if ( m_OcclusionQueryObjects[h].m_QueryHandle[i] != INVALID_SHADERAPI_OCCLUSION_QUERY_HANDLE )
			{
				g_pShaderAPI->DestroyOcclusionQueryObject( m_OcclusionQueryObjects[h].m_QueryHandle[i] );
			}
		}
		m_Mutex.Lock();
		m_OcclusionQueryObjects.Remove( h );
		m_Mutex.Unlock();
	}
#line 94
#endif
}


//-----------------------------------------------------------------------------
// Advance frame
//-----------------------------------------------------------------------------
void COcclusionQueryMgr::AdvanceFrame()
{
	++m_nFrameCount;
}


//-----------------------------------------------------------------------------
// Alt-tab support
// NOTE: This doesn't queue anything up
//-----------------------------------------------------------------------------
void COcclusionQueryMgr::AllocOcclusionQueryObjects( void )
{
#ifdef PLATFORM_64BITS
	CUtlVector<OcclusionQueryObject_t *> objects;
	GetAllObjects( objects );
	FOR_EACH_VEC( objects, n )
	{
		for ( int i = 0; i < COUNT_OCCLUSION_QUERY_STACK; i++)
		{
			objects[n]->m_QueryHandle[i] = g_pShaderAPI->CreateOcclusionQueryObject();
			objects[n]->m_bHasBeenIssued[i] = false;		// any in-flight queries are never returning
		}
	}
#else
#line 113
	FOR_EACH_LL( m_OcclusionQueryObjects, iterator )
	{
		for ( int i = 0; i < COUNT_OCCLUSION_QUERY_STACK; i++)
		{
			m_OcclusionQueryObjects[iterator].m_QueryHandle[i] = g_pShaderAPI->CreateOcclusionQueryObject();
			m_OcclusionQueryObjects[iterator].m_bHasBeenIssued[i] = false;		// any in-flight queries are never returning
		}
	}
#line 120
#endif
}

void COcclusionQueryMgr::FreeOcclusionQueryObjects( void )
{
#ifdef PLATFORM_64BITS
	CUtlVector<OcclusionQueryObject_t *> objects;
	GetAllObjects( objects );
	FOR_EACH_VEC( objects, n )
	{
		for ( int i = 0; i < COUNT_OCCLUSION_QUERY_STACK; i++)
		{
			if ( objects[n]->m_QueryHandle[i] != INVALID_SHADERAPI_OCCLUSION_QUERY_HANDLE )
			{
				g_pShaderAPI->DestroyOcclusionQueryObject( objects[n]->m_QueryHandle[i] );
				objects[n]->m_QueryHandle[i] = INVALID_SHADERAPI_OCCLUSION_QUERY_HANDLE;
				objects[n]->m_bHasBeenIssued[i] = false;
			}
		}
	}
#else
#line 125
	FOR_EACH_LL( m_OcclusionQueryObjects, iterator )
	{
		for ( int i = 0; i < COUNT_OCCLUSION_QUERY_STACK; i++)
		{
			if ( m_OcclusionQueryObjects[iterator].m_QueryHandle[i] != INVALID_SHADERAPI_OCCLUSION_QUERY_HANDLE )
			{
				g_pShaderAPI->DestroyOcclusionQueryObject( m_OcclusionQueryObjects[iterator].m_QueryHandle[i] );
				m_OcclusionQueryObjects[iterator].m_QueryHandle[i] = INVALID_SHADERAPI_OCCLUSION_QUERY_HANDLE;
				m_OcclusionQueryObjects[iterator].m_bHasBeenIssued[i] = false;
			}
		}
	}
#line 136
#endif
}


//-----------------------------------------------------------------------------
// Used to make the handle think it's never had a successful query before
//-----------------------------------------------------------------------------
void COcclusionQueryMgr::ResetOcclusionQueryObject( OcclusionQueryObjectHandle_t hOcclusionQuery )
{
#ifdef PLATFORM_64BITS
	OcclusionQueryObject_t *pObject = FindObject( hOcclusionQuery );
	Assert( pObject );
	if ( pObject )
	{
		// Forget we've issued any previous queries - there's no need to flush them.
		for ( int i = 0; i < COUNT_OCCLUSION_QUERY_STACK; i++)
		{
			pObject->m_bHasBeenIssued[i] = false;
		}

		pObject->m_LastResult = -1;
		pObject->m_nFrameIssued = -1;
	}
#else
#line 145
	int h = OcclusionQueryIndex( hOcclusionQuery );
	Assert( m_OcclusionQueryObjects.IsValidIndex( h ) );
	if ( m_OcclusionQueryObjects.IsValidIndex( h ) )
	{
		// Forget we've issued any previous queries - there's no need to flush them.
		for ( int i = 0; i < COUNT_OCCLUSION_QUERY_STACK; i++)
		{
			m_OcclusionQueryObjects[h].m_bHasBeenIssued[i] = false;
		}

		m_OcclusionQueryObjects[h].m_LastResult = -1;
		m_OcclusionQueryObjects[h].m_nFrameIssued = -1;
	}
#line 157
#endif
}


//-----------------------------------------------------------------------------
// Bracket drawing with begin and end so that we can get counts next frame.
//-----------------------------------------------------------------------------
void COcclusionQueryMgr::BeginOcclusionQueryDrawing( OcclusionQueryObjectHandle_t hOcclusionQuery )
{
#ifdef PLATFORM_64BITS
	OcclusionQueryObject_t *pObject = FindObject( hOcclusionQuery );
	Assert( pObject );
	if ( pObject )
	{
		int nCurrent = pObject->m_nCurrentIssue;
		ShaderAPIOcclusionQuery_t hQuery = pObject->m_QueryHandle[nCurrent];
		if ( hQuery != INVALID_SHADERAPI_OCCLUSION_QUERY_HANDLE )
		{
			// If it's been issued, but we haven't gotten a result when we polled last time,
			// try polling one last time, since we can't poll again after we issue again.
			if ( pObject->m_bHasBeenIssued[nCurrent] )
			{
				int nPixels = g_pShaderAPI->OcclusionQuery_GetNumPixelsRendered( hQuery, false );
				if ( ( nPixels == OCCLUSION_QUERY_RESULT_PENDING ) && ( pObject->m_nFrameIssued == m_nFrameCount ) )
				{
					static int s_nWarnCount = 0;
					if ( s_nWarnCount++ < 5 )
					{
						DevWarning( "blocking issue in occlusion queries! Grab brian!\n" );
					}
				}
				while( !OCCLUSION_QUERY_FINISHED( nPixels ) )
				{
					// We're going to reuse this query, so issue a flush to force the query results to come back.
					nPixels = g_pShaderAPI->OcclusionQuery_GetNumPixelsRendered( hQuery, true );
				}
				if ( nPixels >= 0 )
				{
					pObject->m_LastResult = nPixels;
				}
				else if ( pObject->m_LastResult < 0 )
				{
					pObject->m_LastResult = 0;		// an error without an earlier result, as in OcclusionQuery_IssueNumPixelsRenderedQuery
				}
				pObject->m_bHasBeenIssued[nCurrent] = false;
			}
			g_pShaderAPI->BeginOcclusionQueryDrawing( hQuery );
		}
	}
#else
#line 166
	int h = OcclusionQueryIndex( hOcclusionQuery );
	Assert( m_OcclusionQueryObjects.IsValidIndex( h ) );
	if ( m_OcclusionQueryObjects.IsValidIndex( h ) )
	{
		int nCurrent = m_OcclusionQueryObjects[h].m_nCurrentIssue;
		ShaderAPIOcclusionQuery_t hQuery = m_OcclusionQueryObjects[h].m_QueryHandle[nCurrent];
		if ( hQuery != INVALID_SHADERAPI_OCCLUSION_QUERY_HANDLE )
		{
			// If it's been issued, but we haven't gotten a result when we polled last time,
			// try polling one last time, since we can't poll again after we issue again.
			if ( m_OcclusionQueryObjects[h].m_bHasBeenIssued[nCurrent] )
			{
				int nPixels = g_pShaderAPI->OcclusionQuery_GetNumPixelsRendered( hQuery, false );
				if ( ( nPixels == OCCLUSION_QUERY_RESULT_PENDING ) && ( m_OcclusionQueryObjects[h].m_nFrameIssued == m_nFrameCount ) )
				{
					static int s_nWarnCount = 0;
					if ( s_nWarnCount++ < 5 )
					{
						DevWarning( "blocking issue in occlusion queries! Grab brian!\n" );
					}
				}
				while( !OCCLUSION_QUERY_FINISHED( nPixels ) ) 
				{
					// We're going to reuse this query, so issue a flush to force the query results to come back.
					nPixels = g_pShaderAPI->OcclusionQuery_GetNumPixelsRendered( hQuery, true );
				}
				if ( nPixels >= 0 )
				{
					m_OcclusionQueryObjects[h].m_LastResult = nPixels;
				}
				m_OcclusionQueryObjects[h].m_bHasBeenIssued[nCurrent] = false;
			}
			g_pShaderAPI->BeginOcclusionQueryDrawing( hQuery );
		}
	}
#line 200
#endif
}


void COcclusionQueryMgr::EndOcclusionQueryDrawing( OcclusionQueryObjectHandle_t hOcclusionQuery )
{
#ifdef PLATFORM_64BITS
	OcclusionQueryObject_t *pObject = FindObject( hOcclusionQuery );
	Assert( pObject );
	if ( pObject )
	{
		int nCurrent = pObject->m_nCurrentIssue;
		ShaderAPIOcclusionQuery_t hQuery = pObject->m_QueryHandle[nCurrent];
		if ( hQuery != INVALID_SHADERAPI_OCCLUSION_QUERY_HANDLE )
		{
			g_pShaderAPI->EndOcclusionQueryDrawing( hQuery );

			pObject->m_bHasBeenIssued[nCurrent] = true;
			pObject->m_nFrameIssued = m_nFrameCount;

			nCurrent = ( nCurrent + 1 ) % COUNT_OCCLUSION_QUERY_STACK;
			pObject->m_nCurrentIssue = nCurrent;
		}
	}
#else
#line 206
	int h = OcclusionQueryIndex( hOcclusionQuery );
	Assert( m_OcclusionQueryObjects.IsValidIndex( h ) );
	if ( m_OcclusionQueryObjects.IsValidIndex( h ) )
	{
		int nCurrent = m_OcclusionQueryObjects[h].m_nCurrentIssue;
		ShaderAPIOcclusionQuery_t hQuery = m_OcclusionQueryObjects[h].m_QueryHandle[nCurrent];
		if ( hQuery != INVALID_SHADERAPI_OCCLUSION_QUERY_HANDLE )
		{
			g_pShaderAPI->EndOcclusionQueryDrawing( hQuery );

			m_OcclusionQueryObjects[h].m_bHasBeenIssued[nCurrent] = true;
			m_OcclusionQueryObjects[h].m_nFrameIssued = m_nFrameCount;

			nCurrent = ( nCurrent + 1 ) % COUNT_OCCLUSION_QUERY_STACK;
			m_OcclusionQueryObjects[h].m_nCurrentIssue = nCurrent;
		}
	}
#line 222
#endif
}


//-----------------------------------------------------------------------------
// Get the number of pixels rendered between begin and end on an earlier frame.
// Calling this in the same frame is a huge perf hit!
//-----------------------------------------------------------------------------
void COcclusionQueryMgr::OcclusionQuery_IssueNumPixelsRenderedQuery( OcclusionQueryObjectHandle_t hOcclusionQuery )
{
#ifdef PLATFORM_64BITS
	OcclusionQueryObject_t *pObject = FindObject( hOcclusionQuery );
	Assert( pObject );
	if ( pObject )
	{
		for( int i = 0; i < COUNT_OCCLUSION_QUERY_STACK; i++ )
		{
			int nIndex = ( pObject->m_nCurrentIssue + i ) % COUNT_OCCLUSION_QUERY_STACK;
			ShaderAPIOcclusionQuery_t hQuery = pObject->m_QueryHandle[nIndex];
			if ( hQuery != INVALID_SHADERAPI_OCCLUSION_QUERY_HANDLE && pObject->m_bHasBeenIssued[nIndex] )
			{
				int nPixels = g_pShaderAPI->OcclusionQuery_GetNumPixelsRendered( hQuery );
				if ( nPixels == OCCLUSION_QUERY_RESULT_ERROR )
				{
					// In GL mode, it's possible for queries to fail (say when mat_queue_mode is toggled). In this case, just clear m_bHasBeenIssued and forget we ever issued this query.
					pObject->m_bHasBeenIssued[nIndex] = false;
					// Without an earlier result the caller would read "pending" for good and never issue the query again
					// (pixel visibility: lens flares and glows stay hidden). It reads no pixels and issues it again.
					if ( pObject->m_LastResult < 0 )
						pObject->m_LastResult = 0;
				}
				else if ( nPixels >= 0 )
				{
					pObject->m_LastResult = nPixels;
					pObject->m_bHasBeenIssued[nIndex] = false;
				}
			}
		}
	}
#else
#line 232
	int h = OcclusionQueryIndex( hOcclusionQuery );
	Assert( m_OcclusionQueryObjects.IsValidIndex( h ) );
	if ( m_OcclusionQueryObjects.IsValidIndex( h ) )
	{
		for( int i = 0; i < COUNT_OCCLUSION_QUERY_STACK; i++ )
		{
			int nIndex = ( m_OcclusionQueryObjects[h].m_nCurrentIssue + i ) % COUNT_OCCLUSION_QUERY_STACK;
			ShaderAPIOcclusionQuery_t hQuery = m_OcclusionQueryObjects[h].m_QueryHandle[nIndex];
			if ( hQuery != INVALID_SHADERAPI_OCCLUSION_QUERY_HANDLE && m_OcclusionQueryObjects[h].m_bHasBeenIssued[nIndex] )
			{
				int nPixels = g_pShaderAPI->OcclusionQuery_GetNumPixelsRendered( hQuery );
				if ( nPixels == OCCLUSION_QUERY_RESULT_ERROR )
				{
					// In GL mode, it's possible for queries to fail (say when mat_queue_mode is toggled). In this case, just clear m_bHasBeenIssued and forget we ever issued this query.
					m_OcclusionQueryObjects[h].m_bHasBeenIssued[nIndex] = false;
				}
				else if ( nPixels >= 0 )
				{
					m_OcclusionQueryObjects[h].m_LastResult = nPixels;
					m_OcclusionQueryObjects[h].m_bHasBeenIssued[nIndex] = false;
				}
			}
		}
	}
#line 255
#endif
}

int COcclusionQueryMgr::OcclusionQuery_GetNumPixelsRendered( OcclusionQueryObjectHandle_t h, bool bDoQuery )
{
	if ( bDoQuery )
	{
		OcclusionQuery_IssueNumPixelsRenderedQuery( h );
	}

#ifdef PLATFORM_64BITS
	// The queued context calls this on the main thread (its issue is queued).
	OcclusionQueryObject_t *pObject = FindObject( h );
	Assert( pObject );
	return pObject ? pObject->m_LastResult : OCCLUSION_QUERY_RESULT_PENDING;
#else
#line 265
	int nPixels = m_OcclusionQueryObjects[OcclusionQueryIndex( h )].m_LastResult;
	return nPixels;
#line 266
#endif
}
#ifdef OSX


//-----------------------------------------------------------------------------
// -mat_test_occrace (test hook; off unless the parameter is given).
//
// Reproduces the lookup race above (a crash in EndOcclusionQueryDrawing on the material system's queue thread).
// With 64-bit pointers CUtlFixedMemory finds an element through a table of its blocks, which Grow reallocates
// (public/tier1/utlfixedmemory.h). CreateOcclusionQueryObject grows the list on the main thread while the queue thread
// looks handles up in the same table. When realloc moves a small table, macOS zeroes the old one as it frees it, and a
// lookup that loaded the old table's address finds a null block and faults at 0x10.
//
// The list gets blocks of kRaceGrowSize objects (set at the first create), so its table stays small and realloc moves
// it now and then, as with the game's own doubling blocks. In queued mode, each frame:
// - the main thread queues RaceTestReader, which runs on the queue thread at the start of that frame's queue and keeps
//   looking up kRaceQueries real queries through the manager's own calls until the main thread's next burst is over
//   (or kRaceReaderMs);
// - the main thread waits (at most kRaceReaderMs) until the previous frame's reader is running, then creates
//   kRaceGrowSize objects (exactly one table growth) as CMatQueuedRenderContext::CreateOcclusionQueryObject does, with
//   no shader-API queries; they are never used or destroyed.
// After kRaceBursts bursts the hook only keeps its real queries running.
//-----------------------------------------------------------------------------
static const int kRaceQueries = 16;
static const int kRacePasses = 4;
static const int kRaceBursts = 256;
static const float kRaceReaderMs = 4.0f;

static OcclusionQueryObjectHandle_t s_hRaceQueries[kRaceQueries];
static CInterlockedInt s_nRaceReaderRunning;
static CInterlockedInt s_nRaceBurstDone;
static int s_nRaceReaderCalls;

static bool RaceTestEnabled()
{
	static int s_nEnabled = -1;
	if ( s_nEnabled < 0 )
		s_nEnabled = CommandLine()->FindParm( "-mat_test_occrace" ) ? 1 : 0;
	return s_nEnabled != 0;
}

// Queue thread.
void COcclusionQueryMgr::RaceTestReader()
{
	s_nRaceBurstDone = 0;
	s_nRaceReaderRunning = 1;
	const double flEnd = Plat_FloatTime() + kRaceReaderMs / 1000.0;
	int nCalls = 0;
	while ( !s_nRaceBurstDone && Plat_FloatTime() < flEnd )
	{
		for ( int i = 0; i < kRaceQueries; i++ )
		{
			OcclusionQuery_IssueNumPixelsRenderedQuery( s_hRaceQueries[i] );
		}
		nCalls += kRaceQueries;
	}
	s_nRaceReaderCalls += nCalls;
	s_nRaceReaderRunning = 0;
}

// Main thread.
void COcclusionQueryMgr::RaceTestFrame( IMatRenderContextInternal *pRenderContext )
{
	if ( !RaceTestEnabled() )
		return;

	static int s_nFrames = 0;
	static int s_nBursts = 0;
	static int s_nOverlapped = 0;
	if ( s_nFrames++ == 0 )
	{
		for ( int i = 0; i < kRaceQueries; i++ )
			s_hRaceQueries[i] = pRenderContext->CreateOcclusionQueryObject();
		Msg( "[occrace] started: %d queries; %d bursts of %d objects, each while the queue thread looks queries up\n",
			kRaceQueries, kRaceBursts, kRaceGrowSize );
	}

	for ( int nPass = 0; nPass < kRacePasses; nPass++ )
	{
		for ( int i = 0; i < kRaceQueries; i++ )
		{
			pRenderContext->BeginOcclusionQueryDrawing( s_hRaceQueries[i] );
			pRenderContext->EndOcclusionQueryDrawing( s_hRaceQueries[i] );
		}
	}
	for ( int i = 0; i < kRaceQueries; i++ )
		pRenderContext->OcclusionQuery_GetNumPixelsRendered( s_hRaceQueries[i] );

	ICallQueue *pCallQueue = pRenderContext->GetCallQueue();
	if ( !pCallQueue )
		return;		// not queued (a map load, mat_queue_mode 0): nothing runs concurrently

	if ( s_nBursts < kRaceBursts )
	{
		// The reader queued last frame starts once the queue thread takes that frame's queue (after EndFrame).
		const double flEnd = Plat_FloatTime() + kRaceReaderMs / 1000.0;
		while ( !s_nRaceReaderRunning && Plat_FloatTime() < flEnd )
			ThreadPause();
		const bool bOverlapped = s_nRaceReaderRunning != 0;
		for ( int n = 0; n < kRaceGrowSize; n++ )
			CreateOcclusionQueryObject();
		s_nRaceBurstDone = 1;
		s_nRaceReaderRunning = 0;		// the next wait is for the next frame's reader
		s_nBursts++;
		s_nOverlapped += bOverlapped ? 1 : 0;
		if ( s_nBursts % 16 == 0 || s_nBursts == kRaceBursts )
		{
			Msg( "[occrace] %d bursts, %d of them while the reader ran; %d objects; %d reader lookups\n",
				s_nBursts, s_nOverlapped, m_OcclusionQueryObjects.Count(), s_nRaceReaderCalls );
		}
	}
	pCallQueue->QueueCall( this, &COcclusionQueryMgr::RaceTestReader );
}
#endif
