//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa player code shared by the client and server
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base.h"

#ifdef CLIENT_DLL
#include "c_bms_player.h"
#else
#include "bms_player.h"
#include "bms_viewmodel.h"
#include "bm_playeranimstate.h"
#include "basetempentity.h"
#include "ilagcompensationmanager.h"
#include "func_ladder.h"
#include "in_buttons.h"
#include "gamerules.h"
#include "soundenvelope.h"
#include "ai_speech.h"
#include "bm_mp_teamplay_gamerules.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

ConVar sv_speed_sprint( "sv_speed_sprint", "320", FCVAR_NOTIFY|FCVAR_REPLICATED, "", true, 0.0f, true, 320.0f );
ConVar sv_speed_run( "sv_speed_run", "190", FCVAR_NOTIFY|FCVAR_REPLICATED, "", true, 0.0f, true, 320.0f );
ConVar sv_speed_walk( "sv_speed_walk", "90", FCVAR_NOTIFY|FCVAR_REPLICATED, "", true, 0.0f, true, 190.0f );
ConVar sv_speed_mp( "sv_speed_mp", "320", FCVAR_NOTIFY|FCVAR_REPLICATED, "", true, 0.0f, true, 320.0f );
ConVar sv_speed_crouch_crop( "sv_speed_crouch_crop", "0.333333333333", FCVAR_NOTIFY|FCVAR_REPLICATED, "", true, 0.0f, true, 1.0f );
ConVar sv_max_lift_size( "bm_sv_max_lift_size", "128", FCVAR_DEVELOPMENTONLY|FCVAR_CHEAT );
ConVar sv_max_lift_mass( "bm_max_lift_mass", "85", FCVAR_DEVELOPMENTONLY|FCVAR_CHEAT );

extern ConVar bm_avoidteammates;
extern ConVar sv_always_run;
extern ConVar sv_rollspeed;

extern void *SendProxy_SendNonLocalDataTable( const SendProp *pProp, const void *pStruct, const void *pVarData, CSendProxyRecipients *pRecipients, int objectID );

//-----------------------------------------------------------------------------
// Purpose: Third-person animation events, sent to everyone but the player
//-----------------------------------------------------------------------------
class CTEPlayerAnimEvent : public CBaseTempEntity
{
public:
	DECLARE_CLASS( CTEPlayerAnimEvent, CBaseTempEntity );
	DECLARE_SERVERCLASS();

	CTEPlayerAnimEvent( const char *name ) : CBaseTempEntity( name )
	{
	}

	CNetworkHandle( CBasePlayer, m_hPlayer );
	CNetworkVar( int, m_iEvent );
	CNetworkVar( int, m_nData );
};

IMPLEMENT_SERVERCLASS_ST_NOBASE( CTEPlayerAnimEvent, DT_TEPlayerAnimEvent )
	SendPropEHandle( SENDINFO( m_hPlayer ) ),
	SendPropInt( SENDINFO( m_iEvent ), 4, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_nData ), 32 ),
END_SEND_TABLE()

static CTEPlayerAnimEvent g_TEPlayerAnimEvent( "PlayerAnimEvent" );

BEGIN_SEND_TABLE_NOBASE( PlayerPersistentData_t, DT_PlayerPersistentData )
END_SEND_TABLE()

BEGIN_SIMPLE_DATADESC( PlayerPersistentData_t )
	DEFINE_ARRAY( m_bPlayedWeaponPickup, FIELD_BOOLEAN, MAX_WEAPONS ),
END_DATADESC()

BEGIN_SEND_TABLE_NOBASE( CBlackMesaPlayer, DT_BlackMesaLocalPlayerExclusive )
	SendPropVectorXY( SENDINFO( m_vecOrigin ), -1, SPROP_NOSCALE|SPROP_CHANGES_OFTEN, 0.0f, HIGH_DEFAULT, SendProxy_OriginXY, 2 ),
	SendPropFloat( SENDINFO_VECTORELEM( m_vecOrigin, 2 ), -1, SPROP_NOSCALE|SPROP_CHANGES_OFTEN, 0.0f, HIGH_DEFAULT, SendProxy_OriginZ, 4 ),
	SendPropAngle( SENDINFO_VECTORELEM( m_angEyeAngles, 0 ), 11, SPROP_CHANGES_OFTEN, SendProxy_AngleToFloat, 3 ),
	SendPropAngle( SENDINFO_VECTORELEM( m_angEyeAngles, 1 ), 11, SPROP_CHANGES_OFTEN, SendProxy_AngleToFloat, 3 ),
	SendPropBool( SENDINFO( m_bZooming ) ),
	SendPropBool( SENDINFO( m_bFlashlightEnabled ) ),
	SendPropFloat( SENDINFO( m_flViewRoll ) ),
	SendPropBool( SENDINFO( m_bIronSightsClassicZoom ) ),
	SendPropBool( SENDINFO( m_bIronSightsSticky ) ),
	SendPropBool( SENDINFO( m_bAutoCrouchJump ) ),
	SendPropArray3( SENDINFO_ARRAY3( m_flCharacterFlexData ), SendPropFloat( SENDINFO_ARRAY( m_flCharacterFlexData ), 11, SPROP_ROUNDDOWN, 0.0f, 0.999512f ) ),
	SendPropInt( SENDINFO( m_fFlags ) ),
	SendPropFloat( SENDINFO( m_flLastTimeHitEnemyPlayer ) ),
	SendPropEHandle( SENDINFO( m_hAutoAimTarget ) ),
	SendPropVector( SENDINFO( m_vecAutoAimPoint ) ),
	SendPropBool( SENDINFO( m_bAutoAimTarget ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( player, CBlackMesaPlayer );

BEGIN_SEND_TABLE_NOBASE( CBlackMesaPlayer, DT_BlackMesaNonLocalPlayerExclusive )
	SendPropVectorXY( SENDINFO( m_vecOrigin ), -1, SPROP_CHANGES_OFTEN|SPROP_COORD_MP_LOWPRECISION, 0.0f, HIGH_DEFAULT, SendProxy_OriginXY, 7 ),
	SendPropFloat( SENDINFO_VECTORELEM( m_vecOrigin, 2 ), -1, SPROP_CHANGES_OFTEN|SPROP_COORD_MP_LOWPRECISION, 0.0f, HIGH_DEFAULT, SendProxy_OriginZ, 8 ),
	SendPropFloat( SENDINFO_VECTORELEM( m_angEyeAngles, 0 ), 8, SPROP_CHANGES_OFTEN, -90.0f, 90.0f ),
	SendPropAngle( SENDINFO_VECTORELEM( m_angEyeAngles, 1 ), 10, SPROP_CHANGES_OFTEN ),
END_SEND_TABLE()

IMPLEMENT_SERVERCLASS_ST( CBlackMesaPlayer, DT_BlackMesaPlayer )
	SendPropExclude( "DT_BaseAnimating", "m_flPoseParameter" ),
	SendPropExclude( "DT_BaseAnimating", "m_flPlaybackRate" ),
	SendPropExclude( "DT_BaseAnimating", "m_nSequence" ),
	SendPropExclude( "DT_BaseEntity", "m_angRotation" ),
	SendPropExclude( "DT_BaseAnimatingOverlay", "overlay_vars" ),
	SendPropExclude( "DT_BaseEntity", "m_vecOrigin" ),
	SendPropExclude( "DT_ServerAnimationData", "m_flCycle" ),
	SendPropExclude( "DT_AnimTimeMustBeFirst", "m_flAnimTime" ),
	SendPropExclude( "DT_BaseFlex", "m_flexWeight" ),
	SendPropExclude( "DT_BaseFlex", "m_blinktoggle" ),
	SendPropExclude( "DT_BaseFlex", "m_viewtarget" ),
	SendPropExclude( "DT_CollisionProperty", "m_vecMins" ),
	SendPropExclude( "DT_CollisionProperty", "m_vecMaxs" ),
	SendPropExclude( "DT_BaseAnimating", "m_ragdollType" ),
	SendPropExclude( "DT_BaseAnimating", "m_nDeathFlags" ),
	SendPropDataTable( "blackmesalocaldata", 0, &REFERENCE_SEND_TABLE( DT_BlackMesaLocalPlayerExclusive ), SendProxy_SendLocalDataTable ),
	SendPropDataTable( "blackmesanonlocaldata", 0, &REFERENCE_SEND_TABLE( DT_BlackMesaNonLocalPlayerExclusive ), SendProxy_SendNonLocalDataTable ),
	SendPropInt( SENDINFO( m_iSpawnCounter ) ),
	SendPropBool( SENDINFO( m_bIsSprinting ) ),
	SendPropBool( SENDINFO( m_bSprintEnabled ) ),
	SendPropEHandle( SENDINFO( m_hLadder ) ),
	SendPropInt( SENDINFO( m_ArmorValue ), 8 ),
	SendPropInt( SENDINFO( m_nPlayerState ), 3, SPROP_UNSIGNED ),
	SendPropEHandle( SENDINFO( m_hRagdoll ) ),
	SendPropEHandle( SENDINFO( m_hDeathCamera ) ),
	SendPropFloat( SENDINFO( m_flGravity ) ),
	SendPropDataTable( SENDINFO_DT( m_JumpData ), &REFERENCE_SEND_TABLE( DT_BlackMesaJumpData ), SendProxy_SendLocalDataTable ),
	SendPropFloat( SENDINFO_VECTORELEM( m_recoilPunchAngles, 0 ), -1, SPROP_NOSCALE|SPROP_CHANGES_OFTEN, -89.0f, 89.0f ),
	SendPropFloat( SENDINFO_VECTORELEM( m_recoilPunchAngles, 1 ), -1, SPROP_NOSCALE|SPROP_CHANGES_OFTEN, -179.0f, 179.0f ),
	SendPropFloat( SENDINFO_VECTORELEM( m_recoilPunchAngles, 2 ), -1, SPROP_NOSCALE|SPROP_CHANGES_OFTEN, -8.0f, 8.0f ),
	SendPropFloat( SENDINFO_VECTORELEM( m_recoilPositionOffset, 0 ), -1, SPROP_NOSCALE|SPROP_CHANGES_OFTEN, -8.0f, 8.0f ),
	SendPropFloat( SENDINFO_VECTORELEM( m_recoilPositionOffset, 1 ), -1, SPROP_NOSCALE|SPROP_CHANGES_OFTEN, -8.0f, 8.0f ),
	SendPropFloat( SENDINFO_VECTORELEM( m_recoilPositionOffset, 2 ), -1, SPROP_NOSCALE|SPROP_CHANGES_OFTEN, -8.0f, 8.0f ),
	SendPropFloat( SENDINFO( m_recoilStartTime ), -1, SPROP_CHANGES_OFTEN ),
	SendPropArray3( SENDINFO_ARRAY3( m_bPlayerDominated ), SendPropInt( SENDINFO_ARRAY( m_bPlayerDominated ), 1, SPROP_UNSIGNED ) ),
	SendPropArray3( SENDINFO_ARRAY3( m_bPlayerDominatingMe ), SendPropInt( SENDINFO_ARRAY( m_bPlayerDominatingMe ), 1, SPROP_UNSIGNED ) ),
	SendPropDataTable( SENDINFO_DT( m_persistentData ), &REFERENCE_SEND_TABLE( DT_PlayerPersistentData ), SendProxy_SendLocalDataTable ),
END_SEND_TABLE()

BEGIN_SIMPLE_DATADESC( LadderMove_t )
	DEFINE_FIELD( m_bForceLadderMove, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bForceMount, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flStartTime, FIELD_TIME ),
	DEFINE_FIELD( m_flArrivalTime, FIELD_TIME ),
	DEFINE_FIELD( m_vecGoalPosition, FIELD_POSITION_VECTOR ),
	DEFINE_FIELD( m_vecStartPosition, FIELD_POSITION_VECTOR ),
	DEFINE_FIELD( m_hForceLadder, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hReservedSpot, FIELD_EHANDLE ),
END_DATADESC()

BEGIN_DATADESC( CBlackMesaPlayer )
	DEFINE_FIELD( m_angEyeAngles, FIELD_VECTOR ),
	DEFINE_FIELD( m_bIsSprinting, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bIsWalking, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bSprintEnabled, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flAdmireGlovesAnimTime, FIELD_TIME ),
	DEFINE_FIELD( m_hLadder, FIELD_EHANDLE ),
	DEFINE_EMBEDDED( m_LadderMove ),
	DEFINE_EMBEDDED( m_JumpData ),
	DEFINE_FIELD( m_bZooming, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bFlashlightEnabled, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flNextFlashlightCheckTime, FIELD_TIME ),
	DEFINE_FIELD( m_flTimeUseSuspended, FIELD_TIME ),
	DEFINE_FIELD( m_flTargetFindTime, FIELD_TIME ),
	DEFINE_FIELD( m_bUseCappedPhysicsDamageTable, FIELD_BOOLEAN ),
	DEFINE_FUNCTION( PlayerThink ),
	DEFINE_EMBEDDED( m_persistentData ),
	DEFINE_INPUTFUNC( FIELD_VOID, "ForceDropPhysObjects", InputForceDropPhysObjects ),
	DEFINE_INPUTFUNC( FIELD_STRING, "PerformForcedWeaponDeploy", InputPerformForcedWeaponDeploy ),
	DEFINE_SOUNDPATCH( m_sndLJBreak ),
END_DATADESC()

void CBlackMesaPlayer::SetAnimation( PLAYER_ANIM playerAnim )
{
}

int CBlackMesaPlayer::FlashlightIsOn( void )
{
	return IsEffectActive( EF_DIMLIGHT );
}

void CBlackMesaPlayer::GetAimAngles( QAngle &angles )
{
	angles = EyeAngles();
	angles += m_Local.m_vecPunchAngle;
	angles += m_recoilPunchAngles;
}

void CBlackMesaPlayer::UpdateStepSound( surfacedata_t *psurface, const Vector &vecOrigin, const Vector &vecVelocity )
{
	if ( m_bIsWalking )
		return;

	BaseClass::UpdateStepSound( psurface, vecOrigin, vecVelocity );
}

surfacedata_t *CBlackMesaPlayer::GetLadderSurface( const Vector &origin )
{
	CBaseEntity *pLadder = m_hLadder.Get();
	if ( pLadder )
	{
		const char *pSurfaceprops = FuncLadder_GetSurfaceprops( pLadder );
		return physprops->GetSurfaceData( physprops->GetSurfaceIndex( pSurfaceprops ) );
	}

	return BaseClass::GetLadderSurface( origin );
}

void CBlackMesaPlayer::FireBullets( const FireBulletsInfo_t &info )
{
	NoteWeaponFired();

	lagcompensation->StartLagCompensation( this, LAG_COMPENSATE_HITBOXES );
	BaseClass::FireBullets( info );
	lagcompensation->FinishLagCompensation( this );
}

void CBlackMesaPlayer::CalcViewRoll( QAngle& eyeAngles )
{
	if ( GetMoveType() == MOVETYPE_NOCLIP )
		return;

	float side = CalcRoll( eyeAngles, GetAbsVelocity(), m_flViewRoll, sv_rollspeed.GetFloat() );
	eyeAngles[ROLL] += side;
}

void CBlackMesaPlayer::CalcPlayerView( Vector& eyeOrigin, QAngle& eyeAngles, float& fov )
{
	CBaseEntity *pDeathCamera = m_hDeathCamera.Get();
	if ( !IsAlive() && pDeathCamera )
	{
		eyeOrigin = pDeathCamera->GetAbsOrigin();
		eyeAngles = pDeathCamera->GetAbsAngles();
		fov = GetFOV();
		return;
	}

	eyeOrigin = EyePosition();
	eyeAngles = EyeAngles();

	SmoothViewOnStairs( eyeOrigin );
	CalcViewRoll( eyeAngles );

	eyeAngles += m_Local.m_vecPunchAngle;
	eyeAngles += m_recoilPunchAngles;

	Vector vecForward, vecRight, vecUp;
	AngleVectors( eyeAngles, &vecForward, &vecRight, &vecUp );
	eyeOrigin += vecForward * m_recoilPositionOffset.GetX() + vecRight * m_recoilPositionOffset.GetY() + vecUp * m_recoilPositionOffset.GetZ();

	fov = GetFOV();
}

void CBlackMesaPlayer::UpdateCollisionBounds( void )
{
	SetCollisionBounds( GetPlayerMins(), GetPlayerMaxs() );
}

bool CBlackMesaPlayer::ShouldCollide( int collisionGroup, int contentsMask ) const
{
	if ( collisionGroup == COLLISION_GROUP_PLAYER_MOVEMENT && bm_avoidteammates.GetBool() )
	{
		switch ( GetTeamNumber() )
		{
		case FIRST_GAME_TEAM:
			if ( contentsMask & CONTENTS_TEAM1 )
				return false;
			break;
		case FIRST_GAME_TEAM + 1:
			if ( contentsMask & CONTENTS_TEAM2 )
				return false;
			break;
		}
	}

	return BaseClass::ShouldCollide( collisionGroup, contentsMask );
}

Activity CBlackMesaPlayer::TranslateActivity( Activity baseAct, bool *pRequired )
{
	CBaseCombatWeapon *pWeapon = GetActiveWeapon();
	if ( pWeapon )
		return pWeapon->ActivityOverride( baseAct, pRequired );

	if ( pRequired )
		*pRequired = false;

	switch ( baseAct )
	{
	case ACT_MP_STAND_IDLE:		return ACT_BMMP_IDLE;
	case ACT_MP_CROUCH_IDLE:	return ACT_BMMP_CROUCH_IDLE;
	case ACT_MP_RUN:			return ACT_BMMP_RUN;
	case ACT_MP_CROUCHWALK:		return ACT_BMMP_WALK_CROUCH;
	case ACT_MP_JUMP_START:		return ACT_BMMP_JUMP_START;
	case ACT_MP_JUMP_FLOAT:		return ACT_BMMP_JUMP_FLOAT;
	case ACT_MP_JUMP_LAND:		return ACT_BMMP_JUMP_LAND_NOWEAPON;
	case ACT_MP_SWIM:			return ACT_BMMP_SWIM;
	default:
		break;
	}

	return baseAct;
}

static bool BlackMesaPlayerCanUseFlashlight( CBlackMesaPlayer *pPlayer )
{
	return pPlayer->m_bFlashlightEnabled && pPlayer->IsAlive() && pPlayer->IsSuitEquipped() && g_pGameRules->FAllowFlashlight();
}

bool CBlackMesaPlayer::FlashlightTurnOn( bool playSound )
{
	if ( !BlackMesaPlayerCanUseFlashlight( this ) )
		return false;

	if ( IsEffectActive( EF_DIMLIGHT ) )
		return false;

	AddEffects( EF_DIMLIGHT );

	if ( playSound )
	{
		CPASAttenuationFilter filter( this, "HL2Player.FlashlightOn" );
		EmitSound( filter, entindex(), "HL2Player.FlashlightOn" );
	}

	variant_t emptyVariant;
	FirePlayerProxyOutput( "OnFlashlightOn", emptyVariant, this, this );
	return true;
}

void CBlackMesaPlayer::ExitLadder()
{
	if ( GetMoveType() != MOVETYPE_LADDER )
		return;

	SetMoveType( MOVETYPE_WALK, MOVECOLLIDE_DEFAULT );
	m_hLadder = NULL;
}

void CBlackMesaPlayer::FlashlightTurnOff( bool playSound )
{
	if ( !IsEffectActive( EF_DIMLIGHT ) )
		return;

	RemoveEffects( EF_DIMLIGHT );

	if ( playSound && IsAlive() )
	{
		CPASAttenuationFilter filter( this, "HL2Player.FlashLightOff" );
		EmitSound( filter, entindex(), "HL2Player.FlashLightOff" );
	}

	variant_t emptyVariant;
	FirePlayerProxyOutput( "OnFlashlightOff", emptyVariant, this, this );
}

#ifdef GAME_DLL
class CUserMessageThrottleScope
{
public:
	CUserMessageThrottleScope( CBasePlayer *pPlayer, const char **ppszMessages, int nMessageCount ) : m_pPlayer( pPlayer )
	{
		m_pPlayer->StartUserMessageThrottling( ppszMessages, nMessageCount );
	}
	~CUserMessageThrottleScope()
	{
		m_pPlayer->FinishUserMessageThrottling();
	}

private:
	CBasePlayer *m_pPlayer;
};
#endif

void CBlackMesaPlayer::ItemPostFrame( void )
{
	if ( m_bFlashlightEnabled && m_lifeState == LIFE_ALIVE && IsSuitEquipped() && g_pGameRules->FAllowFlashlight() )
	{
		if ( GetImpulse() == 100 )
		{
			if ( FlashlightIsOn() )
				FlashlightTurnOff( true );
			else
				FlashlightTurnOn( true );
		}
	}
	else if ( FlashlightIsOn() )
	{
		FlashlightTurnOff( true );
	}

#ifdef GAME_DLL
	const char *pszMessages[] = { "Fade", "Damage" };
	CUserMessageThrottleScope throttle( this, pszMessages, ARRAYSIZE( pszMessages ) );
#endif

	if ( m_bPlayUseDenySound )
	{
		m_bPlayUseDenySound = false;
		EmitSound( "HL2Player.UseDeny" );
	}

	BaseClass::ItemPostFrame();
}

void CBlackMesaPlayer::SharedSpawn()
{
	m_angEyeAngles = EyeAngles();
	m_PlayerAnimState->Update( m_angEyeAngles[YAW], m_angEyeAngles[PITCH] );

	BaseClass::SharedSpawn();

	ClearRecoil( true );
	m_flSpawnTime = gpGlobals->curtime;
}

void TE_PlayerAnimEvent( CBasePlayer *pPlayer, PlayerAnimEvent_t event, int nData )
{
	CPVSFilter filter( (const Vector&)pPlayer->EyePosition() );

	g_TEPlayerAnimEvent.m_hPlayer = pPlayer;
	g_TEPlayerAnimEvent.m_iEvent = event;
	g_TEPlayerAnimEvent.m_nData = nData;
	g_TEPlayerAnimEvent.Create( filter, 0 );
}

CBlackMesaViewModel *CBlackMesaPlayer::GetBlackMesaViewModel( int iViewModel )
{
	CBaseViewModel *pViewModel = GetViewModel( iViewModel, true );
	if ( pViewModel && pViewModel->IsViewModel() )
		return static_cast< CBlackMesaViewModel * >( pViewModel );

	return NULL;
}

bool CBlackMesaPlayer::IsWeaponLowered( void ) const
{
	CBaseCombatWeapon *pWeapon = GetActiveWeapon();
	if ( pWeapon && pWeapon->IsBaseCombatWeapon() )
		static_cast< CBlackMesaBaseWeapon * >( pWeapon )->CanLower();

	return false;
}

CBlackMesaBaseWeapon *CBlackMesaPlayer::GetActiveBlackMesaWeapon( void ) const
{
	CBaseCombatWeapon *pWeapon = GetActiveWeapon();
	if ( pWeapon && pWeapon->IsBaseCombatWeapon() )
		return static_cast< CBlackMesaBaseWeapon * >( pWeapon );

	return NULL;
}

bool CBlackMesaPlayer::CanSprint( void ) const
{
	if ( g_pGameRules->IsMultiplayer() )
		return false;

	if ( !m_Local.m_bWearingSuit )
		return false;

	if ( m_Local.m_bDucked && !m_Local.m_bDucking )
		return false;

	if ( !m_bSprintEnabled )
		return false;

	if ( m_hLadder.Get() )
		return false;

	if ( m_Local.m_flFallVelocity >= g_pGameRules->CalcMaxSafeFallSpeed() )
		return false;

	if ( !( m_nButtons & IN_FORWARD ) && !( m_nButtons & IN_BACK ) && !( m_nButtons & IN_MOVELEFT ) && !( m_nButtons & IN_MOVERIGHT ) )
		return false;

	if ( ( sv_always_run.GetBool() || ( m_nButtons & IN_SPEED ) || ( m_afButtonPressed & IN_SPEED ) ) && GetWaterLevel() < WL_Waist )
		return GetGroundEntity() != NULL;

	return false;
}

bool CBlackMesaPlayer::IsSprinting( void ) const
{
	return m_bIsSprinting;
}

void CBlackMesaPlayer::SetSprinting( bool bSprinting )
{
	if ( bSprinting )
	{
		if ( !m_bSprintEnabled || m_bIsSprinting )
			return;

		m_bIsSprinting = true;
	}
	else
	{
		if ( !m_bIsSprinting )
			return;

		m_bIsSprinting = false;
	}

	if ( g_pGameRules->IsMultiplayer() )
		SetMaxSpeed( sv_speed_mp.GetFloat() );
	else if ( m_bIsSprinting )
		SetMaxSpeed( sv_speed_sprint.GetFloat() );
	else if ( m_bIsWalking )
		SetMaxSpeed( sv_speed_walk.GetFloat() );
	else
		SetMaxSpeed( sv_speed_run.GetFloat() );
}

void CBlackMesaPlayer::StartWalking( void )
{
	SetMaxSpeed( sv_speed_walk.GetFloat() );
	m_bIsWalking = true;
}

void CBlackMesaPlayer::StopWalking( void )
{
	if ( g_pGameRules->IsMultiplayer() )
	{
		SetMaxSpeed( sv_speed_sprint.GetFloat() );
	}
	else if ( !sv_always_run.GetBool() )
	{
		SetMaxSpeed( sv_speed_run.GetFloat() );
	}
	else if ( !m_Local.m_bWearingSuit )
	{
		SetMaxSpeed( sv_speed_run.GetFloat() );
	}
	else
	{
		SetMaxSpeed( sv_speed_sprint.GetFloat() );
	}

	m_bIsWalking = false;
}

void CBlackMesaPlayer::SimulateSprint( void )
{
	bool bWantsSprint = ( m_nButtons & IN_SPEED ) != 0 && m_bSprintEnabled && IsAlive() && ( GetFlags() & FL_ONGROUND );
	if ( bWantsSprint && !m_bIsSprinting )
	{
		SetSprinting( true );

		CPASAttenuationFilter filter( this );
		filter.UsePredictionRules();
		EmitSound( filter, entindex(), "HL2Player.SprintStart" );
	}
	else if ( !bWantsSprint && m_bIsSprinting )
	{
		SetSprinting( false );
	}

	bool bWantsWalk = ( m_nButtons & IN_WALK ) != 0 && !m_bIsSprinting;
	if ( bWantsWalk != m_bIsWalking )
	{
		m_bIsWalking = bWantsWalk;
		if ( !g_pGameRules->IsMultiplayer() )
			SetMaxSpeed( m_bIsWalking ? sv_speed_walk.GetFloat() : sv_speed_run.GetFloat() );
	}
}

const QAngle &CBlackMesaPlayer::GetAnimEyeAngles( void )
{
	return m_angEyeAngles.Get();
}

LadderMove_t *CBlackMesaPlayer::GetLadderMove( void )
{
	return &m_LadderMove;
}

CBaseEntity *CBlackMesaPlayer::GetLadderEntity( void )
{
	return m_hLadder.Get();
}

void CBlackMesaPlayer::SetLadderEntity( CBaseEntity *pLadder )
{
	m_hLadder.Set( pLadder );
}

void CBlackMesaPlayer::DoAnimationEvent( PlayerAnimEvent_t event, int nData )
{
	m_PlayerAnimState->DoAnimationEvent( event, nData );
	TE_PlayerAnimEvent( this, event, nData );
}

bool CBlackMesaPlayer::CanUseFlashlight( void ) const
{
	return m_bFlashlightEnabled && m_lifeState == LIFE_ALIVE && IsSuitEquipped() && g_pGameRules->FAllowFlashlight();
}

void CBlackMesaPlayer::UpdateFlashlightImpulse( void )
{
	if ( !CanUseFlashlight() )
	{
		if ( FlashlightIsOn() )
			FlashlightTurnOff( true );

		return;
	}

	if ( GetImpulse() != 100 )
		return;

	if ( FlashlightIsOn() )
		FlashlightTurnOff( true );
	else
		FlashlightTurnOn();
}

bool CBlackMesaPlayer::GetTeamColor( Color &color )
{
	if ( !BlackMesaMPTeamplayGameRules() )
		return false;

	return BlackMesaMPTeamplayGameRules()->GetTeamColor( GetTeamNumber(), color );
}

void CBlackMesaPlayer::IncrementRecoil( const QAngle &angPunch, const QAngle &angSnap, const Vector &vecOffset )
{
	QAngle angRecoil = m_recoilPunchAngles.Get() + angPunch;
	angRecoil.x = clamp( angRecoil.x, -89.0f, 89.0f );
	angRecoil.y = clamp( angRecoil.y, -179.0f, 179.0f );
	angRecoil.z = clamp( angRecoil.z, -8.0f, 8.0f );
	m_recoilPunchAngles = angRecoil;

	Vector vecRecoil = m_recoilPositionOffset.Get() + vecOffset;
	vecRecoil.x = clamp( vecRecoil.x, -8.0f, 8.0f );
	vecRecoil.y = clamp( vecRecoil.y, -8.0f, 8.0f );
	vecRecoil.z = clamp( vecRecoil.z, -8.0f, 8.0f );
	m_recoilPositionOffset = vecRecoil;

	m_recoilStartTime = gpGlobals->curtime;

	ViewPunch( angSnap );
}

void CBlackMesaPlayer::SimulateRecoil( void )
{
	if ( gpGlobals->curtime - m_recoilStartTime < 0.1f )
		return;

	float flDecay = gpGlobals->frametime * 10.0f;

	QAngle angRecoil = m_recoilPunchAngles;
	angRecoil.x = Approach( 0.0f, angRecoil.x, flDecay * fabsf( angRecoil.x ) + flDecay );
	angRecoil.y = Approach( 0.0f, angRecoil.y, flDecay * fabsf( angRecoil.y ) + flDecay );
	angRecoil.z = Approach( 0.0f, angRecoil.z, flDecay * fabsf( angRecoil.z ) + flDecay );
	m_recoilPunchAngles = angRecoil;

	Vector vecRecoil = m_recoilPositionOffset;
	vecRecoil.x = Approach( 0.0f, vecRecoil.x, flDecay * fabsf( vecRecoil.x ) + flDecay );
	vecRecoil.y = Approach( 0.0f, vecRecoil.y, flDecay * fabsf( vecRecoil.y ) + flDecay );
	vecRecoil.z = Approach( 0.0f, vecRecoil.z, flDecay * fabsf( vecRecoil.z ) + flDecay );
	m_recoilPositionOffset = vecRecoil;
}

void CBlackMesaPlayer::ClearRecoil( bool bClearPunch )
{
	m_recoilPunchAngles = vec3_angle;
	m_recoilPositionOffset = vec3_origin;
	m_recoilStartTime = 0.0f;
}

CBlackMesaPlayer::CBlackMesaPlayer()
{
	m_PlayerAnimState = new CBlackMesaPlayerAnimState( this );
	UseClientSideAnimation();
	m_pExpresser = NULL;
	m_pCurStateInfo = NULL;
	m_sndLJBreak = NULL;

	m_angEyeAngles.Init();
	m_iSpawnCounter = 0;
	m_flSpawnTime = 0.0f;
	m_flLastTimeHitEnemyPlayer = 0.0f;
	m_bIsSprinting = false;
	m_bSprintEnabled = true;
	m_bIsWalking = false;
	m_flAdmireGlovesAnimTime = 0.0f;
	m_iLastWeaponFireUsercmd = 0;
	m_bPlayUseDenySound = false;
	m_flNextFlinchTime = 0.0f;
	m_bZooming = false;
	m_bFlashlightEnabled = true;
	m_flNextFlashlightCheckTime = 0.0f;
	m_nPlayerState = STATE_CONNECTING;
	m_bAbortFreezeCam = false;
	m_bPlayedFreezeCamSound = false;
	m_flTimeUseSuspended = 0.0f;
	m_flTargetFindTime = 0.0f;
	m_bUseCappedPhysicsDamageTable = false;
	m_iAutoBalanceScore = 0;
	m_flLastAutoBalanceTime = 0.0f;
	m_flConnectTime = 0.0f;
	m_flViewRoll = 0.3f;
	m_bIronSightsClassicZoom = false;
	m_bIronSightsSticky = false;
	m_bAutoCrouchJump = false;
	m_szCharacterName[0] = '\0';
	for ( int i = 0; i < 3; i++ )
	{
		m_CharacterColors[i].r = 255;
		m_CharacterColors[i].g = 255;
		m_CharacterColors[i].b = 255;
		m_CharacterColors[i].a = 255;
	}
	m_bClientSettingsReceived = false;
	m_iCurrentSpeechPriority = SPEECH_PRIORITY_NORMAL;
	m_iPendingSpeechPriority = SPEECH_PRIORITY_NORMAL;
	m_iszExpressionScene = NULL_STRING;
	m_flNextRandomExpressionTime = 0.0f;
	m_iHealthBeforeDamage = 0;
	m_recoilPunchAngles.Init();
	m_recoilPositionOffset.Init();
	m_recoilStartTime = 0.0f;
	m_bHoldingUse = false;
	m_bUsesSpawnpointWeapons = false;
	m_bRadiationChargeState = false;
	m_iForcedWeaponDeployID = -1;
	m_flAutoAimLockTime = -1.0f;
	m_vecAutoAimPoint.Init();
	m_bAutoAimTarget = false;
}

CBlackMesaPlayer::~CBlackMesaPlayer()
{
	DestroyRagdoll();
	if ( m_PlayerAnimState )
	{
		m_PlayerAnimState->Release();
		m_PlayerAnimState = NULL;
	}
}

CAI_Expresser *CBlackMesaPlayer::GetExpresser()
{
	return m_pExpresser;
}

CMultiplayer_Expresser *CBlackMesaPlayer::GetMultiplayerExpresser()
{
	return m_pExpresser;
}

float CBlackMesaPlayer::GetSpawnTime() const
{
	return m_flSpawnTime;
}

bool CBlackMesaPlayer::UsesSpawnpointWeapons() const
{
	return m_bUsesSpawnpointWeapons;
}

void CBlackMesaPlayer::SetUsesSpawnpointWeapons( bool bUses )
{
	m_bUsesSpawnpointWeapons = bUses;
}

int CBlackMesaPlayer::GetMaxBattery() const
{
	return 100;
}

int CBlackMesaPlayer::GetAutoBalanceScore() const
{
	return m_iAutoBalanceScore;
}

bool CBlackMesaPlayer::ModeWantsSpectatorGUI( int iMode )
{
	return true;
}

void CBlackMesaPlayer::SuspendUse( float flDuration )
{
	m_flTimeUseSuspended = gpGlobals->curtime + flDuration;
}

const char *CBlackMesaPlayer::GetBurnPainSound( void )
{
	return ( g_pGameRules && g_pGameRules->IsMultiplayer() ) ? "Multiplayer.BurnPain" : "HL2Player.BurnPain";
}

const char *CBlackMesaPlayer::GetFallPainSound( void )
{
	return ( g_pGameRules && g_pGameRules->IsMultiplayer() ) ? "Multiplayer.FallDamage" : "Player.FallDamage";
}

const char *CBlackMesaPlayer::GetDrownStartSound( void )
{
	return ( g_pGameRules && g_pGameRules->IsMultiplayer() ) ? "Multiplayer.Drownstart" : "Player.Drownstart";
}

const char *CBlackMesaPlayer::GetDrownContinueSound( void )
{
	return ( g_pGameRules && g_pGameRules->IsMultiplayer() ) ? "Multiplayer.DrownContinue" : "Player.Drowncontinue";
}

#endif // !CLIENT_DLL
