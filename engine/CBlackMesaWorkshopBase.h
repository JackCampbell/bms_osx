//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa Steam Workshop addon support shared by the client and
//			dedicated server engines
//
//===========================================================================//

#ifndef CBLACKMESAWORKSHOPBASE_H
#define CBLACKMESAWORKSHOPBASE_H
#ifdef _WIN32
#pragma once
#endif

#include "Color.h"
#include "tier1/utlvector.h"
#include "steam/steam_api.h"

enum EBlackMesaWorkshopMessageType
{
	BLACKMESA_WORKSHOP_MESSAGE_DEBUG = 0,
	BLACKMESA_WORKSHOP_MESSAGE_INFO,
	BLACKMESA_WORKSHOP_MESSAGE_WARNING,
	BLACKMESA_WORKSHOP_MESSAGE_ERROR,
};

namespace EBlackMesaWorkshopMessageColor
{
	static Color DBG( 47, 206, 190, 255 );
	static Color INFO( 47, 206, 190, 255 );
	static Color WARNING( 47, 206, 190, 255 );
	static Color ERR( 255, 0, 0, 255 );
}

//-----------------------------------------------------------------------------
// Interface handed to the game through IVEngineServer::GetWorkshop
//-----------------------------------------------------------------------------
class IWorkshop
{
public:
	virtual void GetSubscribedAddons( CUtlVector< SteamUGCDetails_t > &addons ) = 0;
};

class CBlackMesaWorkshopBase : public IWorkshop
{
public:
	CBlackMesaWorkshopBase();
	virtual ~CBlackMesaWorkshopBase();

	virtual bool Initialize();
	virtual bool Shutdown() = 0;
#ifdef BMS_WIN32
	virtual void Update() = 0;
#else
	virtual void RunFrame() = 0;
#endif

	virtual void OnQuerySusbcribedAddons( SteamUGCQueryCompleted_t *pResult, bool bIOFailure );

	virtual void OnFileSubscribed( RemoteStoragePublishedFileSubscribed_t *pParam ) = 0;
	virtual void OnFileUnsubscribed( RemoteStoragePublishedFileUnsubscribed_t *pParam ) = 0;
	virtual bool OnSubscribedAddonQueried( uint32 nItemState, const char *pszInstallFolder, UGCQueryHandle_t hQuery, SteamUGCDetails_t *pDetails ) = 0;

	virtual void AddVPKSearchPath( const char *pszVPK ) const;
	virtual bool MountVPKsInPath( const char *pszPath ) const;

	virtual ISteamUGC *GetSteamUGC() = 0;
	virtual CSteamID GetSteamID() = 0;

	virtual void GetSubscribedAddons( CUtlVector< SteamUGCDetails_t > &addons );

protected:
	void DebugMessage( EBlackMesaWorkshopMessageType eType, const char *pszFormat, ... );

	void OnFileSubscribedInternal( RemoteStoragePublishedFileSubscribed_t *pParam );
	void OnFileUnsubscribedInternal( RemoteStoragePublishedFileUnsubscribed_t *pParam );

	CUtlVector< SteamUGCDetails_t > m_SubscribedAddons;
	bool m_bInitialized;

	CCallback< CBlackMesaWorkshopBase, RemoteStoragePublishedFileSubscribed_t > m_CallbackFileSubscribed;
	CCallback< CBlackMesaWorkshopBase, RemoteStoragePublishedFileUnsubscribed_t > m_CallbackFileUnsubscribed;
	CCallResult< CBlackMesaWorkshopBase, SteamUGCQueryCompleted_t > m_CallResultQuerySubscribedAddons;
};

extern CBlackMesaWorkshopBase *g_pWorkshop;

#endif // CBLACKMESAWORKSHOPBASE_H
