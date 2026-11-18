//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "util_shared.h"
#include "ai_basehelicopter.h"
#include "particleemitterhelper.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_apache_health( "sk_apache_health", "200", 0 );
ConVar sk_apache_fire_cone( "sk_apache_fire_cone", "20", 0 );
ConVar sk_apache_fire_cone_nerfed( "sk_apache_fire_cone_nerfed", "40", 0 );
ConVar sk_apache_resttime( "sk_apache_resttime", "2", 0 );
ConVar sk_apache_chargetime( "sk_apache_chargetime", "2", 0 );
ConVar sk_apache_burst_count_max( "sk_apache_burst_count_max", "40", 0 );
ConVar sk_apache_burst_count_min( "sk_apache_burst_count_min", "30", 0 );
ConVar sk_apache_burst_hit_max( "sk_apache_burst_hit_max", "5", 0 );
ConVar sk_apache_burst_hit_min( "sk_apache_burst_hit_min", "1", 0 );
ConVar sk_apache_burst_interval( "sk_apache_burst_interval", "5", 0 );
ConVar sk_apache_rocket_resttime( "sk_apache_rocket_resttime", "16", 0 );
ConVar sk_apache_rocket_resttime_nominigun( "sk_apache_rocket_resttime_nominigun", "8", 0 );
ConVar sk_apache_rocket_barrage_count( "sk_apache_rocket_barrage_count", "8", 0 );
ConVar sk_apache_rocket_barrage_resttime( "sk_apache_rocket_barrage_resttime", "4", 0 );
ConVar sk_apache_rocket_barrage_bursttime( "sk_apache_rocket_barrage_bursttime", "0.1", 0 );
ConVar sk_apache_rocket_min_rocket_distance( "sk_apache_rocket_min_rocket_distance", "2000", 0 );
ConVar sk_apache_rocket_min_rocket_dot( "sk_apache_rocket_min_rocket_dot", "0.8", 0 );
ConVar sk_apache_boss_stage_0_health( "sk_apache_boss_stage_0_health", "25", 0 );
ConVar sk_apache_boss_stage_1_health( "sk_apache_boss_stage_1_health", "35", 0 );
ConVar sk_apache_boss_stage_2_health( "sk_apache_boss_stage_2_health", "35", 0 );
ConVar sk_apache_boss_stage_3_health( "sk_apache_boss_stage_3_health", "35", 0 );
ConVar sk_apache_boss_max_stages( "sk_apache_boss_max_stages", "3", 0 );
ConVar sk_apache_rpg_speed( "sk_apache_rpg_speed", "250", 0 );
ConVar sk_apache_50cal_dmg( "sk_apache_50cal_dmg", "7", 0 );

class CTraceFilterChopper : public CTraceFilterSimple
{
public:
	DECLARE_CLASS( CTraceFilterChopper, CTraceFilterSimple );

	virtual bool ShouldHitEntity( IHandleEntity* a0, int a1 );

private:
};

class CNPC_Apache : public CAI_BaseHelicopter
{
public:
	CNPC_Apache() :
		m_MuzzleParticle( "npc_apache_muzzleflash" )
	{
	}

	DECLARE_CLASS( CNPC_Apache, CAI_BaseHelicopter );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual void Activate();
	virtual void OnRestore();
	virtual Class_T Classify();
	virtual float GetAutoAimRadius();
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual void StopLoopingSounds();
	virtual void MakeTracer( Vector const& a0, CGameTrace const& a1, int a2 );
	virtual bool FVisible( CBaseEntity* a0, int a1, CBaseEntity** a2 );
	virtual void PopulatePoseParameters();
	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& a0 );
	virtual Vector GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 );
	virtual void RunAI();
	virtual int SelectSchedule();
	virtual CBaseEntity * BestEnemy();
	virtual bool IsValidEnemy( CBaseEntity* a0 );
	virtual bool ShouldChooseNewEnemy();
	virtual bool IsCurTaskContinuousMove();
	virtual bool FValidateHintType( CAI_Hint* a0 );
	virtual Vector GetActualShootPosition( Vector const& a0 );
	virtual CBaseEntity * FindTrackBlocker( Vector const& a0, Vector const& a1 );
	virtual bool ShouldUseFixedPatrolLogic();
	virtual void ComputeLinearAcceleration( Vector& a0 );
	virtual void GetAngleLimits( float& a0, float& a1, float& a2 );
	virtual float GetMaxSpeed();
	virtual Vector GetLinearAccel();
	virtual Vector2D GetThetaPitchLimit();
	virtual Vector2D GetThetaRollLimit();
	virtual Vector2D GetVelYawLimit();
	virtual Vector GetMaxAngularAccel();
	virtual void IntializeBoneController();
	void InputSetRocketTarget( inputdata_t &inputdata );
	void InputEnableRockets( inputdata_t &inputdata );
	void InputDisableRockets( inputdata_t &inputdata );
	void InputEnableMiniGun( inputdata_t &inputdata );
	void InputDisableMiniGun( inputdata_t &inputdata );
	void InputEnableRocketBarrage( inputdata_t &inputdata );
	void InputDisableRocketBarrage( inputdata_t &inputdata );
	void InputForceIncrementDamageEffectLevel( inputdata_t &inputdata );
	void InputOmniscientOn( inputdata_t &inputdata );
	void InputOmniscientOff( inputdata_t &inputdata );
	void InputBlindfireOn( inputdata_t &inputdata );
	void InputBlindfireOff( inputdata_t &inputdata );

private:
	char	m_pad_lead[4036 - sizeof( CAI_BaseHelicopter )];
	int	m_nRocketState;	// 0xfc4
	float	m_flNextRpgAttack;	// 0xfc8
	float	m_flGoalRollDmg;	// 0xfcc
	EHANDLE	m_hForcedRocketTarget;	// 0xfd0
	int	m_nGunState;	// 0xfd4
	float	m_flChargeTime;	// 0xfd8
	Vector	m_vecTargetPosition;	// 0xfdc
	Vector	m_angGun;	// 0xfe8
	int	m_nRemainingBursts;	// 0xff4
	int	m_nMaxBurstHits;	// 0xff8
	int	m_nBurstHits;	// 0xffc
	int	m_iDamageLevel;	// 0x1000
	int	m_nBossStage;	// 0x1004
	COutputEvent	m_OnBossStage0;	// 0x1008
	COutputEvent	m_OnBossStage1;	// 0x1020
	COutputEvent	m_OnBossStage2;	// 0x1038
	COutputEvent	m_OnBossStage3;	// 0x1050
	Vector	m_vLinearAcceleration;	// 0x1068
	Vector	m_vTargetPosition;	// 0x1074
	Vector	m_vFacingDirection;	// 0x1080
	CParticleEmitterHelper	m_MuzzleParticle;	// 0x108c
	COutputEvent	m_OnWishToDie;	// 0x1094
	char	m_pad_10ac[8];
	bool	m_bAllowMiniGun;	// 0x10b4
	bool	m_bAllowRockets;	// 0x10b5
	bool	m_bAllowRocketBarrage;	// 0x10b6
	char	m_pad_10b7[1];
	int	m_iRocketBarrageShots;	// 0x10b8
	bool	m_bRightRocket;	// 0x10bc
	char	m_pad_10bd[3];
	EHANDLE	m_hRocketWarningLight[2];	// 0x10c0
	bool	m_bBlindfire;	// 0x10c8
	bool	m_bOmniscient;	// 0x10c9
	bool	m_bNerfedFireCone;	// 0x10ca
	char	m_pad_10cb[1];
	// sizeof 4300 (0x10cc)
};

bool CTraceFilterChopper::ShouldHitEntity( IHandleEntity* a0, int a1 )
{
	return BaseClass::ShouldHitEntity( a0, a1 );
}

void CNPC_Apache::Spawn()
{
	BaseClass::Spawn();
}

void CNPC_Apache::Precache()
{
	BaseClass::Precache();
}

void CNPC_Apache::Activate()
{
	BaseClass::Activate();
}

void CNPC_Apache::OnRestore()
{
	BaseClass::OnRestore();
}

Class_T CNPC_Apache::Classify()
{
	return BaseClass::Classify();
}

float CNPC_Apache::GetAutoAimRadius()
{
	return BaseClass::GetAutoAimRadius();
}

void CNPC_Apache::Event_Killed( CTakeDamageInfo const& a0 )
{
	BaseClass::Event_Killed( a0 );
}

void CNPC_Apache::StopLoopingSounds()
{
	BaseClass::StopLoopingSounds();
}

void CNPC_Apache::MakeTracer( Vector const& a0, CGameTrace const& a1, int a2 )
{
	BaseClass::MakeTracer( a0, a1, a2 );
}

bool CNPC_Apache::FVisible( CBaseEntity* a0, int a1, CBaseEntity** a2 )
{
	return BaseClass::FVisible( a0, a1, a2 );
}

void CNPC_Apache::PopulatePoseParameters()
{
	BaseClass::PopulatePoseParameters();
}

int CNPC_Apache::OnTakeDamage_Alive( CTakeDamageInfo const& a0 )
{
	return BaseClass::OnTakeDamage_Alive( a0 );
}

Vector CNPC_Apache::GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 )
{
	return BaseClass::GetAttackSpread( a0, a1 );
}

void CNPC_Apache::RunAI()
{
	BaseClass::RunAI();
}

int CNPC_Apache::SelectSchedule()
{
	return BaseClass::SelectSchedule();
}

CBaseEntity * CNPC_Apache::BestEnemy()
{
	return BaseClass::BestEnemy();
}

bool CNPC_Apache::IsValidEnemy( CBaseEntity* a0 )
{
	return BaseClass::IsValidEnemy( a0 );
}

bool CNPC_Apache::ShouldChooseNewEnemy()
{
	return BaseClass::ShouldChooseNewEnemy();
}

bool CNPC_Apache::IsCurTaskContinuousMove()
{
	return BaseClass::IsCurTaskContinuousMove();
}

bool CNPC_Apache::FValidateHintType( CAI_Hint* a0 )
{
	return BaseClass::FValidateHintType( a0 );
}

Vector CNPC_Apache::GetActualShootPosition( Vector const& a0 )
{
	return BaseClass::GetActualShootPosition( a0 );
}

CBaseEntity * CNPC_Apache::FindTrackBlocker( Vector const& a0, Vector const& a1 )
{
	return BaseClass::FindTrackBlocker( a0, a1 );
}

bool CNPC_Apache::ShouldUseFixedPatrolLogic()
{
	return BaseClass::ShouldUseFixedPatrolLogic();
}

void CNPC_Apache::ComputeLinearAcceleration( Vector& a0 )
{
	BaseClass::ComputeLinearAcceleration( a0 );
}

void CNPC_Apache::GetAngleLimits( float& a0, float& a1, float& a2 )
{
	BaseClass::GetAngleLimits( a0, a1, a2 );
}

float CNPC_Apache::GetMaxSpeed()
{
	return BaseClass::GetMaxSpeed();
}

Vector CNPC_Apache::GetLinearAccel()
{
	return BaseClass::GetLinearAccel();
}

Vector2D CNPC_Apache::GetThetaPitchLimit()
{
	return BaseClass::GetThetaPitchLimit();
}

Vector2D CNPC_Apache::GetThetaRollLimit()
{
	return BaseClass::GetThetaRollLimit();
}

Vector2D CNPC_Apache::GetVelYawLimit()
{
	return BaseClass::GetVelYawLimit();
}

Vector CNPC_Apache::GetMaxAngularAccel()
{
	return BaseClass::GetMaxAngularAccel();
}

void CNPC_Apache::IntializeBoneController()
{
	BaseClass::IntializeBoneController();
}

void CNPC_Apache::InputSetRocketTarget( inputdata_t &inputdata )
{
}

void CNPC_Apache::InputEnableRockets( inputdata_t &inputdata )
{
}

void CNPC_Apache::InputDisableRockets( inputdata_t &inputdata )
{
}

void CNPC_Apache::InputEnableMiniGun( inputdata_t &inputdata )
{
}

void CNPC_Apache::InputDisableMiniGun( inputdata_t &inputdata )
{
}

void CNPC_Apache::InputEnableRocketBarrage( inputdata_t &inputdata )
{
}

void CNPC_Apache::InputDisableRocketBarrage( inputdata_t &inputdata )
{
}

void CNPC_Apache::InputForceIncrementDamageEffectLevel( inputdata_t &inputdata )
{
}

void CNPC_Apache::InputOmniscientOn( inputdata_t &inputdata )
{
}

void CNPC_Apache::InputOmniscientOff( inputdata_t &inputdata )
{
}

void CNPC_Apache::InputBlindfireOn( inputdata_t &inputdata )
{
}

void CNPC_Apache::InputBlindfireOff( inputdata_t &inputdata )
{
}

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_Apache )	// base CAI_BaseHelicopter
	DEFINE_FIELD( m_vecTargetPosition, FIELD_VECTOR ),	// +0xfdc
	DEFINE_FIELD( m_angGun, FIELD_VECTOR ),	// +0xfe8
	DEFINE_FIELD( m_nRemainingBursts, FIELD_INTEGER ),	// +0xff4
	DEFINE_FIELD( m_nMaxBurstHits, FIELD_INTEGER ),	// +0xff8
	DEFINE_FIELD( m_nBurstHits, FIELD_INTEGER ),	// +0xffc
	DEFINE_FIELD( m_flChargeTime, FIELD_TIME ),	// +0xfd8
	DEFINE_FIELD( m_nGunState, FIELD_INTEGER ),	// +0xfd4
	DEFINE_FIELD( m_nBossStage, FIELD_INTEGER ),	// +0x1004
	DEFINE_FIELD( m_nRocketState, FIELD_INTEGER ),	// +0xfc4
	DEFINE_FIELD( m_vLinearAcceleration, FIELD_VECTOR ),	// +0x1068
	DEFINE_FIELD( m_vTargetPosition, FIELD_VECTOR ),	// +0x1074
	DEFINE_FIELD( m_vFacingDirection, FIELD_VECTOR ),	// +0x1080
	DEFINE_FIELD( m_flNextRpgAttack, FIELD_TIME ),	// +0xfc8
	DEFINE_FIELD( m_flGoalRollDmg, FIELD_FLOAT ),	// +0xfcc
	DEFINE_FIELD( m_hForcedRocketTarget, FIELD_EHANDLE ),	// +0xfd0
	DEFINE_FIELD( m_iDamageLevel, FIELD_INTEGER ),	// +0x1000
	DEFINE_EMBEDDED( m_MuzzleParticle ),	// +0x108c td=CParticleEmitterHelper
//	DEFINE_INPUTFUNC( FIELD_STRING, "SetRocketTarget", InputSetRocketTarget ),
//	DEFINE_INPUTFUNC( FIELD_VOID, "EnableRockets", InputEnableRockets ),
//	DEFINE_INPUTFUNC( FIELD_VOID, "DisableRockets", InputDisableRockets ),
//	DEFINE_INPUTFUNC( FIELD_VOID, "EnableMiniGun", InputEnableMiniGun ),
//	DEFINE_INPUTFUNC( FIELD_VOID, "DisableMiniGun", InputDisableMiniGun ),
//	DEFINE_INPUTFUNC( FIELD_VOID, "EnableRocketBarrage", InputEnableRocketBarrage ),
//	DEFINE_INPUTFUNC( FIELD_VOID, "DisableRocketBarrage", InputDisableRocketBarrage ),
//	DEFINE_INPUTFUNC( FIELD_INTEGER, "ForceIncrementDamageEffectLevel", InputForceIncrementDamageEffectLevel ),
//	DEFINE_INPUTFUNC( FIELD_VOID, "OmniscientOn", InputOmniscientOn ),
//	DEFINE_INPUTFUNC( FIELD_VOID, "OmniscientOff", InputOmniscientOff ),
//	DEFINE_INPUTFUNC( FIELD_VOID, "BlindfireOn", InputBlindfireOn ),
//	DEFINE_INPUTFUNC( FIELD_VOID, "BlindfireOff", InputBlindfireOff ),
	DEFINE_OUTPUT( m_OnWishToDie, "OnWishToDie" ),	// +0x1094
	DEFINE_OUTPUT( m_OnBossStage0, "m_OnBossStage0" ),	// +0x1008
	DEFINE_OUTPUT( m_OnBossStage1, "m_OnBossStage1" ),	// +0x1020
	DEFINE_OUTPUT( m_OnBossStage2, "m_OnBossStage2" ),	// +0x1038
	DEFINE_OUTPUT( m_OnBossStage3, "m_OnBossStage3" ),	// +0x1050
//	DEFINE_SOUNDPATCH( m_pGunFiringSound ),	// +0x10ac
//	DEFINE_SOUNDPATCH( m_pDangerCrashSound ),	// +0x10b0
	DEFINE_FIELD( m_bAllowMiniGun, FIELD_BOOLEAN ),	// +0x10b4
	DEFINE_FIELD( m_bAllowRockets, FIELD_BOOLEAN ),	// +0x10b5
	DEFINE_FIELD( m_bAllowRocketBarrage, FIELD_BOOLEAN ),	// +0x10b6
	DEFINE_FIELD( m_iRocketBarrageShots, FIELD_INTEGER ),	// +0x10b8
	DEFINE_FIELD( m_bRightRocket, FIELD_BOOLEAN ),	// +0x10bc
	DEFINE_FIELD( m_hRocketWarningLight[0], FIELD_EHANDLE ),	// +0x10c0
	DEFINE_FIELD( m_hRocketWarningLight[1], FIELD_EHANDLE ),	// +0x10c4
	DEFINE_FIELD( m_bBlindfire, FIELD_BOOLEAN ),	// +0x10c8
	DEFINE_FIELD( m_bOmniscient, FIELD_BOOLEAN ),	// +0x10c9
	DEFINE_KEYFIELD( m_bNerfedFireCone, FIELD_BOOLEAN, "bNerfedFireCone" ),	// +0x10ca
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_apache, CNPC_Apache );	// sizeof 4300

