//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: What the player's own game does for players: the character settings, the dead body, other players'
//			flashlights, the auto-aim pull, the death camera and pushing through team mates.
//
//=============================================================================//

#include "cbase.h"
#include "c_bms_player.h"
#include "in_main.h"
#include "input.h"
#include "view.h"
#include "iviewrender.h"
#include "view_scene.h"
#include "icvar.h"
#include "c_team.h"
#include "c_world.h"
#include "c_ai_basenpc.h"
#include "playerandobjectenumerator.h"
#include "engine/ivdebugoverlay.h"
#include "in_buttons.h"
#include "takedamageinfo.h"
#include "effect_dispatch_data.h"
#include "tempent.h"
#include "itempents.h"
#include "collisionutils.h"
#include "beamdraw.h"
#include "hud.h"
#include "physics.h"
#include "ragdoll_shared.h"
#include "CharacterFile.h"
#include "newrenderer.h"
#include "bms_codelights.h"
#include "bms_viewmodel.h"
#include "bms_weapon_base.h"
#include "bm_playeranimstate.h"
#include "bm_killstreak_announcer.h"
#include "clientmode_bmsnormal.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// How fast to avoid collisions with center of other object, in units per second
#define AVOID_SPEED 2000.0f
extern ConVar cl_forwardspeed;
extern ConVar cl_backspeed;
extern ConVar cl_sidespeed;
extern ConVar cl_ragdoll_force_multiplier;
extern ConVar bm_killstreaks_voice_pack_file;

extern int g_nKillCamMode;

extern float UTIL_WaterLevel( const Vector &position, float minz, float maxz );

void SpawnBlood( Vector vecSpot, const Vector &vecDir, int bloodColor, float flDamage );

static void cl_charactertype_changed( IConVar *pConVar, const char *pOldValue, float flOldValue );

ConVar r_flashlight_3rd_draw( "r_flashlight_3rd_draw", "1", FCVAR_CHEAT, "Draw flashlight beams for other players" );
ConVar r_flashlight_3rd_person_range( "r_flashlight_3rd_person_range", "200", FCVAR_CHEAT, "Distance to draw flashlight beams for other players" );
// Despite the help text these two hold names: the player model and the saved character
ConVar cl_charactertype( "cl_charactertype", "0", FCVAR_USERINFO, "Index of the active character present from the character file.", cl_charactertype_changed );
ConVar cl_charactername( "cl_charactername", "0", FCVAR_ARCHIVE | FCVAR_SERVER_CAN_EXECUTE, "Index of the active character present from the character file." );
ConVar cl_characterskin( "cl_characterskin", "0", FCVAR_HIDDEN | FCVAR_USERINFO );
ConVar cl_defaultweapon( "cl_defaultweapon", "weapon_glock", FCVAR_ARCHIVE | FCVAR_USERINFO, "Default Spawn Weapon" );
ConVar cl_charactercolor0( "cl_charactercolor0", "255 255 255 255", FCVAR_HIDDEN | FCVAR_USERINFO, "" );
ConVar cl_charactercolor1( "cl_charactercolor1", "255 255 255 255", FCVAR_HIDDEN | FCVAR_USERINFO, "" );
ConVar cl_charactercolor2( "cl_charactercolor2", "255 255 255 255", FCVAR_HIDDEN | FCVAR_USERINFO, "" );
ConVar cl_blobbyshadows( "cl_blobbyshadows", "0", FCVAR_CLIENTDLL );
ConVar cl_ironsight_sticky( "cl_ironsight_sticky", "0", FCVAR_ARCHIVE | FCVAR_USERINFO, "no need to hold down the ironsight button to keep ironsights up" );
ConVar cl_ironsight_classic( "cl_ironsight_classic", "0", FCVAR_ARCHIVE | FCVAR_USERINFO, "Use the classic zoom in/out fov without changing the viewmodel animations" );
ConVar cl_view_roll( "cl_view_roll", "2", FCVAR_ARCHIVE | FCVAR_USERINFO, "Max view roll angle", true, 0.0f, true, 3.5f );
ConVar cl_auto_crouch_jump( "cl_auto_crouch_jump", "1", FCVAR_ARCHIVE | FCVAR_USERINFO, "auto duck while jumping" );
// Slowing down near NPCs never happens: m_hClosestNPC is only set in code this game leaves out
ConVar cl_npc_speedmod_intime( "cl_npc_speedmod_intime", "0.25", FCVAR_CLIENTDLL | FCVAR_ARCHIVE );
ConVar cl_npc_speedmod_outtime( "cl_npc_speedmod_outtime", "1.5", FCVAR_CLIENTDLL | FCVAR_ARCHIVE );
ConVar cl_weapon_autoswitch( "cl_weapon_autoswitch", "1", FCVAR_CLIENTDLL | FCVAR_ARCHIVE | FCVAR_USERINFO, "Whether or not the player will switch weapons automatically when picking up a weapon of higher \"value\"" );

static void CC_RandomizeCharacterFlexes( const CCommand &args );
static ConCommand cl_randomize_character_flexes( "cl_randomize_character_flexes", CC_RandomizeCharacterFlexes, "Randomizes the character flex data\n", FCVAR_CHEAT );

static ConVar *const s_pCharacterColorConVars[CCharacter::CHARACTER_COLOR_COUNT] =
{
	&cl_charactercolor0,
	&cl_charactercolor1,
	&cl_charactercolor2,
};

//-----------------------------------------------------------------------------
// The server's player ragdoll: makes the dead player become a client ragdoll.
//-----------------------------------------------------------------------------
class C_BlackMesaRagdoll : public C_BaseAnimatingOverlay
{
public:
	DECLARE_CLASS( C_BlackMesaRagdoll, C_BaseAnimatingOverlay );
	DECLARE_CLIENTCLASS();

	C_BlackMesaRagdoll()
	{
		m_bCreatedClientRagdoll = false;
	}

	virtual ~C_BlackMesaRagdoll()
	{
		PhysCleanupFrictionSounds( this );
	}

	virtual int DrawModel( int flags )
	{
		return 0;
	}

	virtual ShadowType_t ShadowCastType( void )
	{
		return SHADOWS_NONE;
	}

	// Copies the player's pose into a normal client ragdoll. This entity itself is never drawn.
	void CreateClientRagdoll( void )
	{
		C_BaseEntity *pPlayer = m_hPlayer.Get();
		if ( pPlayer && pPlayer->IsPlayer() && !pPlayer->IsDormant() )
		{
			if ( !m_bCreatedClientRagdoll )
			{
				C_BaseAnimating *pAnimating = static_cast< C_BaseAnimating * >( pPlayer );

				SClientRagdollParams params( 2, 2, pPlayer->GetMaxHealth(), m_nDeathFlags, m_ModulationColors );
				m_hClientRagdoll.Set( pAnimating->C_BaseAnimating::BecomeRagdollOnClient( params ) );
				CopyRagdollAnimationLayers( pAnimating );
			}
		}

		m_nRenderFX = kRenderFxRagdoll;
		SetRenderMode( kRenderNone );
		SetRenderColor( 0, 0, 0, 0 );
		m_bCreatedClientRagdoll = true;
	}

	virtual void OnDataChanged( DataUpdateType_t type )
	{
		BaseClass::OnDataChanged( type );

		if ( type == DATA_UPDATE_CREATED )
		{
			if ( !g_RagdollLVManager.IsLowViolence() )
			{
				CreateClientRagdoll();
			}
		}
	}

public:
	CNetworkHandle( C_BaseEntity, m_hPlayer );				// 0xa68
	CNetworkVector( m_vecRagdollVelocity );					// 0xa6c
	CNetworkVector( m_vecRagdollOrigin );					// 0xa78
	CNetworkVar( int, m_iDeathPose );						// 0xa84
	CNetworkVar( int, m_iDeathFrame );						// 0xa88
	CNetworkVar( bool, m_bInterpOrigin );					// 0xa8c
	Vector m_vecUnknownA90;									// 0xa90
	bool m_bCreatedClientRagdoll;							// 0xa9c
	CHandle< C_BaseAnimating > m_hClientRagdoll;			// 0xaa0
};

static void cl_charactertype_changed( IConVar *pConVar, const char *pOldValue, float flOldValue )
{
	static bool s_bChanging = false;

	ConVarRef var( pConVar );
	if ( !s_bChanging )
	{
		char szType[32];
		V_strncpy( szType, var.GetString(), sizeof( szType ) );
		Q_RemoveAllEvilCharacters( szType );

		pConVar->SetValue( szType );
		s_bChanging = false;
	}
}

static void RecvProxy_RagdollForce( const CRecvProxyData *pData, void *pStruct, void *pOut )
{
	CRecvProxyData *pScaled = const_cast< CRecvProxyData * >( pData );
	Vector &vecForce = *reinterpret_cast< Vector * >( pScaled->m_Value.m_Vector );
	// x 8 by default
	vecForce *= cl_ragdoll_force_multiplier.GetFloat();
	RecvProxy_VectorToVector( pScaled, pStruct, pOut );
}

IMPLEMENT_CLIENTCLASS_DT_NOBASE( C_BlackMesaRagdoll, DT_BlackMesaRagdoll, CBlackMesaRagdoll )
	RecvPropArray3( RECVINFO_ARRAY( m_ModulationColors ), RecvPropInt( RECVINFO( m_ModulationColors[0] ), 0, RecvProxy_IntToColor32 ) ),
	RecvPropVector( RECVINFO_NAME( m_vecNetworkOrigin, m_vecOrigin ) ),
	RecvPropVector( RECVINFO( m_vecRagdollOrigin ) ),
	RecvPropEHandle( RECVINFO( m_hPlayer ) ),
	RecvPropInt( RECVINFO( m_nModelIndex ) ),
	RecvPropInt( RECVINFO( m_nForceBone ) ),
	RecvPropVector( RECVINFO( m_vecForce ), 0, RecvProxy_RagdollForce ),
	RecvPropVector( RECVINFO( m_vecRagdollVelocity ) ),
	RecvPropInt( RECVINFO( m_iDeathPose ) ),
	RecvPropInt( RECVINFO( m_iDeathFrame ) ),
	RecvPropInt( RECVINFO( m_iTeamNum ) ),
	RecvPropInt( RECVINFO( m_bClientSideAnimation ) ),
	RecvPropBool( RECVINFO( m_bInterpOrigin ) ),
	RecvPropInt( RECVINFO( m_nDeathFlags ) ),
END_RECV_TABLE()

static Vector WALL_MIN( -WALL_OFFSET, -WALL_OFFSET, -WALL_OFFSET );
static Vector WALL_MAX( WALL_OFFSET, WALL_OFFSET, WALL_OFFSET );

C_BlackMesaPlayer *C_BlackMesaPlayer::GetLocalBlackMesaPlayer( void )
{
	return ToBlackMesaPlayer( C_BasePlayer::GetLocalPlayer() );
}

#ifndef _MSC_VER
FORCEINLINE C_BasePlayer *GetPlayerOrObserved( C_BasePlayer *pPlayer )
{
	if ( pPlayer && pPlayer->GetObserverMode() == OBS_MODE_IN_EYE )
	{
		C_BaseEntity *pTarget = pPlayer->GetObserverTarget();
		if ( pTarget && pTarget->IsPlayer() )
			return ToBasePlayer( pTarget );
	}

	return pPlayer;
}

FORCEINLINE C_BasePlayer *GetPlayerOrObservedOrChased( C_BasePlayer *pPlayer )
{
	if ( pPlayer && ( pPlayer->GetObserverMode() == OBS_MODE_IN_EYE || pPlayer->GetObserverMode() == OBS_MODE_CHASE ) )
	{
		C_BaseEntity *pTarget = pPlayer->GetObserverTarget();
		if ( pTarget && pTarget->IsPlayer() )
			return ToBasePlayer( pTarget );
	}

	return pPlayer;
}
#endif

FORCEINLINE C_BasePlayer *GetPlayerIfObserving( C_BasePlayer *pPlayer, C_BasePlayer *pTarget )
{
	if ( pPlayer && ( pPlayer->GetObserverMode() == OBS_MODE_IN_EYE || pPlayer->GetObserverMode() == OBS_MODE_CHASE ) )
	{
		C_BaseEntity *pObserved = pPlayer->GetObserverTarget();
		if ( !pObserved || !pObserved->IsPlayer() )
			pObserved = NULL;

		if ( pTarget == pObserved )
			return pPlayer;
	}

	return pTarget;
}

//-----------------------------------------------------------------------------
// Purpose: The local player, or the player it is spectating in first person.
//-----------------------------------------------------------------------------
C_BasePlayer *GetLocalOrObservedPlayer( void )
{
#ifdef _MSC_VER
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer && pPlayer->GetObserverMode() == OBS_MODE_IN_EYE )
	{
		C_BaseEntity *pTarget = pPlayer->GetObserverTarget();
		if ( pTarget && pTarget->IsPlayer() )
			return ToBasePlayer( pTarget );
	}

	return pPlayer;
#else
	return GetPlayerOrObserved( C_BasePlayer::GetLocalPlayer() );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: The local player, or the player it is spectating in first person or chase mode.
//-----------------------------------------------------------------------------
C_BasePlayer *GetLocalOrObservedOrChasedPlayer( void )
{
#ifdef _MSC_VER
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer && ( pPlayer->GetObserverMode() == OBS_MODE_IN_EYE || pPlayer->GetObserverMode() == OBS_MODE_CHASE ) )
	{
		C_BaseEntity *pTarget = pPlayer->GetObserverTarget();
		if ( pTarget && pTarget->IsPlayer() )
			return ToBasePlayer( pTarget );
	}

	return pPlayer;
#else
	return GetPlayerOrObservedOrChased( C_BasePlayer::GetLocalPlayer() );
#endif
}

C_BaseEntity *GetLocalPlayerIfObserved( C_BaseEntity *pEntity )
{
	return GetPlayerIfObserving( C_BasePlayer::GetLocalPlayer(), static_cast< C_BasePlayer * >( pEntity ) );
}

bool IsLocalPlayerEntity( const C_BaseEntity *pEntity )
{
	const C_BasePlayer *pPlayer = static_cast< const C_BasePlayer * >( pEntity );
	return C_BasePlayer::GetLocalPlayer() == pPlayer;
}

bool IsLocalOrObservedPlayer( const C_BaseEntity *pEntity )
{
	return GetLocalOrObservedPlayer() == pEntity;
}

bool IsLocalOrObservedOrChasedPlayer( const C_BaseEntity *pEntity )
{
	return pEntity == GetLocalOrObservedOrChasedPlayer();
}

void C_BlackMesaPlayer::InitBoneControllers( void )
{
	CStudioHdr *pStudioHdr = GetModelPtr();
	if ( !pStudioHdr )
		return;

	int nBoneControllerCount = pStudioHdr->numbonecontrollers();
	if ( nBoneControllerCount > NUM_BONECTRLS )
	{
		nBoneControllerCount = NUM_BONECTRLS;
	}

	int i;
	for ( i = 0; i < nBoneControllerCount; i++ )
	{
		SetBoneController( i, 0.0f );
	}

	if ( pStudioHdr->SequencesAvailable() )
	{
		for ( i = 0; i < pStudioHdr->GetNumPoseParameters(); i++ )
		{
			SetPoseParameter( GetModelPtr(), i, 0.0f );
		}
	}
}

void C_BlackMesaPlayer::NotifyShouldTransmit( ShouldTransmitState_t state )
{
	if ( state == SHOULDTRANSMIT_END )
	{
		if ( m_pFlashlightBeam != NULL )
		{
			ReleaseFlashlight();
		}
	}

	BaseClass::NotifyShouldTransmit( state );
}

void C_BlackMesaPlayer::UpdateUnderwaterEffect( void )
{
	if ( GetWaterLevel() < WL_Eyes )
	{
		if ( m_pUnderwaterEffect )
		{
			m_pUnderwaterEffect->StopEmission();
			m_pUnderwaterEffect->SetControlPointEntity( 0, NULL );
			m_pUnderwaterEffect = NULL;
		}
		return;
	}

	if ( !m_pUnderwaterEffect )
	{
		if ( !GetClientWorldEntity()->GetUnderWaterParticle() )
			return;

		m_flWaterSurfaceZ = UTIL_WaterLevel( WorldSpaceCenter(), WorldSpaceCenter().z, WorldSpaceCenter().z + 256.0f );
		m_pUnderwaterEffect = ParticleProp()->Create( GetClientWorldEntity()->GetUnderWaterParticle(), PATTACH_ABSORIGIN );
	}

	if ( m_pUnderwaterEffect )
	{
		Vector vecForward, vecRight, vecUp;
		GetVectors( &vecForward, &vecRight, &vecUp );

		Vector vecOrigin = WorldSpaceCenter() + vecForward * 128.0f + RandomVector( -128.0f, 128.0f );
		if ( vecOrigin.z > m_flWaterSurfaceZ )
		{
			vecOrigin.z = m_flWaterSurfaceZ - 8.0f;
		}

		m_pUnderwaterEffect->SetControlPoint( 0, vecOrigin );
		m_pUnderwaterEffect->SetControlPointOrientation( 0, -vecForward, -vecRight, vecUp );
	}
}

void C_BlackMesaPlayer::ClientThink( void )
{
	C_BaseEntity::ClientThink();

	if ( IsAlive() )
	{
		UpdateCollisionBounds();
		GetClientModeBlackMesaNormal()->UpdatePickupColorCorrection();
	}
}

const QAngle &C_BlackMesaPlayer::GetRenderAngles( void )
{
	if ( IsRagdoll() )
	{
		return vec3_angle;
	}
	else
	{
		return m_PlayerAnimState->GetRenderAngles();
	}
}

int C_BlackMesaPlayer::GetArmorValue( void )
{
	return m_ArmorValue;
}

void C_BlackMesaPlayer::UpdateClientSideAnimation( void )
{
	if ( this == C_BasePlayer::GetLocalPlayer() )
	{
		QAngle angles = EyeAngles();
		m_PlayerAnimState->Update( angles[YAW], angles[PITCH] );
	}
	else
	{
		m_PlayerAnimState->Update( m_angEyeAngles[YAW], m_angEyeAngles[PITCH] );
	}

	BaseClass::UpdateClientSideAnimation();
}

void C_BlackMesaPlayer::TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	Vector vecOrigin = ptr->endpos - vecDir * 4;

	if ( m_takedamage )
	{
		AddMultiDamage( info, this );

		int blood = BloodColor();

		if ( m_ArmorValue > 0 )
		{
			CEffectData data;
			Vector vecNormal = ptr->startpos - ptr->endpos;
			VectorNormalize( vecNormal );
			data.m_vOrigin = ptr->endpos + vecNormal * 5.0f;
			data.m_vNormal = vecNormal;

			CPASFilter filter( data.m_vOrigin );
			te->DispatchEffect( filter, 0.0, data.m_vOrigin, "ArmorEnergyImpact", data );

			UTIL_ArmorImpactEffect( vecOrigin, -ptr->plane.normal, (int)info.GetDamage() );
		}
		else if ( blood != DONT_BLEED )
		{
			SpawnBlood( vecOrigin, vecDir, blood, info.GetDamage() );
			TraceBleed( info.GetDamage(), vecDir, ptr, info.GetDamageType() );
		}
	}
}

C_BaseAnimating *C_BlackMesaPlayer::BecomeRagdollOnClient( const SClientRagdollParams &params )
{
	return NULL;
}

IRagdoll *C_BlackMesaPlayer::GetRepresentativeRagdoll( void ) const
{
	if ( m_nRenderFX == kRenderFxRagdoll )
	{
		if ( m_hRagdoll.Get() )
		{
			C_BlackMesaRagdoll *pRagdoll = static_cast< C_BlackMesaRagdoll * >( m_hRagdoll.Get() );
			C_BaseAnimating *pClientRagdoll = pRagdoll->m_hClientRagdoll.Get();
			if ( pClientRagdoll )
				return pClientRagdoll->m_pRagdoll;
		}
	}

	return NULL;
}

const Vector &C_BlackMesaPlayer::GetRenderOrigin( void )
{
	if ( m_nRenderFX == kRenderFxRagdoll )
	{
		if ( m_hRagdoll )
		{
			C_BlackMesaRagdoll *pRagdoll = static_cast< C_BlackMesaRagdoll * >( m_hRagdoll.Get() );
			if ( pRagdoll->m_bCreatedClientRagdoll )
				return pRagdoll->GetRenderOrigin();
		}
	}

	return BaseClass::GetRenderOrigin();
}

void C_BlackMesaPlayer::ReleaseFlashlight( void )
{
	if ( m_pFlashlightBeam )
	{
		m_pFlashlightBeam->flags = 0;
		m_pFlashlightBeam->die = gpGlobals->curtime - 1;

		m_pFlashlightBeam = NULL;
	}

	if ( m_hFlashlightEffect )
	{
		ParticleProp()->StopEmissionAndDestroyImmediately( m_hFlashlightEffect );
		m_hFlashlightEffect = NULL;
	}
}

void C_BlackMesaPlayer::UpdateFlashlightEffects( void )
{
	if ( C_BasePlayer::GetLocalPlayer() != this )
	{
		if ( GetLocalOrObservedPlayer() != this )
		{
			if ( IsEffectActive( EF_DIMLIGHT ) && r_flashlight_3rd_draw.GetBool() )
			{
				TurnOffFlashlight();
				C_BlackMesaBaseWeapon *pWeapon = GetActiveBlackMesaWeapon();
				if ( !pWeapon )
				{
					ReleaseFlashlight();
					return;
				}
				int iAttachment = pWeapon->GetWorldMuzzleAttachment();
				if ( iAttachment <= 0 )
				{
					ReleaseFlashlight();
					return;
				}

				Vector vecOrigin;
				QAngle angles;
				pWeapon->GetAttachment( iAttachment, vecOrigin, angles );

				Vector vecForward, vecRight, vecUp;
				AngleVectors( angles, &vecForward, &vecRight, &vecUp );

				trace_t tr;
				UTIL_TraceLine( vecOrigin, vecOrigin + vecForward * r_flashlight_3rd_person_range.GetFloat(), MASK_SHOT & ~CONTENTS_HITBOX, this, COLLISION_GROUP_NONE, &tr );

				if ( !m_hFlashlightEffect )
				{
					m_hFlashlightEffect = ParticleProp()->Create( "flashlight_thirdperson", PATTACH_POINT_FOLLOW, iAttachment );
					ParticleProp()->AddControlPoint( m_hFlashlightEffect, 1, this, PATTACH_CUSTOMORIGIN );
					ParticleProp()->AddControlPoint( m_hFlashlightEffect, 2, this, PATTACH_CUSTOMORIGIN );
					ParticleProp()->AddControlPoint( m_hFlashlightEffect, 3, C_BasePlayer::GetLocalPlayer(), PATTACH_EYES_FOLLOW );
				}

				if ( m_hFlashlightEffect )
				{
					m_hFlashlightEffect->SetControlPoint( 1, vecOrigin );
					m_hFlashlightEffect->SetControlPoint( 2, tr.endpos );
					m_hFlashlightEffect->SetControlPointForwardVector( 1, vecUp );
				}

				newCodeLight_Point_t *pLight = g_NewRenderer.CreateCodePointLight( 0 );
				if ( pLight )
				{
					pLight->m_bActive = true;
					pLight->m_nQualityLevel = 0;
					pLight->m_nUnknown34[1] = 0;
					CodeLightSetOrigin( pLight, tr.endpos );
					// A small light where the other player's beam ends
					pLight->m_flRange = 100.0f;
					pLight->m_vecColor.x = GammaToLinearFullRange( 200.0f / 255.0f );
					pLight->m_vecColor.y = GammaToLinearFullRange( 200.0f / 255.0f );
					pLight->m_vecColor.z = GammaToLinearFullRange( 200.0f / 255.0f );
					pLight->m_flMaxDist = 256.0f;
					CodeLightDieTime( pLight ) = gpGlobals->curtime + 0.1;
					g_NewRenderer.AddCodeLight( pLight );
				}
			}
			else
			{
				TurnOffFlashlight();
				ReleaseFlashlight();
				return;
			}
		}
		else
		{
			ReleaseFlashlight();
			return;
		}
	}
	else
	{
		if ( IsEffectActive( EF_DIMLIGHT ) )
		{
			C_BlackMesaViewModel *pViewModel = GetBlackMesaViewModel( 0 );
			C_BlackMesaBaseWeapon *pWeapon = GetActiveBlackMesaWeapon();
			if ( !pWeapon || !pViewModel || !pViewModel->ShouldDraw() || !pWeapon->IsWeaponVisible() )
			{
				ReleaseFlashlight();
			}
			else if ( pViewModel->GetMuzzleAttachment() <= 0 )
			{
				ReleaseFlashlight();
			}
		}
		else if ( m_hLocalFlashlightEffect )
		{
			ParticleProp()->StopEmissionAndDestroyImmediately( m_hLocalFlashlightEffect );
			m_hLocalFlashlightEffect = NULL;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Determines if a player can be safely moved towards a point
// Input:   pos - position to test move to, fVertDist - how far to trace downwards to see if the player would fall,
//			radius - how close the player can be to the object, objPos - position of the object to avoid,
//			objDir - direction the object is travelling
//-----------------------------------------------------------------------------
bool C_BlackMesaPlayer::TestMove( const Vector &pos, float fVertDist, float radius, const Vector &objPos, const Vector &objDir )
{
	trace_t trUp;
	trace_t trOver;
	trace_t trDown;
	float flHit1, flHit2;
	
	UTIL_TraceHull( GetAbsOrigin(), pos, GetPlayerMins(), GetPlayerMaxs(), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &trOver );
	if ( trOver.fraction < 1.0f )
	{
		// check if the endpos intersects with the direction the object is travelling.  if it doesn't, this is a good direction to move.
		if ( objDir.IsZero() ||
			( IntersectInfiniteRayWithSphere( objPos, objDir, trOver.endpos, radius, &flHit1, &flHit2 ) && 
			( ( flHit1 >= 0.0f ) || ( flHit2 >= 0.0f ) ) )
			)
		{
			// our first trace failed, so see if we can go farther if we step up.

			// trace up to see if we have enough room.
			UTIL_TraceHull( GetAbsOrigin(), GetAbsOrigin() + Vector( 0, 0, m_Local.m_flStepSize ), 
				GetPlayerMins(), GetPlayerMaxs(), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &trUp );

			// do a trace from the stepped up height
			UTIL_TraceHull( trUp.endpos, pos + Vector( 0, 0, trUp.endpos.z - trUp.startpos.z ), 
				GetPlayerMins(), GetPlayerMaxs(), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &trOver );

			if ( trOver.fraction < 1.0f )
			{
				// check if the endpos intersects with the direction the object is travelling.  if it doesn't, this is a good direction to move.
				if ( objDir.IsZero() &&
					( IntersectInfiniteRayWithSphere( objPos, objDir, trOver.endpos, radius, &flHit1, &flHit2 ) && ( ( flHit1 >= 0.0f ) || ( flHit2 >= 0.0f ) ) ) )
				{
					return false;
				}
			}
		}
	}

	// trace down to see if this position is on the ground
	UTIL_TraceLine( trOver.endpos, trOver.endpos - Vector( 0, 0, fVertDist ), 
		MASK_SOLID_BRUSHONLY, NULL, COLLISION_GROUP_NONE, &trDown );

	if ( trDown.fraction == 1.0f ) 
		return false;

	return true;
}

void C_BlackMesaPlayer::PerformClientSideNPCSpeedModifiers( CUserCmd *pCmd )
{
	if ( m_hClosestNPC == NULL )
	{
		if ( m_flSpeedMod != cl_forwardspeed.GetFloat() )
		{
			float flDeltaTime = (m_flSpeedModTime - gpGlobals->curtime);
			m_flSpeedMod = RemapValClamped( flDeltaTime, cl_npc_speedmod_outtime.GetFloat(), 0, m_flExitSpeedMod, cl_forwardspeed.GetFloat() );
		}
	}
	else
	{
		C_AI_BaseNPC *pNPC = dynamic_cast< C_AI_BaseNPC *>( m_hClosestNPC.Get() );

		if ( pNPC )
		{
			float flDist = (GetAbsOrigin() - pNPC->GetAbsOrigin()).LengthSqr();
			bool bShouldModSpeed = false; 

			// Within range?
			if ( flDist < pNPC->GetSpeedModifyRadius() )
			{
				// Now, only slowdown if we're facing & running parallel to the target's movement
				// Facing check first (in 2D)
				Vector vecTargetOrigin = pNPC->GetAbsOrigin();
				Vector los = ( vecTargetOrigin - EyePosition() );
				los.z = 0;
				VectorNormalize( los );
				Vector facingDir;
				AngleVectors( GetAbsAngles(), &facingDir );
				float flDot = DotProduct( los, facingDir );
				if ( flDot > 0.8 )
				{
					/*
					// Velocity check (abort if the target isn't moving)
					Vector vecTargetVelocity;
					pNPC->EstimateAbsVelocity( vecTargetVelocity );
					float flSpeed = VectorNormalize(vecTargetVelocity);
					Vector vecMyVelocity = GetAbsVelocity();
					VectorNormalize(vecMyVelocity);
					if ( flSpeed > 1.0 )
					{
						// Velocity roughly parallel?
						if ( DotProduct(vecTargetVelocity,vecMyVelocity) > 0.4  )
						{
							bShouldModSpeed = true;
						}
					} 
					else
					{
						// NPC's not moving, slow down if we're moving at him
						//Msg("Dot: %.2f\n", DotProduct( los, vecMyVelocity ) );
						if ( DotProduct( los, vecMyVelocity ) > 0.8 )
						{
							bShouldModSpeed = true;
						} 
					}
					*/

					bShouldModSpeed = true;
				}
			}

			if ( !bShouldModSpeed )
			{
				m_hClosestNPC = NULL;
				m_flSpeedModTime = gpGlobals->curtime + cl_npc_speedmod_outtime.GetFloat();
				m_flExitSpeedMod = m_flSpeedMod;
				return;
			}
			else 
			{
				if ( m_flSpeedMod != pNPC->GetSpeedModifySpeed() )
				{
					float flDeltaTime = (m_flSpeedModTime - gpGlobals->curtime);
					m_flSpeedMod = RemapValClamped( flDeltaTime, cl_npc_speedmod_intime.GetFloat(), 0, cl_forwardspeed.GetFloat(), pNPC->GetSpeedModifySpeed() );
				}
			}
		}
	}

	if ( pCmd->forwardmove > 0.0f )
	{
		pCmd->forwardmove = clamp( pCmd->forwardmove, -m_flSpeedMod, m_flSpeedMod );
	}
	else
	{
		pCmd->forwardmove = clamp( pCmd->forwardmove, -m_flSpeedMod, m_flSpeedMod );
	}
	pCmd->sidemove = clamp( pCmd->sidemove, -m_flSpeedMod, m_flSpeedMod );
   
	//Msg( "fwd %f right %f\n", pCmd->forwardmove, pCmd->sidemove );
}

void C_BlackMesaPlayer::AvoidPlayers( CUserCmd *pCmd )
{
	// Don't test if the player is dead.
	if ( IsAlive() == false )
		return;

	C_Team *pTeam = ( C_Team * )GetTeam();
	if ( !pTeam )
		return;

	// Up vector.
	static Vector vecUp( 0.0f, 0.0f, 1.0f );

	Vector vecBMPlayerCenter = GetAbsOrigin();
	Vector vecBMPlayerMin = GetPlayerMins();
	Vector vecBMPlayerMax = GetPlayerMaxs();
	float flZHeight = vecBMPlayerMax.z - vecBMPlayerMin.z;
	vecBMPlayerCenter.z += 0.5f * flZHeight;
	VectorAdd( vecBMPlayerMin, vecBMPlayerCenter, vecBMPlayerMin );
	VectorAdd( vecBMPlayerMax, vecBMPlayerCenter, vecBMPlayerMax );

	// Find an intersecting player or object.
	C_BlackMesaPlayer *pIntersectPlayer = NULL;
	float flAvoidRadius = 0.0f;

	Vector vecAvoidCenter, vecAvoidMin, vecAvoidMax;
	for ( int i = 0; i < pTeam->GetNumPlayers(); ++i )
	{
		C_BlackMesaPlayer *pAvoidPlayer = static_cast< C_BlackMesaPlayer * >( pTeam->GetPlayer( i ) );
		if ( pAvoidPlayer == NULL )
			continue;
		// Is the avoid player me?
		if ( pAvoidPlayer == this )
			continue;

		// Check to see if the avoid player is dormant.
		if ( pAvoidPlayer->IsDormant() )
			continue;

		// Is the avoid player solid?
		if ( pAvoidPlayer->IsSolidFlagSet( FSOLID_NOT_SOLID ) )
			continue;

		Vector t1, t2;

		vecAvoidCenter = pAvoidPlayer->GetAbsOrigin();
		vecAvoidMin = pAvoidPlayer->GetPlayerMins();
		vecAvoidMax = pAvoidPlayer->GetPlayerMaxs();
		flZHeight = vecAvoidMax.z - vecAvoidMin.z;
		vecAvoidCenter.z += 0.5f * flZHeight;
		VectorAdd( vecAvoidMin, vecAvoidCenter, vecAvoidMin );
		VectorAdd( vecAvoidMax, vecAvoidCenter, vecAvoidMax );

		if ( IsBoxIntersectingBox( vecBMPlayerMin, vecBMPlayerMax, vecAvoidMin, vecAvoidMax ) )
		{
			// Need to avoid this player.
			if ( !pIntersectPlayer )
			{
				pIntersectPlayer = pAvoidPlayer;
				break;
			}
		}
	}

	// Anything to avoid?
	if ( !pIntersectPlayer )
	{
		return;
	}

	// Calculate the push strength and direction.
	Vector vecDelta;

	// Avoid a player - they have precedence.
	VectorSubtract( pIntersectPlayer->WorldSpaceCenter(), vecBMPlayerCenter, vecDelta );

	Vector vRad = pIntersectPlayer->WorldAlignMaxs() - pIntersectPlayer->WorldAlignMins();
	vRad.z = 0;

	flAvoidRadius = vRad.Length();

	float flPushStrength = RemapValClamped( vecDelta.Length(), flAvoidRadius, 0, 0, 256.0f ); //flPushScale;

	// Check to see if we have enough push strength to make a difference.
	if ( flPushStrength < 0.01f )
		return;

	Vector vecPush;
	if ( GetAbsVelocity().Length2DSqr() > 0.1f )
	{
		Vector vecVelocity = GetAbsVelocity();
		vecVelocity.z = 0.0f;
		CrossProduct( vecUp, vecVelocity, vecPush );
		VectorNormalize( vecPush );
	}
	else
	{
		// We are not moving, but we're still intersecting.
		QAngle angView = pCmd->viewangles;
		angView.x = 0.0f;
		AngleVectors( angView, NULL, &vecPush, NULL );
	}

	// Move away from the other player/object.
	Vector vecSeparationVelocity;
	if ( vecDelta.Dot( vecPush ) < 0 )
	{
		vecSeparationVelocity = vecPush * flPushStrength;
	}
	else
	{
		vecSeparationVelocity = vecPush * -flPushStrength;
	}

	// Don't allow the max push speed to be greater than the max player speed.
	float flMaxPlayerSpeed = MaxSpeed();
	float flCropFraction = 1.33333333f;

	if ( ( GetFlags() & FL_DUCKING ) && ( GetGroundEntity() != NULL ) )
	{
		flMaxPlayerSpeed *= flCropFraction;
	}

	float flMaxPlayerSpeedSqr = flMaxPlayerSpeed * flMaxPlayerSpeed;

	if ( vecSeparationVelocity.LengthSqr() > flMaxPlayerSpeedSqr )
	{
		vecSeparationVelocity.NormalizeInPlace();
		VectorScale( vecSeparationVelocity, flMaxPlayerSpeed, vecSeparationVelocity );
	}

	QAngle vAngles = pCmd->viewangles;
	vAngles.x = 0;
	Vector currentdir;
	Vector rightdir;

	AngleVectors( vAngles, &currentdir, &rightdir, NULL );

	Vector vDirection = vecSeparationVelocity;

	VectorNormalize( vDirection );

	// Don't push the player off a ledge.
	trace_t tr;
	CTraceFilterNoNPCsOrPlayer filter( NULL, COLLISION_GROUP_PLAYER_MOVEMENT );
	UTIL_TraceHull( GetAbsOrigin() + vDirection * 20.0f, GetAbsOrigin() + Vector( 0, 0, -m_Local.m_flStepSize ) + vDirection * 20.0f, GetPlayerMins(), GetPlayerMaxs(), MASK_PLAYERSOLID, &filter, &tr );
	if ( !tr.DidHit() )
		return;

	float fwd = currentdir.Dot( vDirection );
	float rt = rightdir.Dot( vDirection );

	float forward = fwd * flPushStrength;
	float side = rt * flPushStrength;

	pCmd->forwardmove	+= forward;
	pCmd->sidemove		+= side;

	// Clamp the move to within legal limits, preserving direction. This is a little
	// complicated because we have different limits for forward, back, and side

	float flForwardScale = 1.0f;
	if ( pCmd->forwardmove > fabs( cl_forwardspeed.GetFloat() ) )
	{
		flForwardScale = fabs( cl_forwardspeed.GetFloat() ) / pCmd->forwardmove;
	}
	else if ( pCmd->forwardmove < -fabs( cl_backspeed.GetFloat() ) )
	{
		flForwardScale = fabs( cl_backspeed.GetFloat() ) / fabs( pCmd->forwardmove );
	}

	float flSideScale = 1.0f;
	if ( fabs( pCmd->sidemove ) > fabs( cl_sidespeed.GetFloat() ) )
	{
		flSideScale = fabs( cl_sidespeed.GetFloat() ) / fabs( pCmd->sidemove );
	}

	float flScale = MIN( flForwardScale, flSideScale );
	pCmd->forwardmove *= flScale;
	pCmd->sidemove *= flScale;
}

int C_BlackMesaPlayer::Virtual_3b2120( void )
{
	return 0;
}

Vector C_BlackMesaPlayer::GetObserverCamOrigin( void )
{
	if ( !IsAlive() )
		return GetRagdollEyePosition();

	return GetRenderOrigin();
}

Vector C_BlackMesaPlayer::GetRagdollEyePosition( void )
{
	Vector vecOrigin = EyePosition();

	if ( m_nRenderFX == kRenderFxRagdoll )
	{
		if ( m_hRagdoll.Get() )
		{
			IRagdoll *pRagdoll = GetRepresentativeRagdoll();
			if ( pRagdoll )
			{
				vecOrigin = pRagdoll->GetRagdollOrigin();
				vecOrigin.z += VEC_DEAD_VIEWHEIGHT_SCALED( this ).z;
			}
		}
	}

	return vecOrigin;
}

// Turns to the killer in one second while backing away from the body at 48 units per second
void C_BlackMesaPlayer::CalcDeathCamView( Vector &eyeOrigin, QAngle &eyeAngles, float &fov )
{
	C_BaseEntity *pKiller = GetObserverTarget();
	C_BaseAnimating *pKillerAnimating = pKiller ? pKiller->GetBaseAnimating() : NULL;

	float interpolation = SimpleSpline( clamp( gpGlobals->curtime - m_flDeathTime, 0.0f, 1.0f ) );

	float flMinDistance = CHASE_CAM_DISTANCE_MIN;
	float flMaxDistance = CHASE_CAM_DISTANCE_MAX;
	if ( pKillerAnimating )
	{
		float flScale = pKillerAnimating->GetModelScale() * pKillerAnimating->GetModelScale();
		flMinDistance = flScale * CHASE_CAM_DISTANCE_MIN;
		flMaxDistance = flScale * CHASE_CAM_DISTANCE_MAX;
	}

	m_flObserverChaseDistance += gpGlobals->frametime*48.0f;
	m_flObserverChaseDistance = clamp( m_flObserverChaseDistance, flMinDistance, flMaxDistance );

	QAngle aForward = eyeAngles = EyeAngles();
	Vector origin = GetRagdollEyePosition();

	if ( pKiller && pKiller != this )
	{
		Vector vKiller = pKiller->EyePosition() - origin;
		QAngle aKiller; VectorAngles( vKiller, aKiller );
		InterpolateAngles( aForward, aKiller, eyeAngles, interpolation );
	}

	Vector vForward; AngleVectors( eyeAngles, &vForward );

	VectorNormalize( vForward );

	VectorMA( origin, -m_flObserverChaseDistance, vForward, eyeOrigin );

	trace_t trace; // clip against world
	C_BaseEntity::PushEnableAbsRecomputations( false ); // HACK don't recompute positions while doing RayTrace
	UTIL_TraceHull( origin, eyeOrigin, WALL_MIN, WALL_MAX, MASK_SOLID, this, COLLISION_GROUP_NONE, &trace );
	C_BaseEntity::PopEnableAbsRecomputations();

	if ( trace.fraction < 1.0 )
	{
		eyeOrigin = trace.endpos;
		m_flObserverChaseDistance = VectorLength( origin - eyeOrigin );
	}

	fov = GetFOV();
}

ShadowType_t C_BlackMesaPlayer::ShadowCastType( void )
{
	if ( !IsVisible() )
		return SHADOWS_NONE;

	if ( IsEffectActive( EF_NODRAW | EF_NOSHADOW ) )
		return SHADOWS_NONE;

	if ( m_nRenderFX == kRenderFxRagdoll )
		return SHADOWS_NONE;

	if ( !ShouldDrawThisPlayer() )
		return SHADOWS_NONE;

	// cl_blobbyshadows 1 = a plain round shadow straight below the player
	return cl_blobbyshadows.GetBool() ? SHADOWS_SIMPLE : SHADOWS_RENDER_TO_TEXTURE_DYNAMIC;
}

void C_BlackMesaPlayer::GetShadowRenderBounds( Vector &mins, Vector &maxs, ShadowType_t shadowType )
{
	if ( shadowType == SHADOWS_SIMPLE )
	{
		mins = CollisionProp()->OBBMins();
		maxs = CollisionProp()->OBBMaxs();
		return;
	}

	GetRenderBounds( mins, maxs );
}

bool C_BlackMesaPlayer::GetShadowCastDirection( Vector *pDirection, ShadowType_t shadowType ) const
{
	if ( shadowType == SHADOWS_SIMPLE )
	{
		pDirection->Init( 0.0f, 0.0f, -1.0f );
		return true;
	}

	return BaseClass::GetShadowCastDirection( pDirection, shadowType );
}

bool C_BlackMesaPlayer::ShouldDrawThisPlayer( void )
{
	return BaseClass::ShouldDrawThisPlayer();
}

// true would keep the mouse at normal speed while zoomed in (view.cpp)
bool C_BlackMesaPlayer::UnknownVirtual390( void )
{
	return false;
}

// Turns the view towards the auto-aim target. sk_autoaim_magnetism1 to 3 is the share of the angle per second.
void C_BlackMesaPlayer::UpdateAutoAimView( void )
{
	static ConVarRef sk_autoaim_magnetism1( "sk_autoaim_magnetism1" );
	static ConVarRef sk_autoaim_magnetism2( "sk_autoaim_magnetism2" );
	static ConVarRef sk_autoaim_magnetism3( "sk_autoaim_magnetism3" );
	static ConVarRef skill( "skill" );

	if ( !m_hAutoAimTarget.Get() || m_fOnTarget )
		return;

	float flMagnetism = 0.0f;
	switch ( skill.GetInt() )
	{
	case SKILL_MEDIUM:
		flMagnetism = sk_autoaim_magnetism2.GetFloat();
		break;
	case SKILL_HARD:
		flMagnetism = sk_autoaim_magnetism3.GetFloat();
		break;
	case SKILL_EASY:
		flMagnetism = sk_autoaim_magnetism1.GetFloat();
		break;
	}

	QAngle angTarget;
	QAngle angView;
	QAngle angEyes = EyeAngles();

	Vector vecDir = ( m_vecAutoAimPoint - EyePosition() ).Normalized();

	VectorAngles( vecDir, angTarget );

	InterpolateAngles( angEyes, angTarget, angView, flMagnetism * gpGlobals->frametime );

	Vector vecForward;
	AngleVectors( angView, &vecForward );

	engine->SetViewAngles( angView );
}

void C_BlackMesaPlayer::Simulate( void )
{
	//Frame updates
	if ( GetLocalOrObservedPlayer() == this )
	{
		//Update the flashlight
		Flashlight();

		// Update the player's fog data if necessary.
		UpdateFogController();
	}
	else
	{
		// update step sounds for all other players
		Vector vel;
		EstimateAbsVelocity( vel );
		UpdateStepSound( GetGroundSurface(), GetAbsOrigin(), vel );
	}

	C_BasePlayer::BaseClass::Simulate();
	if ( IsEffectActive( EF_NOINTERP ) || Teleported() )
	{
		ResetLatched();
	}

	QAngle vTempAngles = GetLocalAngles();
	vTempAngles[PITCH] = m_angEyeAngles[PITCH];
	SetLocalAngles( vTempAngles );

	// Zero out model pitch, blending takes care of all of it.
	SetLocalAnglesDim( X_INDEX, 0 );

	UpdateFlashlightEffects();
	UpdateAutoAimView();
}

void C_BlackMesaPlayer::ResetFlexWeights( CStudioHdr *pStudioHdr )
{
	if ( !pStudioHdr || pStudioHdr->numflexdesc() == 0 )
		return;

	for ( LocalFlexController_t i = LocalFlexController_t( 0 ); i < pStudioHdr->numflexcontrollers(); i++ )
	{
		SetFlexWeight( i, 0.0f );
	}

	m_iv_flexWeight.Reset();
}

static bool s_bFlexConVarsInitialized = false;
static ConVar *s_pFlexConVars[36];

ConVar *GetCharacterFlexConVar( int iFlex );

#ifdef _MSC_VER
static FORCEINLINE ConVar *GetCharacterFlexConVarInline( int iFlex )
{
	return GetCharacterFlexConVar( iFlex );
}
#else
static inline ConVar *GetCharacterFlexConVarInline( int iFlex )
{
	if ( (unsigned int)iFlex >= ARRAYSIZE( s_pFlexConVars ) )
		return NULL;

	if ( !s_bFlexConVarsInitialized )
	{
		s_pFlexConVars[0] = cvar->FindVar( "cl_flex_brow_h" );
		s_pFlexConVars[1] = cvar->FindVar( "cl_flex_cheek_depth" );
		s_pFlexConVars[2] = cvar->FindVar( "cl_flex_cheek_fat_max" );
		s_pFlexConVars[3] = cvar->FindVar( "cl_flex_cheek_fat_min" );
		s_pFlexConVars[4] = cvar->FindVar( "cl_flex_chin_butt" );
		s_pFlexConVars[5] = cvar->FindVar( "cl_flex_chin_width" );
		s_pFlexConVars[6] = cvar->FindVar( "cl_flex_chin_height" );
		s_pFlexConVars[7] = cvar->FindVar( "cl_flex_face_d_min" );
		s_pFlexConVars[8] = cvar->FindVar( "cl_flex_face_d_max" );
		s_pFlexConVars[9] = cvar->FindVar( "cl_flex_head_height" );
		s_pFlexConVars[10] = cvar->FindVar( "cl_flex_head_w_min" );
		s_pFlexConVars[11] = cvar->FindVar( "cl_flex_head_w_max" );
		s_pFlexConVars[12] = cvar->FindVar( "cl_flex_neck_size" );
		s_pFlexConVars[13] = cvar->FindVar( "cl_flex_ears_angle" );
		s_pFlexConVars[14] = cvar->FindVar( "cl_flex_ears_height" );
		s_pFlexConVars[15] = cvar->FindVar( "cl_flex_eyes_ang_min" );
		s_pFlexConVars[16] = cvar->FindVar( "cl_flex_eyes_ang_max" );
		s_pFlexConVars[17] = cvar->FindVar( "cl_flex_eyes_height" );
		s_pFlexConVars[18] = cvar->FindVar( "cl_flex_jaw_depth" );
		s_pFlexConVars[19] = cvar->FindVar( "cl_flex_lowlip_size" );
		s_pFlexConVars[20] = cvar->FindVar( "cl_flex_uplip_size" );
		s_pFlexConVars[21] = cvar->FindVar( "cl_flex_mouth_w_min" );
		s_pFlexConVars[22] = cvar->FindVar( "cl_flex_mouth_w_max" );
		s_pFlexConVars[23] = cvar->FindVar( "cl_flex_mouth_h_min" );
		s_pFlexConVars[24] = cvar->FindVar( "cl_flex_mouth_h_max" );
		s_pFlexConVars[25] = cvar->FindVar( "cl_flex_mouth_depth" );
		s_pFlexConVars[26] = cvar->FindVar( "cl_flex_nose_w_min" );
		s_pFlexConVars[27] = cvar->FindVar( "cl_flex_nose_w_max" );
		s_pFlexConVars[28] = cvar->FindVar( "cl_flex_nose_h_min" );
		s_pFlexConVars[29] = cvar->FindVar( "cl_flex_nose_h_max" );
		s_pFlexConVars[30] = cvar->FindVar( "cl_flex_nose_angle" );
		s_pFlexConVars[31] = cvar->FindVar( "cl_flex_nose_d_max" );
		s_pFlexConVars[32] = cvar->FindVar( "cl_flex_nost_height" );
		s_pFlexConVars[33] = cvar->FindVar( "cl_flex_nost_width" );
		s_pFlexConVars[34] = cvar->FindVar( "cl_flex_nose_tip" );
		s_pFlexConVars[35] = cvar->FindVar( "cl_flex_hairline_puff" );
		s_bFlexConVarsInitialized = true;
	}

	return s_pFlexConVars[iFlex];
}
#endif

ConVar *GetCharacterFlexConVar( int iFlex )
{
	if ( iFlex >= 0 && iFlex <= 35 )
	{
		if ( !s_bFlexConVarsInitialized )
		{
			s_pFlexConVars[0] = cvar->FindVar( "cl_flex_brow_h" );
			s_pFlexConVars[1] = cvar->FindVar( "cl_flex_cheek_depth" );
			s_pFlexConVars[2] = cvar->FindVar( "cl_flex_cheek_fat_max" );
			s_pFlexConVars[3] = cvar->FindVar( "cl_flex_cheek_fat_min" );
			s_pFlexConVars[4] = cvar->FindVar( "cl_flex_chin_butt" );
			s_pFlexConVars[5] = cvar->FindVar( "cl_flex_chin_width" );
			s_pFlexConVars[6] = cvar->FindVar( "cl_flex_chin_height" );
			s_pFlexConVars[7] = cvar->FindVar( "cl_flex_face_d_min" );
			s_pFlexConVars[8] = cvar->FindVar( "cl_flex_face_d_max" );
			s_pFlexConVars[9] = cvar->FindVar( "cl_flex_head_height" );
			s_pFlexConVars[10] = cvar->FindVar( "cl_flex_head_w_min" );
			s_pFlexConVars[11] = cvar->FindVar( "cl_flex_head_w_max" );
			s_pFlexConVars[12] = cvar->FindVar( "cl_flex_neck_size" );
			s_pFlexConVars[13] = cvar->FindVar( "cl_flex_ears_angle" );
			s_pFlexConVars[14] = cvar->FindVar( "cl_flex_ears_height" );
			s_pFlexConVars[15] = cvar->FindVar( "cl_flex_eyes_ang_min" );
			s_pFlexConVars[16] = cvar->FindVar( "cl_flex_eyes_ang_max" );
			s_pFlexConVars[17] = cvar->FindVar( "cl_flex_eyes_height" );
			s_pFlexConVars[18] = cvar->FindVar( "cl_flex_jaw_depth" );
			s_pFlexConVars[19] = cvar->FindVar( "cl_flex_lowlip_size" );
			s_pFlexConVars[20] = cvar->FindVar( "cl_flex_uplip_size" );
			s_pFlexConVars[21] = cvar->FindVar( "cl_flex_mouth_w_min" );
			s_pFlexConVars[22] = cvar->FindVar( "cl_flex_mouth_w_max" );
			s_pFlexConVars[23] = cvar->FindVar( "cl_flex_mouth_h_min" );
			s_pFlexConVars[24] = cvar->FindVar( "cl_flex_mouth_h_max" );
			s_pFlexConVars[25] = cvar->FindVar( "cl_flex_mouth_depth" );
			s_pFlexConVars[26] = cvar->FindVar( "cl_flex_nose_w_min" );
			s_pFlexConVars[27] = cvar->FindVar( "cl_flex_nose_w_max" );
			s_pFlexConVars[28] = cvar->FindVar( "cl_flex_nose_h_min" );
			s_pFlexConVars[29] = cvar->FindVar( "cl_flex_nose_h_max" );
			s_pFlexConVars[30] = cvar->FindVar( "cl_flex_nose_angle" );
			s_pFlexConVars[31] = cvar->FindVar( "cl_flex_nose_d_max" );
			s_pFlexConVars[32] = cvar->FindVar( "cl_flex_nost_height" );
			s_pFlexConVars[33] = cvar->FindVar( "cl_flex_nost_width" );
			s_pFlexConVars[34] = cvar->FindVar( "cl_flex_nose_tip" );
			s_pFlexConVars[35] = cvar->FindVar( "cl_flex_hairline_puff" );
			s_bFlexConVarsInitialized = true;
		}

		return s_pFlexConVars[iFlex];
	}

	return NULL;
}

inline int GetCharacterFlexIndex( const char *pszFlexName )
{
	static CUtlMap< const char *, int > s_FlexIndices;
	static bool s_bInitialized = false;

	if ( !s_bInitialized )
	{
		s_FlexIndices.SetLessFunc( DefLessFunc( const char * ) );
		s_FlexIndices.Insert( "brow_h", 0 );
		s_FlexIndices.Insert( "cheek_depth", 1 );
		s_FlexIndices.Insert( "cheek_fat_max", 2 );
		s_FlexIndices.Insert( "cheek_fat_min", 3 );
		s_FlexIndices.Insert( "chin_butt", 4 );
		s_FlexIndices.Insert( "chin_width", 5 );
		s_FlexIndices.Insert( "chin_height", 6 );
		s_FlexIndices.Insert( "face_d_min", 7 );
		s_FlexIndices.Insert( "face_d_max", 8 );
		s_FlexIndices.Insert( "head_height", 9 );
		s_FlexIndices.Insert( "head_w_min", 10 );
		s_FlexIndices.Insert( "head_w_max", 11 );
		s_FlexIndices.Insert( "neck_size", 12 );
		s_FlexIndices.Insert( "ears_angle", 13 );
		s_FlexIndices.Insert( "ears_height", 14 );
		s_FlexIndices.Insert( "eyes_ang_min", 15 );
		s_FlexIndices.Insert( "eyes_ang_max", 16 );
		s_FlexIndices.Insert( "eyes_height", 17 );
		s_FlexIndices.Insert( "jaw_depth", 18 );
		s_FlexIndices.Insert( "lowlip_size", 19 );
		s_FlexIndices.Insert( "uplip_size", 20 );
		s_FlexIndices.Insert( "mouth_w_min", 21 );
		s_FlexIndices.Insert( "mouth_w_max", 22 );
		s_FlexIndices.Insert( "mouth_h_min", 23 );
		s_FlexIndices.Insert( "mouth_h_max", 24 );
		s_FlexIndices.Insert( "mouth_depth", 25 );
		s_FlexIndices.Insert( "nose_w_min", 26 );
		s_FlexIndices.Insert( "nose_w_max", 27 );
		s_FlexIndices.Insert( "nose_h_min", 28 );
		s_FlexIndices.Insert( "nose_h_max", 29 );
		s_FlexIndices.Insert( "nose_angle", 30 );
		s_FlexIndices.Insert( "nose_d_max", 31 );
		s_FlexIndices.Insert( "nost_height", 32 );
		s_FlexIndices.Insert( "nost_width", 33 );
		s_FlexIndices.Insert( "nose_tip", 34 );
		s_FlexIndices.Insert( "hairline_puff", 35 );
		s_bInitialized = true;
	}

	unsigned short i = s_FlexIndices.Find( pszFlexName );
	if ( i != s_FlexIndices.InvalidIndex() )
		return s_FlexIndices[i];

	return -1;
}

static
#ifdef _MSC_VER
__declspec(noinline)
#endif
const char *GetCharacterFlexName( int iFlex )
{
	switch ( iFlex )
	{
	case 0: return "brow_h";
	case 1: return "cheek_depth";
	case 2: return "cheek_fat_max";
	case 3: return "cheek_fat_min";
	case 4: return "chin_butt";
	case 5: return "chin_width";
	case 6: return "chin_height";
	case 7: return "face_d_min";
	case 8: return "face_d_max";
	case 9: return "head_height";
	case 10: return "head_w_min";
	case 11: return "head_w_max";
	case 12: return "neck_size";
	case 13: return "ears_angle";
	case 14: return "ears_height";
	case 15: return "eyes_ang_min";
	case 16: return "eyes_ang_max";
	case 17: return "eyes_height";
	case 18: return "jaw_depth";
	case 19: return "lowlip_size";
	case 20: return "uplip_size";
	case 21: return "mouth_w_min";
	case 22: return "mouth_w_max";
	case 23: return "mouth_h_min";
	case 24: return "mouth_h_max";
	case 25: return "mouth_depth";
	case 26: return "nose_w_min";
	case 27: return "nose_w_max";
	case 28: return "nose_h_min";
	case 29: return "nose_h_max";
	case 30: return "nose_angle";
	case 31: return "nose_d_max";
	case 32: return "nost_height";
	case 33: return "nost_width";
	case 34: return "nose_tip";
	case 35: return "hairline_puff";
	}

	return "INVALID";
}

void C_BlackMesaPlayer::UpdateCharacterFlexes( bool bFindControllers )
{
	if ( bFindControllers )
	{
		for ( int i = 0; i < 36; i++ )
		{
			m_CharacterFlexControllers[i] = FindFlexController( GetCharacterFlexName( i ) );
		}
	}

	m_iv_flexWeight.Reset();

	for ( int i = 0; i < 36; i++ )
	{
		if ( IsLocalPlayer() )
		{
			ConVar *pConVar = GetCharacterFlexConVarInline( i );
			if ( pConVar )
			{
				SetFlexWeight( m_CharacterFlexControllers[i], pConVar->GetFloat() );
				continue;
			}
		}

		SetFlexWeight( m_CharacterFlexControllers[i], m_flCharacterFlexData[i] );
	}
}

static void CC_RandomizeCharacterFlexes( const CCommand &args )
{
	C_BlackMesaPlayer *pPlayer = ToBlackMesaPlayer( C_BasePlayer::GetLocalPlayer() );
	if ( !pPlayer )
		return;

	for ( int i = 0; i < 36; i++ )
	{
#ifdef _MSC_VER
		IConVar *pConVar = GetCharacterFlexConVar( i );
#else
		IConVar *pConVar = GetCharacterFlexConVarInline( i );
#endif
		if ( pConVar )
		{
			float flValue = RandomFloat( 0.0f, 1.0f );
			pConVar->SetValue( flValue );
		}
	}

#ifdef _MSC_VER
	pPlayer->UpdateCharacterFlexes( false );
#else
	pPlayer->m_iv_flexWeight.Reset();
	for ( int i = 0; i < 36; i++ )
	{
		if ( pPlayer->IsLocalPlayer() )
		{
			ConVar *pConVar = GetCharacterFlexConVar( i );
			if ( pConVar )
			{
				pPlayer->SetFlexWeight( pPlayer->m_CharacterFlexControllers[i], pConVar->GetFloat() );
				continue;
			}
		}

		pPlayer->SetFlexWeight( pPlayer->m_CharacterFlexControllers[i], pPlayer->m_flCharacterFlexData[i] );
	}
#endif
}

//-----------------------------------------------------------------------------
// Client-side obstacle avoidance
//-----------------------------------------------------------------------------
void C_BlackMesaPlayer::PerformClientSideObstacleAvoidance( CUserCmd *pCmd )
{
	// Don't avoid if noclipping or in movetype none
	switch ( GetMoveType() )
	{
	case MOVETYPE_NOCLIP:
	case MOVETYPE_NONE:
	case MOVETYPE_OBSERVER:
		return;
	default:
		break;
	}

	// Try to steer away from any objects/players we might interpenetrate
	Vector size = WorldAlignSize();

	float radius = 0.7f * sqrt( size.x * size.x + size.y * size.y );
	float curspeed = GetLocalVelocity().Length2D();

	//int slot = 1;
	//engine->Con_NPrintf( slot++, "speed %f\n", curspeed );
	//engine->Con_NPrintf( slot++, "radius %f\n", radius );

	// If running, use a larger radius
	float factor = 1.0f;

	if ( curspeed > 150.0f )
	{
		curspeed = MIN( 2048.0f, curspeed );
		factor = ( 1.0f + ( curspeed - 150.0f ) / 150.0f );

		//engine->Con_NPrintf( slot++, "scaleup (%f) to radius %f\n", factor, radius * factor );

		radius = radius * factor;
	}

	Vector currentdir;
	Vector rightdir;

	QAngle vAngles = pCmd->viewangles;
	vAngles.x = 0;

	AngleVectors( vAngles, &currentdir, &rightdir, NULL );
		
	bool istryingtomove = false;
	bool ismovingforward = false;
	if ( fabs( pCmd->forwardmove ) > 0.0f || 
		fabs( pCmd->sidemove ) > 0.0f )
	{
		istryingtomove = true;
		if ( pCmd->forwardmove > 1.0f )
		{
			ismovingforward = true;
		}
	}

	if ( istryingtomove == true )
		 radius *= 1.3f;

	CPlayerAndObjectEnumerator avoid( radius );
	partition->EnumerateElementsInSphere( PARTITION_CLIENT_SOLID_EDICTS, GetAbsOrigin(), radius, false, &avoid );

	// Okay, decide how to avoid if there's anything close by
	int c = avoid.GetObjectCount();
	if ( c <= 0 )
		return;

	//engine->Con_NPrintf( slot++, "moving %s forward %s\n", istryingtomove ? "true" : "false", ismovingforward ? "true" : "false"  );

	float adjustforwardmove = 0.0f;
	float adjustsidemove	= 0.0f;

	for ( int i = 0; i < c; i++ )
	{
		C_AI_BaseNPC *obj = static_cast< C_AI_BaseNPC *>( avoid.GetObject( i ) );

		if ( !obj || !obj->IsNPC() )
			continue;

		Vector vecToObject = obj->GetAbsOrigin() - GetAbsOrigin();

		float flDist = vecToObject.Length2D();
		
		// Figure out a 2D radius for the object
		Vector vecWorldMins, vecWorldMaxs;
		obj->CollisionProp()->WorldSpaceAABB( &vecWorldMins, &vecWorldMaxs );
		Vector objSize = vecWorldMaxs - vecWorldMins;

		float objectradius = 0.5f * sqrt( objSize.x * objSize.x + objSize.y * objSize.y );

		//Don't run this code if the NPC is not moving UNLESS we are in stuck inside of them.
		if ( !obj->IsMoving() && flDist > objectradius )
			  continue;

		if ( flDist > objectradius && obj->IsEffectActive( EF_NODRAW ) )
		{
			obj->RemoveEffects( EF_NODRAW );
		}

		Vector vecNPCVelocity;
		obj->EstimateAbsVelocity( vecNPCVelocity );
		float flNPCSpeed = VectorNormalize( vecNPCVelocity );

		Vector vPlayerVel = GetAbsVelocity();
		VectorNormalize( vPlayerVel );

		float flHit1, flHit2;
		Vector vRayDir = vecToObject;
		VectorNormalize( vRayDir );

		float flVelProduct = DotProduct( vecNPCVelocity, vPlayerVel );
		float flDirProduct = DotProduct( vRayDir, vPlayerVel );

		if ( !IntersectInfiniteRayWithSphere(
				GetAbsOrigin(),
				vRayDir,
				obj->GetAbsOrigin(),
				radius,
				&flHit1,
				&flHit2 ) )
			continue;

        Vector dirToObject = -vecToObject;
		VectorNormalize( dirToObject );

		float fwd = 0;
		float rt = 0;

		float sidescale = 2.0f;
		float forwardscale = 1.0f;
		bool foundResult = false;

		Vector vMoveDir = vecNPCVelocity;
		if ( flNPCSpeed > 0.001f )
		{
			// This NPC is moving. First try deflecting the player left or right relative to the NPC's velocity.
			// Start with whatever side they're on relative to the NPC's velocity.
			Vector vecNPCTrajectoryRight;
			vecNPCTrajectoryRight = CrossProduct( vecNPCVelocity, Vector( 0, 0, 1 ) );
			int iDirection = ( vecNPCTrajectoryRight.Dot( dirToObject ) > 0 ) ? 1 : -1;
			for ( int nTries = 0; nTries < 2; nTries++ )
			{
				Vector vecTryMove = vecNPCTrajectoryRight * iDirection;
				VectorNormalize( vecTryMove );
				
				Vector vTestPosition = GetAbsOrigin() + vecTryMove * radius * 2;

				if ( TestMove( vTestPosition, size.z * 2, radius * 2, obj->GetAbsOrigin(), vMoveDir ) )
				{
					fwd = currentdir.Dot( vecTryMove );
					rt = rightdir.Dot( vecTryMove );
					
					//Msg( "PUSH DEFLECT fwd=%f, rt=%f\n", fwd, rt );
					
					foundResult = true;
					break;
				}
				else
				{
					// Try the other direction.
					iDirection *= -1;
				}
			}
		}
		else
		{
			// the object isn't moving, so try moving opposite the way it's facing
			Vector vecNPCForward;
			obj->GetVectors( &vecNPCForward, NULL, NULL );
			
			Vector vTestPosition = GetAbsOrigin() - vecNPCForward * radius * 2;
			if ( TestMove( vTestPosition, size.z * 2, radius * 2, obj->GetAbsOrigin(), vMoveDir ) )
			{
				fwd = currentdir.Dot( -vecNPCForward );
				rt = rightdir.Dot( -vecNPCForward );

				if ( flDist < objectradius )
				{
					obj->AddEffects( EF_NODRAW );
				}

				//Msg( "PUSH AWAY FACE fwd=%f, rt=%f\n", fwd, rt );

				foundResult = true;
			}
		}

		if ( !foundResult )
		{
			// test if we can move in the direction the object is moving
			Vector vTestPosition = GetAbsOrigin() + vMoveDir * radius * 2;
			if ( TestMove( vTestPosition, size.z * 2, radius * 2, obj->GetAbsOrigin(), vMoveDir ) )
			{
				fwd = currentdir.Dot( vMoveDir );
				rt = rightdir.Dot( vMoveDir );

				if ( flDist < objectradius )
				{
					obj->AddEffects( EF_NODRAW );
				}

				//Msg( "PUSH ALONG fwd=%f, rt=%f\n", fwd, rt );

				foundResult = true;
			}
			else
			{
				// try moving directly away from the object
				Vector vTestPosition = GetAbsOrigin() - dirToObject * radius * 2;
				if ( TestMove( vTestPosition, size.z * 2, radius * 2, obj->GetAbsOrigin(), vMoveDir ) )
				{
					fwd = currentdir.Dot( -dirToObject );
					rt = rightdir.Dot( -dirToObject );
					foundResult = true;

					//Msg( "PUSH AWAY fwd=%f, rt=%f\n", fwd, rt );
				}
			}
		}

		if ( !foundResult )
		{
			// test if we can move through the object
			Vector vTestPosition = GetAbsOrigin() - vMoveDir * radius * 2;
			fwd = currentdir.Dot( -vMoveDir );
			rt = rightdir.Dot( -vMoveDir );

			if ( flDist < objectradius )
			{
				obj->AddEffects( EF_NODRAW );
			}

			//Msg( "PUSH THROUGH fwd=%f, rt=%f\n", fwd, rt );

			foundResult = true;
		}

		// If running, then do a lot more sideways veer since we're not going to do anything to
		//  forward velocity
		if ( istryingtomove )
		{
			sidescale = 6.0f;
		}

		if ( flVelProduct > 0.0f && flDirProduct > 0.0f )
		{
			sidescale = 0.1f;
		}

		float force = 1.0f;
		float forward = forwardscale * fwd * force * AVOID_SPEED;
		float side = sidescale * rt * force * AVOID_SPEED;

		adjustforwardmove	+= forward;
		adjustsidemove		+= side;
	}

	pCmd->forwardmove	+= adjustforwardmove;
	pCmd->sidemove		+= adjustsidemove;
	
	// Clamp the move to within legal limits, preserving direction. This is a little
	// complicated because we have different limits for forward, back, and side

	//Msg( "PRECLAMP: forwardmove=%f, sidemove=%f\n", pCmd->forwardmove, pCmd->sidemove );

	float flForwardScale = 1.0f;
	if ( pCmd->forwardmove > fabs( cl_forwardspeed.GetFloat() ) )
	{
		flForwardScale = fabs( cl_forwardspeed.GetFloat() ) / pCmd->forwardmove;
	}
	else if ( pCmd->forwardmove < -fabs( cl_backspeed.GetFloat() ) )
	{
		flForwardScale = fabs( cl_backspeed.GetFloat() ) / fabs( pCmd->forwardmove );
	}
	
	float flSideScale = 1.0f;
	if ( fabs( pCmd->sidemove ) > fabs( cl_sidespeed.GetFloat() ) )
	{
		flSideScale = fabs( cl_sidespeed.GetFloat() ) / fabs( pCmd->sidemove );
	}
	
	float flScale = MIN( flForwardScale, flSideScale );
	pCmd->forwardmove *= flScale;
	pCmd->sidemove *= flScale;

	//Msg( "POSTCLAMP: forwardmove=%f, sidemove=%f\n", pCmd->forwardmove, pCmd->sidemove );
}

void C_BlackMesaPlayer::SetupWeights( const matrix3x4_t *pBoneToWorld, int nFlexWeightCount, float *pFlexWeights, float *pFlexDelayedWeights )
{
	BaseClass::SetupWeights( pBoneToWorld, nFlexWeightCount, pFlexWeights, pFlexDelayedWeights );
}

CStudioHdr *C_BlackMesaPlayer::OnNewModel( void )
{
	CStudioHdr *hdr = BaseClass::OnNewModel();

	ClearSceneEvents( NULL, false );
	ResetFlexWeights( hdr );

	if ( m_PlayerAnimState )
	{
		m_PlayerAnimState->OnNewModel();
	}

	if ( hdr )
	{
		InitPhonemeMappings();
		UpdateCharacterFlexes( true );
		InitBoneControllers();
	}

	return hdr;
}

void C_BlackMesaPlayer::OnPreDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnPreDataChanged( updateType );

	m_iOldTeam = m_iTeamNum;
	m_iOldHealth = m_iHealth;
	m_iOldSpawnCounter = m_iSpawnCounter;
}

void C_BlackMesaPlayer::OnDataChanged( DataUpdateType_t updateType )
{
	SetNetworkAngles( GetLocalAngles() );

	BaseClass::OnDataChanged( updateType );

	// Make sure we're thinking
	if ( updateType == DATA_UPDATE_CREATED )
	{
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}

	if ( m_iTeamNum != m_iOldTeam )
	{
		gHUD.ResetHUD();

		if ( IsLocalPlayer() && g_pGameRules && g_pGameRules->IsTeamplay() )
		{
			if ( !BlackMesaKillStreaksSystem()->LoadTeamVoicePack( m_iTeamNum ) )
			{
				Warning( "Failed to load killstreak pack for team %d\n", m_iTeamNum );
				BlackMesaKillStreaksSystem()->LoadVoicePack( bm_killstreaks_voice_pack_file.GetString() );
			}
		}
	}

	// Healing to full health removes the blood and bullet marks from the player model
	if ( m_iHealth > m_iOldHealth && m_iHealth >= GetMaxHealth() )
	{
		RemoveAllDecals();
	}

	if ( m_iOldSpawnCounter != m_iSpawnCounter )
	{
		ClientPlayerRespawn();
	}
}

void C_BlackMesaPlayer::AddEntity( void )
{
	if ( IsLocalPlayer() )
	{
		UpdateUnderwaterEffect();
	}

	BaseClass::AddEntity();
}

void C_BlackMesaPlayer::Spawn( void )
{
	BaseClass::Spawn();

	if ( g_pGameRules && g_pGameRules->IsMultiplayer() && engine->GetLocalPlayer() == index )
	{
		ApplyCharacterPreset();
	}
}

void C_BlackMesaPlayer::ApplyCharacterPreset( void )
{
	CCharacterFile *pCharacterFile = CCharacterFile::LoadCharacterFile();

	CCharacter character = pCharacterFile->GetCharacterByName( cl_charactername.GetString() );
	cl_charactertype.SetValue( character.GetType() );
	cl_characterskin.SetValue( character.GetSkin() );

	CStudioHdr *pStudioHdr = GetModelPtr();
	if ( pStudioHdr )
	{
		for ( LocalFlexController_t i = LocalFlexController_t( 0 ); i < pStudioHdr->numflexcontrollers(); i++ )
		{
			const char *pszName = pStudioHdr->pFlexcontroller( i )->pszName();
			float flValue = character.GetFlexControl( i );
			int iFlex = GetCharacterFlexIndex( pszName );
			ConVar *pConVar = GetCharacterFlexConVarInline( iFlex );
			if ( pConVar )
			{
				if ( fabs( flValue - pConVar->GetFloat() ) >= 0.01f )
				{
					pConVar->SetValue( flValue );
				}
			}
		}
	}

	for ( int i = 0; i < CCharacter::CHARACTER_COLOR_COUNT; i++ )
	{
		Color color = character.GetColor( (CCharacter::ECharacterColor)i );

		char szColor[16];
		V_snprintf( szColor, sizeof( szColor ), "%d %d %d %d", color.r(), color.g(), color.b(), color.a() );
		szColor[sizeof( szColor ) - 1] = '\0';
		s_pCharacterColorConVars[i]->SetValue( szColor );
	}

	pCharacterFile->DeleteThis();
}

void C_BlackMesaPlayer::ClientPlayerRespawn( void )
{
	if ( IsLocalPlayer() )
	{
		ResetToneMapping( 1.0f );
		KeyUp( &in_ducktoggle, NULL );

		if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
		{
			ApplyCharacterPreset();
		}

		StopSound( "item_spawnplayer.pick" );
	}

	UpdateVisibility();
	DestroyBoneAttachments();
	UpdateCharacterFlexes( false );
}

// Called when the local player's entity arrives (c_baseplayer.cpp)
void C_BlackMesaPlayer::UnknownVirtual318( void )
{
	ApplyCharacterPreset();
	view->SetScreenOverlayMaterial( NULL );
	SetNetworkOrigin( m_vecReceivedOrigin );
}

void C_BlackMesaPlayer::PreThink( void )
{
	BaseClass::PreThink();

	if ( m_lifeState < LIFE_DYING )
	{
		SimulateSprint();
		SimulateRecoil();
	}
}

const QAngle &C_BlackMesaPlayer::EyeAngles( void )
{
	if ( IsLocalPlayer( this ) && !g_nKillCamMode )
	{
		return BaseClass::EyeAngles();
	}
	else
	{
		return m_angEyeAngles;
	}
}

float C_BlackMesaPlayer::GetFOV( void )
{
	//Find our FOV with offset zoom value
	float flFOVOffset = BaseClass::GetFOV();

	// Clamp FOV in MP
	int min_fov = ( gpGlobals->maxClients == 1 ) ? 5 : GetMinFOV();

	// Don't let it go too low
	flFOVOffset = MAX( min_fov, flFOVOffset );

	return flFOVOffset;
}

bool C_BlackMesaPlayer::CreateMove( float flInputSampleTime, CUserCmd *pCmd )
{
	bool bResult = BaseClass::CreateMove( flInputSampleTime, pCmd );

	if ( !IsInAVehicle() )
	{
		PerformClientSideObstacleAvoidance( pCmd );
		PerformClientSideNPCSpeedModifiers( pCmd );

		if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
		{
			AvoidPlayers( pCmd );
		}
	}

	return bResult;
}

void C_BlackMesaPlayer::CalcInEyeCamView( Vector &eyeOrigin, QAngle &eyeAngles, float &fov )
{
	EyeAngles();
	BaseClass::CalcInEyeCamView( eyeOrigin, eyeAngles, fov );
}

void C_BlackMesaPlayer::GetRenderBounds( Vector &theMins, Vector &theMaxs )
{
	C_BaseAnimating::GetRenderBounds( theMins, theMaxs );
}

int C_BlackMesaPlayer::DrawModel( int flags )
{
	if ( m_nRenderFX == kRenderFxRagdoll )
		return 0;

	return BaseClass::DrawModel( flags );
}

void C_BlackMesaPlayer::BuildTransformations( CStudioHdr *pStudioHdr, Vector *pos, Quaternion q[], const matrix3x4_t &cameraTransform, int boneMask, CBoneBitList &boneComputed )
{
	BaseClass::BuildTransformations( pStudioHdr, pos, q, cameraTransform, boneMask, boneComputed );

	if ( !GetGroundEntity() )
	{
		Vector vecHullSize, vecDuckHullSize;
		vecHullSize = VEC_HULL_MAX_SCALED( this ) - VEC_HULL_MIN_SCALED( this );
		vecDuckHullSize = VEC_DUCK_HULL_MAX_SCALED( this ) - VEC_DUCK_HULL_MIN_SCALED( this );
		Vector vecSizeDelta = vecHullSize - vecDuckHullSize;

		if ( GetFlags() & FL_DUCKING )
		{
			if ( !m_bDuckJumping )
			{
				m_flDuckJumpStartTime = gpGlobals->curtime;
			}

			// Crouching in the air moves the feet up, so slide the model there over 0.15 seconds instead of jumping
			m_bDuckJumping = true;
			m_flDuckJumpTime = gpGlobals->curtime;
			m_flDuckJumpFraction = 1.0f - MIN( 0.15f, gpGlobals->curtime - m_flDuckJumpStartTime ) / 0.15f;
		}
		else if ( m_bDuckJumping )
		{
			m_flDuckJumpFraction = -( 1.0f - MIN( 0.15f, gpGlobals->curtime - m_flDuckJumpTime ) / 0.15f );
			if ( m_flDuckJumpFraction == 0.0f )
			{
				m_bDuckJumping = false;
			}
		}

		if ( m_bDuckJumping && m_flDuckJumpFraction != 0.0f )
		{
			vecSizeDelta *= m_flDuckJumpFraction;
			for ( int i = 0; i < pStudioHdr->numbones(); i++ )
			{
				if ( !( pStudioHdr->boneFlags( i ) & boneMask ) )
					continue;

				matrix3x4_t &bone = GetBoneForWrite( i );
				Vector vecBonePos;
				MatrixGetColumn( bone, 3, vecBonePos );
				MatrixSetColumn( vecBonePos - vecSizeDelta, 3, bone );
			}
		}
	}
	else if ( m_bDuckJumping )
	{
		m_bDuckJumping = false;
	}

	m_BoneAccessor.SetWritableBones( BONE_USED_BY_ANYTHING );
}
