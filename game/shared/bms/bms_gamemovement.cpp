//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: The parts of player movement that Black Mesa changes: jumping, the long jump, crouch speed, view
//			punch, and landing and water sounds. Runs on both the client and the server.
//
//			Long jump: with the module, press jump again in the air soon after a normal jump. It adds speed in
//			the direction of travel and costs "mana", which fills up again by itself.
//
//=============================================================================//

#include "cbase.h"
#include "bms_gamemovement.h"
#include "bm_playeranimstate.h"
#include "in_buttons.h"
#include "movevars_shared.h"
#include "engine/IEngineSound.h"
#ifdef CLIENT_DLL
#include "prediction.h"
#define CRecipientFilter C_RecipientFilter
#endif
#line 13

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define PFLAG_ONBARNACLE	( 1<<6 )
extern bool g_bMovementOptimizations;

// Heights in units: 34 both standing and crouched (skill.cfg)
ConVar sv_jump_height( "sv_jump_height", "45", FCVAR_REPLICATED );
ConVar sv_jump_height_crouch( "sv_jump_height_crouch", "45", FCVAR_REPLICATED );
// Nothing reads this one
ConVar sv_long_jump_min_horizontal_speed_required( "sv_long_jump_min_horizontal_speed_required", "50", FCVAR_REPLICATED );
ConVar sv_long_jump_vertical_speed_threshold( "sv_long_jump_vertical_speed_threshold", "1", FCVAR_REPLICATED );
// Speed added: 460. Time allowed after the first jump: 800 ms. (skill.cfg)
ConVar sv_long_jump_horizontal_speed( "sv_long_jump_horizontal_speed", "100", FCVAR_REPLICATED );
ConVar sv_long_jump_timeperiod( "sv_long_jump_timeperiod", "400", FCVAR_REPLICATED, " Long Jump timeperiod in ms" );
// Out of 100 mana, which refills at 10 per second: three jumps in a row, then one every 3 seconds
ConVar sv_long_jump_manacost( "sv_long_jump_manacost", "30", FCVAR_REPLICATED, " Long Jump mana cost" );
ConVar sv_double_jump_manacost( "sv_double_jump_manacost", "0", FCVAR_REPLICATED, " Double Jump mana cost" );
ConVar sv_long_jump_charge_rate( "sv_long_jump_charge_rate", "10", FCVAR_REPLICATED, " sv_long_jump_charge_rate" );
ConVar sv_long_jump_height( "sv_long_jump_height", "10", FCVAR_REPLICATED );
// Above 0: holding jump this many seconds also triggers the long jump
ConVar sv_long_jump_hold( "sv_long_jump_hold", "0", FCVAR_REPLICATED );
ConVar debug_viewpunch_damping( "sv_viewpunch_damping", "9", FCVAR_REPLICATED );
ConVar debug_viewpunch_spring_constant( "sv_viewpunch_spring_constant", "65", FCVAR_REPLICATED );
ConVar bm_avoidteammates( "bm_avoidteammates", "1", FCVAR_REPLICATED|FCVAR_CHEAT, "Controls how teammates interact when colliding.\n  0: Teammates block each other\n  1: Teammates pass through each other, but push each other away (default)" );
ConVar sv_jump_long_enabled( "sv_jump_long_enabled", "1", FCVAR_REPLICATED );
ConVar sv_jump_double_enabled( "sv_jump_double_enabled", "1", FCVAR_REPLICATED );
// 1 = long jump as often as you like, in the direction you look
ConVar dev_I_believe_I_can_FLY( "dev_I_believe_I_can_FLY", "0", FCVAR_REPLICATED|FCVAR_CHEAT );
// From here on only for the double jump and air boost, which nothing calls. To bring one back, call
// DidDoubleJump or DidAirBoostJump from CheckJumpButton.
ConVar sv_jump_height_double( "sv_jump_height_double", "20", FCVAR_REPLICATED );
ConVar sv_airboost_height( "sv_airboost_height", "21", FCVAR_REPLICATED );
ConVar sv_airboost_jump_forward_speed( "sv_airboost_jump_forward_speed", "360", FCVAR_REPLICATED );
ConVar sv_airboost_jump_original_speed_mod( "sv_airboost_jump_original_speed_mod", "0.25", FCVAR_REPLICATED );
ConVar sv_air_jump_delay( "sv_air_jump_delay", "0.2", FCVAR_REPLICATED );

extern ConVar sv_rollspeed;
extern ConVar sv_speed_crouch_crop;

static CBlackMesaGameMovement g_GameMovement;
IGameMovement *g_pGameMovement = ( IGameMovement * )&g_GameMovement;

EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CGameMovement, IGameMovement, INTERFACENAME_GAMEMOVEMENT, g_GameMovement );

CBlackMesaGameMovement::~CBlackMesaGameMovement()
{
}

void CBlackMesaGameMovement::CheckParameters( void )
{
	QAngle	v_angle;

	if ( player->GetMoveType() != MOVETYPE_ISOMETRIC &&
		 player->GetMoveType() != MOVETYPE_NOCLIP &&
		 player->GetMoveType() != MOVETYPE_OBSERVER )
	{
		float spd;
		float maxspeed;

		spd = ( mv->m_flForwardMove * mv->m_flForwardMove ) +
			  ( mv->m_flSideMove * mv->m_flSideMove ) +
			  ( mv->m_flUpMove * mv->m_flUpMove );

		maxspeed = mv->m_flClientMaxSpeed;
		if ( maxspeed != 0.0 )
		{
			mv->m_flMaxSpeed = MIN( maxspeed, mv->m_flMaxSpeed );
		}

		float flSpeedFactor = 1.0f;
		if ( player->m_pSurfaceData )
		{
			flSpeedFactor = player->m_pSurfaceData->game.maxSpeedFactor;
		}

		float flConstraintSpeedFactor = ComputeConstraintSpeedFactor();
		if ( flConstraintSpeedFactor < flSpeedFactor )
			flSpeedFactor = flConstraintSpeedFactor;

		mv->m_flMaxSpeed *= flSpeedFactor;

		if ( g_bMovementOptimizations )
		{
			if ( ( spd != 0.0 ) && ( spd > mv->m_flMaxSpeed * mv->m_flMaxSpeed ) )
			{
				float fRatio = mv->m_flMaxSpeed / sqrt( spd );
#ifdef CLIENT_DLL
				mv->m_flForwardMove = fRatio * mv->m_flForwardMove;
#else
				mv->m_flForwardMove *= fRatio;
#endif
				mv->m_flSideMove    *= fRatio;
				mv->m_flUpMove      *= fRatio;
			}
		}
		else
		{
			spd = sqrt( spd );
			if ( ( spd != 0.0 ) && ( spd > mv->m_flMaxSpeed ) )
			{
				float fRatio = mv->m_flMaxSpeed / spd;
				mv->m_flForwardMove *= fRatio;
				mv->m_flSideMove    *= fRatio;
				mv->m_flUpMove      *= fRatio;
			}
		}
	}

	if ( player->GetFlags() & FL_FROZEN ||
		 player->GetFlags() & FL_ONTRAIN ||
#ifndef CLIENT_DLL
#line 113
		 player->HasPhysicsFlag( PFLAG_ONBARNACLE ) ||
#endif
#line 114
		 IsDead() )
	{
		mv->m_flForwardMove = 0;
		mv->m_flSideMove    = 0;
		mv->m_flUpMove      = 0;
	}

	DecayPunchAngle();

	if ( !IsDead() )
	{
		v_angle = mv->m_vecAngles;
#ifdef CLIENT_DLL
		v_angle += player->m_Local.m_vecPunchAngle.Get();
#else
		VectorAdd( v_angle, player->m_Local.m_vecPunchAngle, v_angle );
#endif
		v_angle += m_pBlackMesaPlayer->m_recoilPunchAngles;

		if ( player->GetMoveType() != MOVETYPE_ISOMETRIC &&
			 player->GetMoveType() != MOVETYPE_NOCLIP )
		{
			float flRollAngle = m_pBlackMesaPlayer->m_flViewRoll;
			float flRollSpeed = sv_rollspeed.GetFloat();
			mv->m_vecAngles[ROLL] = CalcRoll( v_angle, mv->m_vecVelocity, flRollAngle, flRollSpeed );
		}
		else
		{
			mv->m_vecAngles[ROLL] = 0.0;
		}
		mv->m_vecAngles[PITCH] = v_angle[PITCH];
		mv->m_vecAngles[YAW]   = v_angle[YAW];
	}
	else
	{
		mv->m_vecAngles = mv->m_vecOldAngles;
	}

	if ( IsDead() )
	{
#ifdef _MSC_VER
#ifdef CLIENT_DLL
		float flScale = player->GetModelScale();
		Vector vecDeadOffset;
		VectorMultiply( g_pGameRules->GetViewVectors()->m_vDeadViewHeight, flScale, vecDeadOffset );
		player->SetViewOffset( vecDeadOffset );
#else
		Vector vecDeadView;
		VectorScale( VEC_DEAD_VIEWHEIGHT, player->GetModelScale(), vecDeadView );
		player->SetViewOffset( vecDeadView );
#endif
#else
		player->SetViewOffset( VEC_DEAD_VIEWHEIGHT_SCALED( player ) );
#endif
	}

	if ( mv->m_vecAngles[YAW] > 180.0f )
	{
		mv->m_vecAngles[YAW] -= 360.0f;
	}
}

unsigned int CBlackMesaGameMovement::PlayerSolidMask( bool brushOnly, CBasePlayer *testPlayer ) const
{
	unsigned int uMask = 0;
	if ( player )
	{
		switch ( player->GetTeamNumber() )
		{
		case 2:
			uMask = CONTENTS_TEAM1;
			break;
		case 3:
			uMask = CONTENTS_TEAM2;
			break;
		}
	}

	return ( uMask | BaseClass::PlayerSolidMask( brushOnly ) );
}

void CBlackMesaGameMovement::Duck( void )
{
	BaseClass::Duck();
}

bool CBlackMesaGameMovement::CheckWater( void )
{
	bool bInWater = BaseClass::CheckWater();

	if ( m_nOldWaterLevel != player->GetWaterLevel() )
	{
		if ( player->GetWaterLevel() == WL_NotInWater )
		{
			if ( player->GetFlags() & FL_INWATER )
			{
				player->RemoveFlag( FL_INWATER );
				WaterTransitionSound( false );
			}
		}
		else if ( !( player->GetFlags() & FL_INWATER ) )
		{
			player->AddFlag( FL_INWATER );
			WaterTransitionSound( true );
		}
	}

	if ( player->GetWaterLevel() >= WL_Waist )
	{
		if ( fabs( mv->m_flForwardMove ) > 0.01f || fabs( mv->m_flSideMove ) > 0.01f || fabs( mv->m_flUpMove ) > 0.01f )
		{
			if ( player->m_flSwimSoundTime <= 0 )
			{
				player->m_flSwimSoundTime = 1000;
				PlaySwimSound();
			}
		}
	}

	return bInWater;
}
#ifdef CLIENT_DLL
void CBlackMesaGameMovement::ReduceTimers( void )
{
	BaseClass::ReduceTimers();
}
#endif
#line 218

void CBlackMesaGameMovement::CheckFalling( void )
{
	if ( player->GetGroundEntity() != NULL && !IsDead() &&
		 player->m_Local.m_flFallVelocity > 0 && player->m_Local.m_flFallVelocity < PLAYER_FALL_PUNCH_THRESHOLD )
	{
		// Landing gets louder up to 350 units per second. Faster falls are handled by the base class.
		PlayJumpSound( true, MIN( 1.0f, player->m_Local.m_flFallVelocity / PLAYER_FALL_PUNCH_THRESHOLD ) );
	}

	BaseClass::CheckFalling();
}

void CBlackMesaGameMovement::HandleDuckingSpeedCrop( void )
{
	if ( !( m_iSpeedCropped & SPEED_CROPPED_DUCK ) && ( player->GetFlags() & FL_DUCKING ) && ( player->GetGroundEntity() != NULL ) )
	{
		float frac = sv_speed_crouch_crop.GetFloat();
		mv->m_flForwardMove	*= frac;
		mv->m_flSideMove	*= frac;
		mv->m_flUpMove		*= frac;
		m_iSpeedCropped		|= SPEED_CROPPED_DUCK;
	}
}

bool CBlackMesaGameMovement::CheckJumpButton( void )
{
	if ( player->pl.deadflag )
	{
		mv->m_nOldButtons |= IN_JUMP;
		return false;
	}

	if ( DidWaterJump() )
		return false;

	// Slowed players can't jump
	if ( player->m_Local.m_bSlowMovement )
		return false;

	if ( ( sv_long_jump_hold.GetFloat() > 0 && ( gpGlobals->curtime - mv->m_flJumpPressedTime ) > sv_long_jump_hold.GetFloat() ) || !( mv->m_nOldButtons & IN_JUMP ) )
	{
		if ( player->m_Local.m_bDucking && ( player->GetFlags() & FL_DUCKING ) )
			return false;

		if ( player->m_Local.m_flDuckJumpTime > 0.0f )
			return false;

		bool bInAir = player->GetGroundEntity() == NULL;
		bool bDucked = player->m_Local.m_bDucking || ( player->GetFlags() & FL_DUCKING );

		float flGroundFactor = 1.0f;
		if ( player->m_pSurfaceData )
		{
			flGroundFactor = player->m_pSurfaceData->game.jumpFactor;
		}

		float startz = mv->m_vecVelocity[2];
		if ( bInAir )
		{
			// Pressing jump in the air only does something with the long jump module
			if ( !m_pBlackMesaPlayer->m_JumpData.m_bHasJumpModule )
			{
				mv->m_nOldButtons |= IN_JUMP;
				return false;
			}

			if ( !DidLongJump( flGroundFactor, bDucked ) )
				mv->m_flJumpPressedTime = 0;
		}
		else
		{
			PlayJumpSound( false, 1.0f );
			player->SetGroundEntity( NULL );
			DidNormalJump( flGroundFactor, bDucked );
		}

		m_pBlackMesaPlayer->DoAnimationEvent( (PlayerAnimEvent_t)BM_PLAYERANIMEVENT_JUMP );
		MoveHelper()->PlayerSetAnimation( PLAYER_JUMP );

		FinishGravity();

		mv->m_outJumpVel.z += mv->m_vecVelocity[2] - startz;
		mv->m_outStepHeight += 0.15f;

		OnJump( mv->m_outJumpVel.z );

		if ( m_pBlackMesaPlayer->m_bAutoCrouchJump )
		{
			player->m_Local.m_flJumpTime = GAMEMOVEMENT_JUMP_TIME;
			player->m_Local.m_bInDuckJump = true;
		}

		mv->m_nOldButtons |= IN_JUMP;
		return true;
	}

	return false;
#line 328
}

// The view swings back to normal after a punch, like a spring
void CBlackMesaGameMovement::DecayPunchAngle( void )
{
	if ( player->m_Local.m_vecPunchAngle->LengthSqr() > 0.001 || player->m_Local.m_vecPunchAngleVel->LengthSqr() > 0.001 )
	{
		player->m_Local.m_vecPunchAngle += player->m_Local.m_vecPunchAngleVel * gpGlobals->frametime;
		float damping = 1 - ( debug_viewpunch_damping.GetFloat() * gpGlobals->frametime );

		if ( damping < 0 )
		{
			damping = 0;
		}
		player->m_Local.m_vecPunchAngleVel *= damping;

		float springForceMagnitude = debug_viewpunch_spring_constant.GetFloat() * gpGlobals->frametime;
		springForceMagnitude = clamp( springForceMagnitude, 0.f, 2.f );
		player->m_Local.m_vecPunchAngleVel -= player->m_Local.m_vecPunchAngle * springForceMagnitude;

		player->m_Local.m_vecPunchAngle.Init(
			clamp( player->m_Local.m_vecPunchAngle->x, -89.f, 89.f ),
			clamp( player->m_Local.m_vecPunchAngle->y, -179.f, 179.f ),
			clamp( player->m_Local.m_vecPunchAngle->z, -89.f, 89.f ) );
	}
	else
	{
		player->m_Local.m_vecPunchAngle.Init( 0, 0, 0 );
		player->m_Local.m_vecPunchAngleVel.Init( 0, 0, 0 );
	}
}

#ifndef CLIENT_DLL
#line 343
void CBlackMesaGameMovement::ReduceTimers( void )
{
	float frame_msec = 1000.0f * gpGlobals->frametime;

	if ( m_pBlackMesaPlayer->m_JumpData.m_flNextLongJump > 0 )
	{
		m_pBlackMesaPlayer->m_JumpData.m_flNextLongJump = MAX( m_pBlackMesaPlayer->m_JumpData.m_flNextLongJump - frame_msec, 0.0f );
	}

	// Refilled on the server only, the client gets the number over the network
	float flMana = m_pBlackMesaPlayer->m_JumpData.m_flLongJumpMana;
	m_pBlackMesaPlayer->m_JumpData.m_flLongJumpMana = MIN( 100.0f, flMana + sv_long_jump_charge_rate.GetFloat() * frame_msec / 1000.0f );

	if ( m_pBlackMesaPlayer->m_JumpData.m_flNextAirJump > 0 )
	{
		m_pBlackMesaPlayer->m_JumpData.m_flNextAirJump = MAX( m_pBlackMesaPlayer->m_JumpData.m_flNextAirJump - frame_msec, 0.0f );
	}

	BaseClass::ReduceTimers();
}
#endif
#line 363

// Jumping in water: swims up at 100 units per second, or 80 in slime. Also true while held by a barnacle.
bool CBlackMesaGameMovement::DidWaterJump( void )
{
#ifndef CLIENT_DLL
#line 366
	if ( player->m_afPhysicsFlags & PFLAG_ONBARNACLE )
		return true;
#endif
#line 368

	if ( player->m_flWaterJumpTime )
	{
		player->m_flWaterJumpTime -= gpGlobals->frametime;
		if ( player->m_flWaterJumpTime < 0 )
			player->m_flWaterJumpTime = 0;

		m_pBlackMesaPlayer->m_JumpData.m_flNextAirJump += sv_air_jump_delay.GetFloat() * 1000.0f;
		return true;
	}
	else if ( m_pBlackMesaPlayer->GetWaterLevel() >= WL_Waist )
	{
		SetGroundEntity( NULL );

		if ( player->GetWaterType() == CONTENTS_WATER )
			mv->m_vecVelocity[2] = 100;
		else if ( player->GetWaterType() == CONTENTS_SLIME )
			mv->m_vecVelocity[2] = 80;

		if ( m_pBlackMesaPlayer->m_flSwimSoundTime <= 0 )
		{
			m_pBlackMesaPlayer->m_flSwimSoundTime = 1000;
			PlaySwimSound();
		}

		m_pBlackMesaPlayer->m_JumpData.m_flNextAirJump += sv_air_jump_delay.GetFloat() * 1000.0f;
		return true;
	}

	return false;
#line 422
}

void CBlackMesaGameMovement::WaterTransitionSound( bool bEnter )
{
	trace_t tr;
	UTIL_TraceLine( player->EyePosition(), player->EyePosition() - Vector( 0, 0, MAX_TRACE_LENGTH ), MASK_WATER, player, COLLISION_GROUP_NONE, &tr );
	UTIL_TraceLine( tr.endpos, tr.endpos - Vector( 0, 0, MAX_TRACE_LENGTH ), MASK_SOLID_BRUSHONLY, player, COLLISION_GROUP_NONE, &tr );

	float flDepth = ( tr.endpos - tr.startpos ).Length();
	float flEyeHeight = ( player->GetAbsOrigin() - player->EyePosition() ).Length();
	float flLevel = floor( clamp( ( flDepth / flEyeHeight ) * 3.0f, 1.0f, 3.0f ) + 0.5f );

	char szSound[32];
	V_snprintf( szSound, sizeof( szSound ), "BaseEntity.%sWater_%i", bEnter ? "Enter" : "Exit", (int)flLevel );
	player->EmitSound( szSound );
}

bool CBlackMesaGameMovement::DidNormalJump( float flGroundFactor, bool bDucked )
{
	mv->m_vecVelocity[2] += CalcJumpSpeed( flGroundFactor, bDucked ? sv_jump_height_crouch.GetFloat() : sv_jump_height.GetFloat() );
	m_pBlackMesaPlayer->m_JumpData.m_flNextAirJump += sv_air_jump_delay.GetFloat() * 1000.0f;
	m_pBlackMesaPlayer->m_JumpData.m_flNextLongJump = sv_long_jump_timeperiod.GetFloat();
	return true;
}

// Not used by the game
bool CBlackMesaGameMovement::DidAirBoostJump( float flGroundFactor, bool bDucked )
{
#ifdef _MSC_VER
	if ( !m_pBlackMesaPlayer->m_JumpData.m_bCanAirBoost )
		return false;
	if ( !bDucked )
		return false;
	if ( m_pBlackMesaPlayer->m_JumpData.m_flNextAirJump > 0 )
		return false;

	float flForwardSpeed = sv_airboost_jump_forward_speed.GetFloat();
	mv->m_vecVelocity = mv->m_vecVelocity * sv_airboost_jump_original_speed_mod.GetFloat() + m_vecForward * flForwardSpeed;
	mv->m_vecVelocity[2] += CalcJumpSpeed( flGroundFactor, sv_airboost_height.GetFloat() );

	m_pBlackMesaPlayer->m_JumpData.m_bCanAirBoost = false;
	m_pBlackMesaPlayer->m_JumpData.m_flNextAirJump += sv_air_jump_delay.GetFloat() * 1000.0f;

	MoveHelper()->StartSound( mv->GetAbsOrigin(), "Player.AirBoostJump" );
	return true;
#else
	bool bCanAirBoost = m_pBlackMesaPlayer->m_JumpData.m_bCanAirBoost;
	if ( bCanAirBoost )
	{
		if ( !bDucked ) { bCanAirBoost = false; }
		else if ( m_pBlackMesaPlayer->m_JumpData.m_flNextAirJump > 0 ) { bCanAirBoost = false; }
		else
		{
			float flForwardSpeed = sv_airboost_jump_forward_speed.GetFloat();
			Vector vecForward = m_vecForward;
			mv->m_vecVelocity = mv->m_vecVelocity * sv_airboost_jump_original_speed_mod.GetFloat() + vecForward * flForwardSpeed;
			mv->m_vecVelocity[2] += CalcJumpSpeed( flGroundFactor, sv_airboost_height.GetFloat() );

			m_pBlackMesaPlayer->m_JumpData.m_bCanAirBoost = false;
			m_pBlackMesaPlayer->m_JumpData.m_flNextAirJump += sv_air_jump_delay.GetFloat() * 1000.0f;

			MoveHelper()->StartSound( mv->GetAbsOrigin(), "Player.AirBoostJump" );
		}
	}

	return bCanAirBoost;
#endif
}

// Once per normal jump. The reasons for a failed long jump are printed in the console.
bool CBlackMesaGameMovement::DidLongJump( float flGroundFactor, bool bDucked )
{
	char szDenySound[] = "Player.DenyWeaponSelection";

	if ( !sv_jump_long_enabled.GetBool() )
	{
		Msg( " LongJUMP FAILED - Convar Disabled \n" );
		return false;
	}
	if ( !m_pBlackMesaPlayer->m_JumpData.m_bHasJumpModule )
	{
		Msg( " LongJUMP FAILED - YOU DONT HAVE JUMP MODULE \n" );
		return false;
	}

	float flManaCost = sv_long_jump_manacost.GetFloat();
	if ( !dev_I_believe_I_can_FLY.GetBool() && m_pBlackMesaPlayer->m_JumpData.m_flLongJumpMana < flManaCost )
	{
		m_pBlackMesaPlayer->EmitSound( szDenySound );
		return false;
	}

	Vector vecDir = mv->m_vecVelocity;
	if ( dev_I_believe_I_can_FLY.GetBool() )
	{
		vecDir = m_vecForward;
	}
	else
	{
		if ( fabs( vecDir.z ) < sv_long_jump_vertical_speed_threshold.GetFloat() )
		{
			Msg( " LongJUMP FAILED - Insufficient Vertical Speed \n" );
			return false;
		}

		vecDir.z = 0;

		if ( m_pBlackMesaPlayer->m_JumpData.m_flNextLongJump < 0.001f )
		{
			Msg( " LongJUMP FAILED - Time Expired \n" );
			return false;
		}
	}

	mv->m_vecVelocity += vecDir.Normalized() * sv_long_jump_horizontal_speed.GetFloat();
	mv->m_vecVelocity[2] += CalcJumpSpeed( flGroundFactor, sv_long_jump_height.GetFloat() );

	m_pBlackMesaPlayer->m_JumpData.m_flNextAirJump += sv_air_jump_delay.GetFloat() * 1000.0f;

	if ( dev_I_believe_I_can_FLY.GetBool() )
		m_pBlackMesaPlayer->m_JumpData.m_flNextLongJump += 1000.0f;
	else
		m_pBlackMesaPlayer->m_JumpData.m_flNextLongJump = -99.0f;

	m_pBlackMesaPlayer->m_JumpData.m_bIsPerformingLongJump = true;

	MoveHelper()->StartSound( mv->GetAbsOrigin(), "Player.LongJump" );

	m_pBlackMesaPlayer->m_JumpData.m_flLongJumpMana = m_pBlackMesaPlayer->m_JumpData.m_flLongJumpMana - flManaCost;
	Msg( "JumpMana2 - %f \n", m_pBlackMesaPlayer->m_JumpData.m_flLongJumpMana.Get() );

	return true;
#line 535
}

// Not used by the game
bool CBlackMesaGameMovement::DidDoubleJump( float flGroundFactor, bool bDucked )
{
	if ( !sv_jump_double_enabled.GetBool() )
		return false;
	if ( !m_pBlackMesaPlayer->m_JumpData.m_bCanDoubleJump )
		return false;
	float flManaCost = sv_double_jump_manacost.GetFloat();
	if ( !dev_I_believe_I_can_FLY.GetBool() && m_pBlackMesaPlayer->m_JumpData.m_flLongJumpMana < flManaCost )
		return false;
	if ( m_pBlackMesaPlayer->m_JumpData.m_flNextAirJump > 0 )
		return false;
	mv->m_vecVelocity[2] += CalcJumpSpeed( flGroundFactor, sv_jump_height_double.GetFloat() );
	m_pBlackMesaPlayer->m_JumpData.m_bCanDoubleJump = false;
	m_pBlackMesaPlayer->m_JumpData.m_flNextAirJump += sv_air_jump_delay.GetFloat() * 1000.0f;
	m_pBlackMesaPlayer->m_JumpData.m_flNextLongJump = -99.0f;
	MoveHelper()->StartSound( mv->GetAbsOrigin(), "Player.DoubleJump" );
	m_pBlackMesaPlayer->m_JumpData.m_flLongJumpMana = m_pBlackMesaPlayer->m_JumpData.m_flLongJumpMana - flManaCost;
	Msg( "JumpMana1 - %f \n", m_pBlackMesaPlayer->m_JumpData.m_flLongJumpMana.Get() );
	return true;
#line 570
}

CBlackMesaGameMovement::CBlackMesaGameMovement()
{
}

// The upward speed needed to rise flHeight units
float CBlackMesaGameMovement::CalcJumpSpeed( float flGroundFactor, float flHeight )
{
	return flGroundFactor * sqrt( 2 * sv_gravity.GetFloat() * flHeight );
}

void CBlackMesaGameMovement::PlayJumpSound( bool bLanding, float flVolume )
{
#ifdef CLIENT_DLL
	if ( !prediction->IsFirstTimePredicted() )
		return;
#endif
#line 551
	if ( player->m_surfaceProps == -1 || !physprops->GetPropName( player->m_surfaceProps ) )
	{
		Warning( "Attempted to play sound for unknown surface!\n" );
		return;
	}

	surfacedata_t *pSurfaceData = physprops->GetSurfaceData( player->m_surfaceProps );
	if ( !pSurfaceData )
		return;

	const char *pszSound;
	if ( bLanding )
		pszSound = physprops->GetString( pSurfaceData->sounds.land );
	else
		pszSound = physprops->GetString( pSurfaceData->sounds.jump );
	if ( !pszSound )
		return;

	CSoundParameters params;
	if ( !CBaseEntity::GetParametersForSound( pszSound, params, NULL ) )
		return;

	CRecipientFilter filter;
	filter.AddRecipientsByPAS( mv->GetAbsOrigin() );

	EmitSound_t ep;
	ep.m_nChannel = params.channel;
	ep.m_pSoundName = params.soundname;
	ep.m_flVolume = flVolume;
	ep.m_SoundLevel = params.soundlevel;
	ep.m_nFlags = 0;
	ep.m_nPitch = params.pitch;
	ep.m_pOrigin = &mv->GetAbsOrigin();

	CBaseEntity::EmitSound( filter, player->entindex(), ep );
}
