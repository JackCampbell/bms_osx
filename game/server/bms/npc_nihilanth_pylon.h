//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Healing crystals around the Nihilanth's chamber.
//
//=============================================================================//

#ifndef NPC_NIHILANTH_PYLON_H
#define NPC_NIHILANTH_PYLON_H
#ifdef _WIN32
#pragma once
#endif

#include "props.h"

class CNPC_Nihilanth;

class CNPC_NihilanthPylon : public CDynamicProp
{
	DECLARE_CLASS( CNPC_NihilanthPylon, CDynamicProp );
	DECLARE_DATADESC();

public:
	CNPC_NihilanthPylon();

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	OnRestore( void );
	virtual Class_T	Classify( void );
	virtual void	TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator );
	virtual int		OnTakeDamage( const CTakeDamageInfo &info );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual void	PopulatePoseParameters( void );

	void			AnimThink( void );
	void			InputDangerWarning( inputdata_t &inputdata );

	void			KillTheCrystal( void );
	void			OpenCrystal( void );
	void			CloseCrystal( void );
	bool			DidPylonJustGotKilled( void );
	void			RegisterNihi( CNPC_Nihilanth *pNihi );

	bool			IsDead( void ) const { return m_isDead; }
	bool			IsOpen( void ) const { return m_isOpen; }
	bool			ShouldHealNihi( void ) const { return m_bHealNihi; }
	bool			ShouldHealShield( void ) const { return m_bHealShield; }

private:
	bool			m_isDead;
	bool			m_isOpen;
	bool			m_bGodModeOn;
	bool			m_JustKilledFlag;
	float			m_hp;
	bool			m_bHealNihi;
	bool			m_bHealShield;

	COutputEvent	m_CrystalKilled;
	COutputEvent	m_OnDangerWarningReceived;
	COutputEvent	m_Crystal_Open;
	COutputEvent	m_Crystal_Closed;

	CNPC_Nihilanth	*m_pMyNihi;
};

#endif // NPC_NIHILANTH_PYLON_H
