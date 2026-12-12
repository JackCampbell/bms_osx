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


	virtual bool Initialize();
	virtual bool Shutdown();
#ifdef BMS_WIN32
	virtual void Update();
#else
	virtual void RunFrame();
#endif

	virtual void OnFileSubscribed( RemoteStoragePublishedFileSubscribed_t *pParam );
	virtual void OnFileUnsubscribed( RemoteStoragePublishedFileUnsubscribed_t *pParam );
	virtual bool OnSubscribedAddonQueried( uint32 nItemState, const char *pszInstallFolder, UGCQueryHandle_t hQuery, SteamUGCDetails_t *pDetails );

	virtual ISteamUGC *GetSteamUGC();
	virtual CSteamID GetSteamID();

private:
#ifdef BMS_WIN32
	void StartPreviewDownload( UGCHandle_t hPreview );
	void ProcessPreviewImage( RemoteStorageDownloadUGCResult_t *pResult, bool bIOFailure );
	bool MountWorkshopAddon( uint32 nItemState, const char *pszFolder, PublishedFileId_t nPublishedFileId );
#else
	void DownloadPreviewImage( UGCHandle_t hPreview );
	void OnPreviewImageDownloaded( RemoteStorageDownloadUGCResult_t *pResult, bool bIOFailure );
#endif
	void OnDownloadPreviewResult( RemoteStorageDownloadUGCResult_t *pResult, bool bIOFailure );
#ifndef BMS_WIN32
	bool MountAddon( uint32 nItemState, const char *pszFolder, PublishedFileId_t nPublishedFileId );
#endif
	void MountSubscribedAddons();

	CUtlVector< PublishedFileId_t > m_MountedAddons;
	CCallResult< CBlackMesaWorkshopClient, RemoteStorageDownloadUGCResult_t > m_CallResultDownloadPreview;
	CUtlVector< UGCHandle_t > m_PreviewQueue;
	bool m_bDownloadingPreview = false;
};

#endif // CBLACKMESAWORKSHOPCLIENT_H
