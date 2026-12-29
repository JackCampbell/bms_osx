//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The Nihilanth's shield sphere and its frontal vortex shield.
//
//=============================================================================//

#ifndef NPC_NIHI_SHIELD_H
#define NPC_NIHI_SHIELD_H
#ifdef _WIN32
#pragma once
#endif

#include "props.h"
#include "utlvector.h"

class CPropNihilanthShield;
class CNPC_Nihilanth;
class CNihiBallz;

//-----------------------------------------------------------------------------
// Implemented by entities a CPropNihilanthShield protects
//-----------------------------------------------------------------------------
class CEntityWithNihiShield
{
public:
	virtual bool	RegisterShield( CPropNihilanthShield *pShield );
	virtual bool	OnShieldDead( void );
	virtual void	RepairShield( float flAmount );
	virtual int		OnShieldDamage( const CTakeDamageInfo &info );
	virtual void	OnHoleDamage( const CTakeDamageInfo &info ) = 0;

	CPropNihilanthShield	*m_pShield;
};

//-----------------------------------------------------------------------------
class CPropNihilanthShield : public CDynamicProp
{
	DECLARE_CLASS( CPropNihilanthShield, CDynamicProp );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CPropNihilanthShield();
	virtual ~CPropNihilanthShield() {}

	virtual void	Spawn( void );
	virtual void	OnRestore( void );
	virtual int		OnTakeDamage( const CTakeDamageInfo &info );
	virtual int		TakeHealth( float flHealth, int bitsDamageType );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual void	PopulatePoseParameters( void );

	void			MahThink( void );
	bool			BindToProtectedEntity( void );
	void			UpdateMyHPFactor( void );

	float					m_fStartHP;
	string_t				m_szGaurdedEntityName;
	CEntityWithNihiShield	*m_pGuardedEntity;
	CNetworkArray( Vector, m_arrImpactPoints, 32 );
	CNetworkArray( float, m_arrImpactFactor, 32 );
	CNetworkVar( int, m_nImpactCount );
	CNetworkVar( float, m_fHPFactorShield );
	float					m_fHealingBoost;
};

//-----------------------------------------------------------------------------
class CNihilanth_Shield_Front : public CDynamicProp
{
	DECLARE_CLASS( CNihilanth_Shield_Front, CDynamicProp );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CNihilanth_Shield_Front();
#ifdef _MSC_VER
	virtual ~CNihilanth_Shield_Front() {}
#endif

	virtual void	Spawn( void );
	virtual void	OnRestore( void );
	virtual int		OnTakeDamage( const CTakeDamageInfo &info );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual void	PopulatePoseParameters( void );

	void			MahThink( void );
	void			SetGauradedEntity( CNPC_Nihilanth *pEntity );
	bool			CreateABall( bool bShock, float flDamage, Vector vecLocalPos );
	void			UpdatePosAngles( bool bMove );
	bool			ReleaseBallz( int nCount );
	bool			UpdateBallz( void );

	int				m_tMyState;
	float			m_fMyRadius;
	float			m_fGatheredDamage_fire;
	float			m_fGatheredDamage_shock;
	float			m_fTimeToDie[4];
	CBaseEntity		*m_pEnemy;
	CNPC_Nihilanth	*m_pGaurdedEntity;
	CUtlVectorFixed<CNihiBallz *, 1000> m_listBallz;
	CUtlVectorFixed<Vector, 1000> m_listBallz_Offsets;
	int				m_nImpactSequence;
	int				m_nSpawnSequence;
	int				m_nSpinStartSequence;
	int				m_nSpinLoopSequence;
	int				m_nCatchAttachment;
	int				m_nSpinLoopStartEvent;
	float			m_fColImpactDelta;
	float			m_fTimeToPrepToFire;
	float			m_fTimeToFire;
	int				m_nBallzPerSec;
	CNetworkColor32( m_tShieldColor );
	CNetworkColor32( m_tShieldColorFire );
	CNetworkVar( bool, m_bPrepToFire );
	CNetworkVar( float, m_fPrepToFireRadius );
	CNetworkArray( Vector, m_arrImpactPoints, 32 );
	CNetworkArray( float, m_arrImpactFactor, 32 );
	CNetworkArray( int, m_arrImpactDmgType, 32 );
	CNetworkArray( float, m_arrImpactDmg, 32 );
	CNetworkVar( int, m_nImpactCount );
};

#endif // NPC_NIHI_SHIELD_H
