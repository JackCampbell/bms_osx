//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Player code that runs on both the client and the server: walk, run and sprint speed, recoil, the
//			flashlight and the final view angles. The server's network and save tables are here too.
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base.h"

#ifdef CLIENT_DLL
#include "c_bms_player.h"
#include "c_basetempentity.h"
#include "bm_playeranimstate.h"
#include "bms_viewmodel.h"
#include "in_buttons.h"
#include "prediction.h"
#include "datacache/imdlcache.h"
#include "bm_mp_teamplay_gamerules.h"
#include "iviewrender.h"
#include "ivieweffects.h"

extern ConVar sv_always_run;
extern ConVar bm_avoidteammates;
extern ConVar sv_rollspeed;
#else
#line 22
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
#line 27

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Top speeds in units per second. None can be set above 320, so faster players need a higher limit here.
// Multiplayer always runs at sv_speed_sprint. sv_speed_mp only counts until the first movement update.
ConVar sv_speed_sprint( "sv_speed_sprint", "320", FCVAR_NOTIFY|FCVAR_REPLICATED, "", true, 0.0f, true, 320.0f );
ConVar sv_speed_run( "sv_speed_run", "190", FCVAR_NOTIFY|FCVAR_REPLICATED, "", true, 0.0f, true, 320.0f );
ConVar sv_speed_walk( "sv_speed_walk", "90", FCVAR_NOTIFY|FCVAR_REPLICATED, "", true, 0.0f, true, 190.0f );
ConVar sv_speed_mp( "sv_speed_mp", "320", FCVAR_NOTIFY|FCVAR_REPLICATED, "", true, 0.0f, true, 320.0f );
ConVar sv_speed_crouch_crop( "sv_speed_crouch_crop", "0.333333333333", FCVAR_NOTIFY|FCVAR_REPLICATED, "", true, 0.0f, true, 1.0f );

#ifndef CLIENT_DLL
// No code reads these two. The real limits are in CBlackMesaPlayer::PickupObject.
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
		m_iEvent = 0;
		m_nData = 0;
#ifdef BMS_WIN32_SERVER
		m_hPlayer = NULL;
#endif
	}

	CNetworkHandle( CBasePlayer, m_hPlayer );
	CNetworkVar( int, m_iEvent );
	CNetworkVar( int, m_nData );
};

IMPLEMENT_SERVERCLASS_ST_NOBASE( CTEPlayerAnimEvent, DT_TEPlayerAnimEvent )
	SendPropEHandle( SENDINFO( m_hPlayer ) ),
	SendPropInt( SENDINFO( m_iEvent ), Q_log2( 9 ) + 1, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_nData ), 32 ),
END_SEND_TABLE()

static CTEPlayerAnimEvent g_TEPlayerAnimEvent( "PlayerAnimEvent" );

BEGIN_SEND_TABLE_NOBASE( PlayerPersistentData_t, DT_PlayerPersistentData )
END_SEND_TABLE()

BEGIN_SIMPLE_DATADESC( PlayerPersistentData_t )
	DEFINE_ARRAY( m_bPlayedWeaponPickup, FIELD_BOOLEAN, MAX_WEAPONS ),
END_DATADESC()

IMPLEMENT_NETWORKCLASS_ALIASED( BlackMesaPlayer, DT_BlackMesaPlayer )
LINK_ENTITY_TO_CLASS( player, CBlackMesaPlayer );
PRECACHE_REGISTER( player );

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
	SendPropArray3( SENDINFO_ARRAY3( m_flCharacterFlexData ), SendPropFloat( SENDINFO_ARRAY( m_flCharacterFlexData ), 11, SPROP_ROUNDDOWN, 0.0f, 1.0f ) ),
	SendPropInt( SENDINFO( m_fFlags ) ),
	SendPropFloat( SENDINFO( m_flLastTimeHitEnemyPlayer ) ),
	SendPropEHandle( SENDINFO( m_hAutoAimTarget ) ),
	SendPropVector( SENDINFO( m_vecAutoAimPoint ) ),
	SendPropBool( SENDINFO( m_bAutoAimTarget ) ),
END_SEND_TABLE()
#line 100

BEGIN_SEND_TABLE_NOBASE( CBlackMesaPlayer, DT_BlackMesaNonLocalPlayerExclusive )
	SendPropVectorXY( SENDINFO( m_vecOrigin ), -1, SPROP_CHANGES_OFTEN|SPROP_COORD_MP_LOWPRECISION, 0.0f, HIGH_DEFAULT, SendProxy_OriginXY, 7 ),
	SendPropFloat( SENDINFO_VECTORELEM( m_vecOrigin, 2 ), -1, SPROP_CHANGES_OFTEN|SPROP_COORD_MP_LOWPRECISION, 0.0f, HIGH_DEFAULT, SendProxy_OriginZ, 8 ),
	SendPropFloat( SENDINFO_VECTORELEM( m_angEyeAngles, 0 ), 8, SPROP_CHANGES_OFTEN, -90.0f, 90.0f ),
	SendPropAngle( SENDINFO_VECTORELEM( m_angEyeAngles, 1 ), 10, SPROP_CHANGES_OFTEN ),
END_SEND_TABLE()

BEGIN_SEND_TABLE( CBlackMesaPlayer, DT_BlackMesaPlayer )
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
	SendPropArray3( SENDINFO_ARRAY3( m_bPlayerDominated ), SendPropBool( SENDINFO_ARRAY( m_bPlayerDominated ) ) ),
	SendPropArray3( SENDINFO_ARRAY3( m_bPlayerDominatingMe ), SendPropBool( SENDINFO_ARRAY( m_bPlayerDominatingMe ) ) ),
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
	DEFINE_THINKFUNC( PlayerThink ),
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

#endif // !CLIENT_DLL
#line 190
// Where bullets go: the view angles plus the current recoil kick, which is also the centre of the screen
void CBlackMesaPlayer::GetAimAngles( QAngle &angles )
{
	angles = EyeAngles();
	angles += m_Local.m_vecPunchAngle;
	angles += m_recoilPunchAngles;
}

// No footsteps while walking slowly
void CBlackMesaPlayer::UpdateStepSound( surfacedata_t *psurface, const Vector &vecOrigin, const Vector &vecVelocity )
{
	if ( m_bIsWalking )
		return;

	BaseClass::UpdateStepSound( psurface, vecOrigin, vecVelocity );
}

#ifndef CLIENT_DLL
#line 205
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
#endif // !CLIENT_DLL
#line 216

void CBlackMesaPlayer::FireBullets( const FireBulletsInfo_t &info )
{
#ifndef CLIENT_DLL
#line 219
	NoteWeaponFired();

	lagcompensation->StartLagCompensation( this, LAG_COMPENSATE_HITBOXES );
#endif
#line 222
	BaseClass::FireBullets( info );
#ifndef CLIENT_DLL
#line 223
	lagcompensation->FinishLagCompensation( this );
#endif
#line 224
}

#line 226
void CBlackMesaPlayer::CalcViewRoll( QAngle& eyeAngles )
{
	if ( GetMoveType() == MOVETYPE_NOCLIP )
		return;

	float flViewRoll = m_flViewRoll;
	float side = CalcRoll( eyeAngles, GetAbsVelocity(), flViewRoll, sv_rollspeed.GetFloat() );
	eyeAngles[ROLL] += side;
}

#ifdef CLIENT_DLL
void CBlackMesaPlayer::CalcPlayerView( Vector& eyeOrigin, QAngle& eyeAngles, float& fov )
{
	if ( !IsAlive() )
	{
		if ( m_hDeathCamera.Get() )
		{
			eyeOrigin = m_hDeathCamera->WorldSpaceCenter();
			eyeAngles = m_hDeathCamera->GetAbsAngles();
			return;
		}
	}

	if ( !prediction->InPrediction() )
	{
		view->DriftPitch();
	}

	VectorCopy( EyePosition(), eyeOrigin );
	const QAngle &angEyes = EyeAngles();
	VectorCopy( angEyes, eyeAngles );

	if ( !prediction->InPrediction() )
	{
		SmoothViewOnStairs( eyeOrigin );
	}

	QAngle angRecoil = eyeAngles;

	CalcViewRoll( eyeAngles );

	const QAngle &angPunch = m_Local.m_vecPunchAngle;
	eyeAngles += angPunch;
	eyeAngles += m_recoilPunchAngles;

	if ( fabs( m_recoilPositionOffset->LengthSqr() ) > 0.001f )
	{
		Vector vecForward, vecRight, vecUp;
		AngleVectors( angRecoil, &vecForward, &vecRight, &vecUp );
		const Vector &vecRecoil = m_recoilPositionOffset;
		Vector vecOffset = vecForward * vecRecoil.x + vecRight * vecRecoil.y + vecUp * vecRecoil.z;
		eyeOrigin += vecOffset;
	}

	if ( !prediction->InPrediction() )
	{
		vieweffects->CalcShake();
		vieweffects->ApplyShake( eyeOrigin, eyeAngles, 1.0 );
	}

	Vector vSmoothOffset;
	GetPredictionErrorSmoothingVector( vSmoothOffset );
	eyeOrigin += vSmoothOffset;
	m_flObserverChaseDistance = 0.0;

	fov = GetFOV();
}
#else
#line 235
void CBlackMesaPlayer::CalcPlayerView( Vector& eyeOrigin, QAngle& eyeAngles, float& fov )
{
	if ( !IsAlive() )
	{
		if ( m_hDeathCamera.Get() )
		{
			eyeOrigin = m_hDeathCamera->WorldSpaceCenter();
			eyeAngles = m_hDeathCamera->GetAbsAngles();
			return;
		}
	}

	VectorCopy( EyePosition(), eyeOrigin );
	VectorCopy( EyeAngles(), eyeAngles );

	SmoothViewOnStairs( eyeOrigin );

	QAngle angRecoil = eyeAngles;

	CalcViewRoll( eyeAngles );

	const QAngle &angPunch = m_Local.m_vecPunchAngle;
	eyeAngles += angPunch;
	eyeAngles += m_recoilPunchAngles;

	if ( fabs( m_recoilPositionOffset->LengthSqr() ) > 0.001f )
	{
		Vector vecForward, vecRight, vecUp;
		AngleVectors( angRecoil, &vecForward, &vecRight, &vecUp );
		Vector vecOffset = vecForward * m_recoilPositionOffset.GetX() + vecRight * m_recoilPositionOffset.GetY() + vecUp * m_recoilPositionOffset.GetZ();
		eyeOrigin += vecOffset;
	}

	fov = GetFOV();
}

void CBlackMesaPlayer::UpdateCollisionBounds( void )
{
	SetCollisionBounds( GetPlayerMins(), GetPlayerMaxs() );
}

#endif // !CLIENT_DLL
#line 267
void CBlackMesaPlayer::SharedSpawn()
{
	m_angEyeAngles = EyeAngles();
	m_PlayerAnimState->Update( m_angEyeAngles[YAW], m_angEyeAngles[PITCH] );

	BaseClass::SharedSpawn();

	ClearRecoil( true );
	m_flSpawnTime = gpGlobals->curtime;
}

// Teammates walk through each other (bm_avoidteammates 1)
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

#ifndef CLIENT_DLL
#line 287
Activity CBlackMesaPlayer::TranslateActivity( Activity baseAct, bool *pRequired )
{
	Activity translateActivity = baseAct;
	CBaseCombatWeapon *pWeapon = GetActiveWeapon();
	if ( pWeapon )
	{
		translateActivity = pWeapon->ActivityOverride( baseAct, pRequired );
	}
	else
	{
		if ( pRequired )
			*pRequired = false;

		switch ( baseAct )
		{
		case ACT_MP_CROUCH_IDLE:	translateActivity = ACT_BMMP_CROUCH_IDLE; break;
		case ACT_MP_STAND_IDLE:		translateActivity = ACT_BMMP_IDLE; break;
		case ACT_MP_JUMP_FLOAT:		translateActivity = ACT_BMMP_JUMP_FLOAT; break;
		case ACT_MP_JUMP_LAND:		translateActivity = ACT_BMMP_JUMP_LAND_NOWEAPON; break;
		case ACT_MP_JUMP_START:		translateActivity = ACT_BMMP_JUMP_START; break;
		case ACT_MP_RUN:			translateActivity = ACT_BMMP_RUN; break;
		case ACT_MP_SWIM:			translateActivity = ACT_BMMP_SWIM; break;
		case ACT_MP_CROUCHWALK:		translateActivity = ACT_BMMP_WALK_CROUCH; break;
		default:
			break;
		}
	}

	return translateActivity;
#line 404
}

bool CBlackMesaPlayer::FlashlightTurnOn( bool playSound )
{
	if ( !CanUseFlashlight() )
		return false;

	if ( IsEffectActive( EF_DIMLIGHT ) )
		return false;

	AddEffects( EF_DIMLIGHT );

	if ( playSound )
	{
		CPASAttenuationFilter filter( this, "HL2Player.FlashlightOn" );
		EmitSound( filter, entindex(), "HL2Player.FlashlightOn" );
	}

	FirePlayerProxyOutput( "OnFlashlightOn", variant_t(), this, this );
	return true;
}

#endif // !CLIENT_DLL
#line 339
void CBlackMesaPlayer::ExitLadder()
{
	if ( GetMoveType() == MOVETYPE_LADDER )
	{
		SetMoveType( MOVETYPE_WALK );
		SetMoveCollide( MOVECOLLIDE_DEFAULT );

		m_hLadder.Set( NULL );
	}
}

#ifndef CLIENT_DLL
#line 351
void CBlackMesaPlayer::FlashlightTurnOff( bool playSound )
{
	if ( !IsEffectActive( EF_DIMLIGHT ) )
		return;

	RemoveEffects( EF_DIMLIGHT );

	if ( IsAlive() && playSound )
	{
		CPASAttenuationFilter filter( this, "HL2Player.FlashLightOff" );
		EmitSound( filter, entindex(), "HL2Player.FlashLightOff" );

		// Not sent when the light goes out because the player died
		FirePlayerProxyOutput( "OnFlashlightOff", variant_t(), this, this );
	}
}

#ifdef GAME_DLL
class CUserMessageThrottleScope
{
public:
	CUserMessageThrottleScope( CBasePlayer *pPlayer, const char **ppszMessages, int nMessageCount ) : m_pPlayer( pPlayer )
	{
		if ( m_pPlayer )
		{
			m_pPlayer->StartUserMessageThrottling( ppszMessages, nMessageCount );
		}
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
	UpdateFlashlightImpulse();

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

#endif // !CLIENT_DLL
#line 417
#ifdef CLIENT_DLL
void C_BlackMesaPlayer::ItemPostFrame( void )
{
	BaseClass::ItemPostFrame();
}

#endif
#ifndef CLIENT_DLL
#line 428
void TE_PlayerAnimEvent( CBasePlayer *pPlayer, PlayerAnimEvent_t event, int nData )
{
	CPVSFilter filter( (const Vector&)pPlayer->EyePosition() );

	g_TEPlayerAnimEvent.m_hPlayer = pPlayer;
	g_TEPlayerAnimEvent.m_iEvent = event;
	g_TEPlayerAnimEvent.m_nData = nData;
	g_TEPlayerAnimEvent.Create( filter, 0 );
}

#endif // !CLIENT_DLL
#line 440
CBlackMesaViewModel *CBlackMesaPlayer::GetBlackMesaViewModel( int iViewModel )
{
	CBaseViewModel *pViewModel = GetViewModel( iViewModel, true );
	if ( pViewModel && pViewModel->IsViewModel() )
		return static_cast< CBlackMesaViewModel * >( pViewModel );

	return NULL;
}



// Always false, so the view model never tips down and cl_gun_lower_* do nothing.
// Lowering with ACT_VM_IDLE_LOWERED is separate and does work, see CBlackMesaBaseWeapon::Lower().
bool CBlackMesaPlayer::IsWeaponLowered( void ) const
{
	CBaseCombatWeapon *pWeapon = BaseClass::GetActiveWeapon();
	if ( !pWeapon || !pWeapon->IsBaseCombatWeapon() )
		return false;
	static_cast< CBlackMesaBaseWeapon * >( pWeapon )->CanLower();
	return false;
}

CBlackMesaBaseWeapon *CBlackMesaPlayer::GetActiveBlackMesaWeapon( void ) const
{
	CBaseCombatWeapon *pWeapon = BaseClass::GetActiveWeapon();
	if ( pWeapon && pWeapon->IsBaseCombatWeapon() )
		return static_cast< CBlackMesaBaseWeapon * >( pWeapon );

	return NULL;
}


// Sprinting is only for singleplayer, needs the suit, and uses no suit power. It stops while standing still,
// crouched, on a ladder, in the air or in water above the feet.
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

	bool bMoving = false;
	if ( m_nButtons & IN_FORWARD ) bMoving = true;
	if ( m_nButtons & IN_MOVELEFT ) bMoving = true;
	if ( m_nButtons & IN_MOVERIGHT ) bMoving = true;
	if ( m_nButtons & IN_BACK ) bMoving = true;
	if ( !bMoving )
		return false;

	if ( !sv_always_run.GetBool() && !( m_nButtons & IN_SPEED ) && !( m_afButtonPressed & IN_SPEED ) )
		return false;
	if ( GetWaterLevel() > WL_Feet )
		return false;
#ifdef CLIENT_DLL
	if ( !const_cast< CBlackMesaPlayer * >( this )->GetGroundEntity() )
		return false;
#else
	if ( !GetGroundEntity() )
		return false;
#endif
	return true;
}
#line 502

bool CBlackMesaPlayer::IsSprinting( void ) const
{
	return m_bIsSprinting;
}



void CBlackMesaPlayer::SetSprinting( bool bSprinting )
{
	if ( !m_bSprintEnabled )
		return;

	if ( g_pGameRules->IsMultiplayer() )
	{
		SetMaxSpeed( sv_speed_mp.GetFloat() );
		m_bIsSprinting = false;
		return;
	}

	if ( bSprinting )
		SetMaxSpeed( sv_speed_sprint.GetFloat() );
	else
		SetMaxSpeed( sv_speed_run.GetFloat() );

	m_bIsSprinting = bSprinting;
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
	else if ( sv_always_run.GetBool() )
	{
		if ( m_Local.m_bWearingSuit )
			SetMaxSpeed( sv_speed_sprint.GetFloat() );
		else
			SetMaxSpeed( sv_speed_run.GetFloat() );
	}
	else
	{
		SetMaxSpeed( sv_speed_run.GetFloat() );
	}

	m_bIsWalking = false;
}

// Starts and stops sprinting. In multiplayer, or with sv_always_run 1, the sprint key walks slowly instead.
void CBlackMesaPlayer::SimulateSprint( void )
{
	CBlackMesaBaseWeapon *pWeapon = GetActiveBlackMesaWeapon();
#ifndef CLIENT_DLL
	bool bHoldingObject = GetHeldObject() != NULL;
#else
	bool bHoldingObject = false;
#endif
#line 563

	if ( m_bIsSprinting )
	{
		if ( CanSprint() )
			return;

		if ( pWeapon && !pWeapon->m_bInReload && !sv_always_run.GetBool() && pWeapon->GetActivity() != ACT_VM_PICKUP && !bHoldingObject )
			pWeapon->OnSprintLeaved();

		SetSprinting( false );
		return;
	}

	if ( g_pGameRules->IsMultiplayer() || sv_always_run.GetBool() )
	{
#ifdef _MSC_VER
		if ( m_bIsWalking && !( m_nButtons & IN_SPEED ) )
		{
			StopWalking();
		}
		else if ( !m_bIsWalking && ( m_nButtons & IN_SPEED ) && !( m_nButtons & IN_DUCK ) )
		{
			StartWalking();
		}
		else if ( !m_bIsWalking )
		{
			SetMaxSpeed( sv_speed_sprint.GetFloat() );
		}
#else
		if ( !m_bIsWalking )
		{
			if ( ( m_nButtons & ( IN_SPEED | IN_DUCK ) ) == IN_SPEED )
				StartWalking();
			else
				SetMaxSpeed( sv_speed_sprint.GetFloat() );
		}
		else if ( !( m_nButtons & IN_SPEED ) )
		{
			StopWalking();
		}
#endif
		return;
	}

	if ( !CanSprint() )
		return;

	if ( !sv_always_run.GetBool() )
	{
		CPASAttenuationFilter filter( this );
		filter.UsePredictionRules();
		EmitSound( filter, entindex(), "HL2Player.SprintStart" );

		if ( pWeapon && !pWeapon->m_bInReload && pWeapon->GetActivity() != ACT_VM_PICKUP && !bHoldingObject )
			pWeapon->OnSprintEntered();
	}

	SetSprinting( true );
}
#ifndef CLIENT_DLL
const QAngle &CBlackMesaPlayer::GetAnimEyeAngles( void )
{
	return m_angEyeAngles.Get();
}
#endif
#line 612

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
#ifdef CLIENT_DLL
	if ( GetPredictable() && C_BasePlayer::IsLocalPlayer( this ) && !prediction->IsFirstTimePredicted() )
		return;

	MDLCACHE_CRITICAL_SECTION();
#endif
#line 630
	m_PlayerAnimState->DoAnimationEvent( event, nData );
#ifndef CLIENT_DLL
	TE_PlayerAnimEvent( this, event, nData );
#endif
#line 632
}

// Needs the suit. FAllowFlashlight() is false in every multiplayer mode.
bool CBlackMesaPlayer::CanUseFlashlight( void ) const
{
#ifdef CLIENT_DLL
	return m_bFlashlightEnabled && m_lifeState == LIFE_ALIVE && m_Local.m_bWearingSuit;
#else
	return m_bFlashlightEnabled && m_lifeState == LIFE_ALIVE && m_Local.m_bWearingSuit && g_pGameRules->FAllowFlashlight();
#endif
#line 637
}

void CBlackMesaPlayer::UpdateFlashlightImpulse( void )
{
	if ( !CanUseFlashlight() )
	{
		if ( FlashlightIsOn() )
			FlashlightTurnOff( true );

		return;
	}

	// impulse 100 = the flashlight key
	if ( GetImpulse() != 100 )
		return;

	if ( FlashlightIsOn() )
		FlashlightTurnOff( true );
	else
		FlashlightTurnOn( true );
}

bool CBlackMesaPlayer::GetTeamColor( Color &color )
{
	if ( BlackMesaMPTeamplayGameRules() )
		return BlackMesaMPTeamplayGameRules()->GetTeamColor( GetTeamNumber(), color );

	return false;
}

// Adds one shot's kick. The punch and offset pile up to these limits and SimulateRecoil() removes them again.
// The snap turns the player's real view angles, so it stays until they aim back.
void CBlackMesaPlayer::IncrementRecoil( const QAngle &angPunch, const QAngle &angSnap, const Vector &vecOffset )
{
	static const float s_maxPunchAngles[3] = { 89.0f, 179.0f, 8.0f };

	for ( int i = 0; i < 3; i++ )
	{
		m_recoilPunchAngles.Set( i, clamp( m_recoilPunchAngles[i] + angPunch[i], -s_maxPunchAngles[i], s_maxPunchAngles[i] ) );
		m_recoilPositionOffset.Set( i, clamp( m_recoilPositionOffset[i] + vecOffset[i], -8.0f, 8.0f ) );
	}

#ifdef CLIENT_DLL
	if ( !g_pGameRules->IsMultiplayer() || prediction->IsFirstTimePredicted() )
	{
		m_angRecoilSnap.x = angSnap.x;
		m_angRecoilSnap.y = angSnap.y;
		m_angRecoilSnap.z = 0.0f;
		m_flRecoilSnapTime = 0.1f;
	}
#endif
#line 676
	m_recoilStartTime = gpGlobals->curtime;
}

void CBlackMesaPlayer::SimulateRecoil( void )
{
	if ( gpGlobals->frametime <= FLT_EPSILON )
		return;

#ifdef CLIENT_DLL
	if ( m_flRecoilSnapTime > FLT_EPSILON )
	{
		QAngle angView;
		if ( IsLocalPlayer() )
		{
			engine->GetViewAngles( angView );
			if ( m_flRecoilSnapTime > FLT_EPSILON )
			{
				float flDelta = gpGlobals->frametime;
				if ( flDelta > m_flRecoilSnapTime )
					flDelta = m_flRecoilSnapTime;
				angView[PITCH] += m_angRecoilSnap[PITCH] * ( flDelta * 10.0f );
				angView[YAW] += m_angRecoilSnap[YAW] * ( flDelta * 10.0f );
				m_flRecoilSnapTime -= flDelta;
			}
			engine->SetViewAngles( angView );
		}
	}

#endif
#line 684
	// 0.1 s after the last shot, return to centre at 16 degrees (or units) per second, 160 for roll and height
	if ( gpGlobals->curtime - m_recoilStartTime >= 0.1f )
	{
		float flDecayRates[3] = { 16.0f, 16.0f, 160.0f };

		for ( int i = 0; i < 3; i++ )
		{
			if ( fabs( m_recoilPunchAngles[i] ) > 0.001f )
				m_recoilPunchAngles.Set( i, Approach( 0.0f, m_recoilPunchAngles[i], flDecayRates[i] * gpGlobals->frametime ) );
			else
				m_recoilPunchAngles.Set( i, 0.0f );

			if ( fabs( m_recoilPositionOffset[i] ) > 0.001f )
				m_recoilPositionOffset.Set( i, Approach( 0.0f, m_recoilPositionOffset[i], flDecayRates[i] * gpGlobals->frametime ) );
			else
				m_recoilPositionOffset.Set( i, 0.0f );
		}
	}
}
#line 703
void CBlackMesaPlayer::ClearRecoil( bool bClearPunch )
{
	m_recoilPunchAngles.Init();
	m_recoilPositionOffset.Init();
	m_recoilStartTime = 0.0f;
#ifdef CLIENT_DLL
	m_flRecoilSnapTime = 0.0f;
	m_angRecoilSnap.Init();
	if ( bClearPunch )
	{
		m_iv_recoilPunchAngles.Reset();
		m_iv_recoilPositionOffset.Reset();
	}
#endif
#line 708
}

#ifndef CLIENT_DLL
#line 710
CBlackMesaPlayer::CBlackMesaPlayer() : BaseClass(),
	m_bIsWalking( false ),
	m_flAdmireGlovesAnimTime( 0.0f ),
	m_sndLJBreak( NULL ),
	m_iLastWeaponFireUsercmd( 0 ),
	m_flNextFlashlightCheckTime( 0.0f ),
	m_flTimeUseSuspended( 0.0f ),
	m_flTargetFindTime( 0.0f ),
	m_bUseCappedPhysicsDamageTable( false ),
	m_iAutoBalanceScore( 0 ),
	m_flLastAutoBalanceTime( 0.0f ),
	m_flConnectTime( gpGlobals->curtime ),
	m_bRadiationChargeState( false ),
	m_iForcedWeaponDeployID( -1 ),
	m_flAutoAimLockTime( -1.0f )
{
	m_bIsSprinting = false;
#ifdef _MSC_VER
	m_bSprintEnabled = true;
#else
	if ( !m_bSprintEnabled )
		m_bSprintEnabled.GetForModify() = true;
#endif
	m_hLadder.Set( NULL );
	m_iSpawnCounter = 0;
#ifdef _MSC_VER
	m_bFlashlightEnabled = true;
#else
	if ( !m_bFlashlightEnabled )
		m_bFlashlightEnabled.GetForModify() = true;
#endif
#line 895
	m_hDeathCamera = NULL;
	m_nPlayerState = STATE_CONNECTING;

	m_PlayerAnimState = new CBlackMesaPlayerAnimState( this );
	UseClientSideAnimation();

	m_angEyeAngles.Init();
	ClearRecoil( false );

	m_flSpawnTime = 0.0f;
	m_flLastTimeHitEnemyPlayer = 0.0f;
	m_bAbortFreezeCam = false;
	m_bPlayedFreezeCamSound = false;
	m_lifeState = LIFE_DEAD;
	m_pCurStateInfo = NULL;
	m_iHealthBeforeDamage = 0;

	m_iCurrentSpeechPriority = SPEECH_PRIORITY_NORMAL;
	m_iPendingSpeechPriority = SPEECH_PRIORITY_NORMAL;
	m_iszExpressionScene = NULL_STRING;
	m_hExpressionSceneEnt = NULL;
	m_flNextRandomExpressionTime = 0.0f;

	V_strncpy( m_szCharacterName, "mp_scientist_hev", sizeof( m_szCharacterName ) );
	for ( int i = 0; i < 3; i++ )
	{
		m_CharacterColors[i].r = 255;
		m_CharacterColors[i].g = 255;
		m_CharacterColors[i].b = 255;
		m_CharacterColors[i].a = 255;
	}

	m_bHoldingUse = false;
	m_bClientSettingsReceived = false;

	SetContextThink( &CBlackMesaPlayer::PlayerThink, gpGlobals->curtime, "PlayerThink" );

	for ( int i = 0; i < MAX_PLAYERS + 1; i++ )
	{
		m_bPlayerDominated.GetForModify( i ) = false;
		m_bPlayerDominatingMe.GetForModify( i ) = false;
		m_iKillsAgainstPlayer[i] = 0;
		m_iDeathsByPlayer[i] = 0;
	}

	m_flViewRoll = 0.3f;
	m_bIronSightsClassicZoom = false;
	m_bIronSightsSticky = false;
	m_bAutoCrouchJump = false;

	const float flScale = GetModelScale();
	SetViewOffset( g_pGameRules->GetViewVectors()->m_vView * flScale );

	for ( int i = 0; i < m_flCharacterFlexData.Count(); i++ )
	{
		m_flCharacterFlexData.Set( i, 0.0f );
	}

	PlayerPersistentData_t &persistentData = m_persistentData;
	for ( int i = 0; i < MAX_WEAPONS; i++ )
	{
		persistentData.m_bPlayedWeaponPickup[i] = false;
	}

	m_hAutoAimTarget = NULL;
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

#ifndef BMS_WIN32_SERVER
#include "bms_player_accessors.inl"
#endif

#endif // !CLIENT_DLL

#ifdef CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose: Third-person animation events. A predicted player has already
//			played its own primary attack and grenade events.
//-----------------------------------------------------------------------------
class C_TEPlayerAnimEvent : public C_BaseTempEntity
{
public:
	DECLARE_CLASS( C_TEPlayerAnimEvent, C_BaseTempEntity );
	DECLARE_CLIENTCLASS();

#if defined( BMS_WIN32 ) && defined( CLIENT_DLL ) && defined( _M_IX86 )
	__declspec(noinline)
#endif
	C_TEPlayerAnimEvent()
	{
		m_iEvent = 0;
		m_nData = 0;
#if defined( BMS_WIN32 ) && defined( CLIENT_DLL ) && defined( _M_IX86 )
		m_hPlayer = NULL;
#endif
	}

	virtual void PostDataUpdate( DataUpdateType_t updateType )
	{
		C_BlackMesaPlayer *pPlayer = dynamic_cast< C_BlackMesaPlayer * >( m_hPlayer.Get() );
		if ( pPlayer && !pPlayer->IsDormant() )
		{
			int iEvent = m_iEvent;
			if ( pPlayer->GetPredictable() && ( iEvent == PLAYERANIMEVENT_ATTACK_GRENADE || iEvent == PLAYERANIMEVENT_ATTACK_PRIMARY ) )
				return;

			pPlayer->DoAnimationEvent( (PlayerAnimEvent_t)iEvent, m_nData );
		}
	}

public:
	CNetworkHandle( CBasePlayer, m_hPlayer );
	CNetworkVar( int, m_iEvent );
	CNetworkVar( int, m_nData );
};

IMPLEMENT_CLIENTCLASS_EVENT( C_TEPlayerAnimEvent, DT_TEPlayerAnimEvent, CTEPlayerAnimEvent );

BEGIN_RECV_TABLE_NOBASE( C_TEPlayerAnimEvent, DT_TEPlayerAnimEvent )
	RecvPropEHandle( RECVINFO( m_hPlayer ) ),
	RecvPropInt( RECVINFO( m_iEvent ) ),
	RecvPropInt( RECVINFO( m_nData ) ),
END_RECV_TABLE()

BEGIN_RECV_TABLE_NOBASE( PlayerPersistentData_t, DT_PlayerPersistentData )
END_RECV_TABLE()

extern ConVar cl_forwardspeed;

static void RecvProxy_BlackMesaPlayer_OriginXY( const CRecvProxyData *pData, void *pStruct, void *pOut )
{
	float *pVec = (float *)pOut;
	pVec[0] = pData->m_Value.m_Vector[0];
	pVec[1] = pData->m_Value.m_Vector[1];

	C_BlackMesaPlayer *pPlayer = (C_BlackMesaPlayer *)pStruct;
	pPlayer->m_vecReceivedOrigin.x = pData->m_Value.m_Vector[0];
	pPlayer->m_vecReceivedOrigin.y = pData->m_Value.m_Vector[1];
}

static void RecvProxy_BlackMesaPlayer_OriginZ( const CRecvProxyData *pData, void *pStruct, void *pOut )
{
	*(float *)pOut = pData->m_Value.m_Float;

	C_BlackMesaPlayer *pPlayer = (C_BlackMesaPlayer *)pStruct;
	pPlayer->m_vecReceivedOrigin.z = pData->m_Value.m_Float;
}

IMPLEMENT_CLIENTCLASS( C_BlackMesaPlayer, DT_BlackMesaPlayer, CBlackMesaPlayer )

LINK_ENTITY_TO_CLASS( player, C_BlackMesaPlayer );
PRECACHE_REGISTER( player );

BEGIN_RECV_TABLE_NOBASE( C_BlackMesaPlayer, DT_BlackMesaLocalPlayerExclusive )
	RecvPropVectorXY( RECVINFO_NAME( m_vecNetworkOrigin, m_vecOrigin ), 0, RecvProxy_BlackMesaPlayer_OriginXY ),
	RecvPropFloat( RECVINFO_NAME( m_vecNetworkOrigin[2], m_vecOrigin[2] ), 0, RecvProxy_BlackMesaPlayer_OriginZ ),
	RecvPropFloat( RECVINFO( m_angEyeAngles[0] ) ),
	RecvPropFloat( RECVINFO( m_angEyeAngles[1] ) ),
	RecvPropBool( RECVINFO( m_bZooming ) ),
	RecvPropBool( RECVINFO( m_bFlashlightEnabled ) ),
	RecvPropFloat( RECVINFO( m_flViewRoll ) ),
	RecvPropBool( RECVINFO( m_bIronSightsClassicZoom ) ),
	RecvPropBool( RECVINFO( m_bIronSightsSticky ) ),
	RecvPropBool( RECVINFO( m_bAutoCrouchJump ) ),
	RecvPropArray3( RECVINFO_ARRAY( m_flCharacterFlexData ), RecvPropFloat( RECVINFO( m_flCharacterFlexData[0] ) ) ),
	RecvPropInt( RECVINFO( m_fFlags ) ),
	RecvPropFloat( RECVINFO( m_flLastTimeHitEnemyPlayer ) ),
	RecvPropEHandle( RECVINFO( m_hAutoAimTarget ) ),
	RecvPropVector( RECVINFO( m_vecAutoAimPoint ) ),
	RecvPropBool( RECVINFO( m_bAutoAimTarget ) ),
END_RECV_TABLE()

BEGIN_RECV_TABLE_NOBASE( C_BlackMesaPlayer, DT_BlackMesaNonLocalPlayerExclusive )
	RecvPropVectorXY( RECVINFO_NAME( m_vecNetworkOrigin, m_vecOrigin ) ),
	RecvPropFloat( RECVINFO_NAME( m_vecNetworkOrigin[2], m_vecOrigin[2] ) ),
	RecvPropFloat( RECVINFO( m_angEyeAngles[0] ) ),
	RecvPropFloat( RECVINFO( m_angEyeAngles[1] ) ),
END_RECV_TABLE()

BEGIN_RECV_TABLE( C_BlackMesaPlayer, DT_BlackMesaPlayer )
	RecvPropDataTable( "blackmesalocaldata", 0, 0, &REFERENCE_RECV_TABLE( DT_BlackMesaLocalPlayerExclusive ) ),
	RecvPropDataTable( "blackmesanonlocaldata", 0, 0, &REFERENCE_RECV_TABLE( DT_BlackMesaNonLocalPlayerExclusive ) ),
	RecvPropInt( RECVINFO( m_iSpawnCounter ) ),
	RecvPropBool( RECVINFO( m_bIsSprinting ) ),
	RecvPropBool( RECVINFO( m_bSprintEnabled ) ),
	RecvPropEHandle( RECVINFO( m_hLadder ) ),
	RecvPropInt( RECVINFO( m_ArmorValue ) ),
	RecvPropInt( RECVINFO( m_nPlayerState ) ),
	RecvPropEHandle( RECVINFO( m_hRagdoll ) ),
	RecvPropEHandle( RECVINFO( m_hDeathCamera ) ),
	RecvPropFloat( RECVINFO( m_flGravity ) ),
	RecvPropDataTable( RECVINFO_DT( m_JumpData ), 0, &REFERENCE_RECV_TABLE( DT_BlackMesaJumpData ) ),
	RecvPropFloat( RECVINFO_NAME( m_recoilPunchAngles.m_Value[0], m_recoilPunchAngles[0] ) ),
	RecvPropFloat( RECVINFO_NAME( m_recoilPunchAngles.m_Value[1], m_recoilPunchAngles[1] ) ),
	RecvPropFloat( RECVINFO_NAME( m_recoilPunchAngles.m_Value[2], m_recoilPunchAngles[2] ) ),
	RecvPropFloat( RECVINFO_NAME( m_recoilPositionOffset.m_Value[0], m_recoilPositionOffset[0] ) ),
	RecvPropFloat( RECVINFO_NAME( m_recoilPositionOffset.m_Value[1], m_recoilPositionOffset[1] ) ),
	RecvPropFloat( RECVINFO_NAME( m_recoilPositionOffset.m_Value[2], m_recoilPositionOffset[2] ) ),
	RecvPropFloat( RECVINFO( m_recoilStartTime ) ),
	RecvPropArray3( RECVINFO_ARRAY( m_bPlayerDominated ), RecvPropBool( RECVINFO( m_bPlayerDominated[0] ) ) ),
	RecvPropArray3( RECVINFO_ARRAY( m_bPlayerDominatingMe ), RecvPropBool( RECVINFO( m_bPlayerDominatingMe[0] ) ) ),
	RecvPropDataTable( RECVINFO_DT( m_persistentData ), 0, &REFERENCE_RECV_TABLE( DT_PlayerPersistentData ) ),
END_RECV_TABLE()

BEGIN_PREDICTION_DATA( CBlackMesaPlayer )
	DEFINE_PRED_FIELD( m_nPlayerState, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_nSkin, FIELD_INTEGER, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE ),
	DEFINE_PRED_FIELD( m_nBody, FIELD_INTEGER, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE ),
	DEFINE_PRED_FIELD( m_nSequence, FIELD_INTEGER, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE | FTYPEDESC_NOERRORCHECK ),
	DEFINE_PRED_FIELD( m_flPlaybackRate, FIELD_FLOAT, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE | FTYPEDESC_NOERRORCHECK ),
	DEFINE_PRED_FIELD( m_flCycle, FIELD_FLOAT, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE | FTYPEDESC_NOERRORCHECK ),
	DEFINE_PRED_ARRAY_TOL( m_flEncodedController, FIELD_FLOAT, MAXSTUDIOBONECTRLS, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE, 0.02f ),
	DEFINE_PRED_FIELD( m_nNewSequenceParity, FIELD_INTEGER, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE | FTYPEDESC_NOERRORCHECK ),
	DEFINE_PRED_FIELD( m_nResetEventsParity, FIELD_INTEGER, FTYPEDESC_OVERRIDE | FTYPEDESC_PRIVATE | FTYPEDESC_NOERRORCHECK ),
	DEFINE_PRED_FIELD( m_bIsSprinting, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_hLadder, FIELD_EHANDLE, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_fFlags, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flGravity, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD_TOL( m_recoilPunchAngles, FIELD_VECTOR, FTYPEDESC_INSENDTABLE, 0.001f ),
	DEFINE_PRED_FIELD_TOL( m_recoilStartTime, FIELD_FLOAT, FTYPEDESC_INSENDTABLE, 0.001f ),
END_PREDICTION_DATA()

BEGIN_DATADESC( CBlackMesaPlayer )
END_DATADESC()

C_BlackMesaPlayer::C_BlackMesaPlayer() :
	m_flSpeedMod( cl_forwardspeed.GetFloat() ),
	m_flExitSpeedMod( 0.0f ),
	m_flSpeedModTime( 0.0f ),
	m_iv_angEyeAngles( "CBlackMesaPlayer::m_iv_angEyeAngles" ),
	m_iOldSpawnCounter( 0 ),
	m_iOldHealth( 0 ),
	m_bIsWalking( false ),
	m_ArmorValue( 0 ),
	m_iv_recoilPunchAngles( "CBlackMesaPlayer::m_iv_recoilPunchAngles" ),
	m_iv_recoilPositionOffset( "CBlackMesaPlayer::m_iv_recoilPositionOffset" )
{
	m_bIsSprinting = false;
#ifdef _MSC_VER
	m_bSprintEnabled = true;
#else
	if ( !m_bSprintEnabled )
		m_bSprintEnabled.GetForModify() = true;
#endif
	m_hLadder.Set( NULL );
	m_iSpawnCounter = 0;
#ifdef _MSC_VER
	m_bFlashlightEnabled = true;
#else
	if ( !m_bFlashlightEnabled )
		m_bFlashlightEnabled.GetForModify() = true;
#endif
#line 1207
	m_hDeathCamera = NULL;
	m_nPlayerState = 4;

	m_PlayerAnimState = new CBlackMesaPlayerAnimState( this );
	UseClientSideAnimation();

	m_angEyeAngles.Init();
	ClearRecoil( false );
	m_flSpawnTime = 0;
	m_flLastTimeHitEnemyPlayer = 0.0f;
	m_pUnderwaterEffect = NULL;
	m_flWaterSurfaceZ = 0;
	m_iOldTeam = 0;
	m_pFlashlightBeam = NULL;
	m_hFlashlightEffect = NULL;
	m_bDuckJumping = false;
	m_flDuckJumpStartTime = 0.0f;
	m_flDuckJumpTime = 0.0f;
	m_flDuckJumpFraction = 0.0f;

	AddVar( &m_angEyeAngles, &m_iv_angEyeAngles, LATCH_SIMULATION_VAR );
	AddVar( &m_recoilPunchAngles, &m_iv_recoilPunchAngles, LATCH_SIMULATION_VAR );
	AddVar( &m_recoilPositionOffset, &m_iv_recoilPositionOffset, LATCH_SIMULATION_VAR );

	m_flViewRoll = 0.3f;
	m_bIronSightsClassicZoom = false;
	m_bIronSightsSticky = false;
	m_bAutoCrouchJump = false;

#ifdef _MSC_VER
	float flScale = GetModelScale();
	const Vector &vecView = VEC_VIEW;
	SetViewOffset( Vector( vecView.x * flScale, vecView.y * flScale, vecView.z * flScale ) );
#else
	SetViewOffset( VEC_VIEW_SCALED( this ) );
#endif

	for ( int i = 0; i < 36; i++ )
	{
		m_flCharacterFlexData.Set( i, 0.0f );
		m_CharacterFlexControllers[i] = (LocalFlexController_t)-1;
	}

	m_hAutoAimTarget = NULL;
	m_vecAutoAimPoint.Init();
	m_bAutoAimTarget = false;
}

C_BlackMesaPlayer::~C_BlackMesaPlayer()
{
	if ( m_PlayerAnimState )
	{
		m_PlayerAnimState->Release();
		m_PlayerAnimState = NULL;
	}
}

float C_BlackMesaPlayer::GetSpawnTime( void ) const
{
	return m_flSpawnTime;
}

void C_BlackMesaPlayer::UpdateCollisionBounds( void )
{
	SetCollisionBounds( GetPlayerMins(), GetPlayerMaxs() );
}

surfacedata_t *C_BlackMesaPlayer::GetLadderSurface( const Vector &origin )
{
	return BaseClass::GetLadderSurface( origin );
}

const QAngle &C_BlackMesaPlayer::GetAnimEyeAngles( void )
{
	return m_angEyeAngles;
}

Activity C_BlackMesaPlayer::TranslateActivity( Activity baseAct, bool *pRequired )
{
	Activity translateActivity = baseAct;
	C_BaseCombatWeapon *pWeapon = GetActiveWeapon();
	if ( pWeapon )
	{
		translateActivity = pWeapon->ActivityOverride( baseAct, pRequired );
	}
	else
	{
		if ( pRequired )
			*pRequired = false;

		switch ( baseAct )
		{
		case ACT_MP_CROUCH_IDLE:	translateActivity = ACT_BMMP_CROUCH_IDLE; break;
		case ACT_MP_STAND_IDLE:		translateActivity = ACT_BMMP_IDLE; break;
		case ACT_MP_JUMP_FLOAT:		translateActivity = ACT_BMMP_JUMP_FLOAT; break;
		case ACT_MP_JUMP_LAND:		translateActivity = ACT_BMMP_JUMP_LAND_NOWEAPON; break;
		case ACT_MP_JUMP_START:		translateActivity = ACT_BMMP_JUMP_START; break;
		case ACT_MP_RUN:			translateActivity = ACT_BMMP_RUN; break;
		case ACT_MP_SWIM:			translateActivity = ACT_BMMP_SWIM; break;
		case ACT_MP_CROUCHWALK:		translateActivity = ACT_BMMP_WALK_CROUCH; break;
		default:
			break;
		}
	}

	return translateActivity;
}

int C_BlackMesaPlayer::FlashlightIsOn( void )
{
	return IsEffectActive( EF_DIMLIGHT );
}

bool C_BlackMesaPlayer::FlashlightTurnOn( bool bPlaySound )
{
	if ( !m_bFlashlightEnabled )
		return false;

	if ( m_lifeState != LIFE_ALIVE )
		return false;

	if ( !IsSuitEquipped() )
		return false;

	if ( IsEffectActive( EF_DIMLIGHT ) )
		return false;

	AddEffects( EF_DIMLIGHT );

	if ( bPlaySound )
	{
		CPASAttenuationFilter filter( this );
		EmitSound( filter, entindex(), "HL2Player.FlashlightOn" );
	}

	return true;
}

void C_BlackMesaPlayer::FlashlightTurnOff( bool bPlaySound )
{
	if ( IsEffectActive( EF_DIMLIGHT ) )
	{
		RemoveEffects( EF_DIMLIGHT );

		if ( IsAlive() && bPlaySound )
		{
			CPASAttenuationFilter filter( this );
			EmitSound( filter, entindex(), "HL2Player.FlashLightOff" );
		}
	}
}

#endif // CLIENT_DLL
