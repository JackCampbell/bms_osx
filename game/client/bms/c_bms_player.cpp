//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the Black Mesa player.
//
//=============================================================================//

#include "cbase.h"
#include "c_bms_player.h"
#include "in_main.h"
#include "input.h"
#include "view_scene.h"
#include "icvar.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose: The local player, or the player it is spectating in first person.
//-----------------------------------------------------------------------------
C_BasePlayer *GetLocalOrObservedPlayer( void )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer || pPlayer->GetObserverMode() != OBS_MODE_IN_EYE )
		return pPlayer;

	C_BaseEntity *pTarget = pPlayer->GetObserverTarget();
	if ( !pTarget || !pTarget->IsPlayer() )
		return pPlayer;

	return ToBasePlayer( pTarget );
}

//-----------------------------------------------------------------------------
// Purpose: The local player, or the player it is spectating in first person or chase mode.
//-----------------------------------------------------------------------------
C_BasePlayer *GetLocalOrObservedOrChasedPlayer( void )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer && ( pPlayer->GetObserverMode() == OBS_MODE_IN_EYE || pPlayer->GetObserverMode() == OBS_MODE_CHASE ) )
	{
		C_BaseEntity *pTarget = pPlayer->GetObserverTarget();
		if ( pTarget && pTarget->IsPlayer() )
			return ToBasePlayer( pTarget );
	}

	return pPlayer;
}

bool IsLocalPlayerEntity( const C_BaseEntity *pEntity )
{
	return pEntity == C_BasePlayer::GetLocalPlayer();
}

bool IsLocalOrObservedPlayer( const C_BaseEntity *pEntity )
{
	return pEntity == GetLocalOrObservedPlayer();
}

bool C_BlackMesaPlayer::IsZooming( void )
{
	return m_bZooming;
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

void C_BlackMesaPlayer::Function_3b52c0( void )
{
}

static ConVar *GetCharacterFlexConVar( int iFlex )
{
	static bool s_bInitialized = false;
	static ConVar *s_pFlexConVars[36];

	if ( !s_bInitialized )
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
		s_bInitialized = true;
	}

	return s_pFlexConVars[iFlex];
}

void C_BlackMesaPlayer::ClientPlayerRespawn( void )
{
	if ( IsLocalPlayer() )
	{
		ResetToneMapping( 1.0f );
		KeyUp( &in_ducktoggle, NULL );

		if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
		{
			Function_3b52c0();
		}

		StopSound( "item_spawnplayer.pick" );
	}

	UpdateVisibility();
	DestroyBoneAttachments();
	m_iv_flexWeight.Reset();

	for ( int i = 0; i < 36; i++ )
	{
		float flWeight;
		ConVar *pConVar;
		if ( IsLocalPlayer() && ( pConVar = GetCharacterFlexConVar( i ) ) != NULL )
		{
			flWeight = pConVar->GetFloat();
		}
		else
		{
			flWeight = m_flCharacterFlexData[i];
		}

		SetFlexWeight( m_CharacterFlexControllers[i], flWeight );
	}
}

Vector C_BlackMesaPlayer::GetRagdollEyePosition( void )
{
	Vector vecOrigin = EyePosition();

	if ( m_nRenderFX == kRenderFxRagdoll && m_hRagdoll.Get() )
	{
		IRagdoll *pRagdoll = GetRepresentativeRagdoll();
		if ( pRagdoll )
		{
			vecOrigin = pRagdoll->GetRagdollOrigin();
			vecOrigin.z += VEC_DEAD_VIEWHEIGHT_SCALED( this ).z;
		}
	}

	return vecOrigin;
}

int C_BlackMesaPlayer::Virtual_3b2120( void )
{
	return 0;
}

void C_BlackMesaPlayer::Virtual_3b0150( void )
{
}

bool C_BlackMesaPlayer::ShouldDrawThisPlayer( void )
{
	return BaseClass::ShouldDrawThisPlayer();
}
