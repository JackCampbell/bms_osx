//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa Steam Workshop addon support for the client engine
//
//===========================================================================//

#include "mathlib/vector2d.h"
#include "CBlackMesaWorkshopClient.h"
#include "cl_steamauth.h"
#include "common.h"
#include "filesystem.h"
#include "tier0/icommandline.h"
#include "tier1/KeyValues.h"
#include "tier1/strtools.h"
#include "tier1/utlbuffer.h"
#include "mathlib/vector4d.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef BMS_WIN32
// VC12 emits the comparator first and the empty Update after the preview download.
#define SortPublishedFileIds ComparePublishedFileIds
#define DownloadPreviewImage StartPreviewDownload
#define OnPreviewImageDownloaded ProcessPreviewImage
#define MountAddon MountWorkshopAddon
#endif

static int SortPublishedFileIds( const PublishedFileId_t *pLeft, const PublishedFileId_t *pRight )
{
	if ( *pLeft < *pRight )
		return -1;
	if ( *pLeft > *pRight )
		return 1;
	return 0;
}

#ifdef BMS_WIN32
void CBlackMesaWorkshopClient::Update()
#else
void CBlackMesaWorkshopClient::RunFrame()
#endif
{
}

bool CBlackMesaWorkshopClient::Shutdown()
{
	DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "CBlackMesaWorkshopClient::Shutdown\n" );
	return true;
}

void CBlackMesaWorkshopClient::OnFileSubscribed( RemoteStoragePublishedFileSubscribed_t *pParam )
{
	DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "CBlackMesaWorkshopClient::OnFileSubscribedExternally\n" );
}

void CBlackMesaWorkshopClient::OnFileUnsubscribed( RemoteStoragePublishedFileUnsubscribed_t *pParam )
{
	DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "CBlackMesaWorkshopClient::OnFileUnsubscribedExternally\n" );
}

CSteamID CBlackMesaWorkshopClient::GetSteamID()
{
	return Steam3Client().SteamUser()->GetSteamID();
}

ISteamUGC *CBlackMesaWorkshopClient::GetSteamUGC()
{
	return Steam3Client().SteamUGC();
}

void CBlackMesaWorkshopClient::DownloadPreviewImage( UGCHandle_t hPreview )
{
	SteamAPICall_t hCall = Steam3Client().SteamRemoteStorage()->UGCDownload( hPreview, 0 );
	m_CallResultDownloadPreview.Set( hCall, this, &CBlackMesaWorkshopClient::OnDownloadPreviewResult );
	m_bDownloadingPreview = true;
}

void CBlackMesaWorkshopClient::OnPreviewImageDownloaded( RemoteStorageDownloadUGCResult_t *pResult, bool bIOFailure )
{
	if ( bIOFailure || !pResult || pResult->m_eResult != k_EResultOK || pResult->m_nSizeInBytes <= 0 )
	{
		DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_WARNING, "\t\tFailed to download a preview image!\n" );
		return;
	}

	CUtlBuffer buf;
	buf.EnsureCapacity( pResult->m_nSizeInBytes );

	if ( Steam3Client().SteamRemoteStorage()->UGCRead( pResult->m_hFile, buf.Base(), pResult->m_nSizeInBytes, 0, k_EUGCRead_ContinueReadingUntilFinished ) != pResult->m_nSizeInBytes )
	{
		DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_WARNING, "\t\tFailed to download a preview image '%s'!\n", pResult->m_pchFileName );
		return;
	}

	buf.SeekPut( CUtlBuffer::SEEK_HEAD, pResult->m_nSizeInBytes );

	char szPath[MAX_PATH];
	V_snprintf( szPath, sizeof( szPath ), "addons/preview/%s", pResult->m_pchFileName );
	g_pFullFileSystem->CreateDirHierarchy( "addons/preview/", "MOD" );
	if ( !g_pFullFileSystem->WriteFile( szPath, "MOD", buf ) )
	{
		DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_ERROR, "\t\tFailed write downloaded preview image '%s'!\n", pResult->m_pchFileName );
	}
}

void CBlackMesaWorkshopClient::OnDownloadPreviewResult( RemoteStorageDownloadUGCResult_t *pResult, bool bIOFailure )
{
	m_bDownloadingPreview = false;
	OnPreviewImageDownloaded( pResult, bIOFailure );

	if ( m_PreviewQueue.Count() )
	{
		DownloadPreviewImage( m_PreviewQueue[0] );
		m_PreviewQueue.Remove( 0 );
	}
}

bool CBlackMesaWorkshopClient::MountAddon( uint32 nItemState, const char *pszFolder, PublishedFileId_t nPublishedFileId )
{
	if ( m_MountedAddons.Find( nPublishedFileId ) >= 0 )
		return false;

	m_MountedAddons.AddToTail( nPublishedFileId );

	char szGameDir[MAX_PATH];
	COM_GetGameDir( szGameDir, sizeof( szGameDir ) );
	char szGameName[MAX_PATH];
	V_FileBase( szGameDir, szGameName, sizeof( szGameName ) );
	bool bIsBlackMesa = !V_stricmp( szGameName, "bms" );

	if ( g_pFullFileSystem->IsDirectory( pszFolder ) )
	{
		char szGameFolder[MAX_PATH];
		V_ComposeFileName( pszFolder, szGameName, szGameFolder, sizeof( szGameFolder ) );
		char szAddonInfo[MAX_PATH];
		V_ComposeFileName( pszFolder, "addoninfo.txt", szAddonInfo, sizeof( szAddonInfo ) );

		if ( g_pFullFileSystem->FileExists( szAddonInfo ) )
		{
			bool bMounted = false;
			KeyValues *pAddonInfo = new KeyValues( "AddonInfo" );
			if ( pAddonInfo->LoadFromFile( g_pFullFileSystem, szAddonInfo ) )
			{
				for ( KeyValues *pKey = pAddonInfo->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
				{
					const char *pszSubFolder = pKey->GetString( szGameName, NULL );
					int nLen;
					bool bValid = pszSubFolder &&
						( nLen = V_strlen( pszSubFolder ) ) > 0 &&
						pszSubFolder[0] != '.' &&
						!V_strnchr( pszSubFolder, '\\', nLen ) &&
						!V_strnchr( pszSubFolder, '/', nLen ) &&
						!V_strnchr( pszSubFolder, ':', nLen ) &&
						( nLen + 2 + V_strlen( pszFolder ) <= MAX_PATH );
					if ( bValid != false )
					{
						char szSubFolder[MAX_PATH];
						V_ComposeFileName( pszFolder, pszSubFolder, szSubFolder, sizeof( szSubFolder ) );
						if ( !g_pFullFileSystem->IsDirectory( szSubFolder ) )
							continue;

						bMounted = MountVPKsInPath( szSubFolder ) || bMounted;
					}
				}
			}
			pAddonInfo->deleteThis();
			return bMounted;
		}
		else if ( g_pFullFileSystem->IsDirectory( szGameFolder ) )
		{
			char szGameInfo[MAX_PATH];
			V_ComposeFileName( szGameFolder, "gameinfo.txt", szGameInfo, sizeof( szGameInfo ) );
			if ( g_pFullFileSystem->FileExists( szGameInfo ) )
			{
				DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "\tInfo: Workshop Item %llu has gameinfo.txt for \"%s\"! Nothing Mounted.\n", nPublishedFileId, szGameName );
			}
			else
			{
				if ( MountVPKsInPath( szGameFolder ) )
					return true;

				DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "\tWarning: Workshop Item %llu has no VPKs for \"%s\"! Nothing Mounted.\n", nPublishedFileId, szGameName );
			}
		}
		else if ( bIsBlackMesa )
		{
			if ( MountVPKsInPath( pszFolder ) )
				return true;

			DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "\tWarning: Workshop Item %llu has no VPKs! Nothing Mounted.\n", nPublishedFileId );
		}
	}
	else if ( bIsBlackMesa && ( nItemState & k_EItemStateLegacyItem ) && g_pFullFileSystem->FileExists( pszFolder ) )
	{
		AddVPKSearchPath( pszFolder );
		return true;
	}

	return false;
}

void CBlackMesaWorkshopClient::MountSubscribedAddons()
{
	if ( CommandLine()->ParmValue( "+workshop_disable", 0 ) )
	{
		DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_WARNING, "Workshops are disabled by the '+workshop_disable' launch option.\n" );
		return;
	}

	ISteamUGC *pUGC = GetSteamUGC();
	if ( !pUGC )
		return;

	CUtlVector< PublishedFileId_t > items;
	items.SetCount( pUGC->GetNumSubscribedItems() );
	if ( !items.Count() )
		return;

	items.SetCount( pUGC->GetSubscribedItems( items.Base(), items.Count() ) );
	items.Sort( SortPublishedFileIds );

	for ( int i = 0; i < items.Count(); i++ )
	{
		uint32 nItemState = pUGC->GetItemState( items[i] );
		if ( !( nItemState & k_EItemStateInstalled ) )
			continue;

		uint64 nSizeOnDisk;
		char szFolder[MAX_PATH];
		uint32 nTimeStamp;
		if ( !pUGC->GetItemInstallInfo( items[i], &nSizeOnDisk, szFolder, sizeof( szFolder ), &nTimeStamp ) )
			continue;

		if ( MountAddon( nItemState, szFolder, items[i] ) )
		{
			DebugMessage( BLACKMESA_WORKSHOP_MESSAGE_DEBUG, "\tMounted Workshop Item %llu at startup\n", items[i] );
		}
	}
}

bool CBlackMesaWorkshopClient::OnSubscribedAddonQueried( uint32 nItemState, const char *pszInstallFolder, UGCQueryHandle_t hQuery, SteamUGCDetails_t *pDetails )
{
	bool bMounted = MountAddon( nItemState, pszInstallFolder, pDetails->m_nPublishedFileId );

	if ( pDetails->m_hPreviewFile != k_UGCHandleInvalid )
	{
		if ( !m_bDownloadingPreview )
		{
			DownloadPreviewImage( pDetails->m_hPreviewFile );
		}
		else
		{
			m_PreviewQueue.AddToTail( pDetails->m_hPreviewFile );
		}
	}

	return bMounted;
}

bool CBlackMesaWorkshopClient::Initialize()
{
	MountSubscribedAddons();
#ifdef BMS_WIN32
	if ( !BaseClass::Initialize() )
		return false;
	return true;
#else
	return BaseClass::Initialize();
#endif
}
