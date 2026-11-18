//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa Steam Workshop addon support for the client engine
//
//===========================================================================//

#ifndef CBLACKMESAWORKSHOPCLIENT_H
#define CBLACKMESAWORKSHOPCLIENT_H
#ifdef _WIN32
#pragma once
#endif

#include "CBlackMesaWorkshopBase.h"

class CBlackMesaWorkshopClient : public CBlackMesaWorkshopBase
{
public:
	typedef CBlackMesaWorkshopBase BaseClass;

	CBlackMesaWorkshopClient() : m_bDownloadingPreview( false ) {}

	virtual bool Initialize();
	virtual bool Shutdown();
	virtual void RunFrame();

	virtual void OnFileSubscribed( RemoteStoragePublishedFileSubscribed_t *pParam );
	virtual void OnFileUnsubscribed( RemoteStoragePublishedFileUnsubscribed_t *pParam );
	virtual bool OnSubscribedAddonQueried( uint32 nItemState, const char *pszInstallFolder, UGCQueryHandle_t hQuery, SteamUGCDetails_t *pDetails );

	virtual ISteamUGC *GetSteamUGC();
	virtual CSteamID GetSteamID();

private:
	void DownloadPreviewImage( UGCHandle_t hPreview );
	void OnPreviewImageDownloaded( RemoteStorageDownloadUGCResult_t *pResult, bool bIOFailure );
	void OnDownloadPreviewResult( RemoteStorageDownloadUGCResult_t *pResult, bool bIOFailure );
	bool MountAddon( uint32 nItemState, const char *pszFolder, PublishedFileId_t nPublishedFileId );
	bool MountSubscribedAddons();

	CUtlVector< PublishedFileId_t > m_MountedAddons;
	CCallResult< CBlackMesaWorkshopClient, RemoteStorageDownloadUGCResult_t > m_CallResultDownloadPreview;
	CUtlVector< UGCHandle_t > m_PreviewQueue;
	bool m_bDownloadingPreview;
};

#endif // CBLACKMESAWORKSHOPCLIENT_H
