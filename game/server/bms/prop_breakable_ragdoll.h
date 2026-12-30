//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: prop_ragdoll and physics_prop_ragdoll, see prop_breakable_ragdoll.cpp
//
//=============================================================================//

#ifndef PROP_BREAKABLE_RAGDOLL_H
#define PROP_BREAKABLE_RAGDOLL_H
#ifdef _WIN32
#pragma once
#endif

#include "physics_prop_ragdoll.h"
#include "utlmap.h"

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CPropBreakableRagdoll : public CRagdollProp
{
	DECLARE_CLASS( CPropBreakableRagdoll, CRagdollProp );
	DECLARE_DATADESC();

public:
	CPropBreakableRagdoll();

	virtual void	Precache( void );
	virtual int		ObjectCaps( void );
	virtual void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	virtual int		BloodColor( void );
	virtual void	OnRestore( void );

	virtual void	TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator );
	virtual int		OnTakeDamage( const CTakeDamageInfo &info );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual void	VPhysicsCollision( int index, gamevcollisionevent_t *pEvent );
	virtual void	InitRagdoll( const Vector &forceVector, int forceBone, const Vector &forcePos, matrix3x4_t *pPrevBones, matrix3x4_t *pBoneToWorld, float dt, int collisionGroup, bool activateRagdoll, bool bWakeRagdoll = true );

	virtual bool	CanTakeDamage( const CTakeDamageInfo &info );	// may this hit destroy it?

	void			BloodPoolThink( void );
	void			InputAllowBloodPool( inputdata_t &inputdata );

	int				HitGroupFromPhysicsBone( int iPhysicsBone );
	void			SetupBloodPool( void );
	void			RagdollBreakNormal( const CTakeDamageInfo &info, const trace_t &tr );

	static bool		ContainsHitGroup( CBaseAnimating *pAnimating, int iHitGroup );
	static int		BloodColorFromRagdoll( ragdoll_t *pRagdoll );
	static float	VPhysicsGetTotalMass( CBaseEntity *pEntity );

private:
	bool			m_bPropGib;							// the model has gib pieces
	int				m_iBloodColor;
	int				m_iObjectCaps;
	bool			m_bCanCreateBloodPool;
	CUtlMap<int, int> m_HitGroupMap;					// physics bone -> hitgroup, from the model's hitboxes
};

#endif // PROP_BREAKABLE_RAGDOLL_H
