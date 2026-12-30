//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Base class for Black Mesa items the player picks up by touch or use.
//
//=============================================================================//

#ifndef ITEM_BASEPICKUP_H
#define ITEM_BASEPICKUP_H
#ifdef _WIN32
#pragma once
#endif

#include "baseanimating.h"

#define SF_PICKUP_START_ASLEEP			0x00000001		// physics object doesn't move until touched, single player only
#define SF_PICKUP_MOTION_DISABLED		0x00000002		// frozen in place, single player only
#define SF_PICKUP_TIMED_RESPAWN			0x00000004		// multiplayer: comes back on a fixed clock, whenever it was taken
#define SF_PICKUP_SILENT				0x00000008		// no pickup sound and no icon on the HUD

extern ConVar item_respawn_delay;

class CBasePickup : public CBaseAnimating
{
public:
	DECLARE_CLASS( CBasePickup, CBaseAnimating );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CBasePickup( const char *pszModelName );

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual int		ObjectCaps( void );
	virtual void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	// Row in s_szItemClassNames (bms_shareddefs.cpp). Only used to pick the HUD's pickup icon.
	virtual int		GetItemID( void ) const = 0;
	// Give the item here. Return true if it was used up: the item is then removed, or hidden until it respawns.
	virtual bool	OnTryPickUp( CBaseEntity *pOther ) = 0;
	virtual void	SendItemEvent( CBaseEntity *pPlayer );
	virtual void	DoRespawn( void );

	void			PickupTouch( CBaseEntity *pOther );
	void			OnPlayerDenied( CBasePlayer *pPlayer );
	void			OnPlayerPickup( CBasePlayer *pPlayer );
	void			SetEnabled( bool bEnabled );

	void			InputAttachTo( inputdata_t &inputdata );
	void			InputFall( inputdata_t &inputdata );
	void			InputRespawn( inputdata_t &inputdata );
	void			InputEnable( inputdata_t &inputdata );
	void			InputDisable( inputdata_t &inputdata );

protected:
	float			m_fRespawnTime;
	COutputEvent	m_OnPlayerDenied;
	COutputEvent	m_OnPlayerPickup;
	Vector			m_vOriginalSpawnOrigin;
	QAngle			m_vOriginalSpawnAngles;
	bool			m_bEnabled;
};

#endif // ITEM_BASEPICKUP_H
