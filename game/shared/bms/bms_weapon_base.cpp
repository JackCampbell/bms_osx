//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Base class of all Black Mesa weapons (attack modes from the weapon
//			params, lowering, fidgets, sprint animations, NPC firing).
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base.h"
#include "bms_shareddefs.h"
#include "in_buttons.h"
#include "gamerules.h"
#include "particle_parse.h"
#include "te_bullet.h"

#ifdef CLIENT_DLL
#include "c_bms_player.h"
#include "bms_viewmodel.h"
#else
#include "bms_player.h"
#include "bms_viewmodel.h"
#include "igameevents.h"
#include "ai_basenpc.h"
#include "soundent.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar sv_always_run;
#ifndef CLIENT_DLL
extern int gEvilImpulse101;
extern void *SendProxy_SendActiveLocalWeaponDataTable( const SendProp *pProp, const void *pStruct, const void *pVarData, CSendProxyRecipients *pRecipients, int objectID );
#endif

ConVar sv_tracereffects_limit_general( "sv_tracereffects_limit_general", "15", FCVAR_REPLICATED, "Limits the number of visible tracers per frame" );

static float s_flEffectsFrameTime = 0.0f;
static int s_numEffectsThisFrame = 0;

#ifndef CLIENT_DLL
BEGIN_DATADESC( CBlackMesaBaseWeapon )
	DEFINE_FIELD( m_flNextFidget, FIELD_FLOAT ),
	DEFINE_FIELD( m_bIsLowered, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bFirstDeploy, FIELD_BOOLEAN ),
END_DATADESC()
#endif

BEGIN_NETWORK_TABLE_NOBASE( CBlackMesaBaseWeapon, DT_LocalActiveBlackMesaWeaponData )
#ifdef CLIENT_DLL
	RecvPropBool( RECVINFO( m_bReleasedAttack1Button ) ),
	RecvPropBool( RECVINFO( m_bReleasedAttack2Button ) ),
	RecvPropBool( RECVINFO( m_bHoldingAttack1Button ) ),
	RecvPropBool( RECVINFO( m_bHoldingAttack2Button ) ),
	RecvPropBool( RECVINFO( m_bIsLowered ) ),
#else
	SendPropBool( SENDINFO( m_bReleasedAttack1Button ) ),
	SendPropBool( SENDINFO( m_bReleasedAttack2Button ) ),
	SendPropBool( SENDINFO( m_bHoldingAttack1Button ) ),
	SendPropBool( SENDINFO( m_bHoldingAttack2Button ) ),
	SendPropBool( SENDINFO( m_bIsLowered ) ),
#endif
END_NETWORK_TABLE()

IMPLEMENT_NETWORKCLASS_ALIASED( BlackMesaBaseWeapon, DT_BlackMesaBaseWeapon )

BEGIN_NETWORK_TABLE( CBlackMesaBaseWeapon, DT_BlackMesaBaseWeapon )
#ifdef CLIENT_DLL
	RecvPropDataTable( "LocalBlackMesaWeaponData", 0, 0, &REFERENCE_RECV_TABLE( DT_LocalActiveBlackMesaWeaponData ) ),
	RecvPropFloat( RECVINFO( m_flNextFidget ) ),
	RecvPropInt( RECVINFO( m_spawnflags ) ),
#else
	SendPropExclude( "DT_BaseAnimating", "m_nSequence" ),
	SendPropDataTable( "LocalBlackMesaWeaponData", 0, &REFERENCE_SEND_TABLE( DT_LocalActiveBlackMesaWeaponData ), SendProxy_SendActiveLocalWeaponDataTable ),
	SendPropFloat( SENDINFO( m_flNextFidget ) ),
	SendPropInt( SENDINFO( m_spawnflags ) ),
#endif
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CBlackMesaBaseWeapon )
END_PREDICTION_DATA()

ConVar sv_reload_point_enabled( "sv_reload_point_enabled", "1", FCVAR_CHEAT );

bool CBlackMesaBaseWeapon::ForceWeaponSwitch( void ) const
{
	return CanPlayPickupAnimation();
}

bool CBlackMesaBaseWeapon::ShouldResetLower( void ) const
{
	return m_flNextPrimaryAttack > gpGlobals->curtime;
}

bool CBlackMesaBaseWeapon::CanLower( void )
{
	return !ShouldResetLower();
}

void CBlackMesaBaseWeapon::PrimaryAttack( void )
{
	FireBullet( WEAPON_ATTACK_PRIMARY );
}

int CBlackMesaBaseWeapon::GetRandomBurst( void ) const
{
	return random->RandomInt( GetMinBurst(), GetMaxBurst() );
}

float CBlackMesaBaseWeapon::CalcViewmodelBob( void )
{
	return 0.0f;
}

void CBlackMesaBaseWeapon::AddViewmodelBob( CBaseViewModel *viewmodel, Vector &origin, QAngle &angles )
{
}

void CBlackMesaBaseWeapon::WeaponIdle( void )
{
	if ( !HasWeaponIdleTimeElapsed() )
		return;

	if ( IsLowered() )
	{
		SendWeaponAnim( ACT_VM_IDLE_LOWERED );
		return;
	}

	if ( ShouldFidget() )
	{
		SendWeaponAnim( ACT_VM_FIDGET );
		return;
	}

	SendWeaponAnim( GetIdleActivity() );
}

#ifndef CLIENT_DLL
void CBlackMesaBaseWeapon::SecondaryAttackNPC( void )
{
}
#endif

bool CBlackMesaBaseWeapon::IsPredicted( void ) const
{
	return g_pGameRules ? g_pGameRules->IsMultiplayer() : false;
}

Activity CBlackMesaBaseWeapon::GetDrawActivity( void ) const
{
	return CanPlayPickupAnimation() ? ACT_VM_PICKUP : ACT_VM_DRAW;
}

Activity CBlackMesaBaseWeapon::GetIdleActivity( void ) const
{
	return ShouldPlaySprintAnim() ? ACT_VM_SPRINT_IDLE : ACT_VM_IDLE;
}

int CBlackMesaBaseWeapon::GetShellCasingSound( void )
{
	return 32;
}

float CBlackMesaBaseWeapon::GetWeaponFov( void ) const
{
	return GetBlackMesaWpnData().m_flFovViewmodel;
}

int CBlackMesaBaseWeapon::GetMinBurst( void ) const
{
	return GetBlackMesaWpnData().m_NPCAttack.m_nBurstCountMin;
}

int CBlackMesaBaseWeapon::GetMaxBurst( void ) const
{
	return GetBlackMesaWpnData().m_NPCAttack.m_nBurstCountMax;
}

float CBlackMesaBaseWeapon::GetMinRestTime( void ) const
{
	return GetBlackMesaWpnData().m_NPCAttack.m_flRestTimeMin;
}

float CBlackMesaBaseWeapon::GetMaxRestTime( void ) const
{
	return GetBlackMesaWpnData().m_NPCAttack.m_flRestTimeMax;
}

#ifndef CLIENT_DLL
void CBlackMesaBaseWeapon::Operator_ForceNPCFire( CBaseCombatCharacter *pOperator, bool bSecondary )
{
	if ( bSecondary )
	{
		SecondaryAttackNPC();
	}
	else
	{
		PrimaryAttackNPC();
	}
}
#endif

#ifndef CLIENT_DLL
void CBlackMesaBaseWeapon::PrimaryAttackNPC( void )
{
#ifndef CLIENT_DLL
	CAI_BaseNPC *pNPC = GetOwner()->MyNPCPointer();
	if ( !pNPC )
		return;

	WeaponSound( SINGLE_NPC );

	Vector vecShootOrigin = pNPC->Weapon_ShootPosition();
	QAngle angShoot;
	Vector vecShootDir = pNPC->GetActualShootTrajectory( vecShootOrigin );
	VectorAngles( vecShootDir, angShoot );

	FireWeaponBullets( pNPC, vecShootOrigin, angShoot, GetWeaponID(), WEAPON_ATTACK_PRIMARY, CBaseEntity::GetPredictionRandomSeed( true ) );

	pNPC->DoMuzzleFlash();

	CSoundEnt::InsertSound( SOUND_COMBAT | SOUND_CONTEXT_GUNFIRE, pNPC->GetAbsOrigin(), SOUNDENT_VOLUME_MACHINEGUN, 0.2f, pNPC, SOUNDENT_CHANNEL_WEAPON, pNPC->GetEnemy() );

	int iClip = m_iClip1 - 1;
	m_iClip1.GetForModify() = iClip;
#endif
}
#endif

const Vector &CBlackMesaBaseWeapon::GetBulletSpread( WeaponAttackMode_t mode ) const
{
	if ( GetBlackMesaPlayer() )
		return GetBlackMesaWpnData().m_Attacks[mode].m_Bullet.m_vecSpread;

	return GetBlackMesaWpnData().m_NPCAttack.m_Bullet.m_vecSpread;
}

float CBlackMesaBaseWeapon::GetFireRate( WeaponAttackMode_t mode ) const
{
	if ( GetBlackMesaPlayer() )
		return GetBlackMesaWpnData().m_Attacks[mode].m_flCycle;

	return GetBlackMesaWpnData().m_NPCAttack.m_flCycle;
}

bool CBlackMesaBaseWeapon::ShouldPlaySprintAnim( void ) const
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer || m_bInReload || sv_always_run.GetBool() || GetActivity() == ACT_VM_PICKUP )
		return false;

	return pPlayer->IsSprinting();
}

void CBlackMesaBaseWeapon::OnSprintEntered( void )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
		return;

	SendWeaponAnim( ACT_VM_SPRINT_ENTER );
}

void CBlackMesaBaseWeapon::OnSprintLeaved( void )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
		return;

	SendWeaponAnim( ACT_VM_SPRINT_LEAVE );
}

#ifndef CLIENT_DLL
bool CBlackMesaBaseWeapon::CanPlayPickupAnimation( void ) const
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
		return false;

	if ( pPlayer->GetForcedWeaponDeployID() == GetWeaponID() )
		return true;

	if ( !m_bFirstDeploy || g_pGameRules->IsMultiplayer() || gEvilImpulse101 )
		return false;

	BMWeaponID iWeaponID = (BMWeaponID)GetWeaponID();
	pPlayer->m_persistentData.NetworkStateChanged();
	if ( iWeaponID < WEAPON_MAX && pPlayer->m_persistentData.m_bPlayedWeaponPickup[iWeaponID] )
		return false;

	if ( GetWeaponID() != WEAPON_GLOCK )
		return true;

	return !V_strnicmp( STRING( gpGlobals->mapname ), "bm_c2a5e", 8 );
}
#endif

bool CBlackMesaBaseWeapon::Ready( void )
{
	if ( !m_bIsLowered )
		return false;

	return ToggleLowered();
}

bool CBlackMesaBaseWeapon::Lower( void )
{
	if ( !CanLower() )
		return false;

	if ( m_bIsLowered )
		return false;

	return ToggleLowered();
}

void CBlackMesaBaseWeapon::AddViewKick( WeaponAttackMode_t mode, float flScale )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
		return;

	const recoilParams_t &snap = GetBlackMesaWpnData().m_Attacks[mode].m_Recoil;
	const recoilParams_t &offset = GetBlackMesaWpnData().m_Attacks[mode].m_Recoil;
	const recoilParams_t &punch = GetBlackMesaWpnData().m_Attacks[mode].m_Recoil;

	QAngle angPunch;
	angPunch.x = SharedRandomFloat( "PunchPitch", punch.m_vecMinPunchAngles.x, punch.m_vecMaxPunchAngles.x ) * flScale;
	angPunch.y = SharedRandomFloat( "PunchYaw", punch.m_vecMinPunchAngles.y, punch.m_vecMaxPunchAngles.y ) * flScale;
	angPunch.z = SharedRandomFloat( "PunchRoll", punch.m_vecMinPunchAngles.z, punch.m_vecMaxPunchAngles.z ) * flScale;

	QAngle angSnap;
	angSnap.x = SharedRandomFloat( "SnapPitch", snap.m_vecMinSnapAngles.x, snap.m_vecMaxSnapAngles.x ) * flScale;
	angSnap.y = SharedRandomFloat( "SnapYaw", snap.m_vecMinSnapAngles.y, snap.m_vecMaxSnapAngles.y ) * flScale;
	angSnap.z = 0.0f;

	Vector vecOffset;
	vecOffset.x = SharedRandomFloat( "OffsetForward", offset.m_vecMinPunchOffset.x, offset.m_vecMaxPunchOffset.x ) * flScale;
	vecOffset.y = SharedRandomFloat( "OffsetRight", offset.m_vecMinPunchOffset.y, offset.m_vecMaxPunchOffset.y ) * flScale;
	vecOffset.z = SharedRandomFloat( "OffsetUp", offset.m_vecMinPunchOffset.z, offset.m_vecMaxPunchOffset.z ) * flScale;

	pPlayer->IncrementRecoil( angPunch, angSnap, vecOffset );
}

CBlackMesaBaseWeapon::CBlackMesaBaseWeapon()
{
	if ( IsPredicted() )
	{
		SetPredictionEligible( true );
	}

	m_flNextFidget = 0.0f;
	m_bReleasedAttack1Button = false;
	m_bReleasedAttack2Button = false;
	m_bHoldingAttack1Button = false;
	m_bHoldingAttack2Button = false;
	m_bIsLowered = false;
	m_iMuzzleAttachment = -1;
#ifndef CLIENT_DLL
	m_bFirstDeploy = true;
#endif
#ifdef CLIENT_DLL
	m_MuzzleLightColor.SetRawColor( 0 );
	m_flMuzzleLightRadius = 0.0f;
	m_flMuzzleLightDecay = 0.0f;
#endif
}

bool CBlackMesaBaseWeapon::IsActivityAvailable( Activity activity )
{
	return SelectWeightedSequence( activity ) != ACTIVITY_NOT_AVAILABLE;
}

int CBlackMesaBaseWeapon::GetMuzzleAttachmentIndex( void ) const
{
	return m_iMuzzleAttachment;
}

void CBlackMesaBaseWeapon::ResetFidgetTime( void )
{
	m_flNextFidget = gpGlobals->curtime + RandomFloat( 10.0f, 25.0f );
}

bool CBlackMesaBaseWeapon::ShouldFidget( void )
{
	if ( SelectWeightedSequence( ACT_VM_FIDGET ) == ACTIVITY_NOT_AVAILABLE )
		return false;

	if ( GetActivity() == ACT_VM_IDLE_TO_LOWERED || GetActivity() == ACT_VM_IDLE_LOWERED )
	{
		ResetFidgetTime();
		return false;
	}

	if ( m_flNextFidget <= gpGlobals->curtime )
	{
		ResetFidgetTime();
		return true;
	}

	return false;
}

CBlackMesaPlayer *CBlackMesaBaseWeapon::GetBlackMesaPlayer( void ) const
{
	CBaseCombatCharacter *pOwner = GetOwner();
	if ( !pOwner || !pOwner->IsPlayer() )
		return NULL;

	return static_cast< CBlackMesaPlayer * >( pOwner );
}

CBlackMesaViewModel *CBlackMesaBaseWeapon::GetBlackMesaViewModel( int iViewModel ) const
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( pPlayer )
		return pPlayer->GetBlackMesaViewModel( iViewModel );

	return NULL;
}

void CBlackMesaBaseWeapon::SetViewmodelVisible( int iViewModel, bool bVisible )
{
	CBlackMesaViewModel *pViewModel = GetBlackMesaViewModel( iViewModel );
	if ( !pViewModel )
		return;

	if ( bVisible )
	{
		pViewModel->RemoveEffects( EF_NODRAW );
	}
	else
	{
		pViewModel->AddEffects( EF_NODRAW );
	}
}

void CBlackMesaBaseWeapon::SetNextPrimaryAttack( float flTime, bool bOnlyIfLater )
{
	if ( bOnlyIfLater )
	{
		m_flNextPrimaryAttack = MAX( flTime, m_flNextPrimaryAttack );
	}
	else
	{
		m_flNextPrimaryAttack = flTime;
	}
}

void CBlackMesaBaseWeapon::SetNextSecondaryAttack( float flTime, bool bOnlyIfLater )
{
	if ( bOnlyIfLater )
	{
		m_flNextSecondaryAttack = MAX( flTime, m_flNextSecondaryAttack );
	}
	else
	{
		m_flNextSecondaryAttack = flTime;
	}
}

void CBlackMesaBaseWeapon::WeaponPerformShotTrace( trace_t &tr, int iMask, int iCollisionGroup )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
		return;

	Vector vecSrc = pPlayer->EyePosition();
	QAngle angAiming;
	pPlayer->GetAimAngles( angAiming );

	Vector vecForward;
	AngleVectors( angAiming, &vecForward, NULL, NULL );

	CTraceFilterSkipTwoEntities filter( pPlayer, this, iCollisionGroup );
	UTIL_TraceLine( vecSrc, vecSrc + vecForward * MAX_TRACE_LENGTH, iMask, &filter, &tr );
}

void CBlackMesaBaseWeapon::WeaponPerformShotTraceHull( trace_t &tr, const Vector &vecMins, const Vector &vecMaxs, int iMask, int iCollisionGroup )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
		return;

	Vector vecSrc = pPlayer->EyePosition();
	QAngle angAiming;
	pPlayer->GetAimAngles( angAiming );

	Vector vecForward;
	AngleVectors( angAiming, &vecForward, NULL, NULL );

	CTraceFilterSkipTwoEntities filter( pPlayer, this, iCollisionGroup );
	UTIL_TraceHull( vecSrc, vecSrc + vecForward * MAX_TRACE_LENGTH, vecMins, vecMaxs, iMask, &filter, &tr );
}

bool CBlackMesaBaseWeapon::ToggleLowered( void )
{
	if ( SelectWeightedSequence( ACT_VM_IDLE_LOWERED ) == ACTIVITY_NOT_AVAILABLE )
		return false;

	m_bIsLowered = !m_bIsLowered;

	if ( m_bIsLowered )
	{
		if ( GetActivity() == GetIdleActivity() )
		{
			SendWeaponAnim( ACT_VM_IDLE_LOWERED );
		}
	}
	else if ( GetActivity() == ACT_VM_IDLE_LOWERED )
	{
		SendWeaponAnim( GetIdleActivity() );
	}

	return true;
}

bool CBlackMesaBaseWeapon::IsLowered( void ) const
{
	return m_bIsLowered;
}

void CBlackMesaBaseWeapon::OnPickedUp( CBaseCombatCharacter *pNewOwner )
{
	BaseClass::OnPickedUp( pNewOwner );

	if ( ForceWeaponSwitch() )
	{
		pNewOwner->Weapon_Switch( this );
	}
}

void CBlackMesaBaseWeapon::Precache( void )
{
	BaseClass::Precache();

	if ( GetBlackMesaWpnData().m_szMuzzleFlashThirdPerson[0] )
	{
		PrecacheParticleSystem( GetBlackMesaWpnData().m_szMuzzleFlashThirdPerson );
	}

	if ( GetBlackMesaWpnData().m_szMuzzleFlashFirstPerson[0] )
	{
		PrecacheParticleSystem( GetBlackMesaWpnData().m_szMuzzleFlashFirstPerson );
	}

	if ( GetBlackMesaWpnData().m_szTracer[0] )
	{
		PrecacheParticleSystem( GetBlackMesaWpnData().m_szTracer );
	}

	if ( GetBlackMesaWpnData().m_szBrassEjectionModel )
	{
		PrecacheModel( GetBlackMesaWpnData().m_szBrassEjectionModel );
	}

	PrecacheParticleSystem( "blood_impact_red_02" );
	PrecacheParticleSystem( "blood_HEV_01" );
}

void CBlackMesaBaseWeapon::Spawn( void )
{
	BaseClass::Spawn();

	m_iMuzzleAttachment = LookupAttachment( "muzzle" );
}

void CBlackMesaBaseWeapon::Equip( CBaseCombatCharacter *pOwner )
{
	BaseClass::Equip( pOwner );

#ifndef CLIENT_DLL
	IGameEvent *event = gameeventmanager->CreateEvent( "weapon_pickup" );
	if ( event )
	{
		CBasePlayer *pPlayer = ToBasePlayer( pOwner );
		event->SetInt( "userid", pPlayer ? pPlayer->GetUserID() : 0 );
		event->SetInt( "weaponid", GetWeaponID() );
		gameeventmanager->FireEvent( event );
	}
#endif
}

bool CBlackMesaBaseWeapon::Deploy( void )
{
	// TODO: retail 3307 bytes
	return BaseClass::Deploy();
}

bool CBlackMesaBaseWeapon::Holster( CBaseCombatWeapon *pSwitchingTo )
{
	return BaseClass::Holster( pSwitchingTo );
}

bool CBlackMesaBaseWeapon::Reload( void )
{
	bool bRet = BaseClass::Reload();
	if ( !bRet )
		return bRet;

	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( pPlayer )
	{
		pPlayer->DoAnimationEvent( PLAYERANIMEVENT_RELOAD );
	}

	WeaponSound( RELOAD );

	return bRet;
}

void CBlackMesaBaseWeapon::UpdateButtons( void )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
		return;

	if ( !m_bReleasedAttack1Button && !( pPlayer->m_nButtons & IN_ATTACK ) )
		m_bReleasedAttack1Button = true;

	if ( !m_bReleasedAttack2Button && !( pPlayer->m_nButtons & IN_ATTACK2 ) )
		m_bReleasedAttack2Button = true;

	if ( m_bHoldingAttack1Button && !( pPlayer->m_nButtons & IN_ATTACK ) )
		m_bHoldingAttack1Button = false;

	if ( m_bHoldingAttack2Button && !( pPlayer->m_nButtons & IN_ATTACK2 ) )
		m_bHoldingAttack2Button = false;
}

void CBlackMesaBaseWeapon::SendWeaponAnimResetAttack( Activity activity, float flRate )
{
	if ( !BaseClass::SendWeaponAnim( activity ) )
		return;

	if ( flRate <= 0.0f )
		flRate = SequenceDuration();

	m_flNextPrimaryAttack = gpGlobals->curtime + flRate;
	m_flNextSecondaryAttack = gpGlobals->curtime + flRate;
	SetWeaponIdleTime( m_flNextPrimaryAttack );
	ResetFidgetTime();
}

void CBlackMesaBaseWeapon::ItemPreFrame( void )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( pPlayer && ( pPlayer->m_nButtons & IN_ZOOM ) && IsWeaponVisible() )
	{
		int nButtons = IN_ATTACK | IN_ATTACK2;
		if ( InIronsights() && !InIronsightTransition() )
		{
			nButtons = IN_ATTACK;
		}

		pPlayer->m_nButtons &= ~nButtons;
	}

	BaseClass::ItemPreFrame();
}

void CBlackMesaBaseWeapon::ItemPostFrame( void )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( pPlayer )
	{
		if ( pPlayer->m_nButtons )
		{
			ResetFidgetTime();
		}

		UpdateButtons();
	}

	BaseClass::ItemPostFrame();
}

void CBlackMesaBaseWeapon::ItemBusyFrame( void )
{
	BaseClass::ItemBusyFrame();
	UpdateButtons();
}

void CBlackMesaBaseWeapon::MakeTracer( const Vector &vecTracerSrc, const trace_t &tr, int iTracerType )
{
	if ( !GetBlackMesaWpnData().m_szTracer[0] )
		return;

	if ( !GetOwner() )
	{
		BaseClass::MakeTracer( vecTracerSrc, tr, iTracerType );
		return;
	}

	if ( fabs( gpGlobals->curtime - s_flEffectsFrameTime ) > 0.07f )
	{
		s_flEffectsFrameTime = gpGlobals->curtime;
		s_numEffectsThisFrame = 1;
	}
	else
	{
		s_numEffectsThisFrame++;
	}

	if ( s_numEffectsThisFrame <= sv_tracereffects_limit_general.GetInt() )
	{
		Vector vecStart = vecTracerSrc;
		UTIL_ParticleTracer( GetBlackMesaWpnData().m_szTracer, vecStart, tr.endpos, entindex(), m_iMuzzleAttachment, true );
	}
}

void CBlackMesaBaseWeapon::FireBullet( WeaponAttackMode_t mode )
{
	// TODO: retail 2657 bytes
}

#ifndef CLIENT_DLL
void CBlackMesaBaseWeapon::Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator )
{
	// TODO: retail 1453 bytes
	BaseClass::Operator_HandleAnimEvent( pEvent, pOperator );
}
#endif

void CBlackMesaBaseWeapon::WeaponSound( WeaponSound_t sound_type, float soundtime, bool bSkipPrediction )
{
	BaseClass::WeaponSound( sound_type, soundtime, bSkipPrediction );
}

bool CBlackMesaBaseWeapon::Using3DScope( void ) const
{
	return false;
}

bool CBlackMesaBaseWeapon::Has3DScope( void ) const
{
	return false;
}

bool CBlackMesaBaseWeapon::InIronsights( void ) const
{
	return false;
}

bool CBlackMesaBaseWeapon::InIronsightsScopePostprocess( void ) const
{
	return false;
}

bool CBlackMesaBaseWeapon::InIronsightTransition( void ) const
{
	return false;
}

float CBlackMesaBaseWeapon::GetIronsightTransitionDuration( void ) const
{
	return 0.0f;
}

float CBlackMesaBaseWeapon::GetIronsightTransitionRemainingTime( void ) const
{
	return 0.0f;
}

float CBlackMesaBaseWeapon::GetMeleeDamage( WeaponAttackMode_t mode ) const
{
	return 0.0f;
}

float CBlackMesaBaseWeapon::GetMeleeRange( WeaponAttackMode_t mode ) const
{
	return 0.0f;
}

float CBlackMesaBaseWeapon::GetMeleeForce( WeaponAttackMode_t mode ) const
{
	return 0.0f;
}

#ifndef CLIENT_DLL
float CBlackMesaBaseWeapon::GetShotSoundRadius( void )
{
	return 200.0f;
}

float CBlackMesaBaseWeapon::GetImpactSoundRadius( void )
{
	return 64.0f;
}
#endif

WeaponAttackMode_t CBlackMesaBaseWeapon::GetCurrentAttackMode( void ) const
{
	return m_bHoldingAttack2Button ? WEAPON_ATTACK_SECONDARY : WEAPON_ATTACK_PRIMARY;
}

int CBlackMesaBaseWeapon::GetSubType( void )
{
	return 0;
}

#ifdef CLIENT_DLL
void C_BlackMesaBaseWeapon::DoViewModelMuzzleEffects( C_BlackMesaViewModel *pViewModel )
{
	int iAttachment = pViewModel->GetMuzzleAttachment();
	if ( iAttachment >= 0 )
	{
		const char *pszEffect = GetBlackMesaWpnData().m_szMuzzleFlashFirstPerson;
		if ( pszEffect && pszEffect[0] )
		{
			DispatchParticleEffect( pszEffect, PATTACH_POINT_FOLLOW, pViewModel, iAttachment, false );
		}
	}

	if ( GetBlackMesaWpnData().m_bEjectBrassOnMuzzleflash )
	{
		if ( GetBlackMesaWpnData().m_szBrassEjectionModel[0] && pViewModel->GetEjectBrassAttachment() >= 0 )
		{
			Vector vecOrigin;
			QAngle angAngles;
			if ( pViewModel->GetAttachment( pViewModel->GetEjectBrassAttachment(), vecOrigin, angAngles ) )
			{
				EjectShell( vecOrigin, angAngles, true );
			}
		}
	}
}

void C_BlackMesaBaseWeapon::DoWorldModelMuzzleEffects( void )
{
	if ( m_iMuzzleAttachment >= 0 )
	{
		const char *pszEffect = GetBlackMesaWpnData().m_szMuzzleFlashThirdPerson;
		if ( pszEffect && pszEffect[0] )
		{
			DispatchParticleEffect( pszEffect, PATTACH_POINT_FOLLOW, this, m_iMuzzleAttachment, false );
		}
	}
}

void C_BlackMesaBaseWeapon::CreateMuzzleFlashLight( C_BaseAnimating *pEntity, int iAttachment )
{
	// TODO: retail 523 bytes
}

void C_BlackMesaBaseWeapon::EjectShell( const Vector &vecOrigin, const QAngle &angAngles, bool bViewModel )
{
	// TODO: retail 961 bytes
}

void C_BlackMesaBaseWeapon::EjectBrass( const Vector &vecOrigin, const QAngle &angAngles, int iType )
{
	// TODO: retail 1154 bytes
}
#endif
