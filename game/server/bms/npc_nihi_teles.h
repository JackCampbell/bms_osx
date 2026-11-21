//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Portals that teleport props in for the Nihilanth.
//
//=============================================================================//

#ifndef NPC_NIHI_TELES_H
#define NPC_NIHI_TELES_H
#ifdef _WIN32
#pragma once
#endif

#include "props.h"
#include "npc_nihi_portals.h"
#include "npc_nihilanth.h"
#include "attackcomponent_psychokinesis.h"

class CPhysicsProp_Teleprop;

class CNihiPortalsTeleProp : public CNihiPortalsBase, public IPsychokinesisEventListener
{
	DECLARE_CLASS( CNihiPortalsTeleProp, CNihiPortalsBase );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CNihiPortalsTeleProp();
	~CNihiPortalsTeleProp();

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual void	MyThinkSleep( void );
	virtual void	MyThink( void );
	virtual void	OnPsychokinesisObjectLifted( CBaseEntity *pObject, bool bSummoned );
	virtual void	OnPsychokinesisObjectLaunched( CBaseEntity *pObject, bool bSummoned );

	static CNihiPortalsTeleProp *Shoot( CBaseEntity *pOwner, Vector vecOrigin, CBaseEntity *pTarget, NIHI_TELEPROP_PROP_VARIANT_t variant, float flTimeToSpawnProp, float flTimeToDie, float flTimePropHover, float flForceStart, float flForceEnd );

	void			SpawnTheProp( void );

	string_t		m_szPropName;
	bool			m_bPropSpawned;
	float			m_fTimeToSpawnProp;
	float			m_fTimePropHover;
	float			m_fPropLiftForce;
	float			m_fForceStart;
	float			m_fForceEnd;
	CBaseEntity		*m_pTarget;
	CAttackComponentPsychokinesis m_AttackPsychokinesis;
	CPhysicsProp_Teleprop *m_pMyTeleProp;
	CNetworkVar( bool, m_bHoldingTeleprop );
};

class CPhysicsProp_Teleprop : public CPhysicsProp
{
	DECLARE_CLASS( CPhysicsProp_Teleprop, CPhysicsProp );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CPhysicsProp_Teleprop();
	~CPhysicsProp_Teleprop();

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual bool	KeyValue( const char *szKeyName, const char *szValue );

	bool			m_bHammerEntity;
	string_t		m_szOwnnerPortalName;
	CNetworkVar( int, m_nTeleState );
	CNetworkVar( bool, m_bLightNeeded );
	CNetworkHandle( CNihiPortalsTeleProp, m_hMyPortalHandle );
};

#endif // NPC_NIHI_TELES_H
