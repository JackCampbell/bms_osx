//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of npc_apache and npc_osprey: following path_tracks, dying, rotor sound and wind.
//
//=============================================================================//

#ifndef AI_BASEHELICOPTER_H
#define AI_BASEHELICOPTER_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_trackpather.h"
#include "ai_baseaviator.h"
#include "targetmotionevent.h"
#include "ai_rotorwash.h"
#include "physics_bone_follower.h"
#include "dopplereffecthelper.h"

class CAI_BaseHelicopter : public CAI_BaseAviator<CAI_TrackPather>, public CTargetMotionEvent
{
public:
	DECLARE_CLASS( CAI_BaseHelicopter, CAI_BaseAviator<CAI_TrackPather> );
	DECLARE_DATADESC();

	CAI_BaseHelicopter( const char *pszRotorSound = NULL );

	virtual void SetTransmit( CCheckTransmitInfo* a0, bool a1 );
	virtual void Spawn();
	virtual void Precache();
	virtual void OnRestore();
	virtual bool PassesDamageFilter( CTakeDamageInfo const& a0 );
	virtual void TraceAttack( CTakeDamageInfo const& a0, Vector const& a1, trace_t * a2, CDmgAccumulator* a3 );
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual void UpdateOnRemove();
	virtual bool CreateVPhysics();
	virtual void VPhysicsCollision( int a0, gamevcollisionevent_t* a1 );
	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& a0 );
	virtual bool ShouldGib( CTakeDamageInfo const& a0 );
	virtual bool Event_Gibbed( CTakeDamageInfo const& a0 );
	virtual void StartNPC();
	virtual bool CreateComponents();
	virtual void RunAI();
	virtual bool OverrideMove( float a0 );
	virtual bool GetTrackPatherTarget( Vector* a0 );
	virtual CBaseEntity * GetTrackPatherTargetEnt();
	virtual void ValidateGoalPosition( Vector& a0 );
	virtual void ComputeIdealPosition( Vector& a0 );
	virtual float GetSpeed();
	virtual void IntializeBoneController();
	virtual void StartUp();
	virtual void RemoveComponets();
	virtual void CreateExplosion( bool a0, Vector a1 );
	virtual void FindNearestCrashPoint();
	virtual void ComputeRandomOffset();
	virtual void UpdateNavigation();
	virtual bool PathTrackForceAngles();
	virtual bool IsCrashing();
	void InputActivate( inputdata_t &inputdata );
	void InputEnableRotorWash( inputdata_t &inputdata );
	void InputDisableRotorWash( inputdata_t &inputdata );
	void InputMoveTopSpeed( inputdata_t &inputdata );
	void InputMoveSpecifiedSpeed( inputdata_t &inputdata );
	void InputSetAngles( inputdata_t &inputdata );
	void InputEnableRotorSound( inputdata_t &inputdata );
	void InputDisableRotorSound( inputdata_t &inputdata );
	void InputKill( inputdata_t &inputdata );
	void InputSelfDestruct( inputdata_t &inputdata );
	void InputSetHealth( inputdata_t &inputdata );

protected:
	// CAI_BaseAviator<CAI_TrackPather> ends at 0xf04; the CTargetMotionEvent base follows (0x28 bytes)
	IPhysicsMotionController	*m_pCrashingController;	// 0xf2c
	float					m_flRandomOffsetTime;	// 0xf30
	Vector					m_vRandomOffset;		// 0xf34
	CAI_RotorWash			m_RotorWash;			// 0xf40
	CBoneFollowerManager	m_BoneFollowerManager;	// 0xf70
	COutputEvent			m_OnKilled;				// 0xf88
	CDopplerEffectHelper	m_RotorSound;			// 0xfa0
	// sizeof 0xfb4

	void CreateRandomExplosion( int nCount );
};

#endif // AI_BASEHELICOPTER_H
