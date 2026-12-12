//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa Steam Workshop addon support shared by the client and
//			dedicated server engines
//
//===========================================================================//

#include "CBlackMesaWorkshopBase.h"
#include "tier1/convar.h"
#include "tier1/strtools.h"
#include "filesystem.h"
#include "SourceAppInfo.h"
#include "mathlib/vector2d.h"
#ifndef DEDICATED
#include "cdll_engine_int.h"
#include "snd_audio_source.h"
#include "tmessage.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CBlackMesaWorkshopBase *g_pWorkshop = NULL;

ConVar workshop_disable( "workshop_disable", "0", 0, "Disable all Workshops. Only works if used as a game launch argument like that: +workshop_disable 1" );

CUtlVector< SteamUGCDetails_t > m_SubscribedAddonsWTF;

void CBlackMesaWorkshopBase::OnFileSubscribedInternal( RemoteStoragePublishedFileSubscribed_t *pParam )
{
}

void CBlackMesaWorkshopBase::OnFileUnsubscribedInternal( RemoteStoragePublishedFileUnsubscribed_t *pParam )
{
}

void CBlackMesaWorkshopBase::AddVPKSearchPath( const char *pszVPK ) const
{
	g_pFullFileSystem->AddVPKFile( pszVPK, "GAME", PATH_ADD_TO_HEAD );
}

CBlackMesaWorkshopBase::~CBlackMesaWorkshopBase()
{
}

CBlackMesaWorkshopBase::CBlackMesaWorkshopBase() :
	m_CallbackFileSubscribed( this, &CBlackMesaWorkshopBase::OnFileSubscribedInternal ),
	m_CallbackFileUnsubscribed( this, &CBlackMesaWorkshopBase::OnFileUnsubscribedInternal )
{
	m_bInitialized = false;
}

void CBlackMesaWorkshopBase::DebugMessage( EBlackMesaWorkshopMessageType eType, const char *pszFormat, ... )
{
	Color clr;
	switch ( eType )
	{
	case BLACKMESA_WORKSHOP_MESSAGE_DEBUG:
		clr = EBlackMesaWorkshopMessageColor::DBG;
		break;
	case BLACKMESA_WORKSHOP_MESSAGE_INFO:
		clr = EBlackMesaWorkshopMessageColor::INFO;
		break;
	case BLACKMESA_WORKSHOP_MESSAGE_WARNING:
		clr = EBlackMesaWorkshopMessageColor::WARNING;
		break;
	default:
		clr = EBlackMesaWorkshopMessageColor::ERR;
		break;
	}

	char szMessage[2048];
	va_list args;
	va_start( args, pszFormat );
	V_vsnprintf( szMessage, sizeof( szMessage ), pszFormat, args );
	va_end( args );

	ConColorMsg( clr, "%s", szMessage );
}

bool CBlackMesaWorkshopBase::Initialize()
{
	DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "CBlackMesaWorkshopBase::Initialize\n" );

	CSteamID steamID = GetSteamID();
	if ( !steamID.IsValid() )
	{
		DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_ERROR, "Steam ID not valid." );
		return false;
	}

	UGCQueryHandle_t hQuery = GetSteamUGC()->CreateQueryUserUGCRequest( steamID.GetAccountID(), k_EUserUGCList_Subscribed,
		k_EUGCMatchingUGCType_Items, k_EUserUGCListSortOrder_SubscriptionDateDesc,
		GetAppSteamAppId( k_App_BMS ), GetAppSteamAppId( k_App_BMS ), 1 );
	if ( hQuery == k_UGCQueryHandleInvalid )
	{
		DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_ERROR, "Failed to query for UGC.\n" );
		return false;
	}

	SteamAPICall_t hCall = GetSteamUGC()->SendQueryUGCRequest( hQuery );
	m_CallResultQuerySubscribedAddons.Set( hCall, this, &CBlackMesaWorkshopBase::OnQuerySusbcribedAddons );

	m_bInitialized = true;
	return true;
}

bool CBlackMesaWorkshopBase::MountVPKsInPath( const char *pszPath ) const
{
	char szSearch[MAX_PATH];
	V_sprintf_safe( szSearch, "%s/*.vpk", pszPath );

	FileFindHandle_t hFind = FILESYSTEM_INVALID_FIND_HANDLE;
	const char *pszFile = g_pFullFileSystem->FindFirst( szSearch, &hFind );
	if ( !pszFile )
		return false;

	do
	{
		char szVPK[MAX_PATH];
		V_sprintf_safe( szVPK, "%s/%s", pszPath, pszFile );
		AddVPKSearchPath( szVPK );
		pszFile = g_pFullFileSystem->FindNext( hFind );
	}
	while ( pszFile );

	g_pFullFileSystem->FindClose( hFind );
	return true;
}

void CBlackMesaWorkshopBase::GetSubscribedAddons( CUtlVector< SteamUGCDetails_t > &addons )
{
	FOR_EACH_VEC( m_SubscribedAddonsWTF, i )
	{
		addons.AddToTail( m_SubscribedAddonsWTF[i] );
	}
}

void CBlackMesaWorkshopBase::OnQuerySusbcribedAddons( SteamUGCQueryCompleted_t *pResult, bool bIOFailure )
{
	DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "CBlackMesaWorkshopBase::OnQuerySusbcribedAddons\n" );

	if ( workshop_disable.GetBool() )
	{
		DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_WARNING, "Workshops are disabled by the 'workshop_disable' console command.\n" );
		return;
	}

	if ( bIOFailure || !pResult )
	{
		DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_WARNING, "\tUGC query failed.\n" );
		return;
	}

	DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_INFO, "\tYou are subscribed to %d addons.\n", pResult->m_unTotalMatchingResults );

#ifndef DEDICATED
	bool bAnyMounted = false;
#endif
	for ( uint32 i = 0; i < pResult->m_unNumResultsReturned; ++i )
	{
		SteamUGCDetails_t details;
#ifdef OSX
		if ( !GetSteamUGC()->GetQueryUGCResult( pResult->m_handle, i, &details ) )
			continue;

		// Steam's 32-bit details size wraps for large games such as Blue Shift.
		// A download can also lose its installation between the query and this callback.
		uint64 unSizeOnDisk = 0;
		uint32 unTimeStamp;
		char szFolder[MAX_PATH] = {};
		const bool bInstalled = GetSteamUGC()->GetItemInstallInfo( details.m_nPublishedFileId, &unSizeOnDisk,
			szFolder, sizeof( szFolder ), &unTimeStamp ) && szFolder[0];
#else
		GetSteamUGC()->GetQueryUGCResult( pResult->m_handle, i, &details );

		uint64 unSizeOnDisk;
		uint32 unTimeStamp;
		char szFolder[MAX_PATH];
		GetSteamUGC()->GetItemInstallInfo( details.m_nPublishedFileId, &unSizeOnDisk, szFolder, sizeof( szFolder ), &unTimeStamp );
#endif

		DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "\t---------------------------------------\n" );
		DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "\tUGC item: %s\n", details.m_rgchTitle );
#ifdef OSX
		if ( bInstalled )
		{
			DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "\tUGC path: %s\n", szFolder );
			DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "\tUGC size: %llu\n", (unsigned long long)unSizeOnDisk );
		}
		uint32 nItemState = GetSteamUGC()->GetItemState( details.m_nPublishedFileId );
		if ( bInstalled && ( nItemState & k_EItemStateInstalled ) )
#else
		DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "\tUGC path: %s\n", szFolder );
		DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "\tUGC size: %d\n", details.m_nFileSize );

		uint32 nItemState = GetSteamUGC()->GetItemState( details.m_nPublishedFileId );
		if ( nItemState & k_EItemStateInstalled )
#endif
		{
#ifndef DEDICATED
			if ( OnSubscribedAddonQueried( nItemState, szFolder, pResult->m_handle, &details ) )
			{
				bAnyMounted = true;
			}
#else
			OnSubscribedAddonQueried( nItemState, szFolder, pResult->m_handle, &details );
#endif
		}

		m_SubscribedAddons.AddToTail( details );
		m_SubscribedAddonsWTF.AddToTail( details );
	}

	if ( pResult->m_unNumResultsReturned > 0 )
	{
		DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "\t---------------------------------------\n" );
	}

	GetSteamUGC()->ReleaseQueryUGCRequest( pResult->m_handle );

#ifndef DEDICATED
	if ( bAnyMounted )
	{
		if ( audiosourcecache )
		{
#ifdef BMS_WIN32
			audiosourcecache->BuildSearchPathCaches();
#else
			audiosourcecache->UpdateSearchPaths();
#endif
		}

		if ( g_pWorkshopImporter )
		{
			g_pWorkshopImporter->OnAddonsMounted();
		}

		TextMessageShutdown();
		TextMessageInit();
	}
#endif
}
