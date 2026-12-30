//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "particle_parse.h"
#include "props.h"
#include "npc_alien_slave.h"
#include "ai_default.h"
#include "ai_senses.h"
#include "ai_squad.h"
#include "npcevent.h"
#include "ammodef.h"
#include "player_pickup.h"
#include "te_effect_dispatch.h"
#include "beam_shared.h"
#include "Sprite.h"
#include "shake.h"
#include "itempents.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Entity npc_alien_slave_dummy only. Maps that place npc_alien_slave get CNPC_XortEB (npc_xortEB.cpp) instead,
// so changes to this class don't show up on the vortigaunts in the game.
// Behaviour: zaps at any distance above 70 units, claws within 75. Key "passive" 1 makes it friendly to everyone
// until something hurts it or a slave it can see. It then fears that kind of attacker, or attacks it once it has
// enough angry points (IRelationType).

ConVar sk_alien_slave_health( "sk_alien_slave_health", "0", 0 );
ConVar sk_alien_slave_357_damage_scale( "sk_alien_slave_357_damage_scale", "0", 0 );
ConVar sk_alien_slave_dmg_zap( "sk_alien_slave_dmg_zap", "0", 0 );	// 30 shipped (skill.cfg)
ConVar sk_alien_slave_dmg_claw( "sk_alien_slave_dmg_claw", "0", 0 );	// 20 shipped, dealt twice per hit (HandleAnimEvent)
ConVar sk_alien_slave_zap_cone( "sk_alien_slave_zap_cone", "0", 0 );	// A cosine: 0.866 shipped = 30 degrees
ConVar sk_alien_slave_claw_range( "sk_alien_slave_claw_range", "0", 0 );
ConVar sk_alien_slave_dispel_range( "sk_alien_slave_dispel_range", "0", 0 );
ConVar sk_alien_slave_dispel_damage( "sk_alien_slave_dispel_dmg", "0", 0 );
ConVar sk_alien_slave_dispel_punch_angle( "sk_alien_slave_dispel_angle", "0", 0 );
ConVar sk_alien_slave_dispel_force( "sk_alien_slave_dispel_force", "0", 0 );
ConVar sk_alien_slave_dispel_forcez( "sk_alien_slave_dispel_forcez", "0", 0 );
ConVar sk_alien_slave_dispel_time( "sk_alien_slave_dispel_time", "0", 0 );
ConVar sk_alien_slave_dispel_enable( "sk_alien_slave_dispel_enable", "0", 0 );	// 1 = allow the dispel shock wave; not in skill.cfg, so off
ConVar sk_alien_slave_bullet_dmg_scale( "sk_alien_slave_bullet_dmg_scale", "0", 0 );
ConVar sk_alien_slave_357_dmg_scale( "sk_alien_slave_357_dmg_scale", "0", 0 );
ConVar sk_alien_slave_buckshot_dmg_scale( "sk_alien_slave_buckshot_dmg_scale", "0", 0 );
ConVar sk_alien_slave_charge_time( "sk_alien_slave_charge_time", "1.0", 0 );	// Stretches the zap animation: 1.5 shipped
ConVar sk_alien_slave_viewpunch_claw_left( "sk_alien_slave_viewpunch_claw_left", "0", 0 );
ConVar sk_alien_slave_viewpunch_claw_right( "sk_alien_slave_viewpunch_claw_right", "0", 0 );
ConVar gib_system_allow_vort_fx( "sv_gib_system_allow_vort_fx", "1", FCVAR_ARCHIVE );	// Nothing reads this
// Passive slaves only. Points for being hurt, for seeing a friend hurt and for seeing a friend killed. They never
// go down. None of these are in skill.cfg.
ConVar sk_alien_slave_angry_points_limit( "sk_alien_slave_angry_points_limit", "15", 0 );
ConVar sk_alien_slave_angry_points_injured_min( "sk_alien_slave_angry_points_injured_min", "3", 0 );
ConVar sk_alien_slave_angry_points_injured_max( "sk_alien_slave_angry_points_injured_max", "3", 0 );
ConVar sk_alien_slave_angry_points_friendly_injured_min( "sk_alien_slave_angry_points_friendly_injured_min", "1", 0 );
ConVar sk_alien_slave_angry_points_friendly_injured_max( "sk_alien_slave_angry_points_friendly_injured_max", "2", 0 );
ConVar sk_alien_slave_angry_points_friendly_killed_min( "sk_alien_slave_angry_points_friendly_killed_min", "4", 0 );
ConVar sk_alien_slave_angry_points_friendly_killed_max( "sk_alien_slave_angry_points_friendly_killed_max", "6", 0 );
ConVar sk_alien_slave_angry_become_coward_on_health_value_of( "sk_alien_slave_angry_become_coward_on_health_value_of", "0.65", 0 );	// Fraction of full health
ConVar sk_alien_slave_remain_possessed( "sk_alien_slave_remain_possessed", "1", 0 );

// Animation events. ZAP_POWERUP: arm beams, ZAP_SHOOT: the zap itself, DISPEL: the shock wave,
// START_DISPEL: sound only, ACCEL_DISPEL: does nothing.
int AE_VORTIGAUNT_CLAW_LEFT;
int AE_VORTIGAUNT_CLAW_RIGHT;
int AE_VORTIGAUNT_ZAP_POWERUP;
int AE_VORTIGAUNT_ZAP_SHOOT;
int AE_VORTIGAUNT_ZAP_DONE;
int AE_VORTIGAUNT_SWING_SOUND;
int AE_VORTIGAUNT_SHOOT_SOUNDSTART;
int AE_VORTIGAUNT_START_DISPEL;
int AE_VORTIGAUNT_ACCEL_DISPEL;
int AE_VORTIGAUNT_DISPEL;
int ACT_VORTIGAUNT_DISPEL;
extern int ACT_TELEPORT_LAND;

void CNPC_AlienSlave::Spawn()
{
	Precache();

	BaseClass::Spawn();

	SetModel( "models/vortigaunt_slave.mdl" );
	SetMoveType( MOVETYPE_STEP );
	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetHullType( HULL_WIDE_HUMAN );
	SetHullSizeNormal();
	m_flFieldOfView = -0.7f;
	SetBloodColor( BLOOD_COLOR_GREEN );
	m_iHealth = sk_alien_slave_health.GetFloat();
	SetViewOffset( Vector( 0, 0, 64 ) );
	m_HackedGunPos = Vector( 0, 0, 48 );

	CapabilitiesAdd( bits_CAP_SQUAD | bits_CAP_NO_HIT_SQUADMATES | bits_CAP_FRIENDLY_DMG_IMMUNE );
	CapabilitiesAdd( bits_CAP_MOVE_GROUND | bits_CAP_INNATE_RANGE_ATTACK1 | bits_CAP_INNATE_MELEE_ATTACK1 | bits_CAP_INNATE_MELEE_ATTACK2 );

	m_flEyeIntegRate = 0.6f;
	m_takedamage = DAMAGE_YES;
	CollisionProp()->SetSurroundingBoundsType( USE_HITBOXES );

	NPCInit();

	m_bIsPossessed = !m_bIsInitiallyPassive;
	V_memset( m_bIsInFearOfClass, 0, sizeof( m_bIsInFearOfClass ) );

	if ( !m_bIsPossessed )
	{
		CapabilitiesRemove( bits_CAP_FRIENDLY_DMG_IMMUNE );
	}

	m_BodyTargetBone = LookupBone( "ValveBiped.spine3" );
	m_nRunZapSequence = LookupSequence( "run_zap" );
}

void CNPC_AlienSlave::Precache()
{
	m_nLightningSprite = PrecacheModel( "sprites/lgtning.vmt" );
	PrecacheParticleSystem( "vortigaunt_zap" );
	PrecacheModel( "sprites/vortring1.vmt" );

	PrecacheScriptSound( "NPC_Vortigaunt.ZapPowerup" );
	PrecacheScriptSound( "NPC_Vortigaunt.ClawBeam" );
	PrecacheScriptSound( "NPC_Vortigaunt.Swing" );
	PrecacheScriptSound( "NPC_Vortigaunt.StartShootLoop" );
	PrecacheScriptSound( "NPC_Vortigaunt.FootstepLeft" );
	PrecacheScriptSound( "NPC_Vortigaunt.FootstepRight" );
	PrecacheScriptSound( "NPC_Vortigaunt.Explode" );
	PrecacheScriptSound( "NPC_Vortigaunt.Pain" );
	PrecacheScriptSound( "NPC_Vortigaunt.Death" );
	PrecacheScriptSound( "NPC_Vortigaunt.Alert" );
	PrecacheScriptSound( "NPC_Vortigaunt.Idle" );
	PrecacheScriptSound( "NPC_Vortigaunt.Alert_Idle" );
	PrecacheScriptSound( "NPC_Vortigaunt.DispelStart" );
	PrecacheScriptSound( "NPC_Vortigaunt.DispelImpact" );

	PrecacheParticleSystem( "vortigaunt_zap" );
	PrecacheParticleSystem( "vortigaunt_beam" );
	PrecacheParticleSystem( "vortigaunt_beam_charge" );
	PrecacheParticleSystem( "vortigaunt_hand_glow" );
	PrecacheMaterial( "sprites/light_glow02_add" );
	PrecacheParticleSystem( "vortigaunt_evil_eye_test" );
	PrecacheParticleSystem( "telekinesis" );

	PropBreakablePrecacheAll( MAKE_STRING( "models/vortigaunt_slave.mdl" ) );

	BaseClass::Precache();
}

void CNPC_AlienSlave::OnRestore()
{
	BaseClass::OnRestore();

	if ( !m_bIsInitiallyPassive )
	{
		m_bIsPossessed = true;
		CapabilitiesAdd( bits_CAP_FRIENDLY_DMG_IMMUNE );
	}
}

Class_T CNPC_AlienSlave::Classify()
{
	return CLASS_ALIEN_MILITARY;
}

void CNPC_AlienSlave::TraceAttack( const CTakeDamageInfo &inputInfo, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	CTakeDamageInfo info = inputInfo;

	if ( info.GetDamageType() & DMG_BULLET )
	{
		if ( info.GetAmmoType() == GetAmmoDef()->Index( "357" ) )
		{
			info.ScaleDamage( sk_alien_slave_357_damage_scale.GetFloat() );
		}
	}

	BaseClass::TraceAttack( info, vecDir, ptr, NULL );
}

void CNPC_AlienSlave::Event_Killed( const CTakeDamageInfo &info )
{
	if ( !m_bIsPossessed )
	{
		CBaseEntity *pAttacker = info.GetAttacker();
		if ( pAttacker )
		{
			CBaseEntity *pEntity;
			for ( CEntitySphereQuery sphere( GetAbsOrigin(), 512, FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
			{
				CNPC_AlienSlave *pSlave = dynamic_cast< CNPC_AlienSlave * >( pEntity );
				if ( pSlave && pSlave->FVisible( this, MASK_BLOCKLOS ) && pSlave->FVisible( pAttacker, MASK_BLOCKLOS ) && !pSlave->m_bIsPossessed )
				{
					pSlave->m_bIsInFearOfClass[ pAttacker->Classify() ] = true;
					pSlave->m_nAngryMessagePoints += RandomInt( sk_alien_slave_angry_points_friendly_killed_min.GetInt(), sk_alien_slave_angry_points_friendly_killed_max.GetInt() );
				}
			}
		}
	}

	m_bIsPossessed = false;

	BaseClass::Event_Killed( info );
}

void CNPC_AlienSlave::Touch( CBaseEntity* a0 )
{
	CBaseEntity::Touch( a0 );

	if ( !m_bIsPossessed && a0->IsPlayer() )
	{
		SetCondition( COND_GIVE_WAY );
	}
}

bool CNPC_AlienSlave::CBreakGlassFilter::ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask )
{
	CBaseEntity *pEntity = gEntList.GetBaseEntity( pHandleEntity->GetRefEHandle() );
	if ( !pEntity || pEntity == m_hOwner.Get() || ( m_bDamageGlass && pEntity->Classify() == CLASS_ALIEN_MILITARY ) )
		return false;

	if ( pEntity->m_takedamage != DAMAGE_YES || pEntity->IsPlayer() )
		return true;

	if ( ( !pEntity->IsNPC() || pEntity->Classify() != CLASS_BULLSEYE ) && !FClassnameIs( pEntity, "func_breakable_surf" ) )
		return true;

	if ( m_bDamageGlass )
	{
		trace_t tr;
		UTIL_TraceLine( m_pRay->m_Start, m_pRay->m_Start + m_pRay->m_Delta, MASK_SHOT, m_hOwner, COLLISION_GROUP_NONE, &tr );

		if ( tr.DidHit() && tr.m_pEnt == pEntity )
		{
			CTakeDamageInfo info( m_hOwner, m_hOwner, sk_alien_slave_dmg_zap.GetInt(), DMG_SHOCK | DMG_BULLET );
			RadiusDamage( info, tr.endpos, info.GetDamage() * 2.5f, CLASS_SNARK, m_hOwner );
		}
	}

	return false;
}

void CNPC_AlienSlave::StopLoopingSounds()
{
	StopSound( "NPC_Vortigaunt.StartHealLoop" );
	StopSound( "NPC_Vortigaunt.StartShootLoop" );
	StopSound( "NPC_Vortigaunt.SuitCharge" );
	StopSound( "NPC_Vortigaunt.ZapPowerup" );

	BaseClass::StopLoopingSounds();
}

Vector CNPC_AlienSlave::BodyTarget( const Vector &posSrc, bool bNoisy )
{
	if ( m_BodyTargetBone != -1 )
	{
		Vector vecPosition;
		QAngle angAngles;
		GetBonePosition( m_BodyTargetBone, vecPosition, angAngles );
		return vecPosition;
	}

	return BaseClass::BodyTarget( posSrc, bNoisy );
}

float CNPC_AlienSlave::SequenceDuration( CStudioHdr *pStudioHdr, int iSequence )
{
	switch ( GetActivity() )
	{
	case ACT_RANGE_ATTACK1:
		// Makes the zap animation longer, which delays its events, so 1.5 gives the player 50% more time to hide
		if ( sk_alien_slave_charge_time.GetFloat() > 0.0f )
			return BaseClass::SequenceDuration( pStudioHdr, iSequence ) * sk_alien_slave_charge_time.GetFloat();
		break;
	}

	return BaseClass::SequenceDuration( pStudioHdr, iSequence );
}

int CNPC_AlienSlave::SelectWeightedSequence( Activity a0 )
{
	// Always runs with the zap run animation
	if ( a0 == ACT_RUN )
		return m_nRunZapSequence;

	return CBaseAnimating::SelectWeightedSequence( a0 );
}

void CNPC_AlienSlave::HandleAnimEvent( animevent_t *pEvent )
{
	int nEvent = pEvent->Event();

	if ( nEvent == AE_VORTIGAUNT_CLAW_LEFT || nEvent == AE_VORTIGAUNT_CLAW_RIGHT )
	{
		// CheckTraceHullAttack already deals the damage and TakeDamage below deals it again: 40 per claw with the
		// shipped 20
		CBaseEntity *pHurt = CheckTraceHullAttack( sk_alien_slave_claw_range.GetFloat(), Vector( -20, -20, -20 ), Vector( 20, 20, 20 ), sk_alien_slave_dmg_claw.GetFloat(), DMG_SLASH );
		if ( pHurt )
		{
			CTakeDamageInfo info( this, this, sk_alien_slave_dmg_claw.GetFloat(), DMG_SLASH );
			CalculateMeleeDamageForce( &info, GetAbsVelocity(), pHurt->GetAbsOrigin() );
			pHurt->TakeDamage( info );

			if ( pHurt->IsPlayer() )
				pHurt->ViewPunch( UTIL_QAngleFromConVar( ( nEvent == AE_VORTIGAUNT_CLAW_LEFT ) ? sk_alien_slave_viewpunch_claw_left : sk_alien_slave_viewpunch_claw_right ) );
		}
		return;
	}
	if ( nEvent == AE_VORTIGAUNT_ZAP_POWERUP )
	{
		m_flPlaybackRate = 1.0f;

		EntityMessageBegin( this, true );
			WRITE_BYTE( 0 );
			WRITE_LONG( entindex() );
		MessageEnd();

		CSoundParameters params;
		if ( GetParametersForSound( "NPC_Vortigaunt.ZapPowerup", params, NULL ) )
		{
			EmitSound_t ep( params );
			ep.m_nPitch = 150;

			CPASAttenuationFilter filter( this );
			EmitSound( filter, entindex(), ep );
		}
		return;
	}
	if ( nEvent == AE_VORTIGAUNT_ZAP_SHOOT )
	{
		StopLoopingSounds();
		ZapBeam();
		return;
	}
	if ( nEvent == AE_VORTIGAUNT_ZAP_DONE )
	{
		StopLoopingSounds();
		return;
	}
	if ( nEvent == AE_VORTIGAUNT_SWING_SOUND )
	{
		EmitSound( "NPC_Vortigaunt.Swing" );
		return;
	}
	if ( nEvent == AE_VORTIGAUNT_SHOOT_SOUNDSTART )
	{
		CSoundParameters params;
		if ( GetParametersForSound( "NPC_Vortigaunt.StartShootLoop", params, NULL ) )
		{
			EmitSound_t ep( params );
			ep.m_nPitch = 150;

			CPASAttenuationFilter filter( this );
			EmitSound( filter, entindex(), ep );
		}
		return;
	}
	if ( nEvent == AE_NPC_LEFTFOOT )
	{
		EmitSound( "NPC_Vortigaunt.FootstepLeft", pEvent->eventtime );
		return;
	}
	if ( nEvent == AE_NPC_RIGHTFOOT )
	{
		EmitSound( "NPC_Vortigaunt.FootstepRight", pEvent->eventtime );
		return;
	}
	if ( nEvent == AE_VORTIGAUNT_START_DISPEL )
	{
		CSoundParameters params;
		if ( GetParametersForSound( "NPC_Vortigaunt.DispelImpact", params, NULL ) )
		{
			CPASAttenuationFilter filter( this );
			EmitSound_t ep( params );
			ep.m_nChannel = CHAN_BODY;
			EmitSound( filter, entindex(), ep );
		}
		return;
	}
	else if ( nEvent == AE_VORTIGAUNT_ACCEL_DISPEL )
	{
	}
	else if ( nEvent == AE_VORTIGAUNT_DISPEL )
	{
		DispelAttack();
		StopLoopingSounds();
	}
	else
	{
		BaseClass::HandleAnimEvent( pEvent );
	}
}

Activity CNPC_AlienSlave::NPC_TranslateActivity( Activity eNewActivity )
{
	if ( m_bIsPossessed )
	{
		if ( m_NPCState == NPC_STATE_COMBAT || m_NPCState == NPC_STATE_ALERT )
		{
			switch ( eNewActivity )
			{
			case ACT_IDLE:
				return ACT_IDLE_STIMULATED;
			case ACT_WALK:
				return ACT_WALK_AIM;
			default:
				break;
			}
		}
		if ( m_NPCState == NPC_STATE_IDLE && !IsMoving() )
		{
			return ACT_IDLE_ANGRY;
		}
	}

	return BaseClass::NPC_TranslateActivity( eNewActivity );
}

int CNPC_AlienSlave::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	CTakeDamageInfo newInfo = info;
	if ( info.GetDamageType() & DMG_BULLET )
	{
		if ( info.GetAmmoType() != GetAmmoDef()->Index( "357" ) )
		{
			if ( info.GetDamageType() & DMG_BUCKSHOT )
				newInfo.ScaleDamage( sk_alien_slave_buckshot_dmg_scale.GetFloat() );
			else
				newInfo.ScaleDamage( sk_alien_slave_bullet_dmg_scale.GetFloat() );
		}
		else
		{
			newInfo.ScaleDamage( sk_alien_slave_357_dmg_scale.GetFloat() );
		}
	}

	int nRet = BaseClass::OnTakeDamage_Alive( newInfo );

	if ( !m_bIsPossessed && nRet > 0 && m_iHealth - nRet > 0 )
	{
		CBaseEntity *pAttacker = newInfo.GetAttacker();
		if ( pAttacker )
		{
			m_bIsInFearOfClass[ pAttacker->Classify() ] = true;
			m_nAngryMessagePoints += RandomInt( sk_alien_slave_angry_points_injured_min.GetInt(), sk_alien_slave_angry_points_injured_max.GetInt() );

			CBaseEntity *pEntity;
			for ( CEntitySphereQuery sphere( GetAbsOrigin(), 512, FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
			{
				CNPC_AlienSlave *pSlave = dynamic_cast< CNPC_AlienSlave * >( pEntity );
				if ( pSlave && pSlave->FVisible( this, MASK_BLOCKLOS ) && pSlave->FVisible( pAttacker, MASK_BLOCKLOS ) && !pSlave->m_bIsPossessed )
				{
					pSlave->m_bIsInFearOfClass[ pAttacker->Classify() ] = true;
					pSlave->m_nAngryMessagePoints += RandomInt( sk_alien_slave_angry_points_friendly_injured_min.GetInt(), sk_alien_slave_angry_points_friendly_injured_max.GetInt() );
				}
			}
		}
	}

	return nRet;
}

Disposition_t CNPC_AlienSlave::IRelationType( CBaseEntity *pTarget )
{
	if ( !m_bIsPossessed )
	{
		if ( pTarget )
		{
			Class_T targetClass = pTarget->Classify();
			if ( m_bIsInFearOfClass[ targetClass ] )
			{
				bool bAngry;
				// Angry enough and above 65% health: attacks. Otherwise it flees.
				if ( m_nAngryMessagePoints >= sk_alien_slave_angry_points_limit.GetInt() )
				{
					int nHealth = GetHealth();
					if ( nHealth > sk_alien_slave_health.GetInt() * sk_alien_slave_angry_become_coward_on_health_value_of.GetFloat() )
						bAngry = true;
					else
						bAngry = false;
				}
				else
				{
					bAngry = false;
				}
				return bAngry ? D_HT : D_FR;
			}
		}

		return D_LI;
	}

	return BaseClass::IRelationType( pTarget );
}

Vector CNPC_AlienSlave::GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 )
{
	return VECTOR_CONE_1DEGREES;
}

void CNPC_AlienSlave::OnScheduleChange()
{
	StopLoopingSounds();

	BaseClass::OnScheduleChange();
}

int CNPC_AlienSlave::SelectSchedule()
{
	if ( m_bPlayTeleportAnimOnSpawn )
	{
		m_bPlayTeleportAnimOnSpawn = false;
		return SCHED_VORT_TELEPORT;
	}

	if ( !m_bIsPossessed && HasCondition( COND_GIVE_WAY ) )
		return SCHED_MOVE_AWAY;

	return BaseClass::SelectSchedule();
}

int CNPC_AlienSlave::SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t taskFailCode )
{
	if ( GetEnemy() )
	{
		// Nowhere to hide: zap instead
		if ( failedSchedule == SCHED_BACK_AWAY_FROM_ENEMY || failedSchedule == SCHED_TAKE_COVER_FROM_ENEMY )
		{
			if ( GetSenses()->CanSeeEntity( GetEnemy() ) )
				return SCHED_VORTIGAUNT_RANGE_ATTACK;
		}

		if ( failedSchedule == SCHED_CHASE_ENEMY )
			return SCHED_ESTABLISH_LINE_OF_FIRE;
	}

	return BaseClass::SelectFailSchedule( failedSchedule, failedTask, taskFailCode );
}

int CNPC_AlienSlave::TranslateSchedule( int scheduleType )
{
	switch ( scheduleType )
	{
	case SCHED_CHASE_ENEMY:
		if ( m_pSquad && GetEnemy() && FVisible( GetEnemy(), MASK_BLOCKLOS ) )
		{
			float flDist = ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() ).Length();
			if ( flDist > 256 )
			{
				// Only one squad member attacks at a time, two if this one sees more than two others. The rest take cover.
				if ( !OccupyStrategySlotRange( SQUAD_SLOT_ATTACK1, ( m_pSquad->GetVisibleSquadMembers( this ) > 2 ) ) )
					return SCHED_TAKE_COVER_FROM_ENEMY;
			}
		}
		return SCHED_VORTIGAUNT_CHASE_ENEMY;

	case SCHED_COMBAT_FACE:
	case SCHED_STANDOFF:
		return TranslateSchedule( SCHED_CHASE_ENEMY );

	case SCHED_RANGE_ATTACK1:
		return SCHED_VORTIGAUNT_RANGE_ATTACK;

	case SCHED_ALERT_STAND:
	case SCHED_TAKE_COVER_FROM_ENEMY:
		return SCHED_VORTIGAUNT_TAKE_COVER;

	case SCHED_MELEE_ATTACK2:
		return SCHED_VORTIGAUNT_DISPEL_ATTACK;

	case SCHED_COWER:
		return SCHED_TAKE_COVER_FROM_ENEMY;
	}

	return BaseClass::TranslateSchedule( scheduleType );
}

void CNPC_AlienSlave::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_ANNOUNCE_ATTACK:
		{
			Vector vecForward, vecRight, vecUp;
			GetVectors( &vecForward, &vecRight, &vecUp );

			Vector vecSrc = GetAbsOrigin() + GetViewOffset();
			if ( GetEnemy() && FVisible( GetEnemy(), MASK_BLOCKLOS, NULL ) )
				m_vShotDirection = GetShootEnemyDir( vecSrc, GetEnemy()->IsPlayer() );
			else
				m_vShotDirection = GetActualShootTrajectory( vecSrc );

			Vector2D vecShootDir2D = m_vShotDirection.AsVector2D();
			Vector2DNormalize( vecShootDir2D );
			if ( DotProduct2D( vecShootDir2D, BodyDirection2D().AsVector2D() ) < sk_alien_slave_zap_cone.GetFloat() )
				m_vShotDirection = vecForward;

			TaskComplete();
		}
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

void CNPC_AlienSlave::RunTask( const Task_t *pTask )
{
	if ( pTask->iTask != TASK_GET_PATH_TO_ENEMY_LOS )
	{
		BaseClass::RunTask( pTask );
		return;
	}

	Task_t task = { TASK_GET_PATH_TO_ENEMY_LKP_LOS, pTask->flTaskData };
	RunTask( &task );
}

bool CNPC_AlienSlave::IsInterruptable()
{
	// Damage does not interrupt a zap, only death does
	if ( IsCurSchedule( SCHED_VORTIGAUNT_RANGE_ATTACK ) )
		return false;

	return BaseClass::IsInterruptable();
}

bool CNPC_AlienSlave::CanFlinch()
{
	if ( IsCurSchedule( SCHED_VORTIGAUNT_RANGE_ATTACK ) || IsCurSchedule( SCHED_MELEE_ATTACK1 ) )
		return false;

	return BaseClass::CanFlinch();
}

void CNPC_AlienSlave::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "NPC_Vortigaunt.Death" );
}

void CNPC_AlienSlave::AlertSound()
{
	EmitSound( "NPC_Vortigaunt.Alert" );
}

void CNPC_AlienSlave::IdleSound()
{
	EmitSound( "NPC_Vortigaunt.Idle" );
}

void CNPC_AlienSlave::PainSound( const CTakeDamageInfo &info )
{
	if ( gpGlobals->curtime > m_flNextPainSoundTime )
	{
		EmitSound( "NPC_Vortigaunt.Pain" );
		m_flNextPainSoundTime = gpGlobals->curtime + RandomFloat( 1.0f, 4.0f );
	}
}

bool CNPC_AlienSlave::ShouldPlayIdleSound()
{
	if ( m_spawnflags & SF_NPC_GAG )
		return false;

	if ( gpGlobals->curtime < m_flNextIdleSoundTime )
		return false;

	m_flNextIdleSoundTime = gpGlobals->curtime + RandomFloat( 3.0f, 6.0f );
	return random->RandomInt( 0, 2 ) == 0;
}

float CNPC_AlienSlave::MaxYawSpeed()
{
	switch ( GetActivity() )
	{
	case ACT_RANGE_ATTACK1:
		// Can't turn while zapping. ZapBeam still aims at the enemy within the zap cone.
		return 0.0f;

	default:
		return 45.0f;
	}
}

Vector CNPC_AlienSlave::FacingPosition()
{
	return WorldSpaceCenter();
}

int CNPC_AlienSlave::RangeAttack1Conditions( float flDot, float flDist )
{
	if ( m_flNextAttack > gpGlobals->curtime )
		return COND_NONE;

	if ( IsCurSchedule( SCHED_SCENE_GENERIC ) )
		return COND_NONE;

	if ( flDist <= 70 )
		return COND_TOO_CLOSE_TO_ATTACK;

	if ( flDist > InnateRange1MaxRange() )
		return COND_TOO_FAR_TO_ATTACK;

	if ( flDot < 0.707106781187 )
		return COND_NOT_FACING_ATTACK;

	return COND_CAN_RANGE_ATTACK1;
}

int CNPC_AlienSlave::MeleeAttack1Conditions( float flDot, float flDist )
{
	if ( flDist > sk_alien_slave_claw_range.GetFloat() || flDot < 0.7 )
		return COND_NONE;

	return COND_CAN_MELEE_ATTACK1;
}

int CNPC_AlienSlave::MeleeAttack2Conditions( float flDot, float flDist )
{
	if ( !sk_alien_slave_dispel_enable.GetBool() )
		return COND_NONE;

	if ( m_flDispelTestTime > gpGlobals->curtime )
		return COND_NONE;

	if ( flDist > sk_alien_slave_dispel_range.GetFloat() )
		return COND_NONE;

	// Static, so shared by all slaves: only one of them can dispel per 10 s (skill.cfg)
	m_flDispelTestTime = gpGlobals->curtime + sk_alien_slave_dispel_time.GetFloat();
	return COND_CAN_MELEE_ATTACK2;
}

float CNPC_AlienSlave::InnateRange1MaxRange()
{
	// No range limit in practice: this is longer than any map
	return 262144.0f;
}

bool CNPC_AlienSlave::InnateWeaponLOSCondition( const Vector &ownerPos, const Vector &targetPos, bool bSetConditions )
{
	Ray_t ray;
	ray.Init( ownerPos + GetViewOffset(), targetPos );
	CBreakGlassFilter filter( ray, this, false );

	trace_t tr;
	UTIL_TraceHull( ray.m_Start, targetPos, Vector( -2, -2, -2 ), Vector( 2, 2, 2 ), MASK_SHOT, &filter, &tr );

	if ( tr.m_pEnt == GetEnemy() || tr.fraction == 1.0 || IsPlayerHoldingItem( tr.m_pEnt ) )
		return true;

	if ( tr.m_pEnt && tr.m_pEnt->MyCombatCharacterPointer() )
	{
		if ( IRelationType( tr.m_pEnt ) == D_HT )
			return true;

		if ( bSetConditions )
		{
			SetCondition( COND_WEAPON_BLOCKED_BY_FRIEND );
		}
		return false;
	}
	else if ( bSetConditions )
	{
		SetCondition( COND_WEAPON_SIGHT_OCCLUDED );
		SetEnemyOccluder( tr.m_pEnt );
	}

	return false;
}

bool CNPC_AlienSlave::CreateBehaviors()
{
	AddBehavior( &m_ForceLeapBehavior );
	AddBehavior( &m_ActBusyBehavior );
	AddBehavior( &m_AssaultBehavior );
	AddBehavior( &m_FollowBehavior );
	AddBehavior( &m_StandoffBehavior );

	return BaseClass::CreateBehaviors();
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_alienslave, CNPC_AlienSlave )

	DECLARE_ANIMEVENT( AE_VORTIGAUNT_CLAW_LEFT )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_CLAW_RIGHT )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_ZAP_POWERUP )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_ZAP_SHOOT )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_ZAP_DONE )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_SWING_SOUND )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_SHOOT_SOUNDSTART )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_START_DISPEL )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_ACCEL_DISPEL )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_DISPEL )

	DECLARE_ACTIVITY( ACT_VORTIGAUNT_DISPEL )
	DECLARE_ACTIVITY( ACT_TELEPORT_LAND )

	DEFINE_SCHEDULE
	(
		SCHED_VORTIGAUNT_RANGE_ATTACK,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_FACE_ENEMY					0"
		"		TASK_ANNOUNCE_ATTACK			0"
		"		TASK_RANGE_ATTACK1				0"
		"		TASK_WAIT						0.2"
		"	Interrupts"
		"		COND_NO_CUSTOM_INTERRUPTS"
	)


	DEFINE_SCHEDULE
	(
		SCHED_VORTIGAUNT_TAKE_COVER,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_COMBAT_FACE"
		"		TASK_STOP_MOVING				0"
		"		TASK_WAIT						0.2"
		"		TASK_FIND_COVER_FROM_ENEMY		0"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_REMEMBER					MEMORY:INCOVER"
		"		TASK_SET_ACTIVITY				ACTIVITY:ACT_IDLE"
		"		TASK_FACE_ENEMY					0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_LIGHT_DAMAGE"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK2       COND_SEE_ENEMY       COND_SEE_PLAYER"
	)


	DEFINE_SCHEDULE
	(
		SCHED_VORTIGAUNT_DISPEL_ATTACK,

		"	Tasks"
		"		TASK_STOP_MOVING		0"
		"		TASK_FACE_ENEMY			0"
		"		TASK_PLAY_SEQUENCE		ACTIVITY:ACT_VORTIGAUNT_DISPEL"
		"	Interrupts"
		"		COND_NO_CUSTOM_INTERRUPTS"
	)


	DEFINE_SCHEDULE
	(
		SCHED_VORTIGAUNT_CHASE_ENEMY,

		"	Tasks"
		"		TASK_FACE_ENEMY					0"
		"		TASK_STOP_MOVING				0"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_CHASE_ENEMY_FAILED"
		"		TASK_GET_CHASE_PATH_TO_ENEMY	300"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_FACE_ENEMY					0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK2"
		"		COND_TOO_CLOSE_TO_ATTACK"
		"		COND_TASK_FAILED"
		"		COND_LOST_ENEMY"
		"		COND_BETTER_WEAPON_AVAILABLE"
		"		COND_HEAR_DANGER"
	)


	DEFINE_SCHEDULE
	(
		SCHED_VORT_TELEPORT,

		"	Tasks"
		"		TASK_STOP_MOVING		0"
		"		TASK_PLAY_SEQUENCE		ACTIVITY:ACT_TELEPORT_LAND"
		"	Interrupts"
		"		COND_NO_CUSTOM_INTERRUPTS"
	)

AI_END_CUSTOM_NPC()

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_AlienSlave )	// base CAI_BaseActor
	DEFINE_FIELD( m_BodyTargetBone, FIELD_INTEGER ),	// +0x1068
	DEFINE_FIELD( m_vShotDirection, FIELD_VECTOR ),	// +0x12f4
	DEFINE_FIELD( m_nLightningSprite, FIELD_INTEGER ),	// +0x1300
	DEFINE_FIELD( m_flNextPainSoundTime, FIELD_FLOAT ),	// +0x1304
	DEFINE_FIELD( m_nRunZapSequence, FIELD_INTEGER ),	// +0x1308
	DEFINE_KEYFIELD( m_bIsInitiallyPassive, FIELD_BOOLEAN, "passive" ),	// +0x130d
	DEFINE_FIELD( m_bIsPossessed, FIELD_BOOLEAN ),	// +0x130c
	DEFINE_ARRAY( m_bIsInFearOfClass, FIELD_BOOLEAN, 27 ),	// +0x130e
	DEFINE_FIELD( m_hAlienControllerOwner, FIELD_EHANDLE ),	// +0x132c
	DEFINE_FIELD( m_nAngryMessagePoints, FIELD_INTEGER ),	// +0x1330
	DEFINE_KEYFIELD( m_bPlayTeleportAnimOnSpawn, FIELD_BOOLEAN, "bPlayTeleportAnimOnSpawn" ),	// +0x1334
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CNPC_AlienSlave, DT_NPC_AlienSlave )
	SendPropBool( SENDINFO( m_bIsPossessed ) ),	// +0x130c
	SendPropEHandle( SENDINFO( m_hAlienControllerOwner ) ),	// +0x132c
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( npc_alien_slave_dummy, CNPC_AlienSlave );	// sizeof 4920



float CNPC_AlienSlave::m_flDispelTestTime;

bool CNPC_AlienSlave::IsPossessed() const
{
	return m_bIsPossessed;
}

void CNPC_AlienSlave::ZapBeam()
{
	Vector vecForward;
	GetVectors( &vecForward, NULL, NULL );

	Vector vecSrc;
	VectorAdd( GetAbsOrigin(), GetViewOffset(), vecSrc );
	Vector vecAim;
	vecAim = m_vShotDirection;

	if ( GetEnemy() && FVisible( GetEnemy(), MASK_BLOCKLOS, NULL ) )
	{
		Vector vecShootDir = GetShootEnemyDir( vecSrc, GetEnemy()->IsPlayer() );
		Vector2D vecShootDir2D = vecShootDir.AsVector2D();
		Vector2DNormalize( vecShootDir2D );
		if ( DotProduct2D( vecShootDir2D, BodyDirection2D().AsVector2D() ) >= sk_alien_slave_zap_cone.GetFloat() )
		{
			vecAim = vecShootDir;
		}
	}

	Vector vecEnd;
	VectorMA( vecSrc, InnateRange1MaxRange(), vecAim, vecEnd );

	Ray_t ray;
	ray.Init( vecSrc, vecEnd );
	CBreakGlassFilter filter( ray, this, true );

	trace_t tr;
	UTIL_TraceHull( vecSrc, vecEnd, -Vector( 4, 4, 4 ), Vector( 4, 4, 4 ), MASK_SHOT, &filter, &tr );

	EntityMessageBegin( this, true );
		WRITE_BYTE( 1 );
		WRITE_LONG( entindex() );
		WRITE_VEC3COORD( tr.endpos );
	MessageEnd();

	CBaseEntity *pEntity = tr.m_pEnt;
	if ( pEntity && m_takedamage )
	{
		CTakeDamageInfo dmgInfo( this, this, sk_alien_slave_dmg_zap.GetFloat(), DMG_SHOCK );
		dmgInfo.SetDamagePosition( tr.endpos );
		dmgInfo.SetDamageForce( vecAim * ( 10 * 100 * 12 ) );

		if ( !BreakOrDropPlayerHeldItem( this, pEntity, &dmgInfo, 0 ) )
		{
			if ( pEntity->IsPlayer() )
			{
				color32 green = { 0, 128, 0, 64 };
				UTIL_ScreenFade( pEntity, green, 0.35f, 0.1f, FFADE_IN );

				pEntity->ViewPunch( QAngle( vecAim.y, vecAim.z, vecAim.x ) * RandomInt( 5, 10 ) );
			}
			else if ( !pEntity->IsWorld() )
			{
				DispatchParticleEffect( "vortigaunt_zap", PATTACH_ABSORIGIN_FOLLOW, pEntity );
			}

			ClearMultiDamage();
			pEntity->DispatchTraceAttack( dmgInfo, vecAim, &tr );
			ApplyMultiDamage();
		}
	}

	EmitSound( "NPC_Vortigaunt.ClawBeam" );

	CSprite *pBlastSprite = CSprite::SpriteCreate( "sprites/vortring1.vmt", tr.endpos, true );
	if ( pBlastSprite != NULL )
	{
		pBlastSprite->SetTransparency( kRenderTransAddFrameBlend, 255, 255, 255, 255, kRenderFxNone );
		pBlastSprite->SetBrightness( 255 );
		pBlastSprite->SetScale( random->RandomFloat( 1.0f, 1.5f ) );
		pBlastSprite->AnimateAndDie( 45.0f );
		pBlastSprite->EmitSound( "NPC_Vortigaunt.Explode" );
	}

	CPVSFilter filter2( tr.endpos );
	te->GaussExplosion( filter2, 0.0f, tr.endpos, tr.plane.normal, 0 );

	// 2 to 3 s from this shot until it may start the next zap
	m_flNextAttack = gpGlobals->curtime + random->RandomFloat( 2.0f, 3.0f );
}

// Shock wave of the old vortigaunt. Hits 1.5 times sk_alien_slave_dispel_range (192 shipped), through walls.
// 25 damage, pushes away and up.
void CNPC_AlienSlave::DispelAttack()
{
	UTIL_ScreenShake( GetAbsOrigin(), 20.0f, 150.0f, 1.0f, 1250.0f, SHAKE_START );

	CBroadcastRecipientFilter filter;
	te->BeamRingPoint( filter, 0, GetAbsOrigin(),	//origin
		64,			//start radius
		800,		//end radius
		m_nLightningSprite, //texture
		0,			//halo index
		0,			//start frame
		2,			//framerate
		0.1f,		//life
		128,		//width
		0,			//spread
		0,			//amplitude
		255,	//r
		255,	//g
		225,	//b
		32,		//a
		0,		//speed
		FBEAM_FADEOUT
		);

	te->BeamRingPoint( filter, 0, GetAbsOrigin() + Vector( 0, 0, 16 ),	//origin
		64,			//start radius
		800,		//end radius
		m_nLightningSprite, //texture
		0,			//halo index
		0,			//start frame
		2,			//framerate
		0.2f,		//life
		64,			//width
		0,			//spread
		0,			//amplitude
		255,	//r
		255,	//g
		225,	//b
		200,	//a
		0,		//speed
		FBEAM_FADEOUT
		);

	CEffectData data;
	data.m_vOrigin = GetAbsOrigin();
	DispatchEffect( "VortDispel", data );

	CTakeDamageInfo info;
	info.SetAttacker( this );
	info.SetInflictor( this );
	info.SetDamageType( DMG_SONIC );

	CBaseEntity *pEntity;
	for ( CEntitySphereQuery sphere( GetAbsOrigin(), sk_alien_slave_dispel_range.GetFloat() * 1.5f, FL_CLIENT | FL_FAKECLIENT | FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
	{
		CBaseCombatCharacter *pBCC = NULL;
		if ( pEntity->IsPlayer() || pEntity->IsNPC() )
		{
			pBCC = dynamic_cast< CBaseCombatCharacter * >( pEntity );
			if ( IRelationType( pBCC ) != D_HT )
				continue;
		}

		info.SetDamage( sk_alien_slave_dispel_damage.GetFloat() );

		Vector vecDir = pEntity->GetAbsOrigin() - GetAbsOrigin();
		float flDist = VectorNormalize( vecDir );

		CalculateExplosiveDamageForce( &info, vecDir, GetAbsOrigin(), 2.5f );

		if ( pBCC )
		{
			Vector vecForward;
			AngleVectors( GetAbsAngles(), &vecForward );

			float flFalloff = 1.0f - flDist / ( sk_alien_slave_dispel_range.GetFloat() * 2 );
			float flForce = sk_alien_slave_dispel_force.GetFloat() * flFalloff;
			flForce *= (double)fabs( DotProduct( vecForward, vecDir ) );

			pBCC->RemoveFlag( FL_ONGROUND );
			pBCC->SetGroundEntity( NULL );

			if ( flForce > 0 && flFalloff > 0 )
			{
				if ( pBCC->IsPlayer() )
				{
					if ( sk_alien_slave_dispel_punch_angle.GetFloat() > 0 )
					{
						QAngle angPunch;
						VectorAngles( -vecDir, angPunch );

						float flPunch = sk_alien_slave_dispel_punch_angle.GetFloat() * flFalloff;
#ifdef _MSC_VER
						pBCC->ViewPunch( QAngle( -flPunch, 0, clamp( TransformAnglesToLocalSpace( angPunch, pEntity->EntityToWorldTransform() ).y, -flPunch, flPunch ) ) );
#else
						QAngle angLocal = TransformAnglesToLocalSpace( angPunch, pEntity->EntityToWorldTransform() );
						angLocal.z = clamp( angLocal.y, -flPunch, flPunch );
						angLocal.x = -flPunch;
						angLocal.y = 0;
						pBCC->ViewPunch( angLocal );
#endif
					}
				}

				vecDir.x *= flForce;
				vecDir.y *= flForce;
				vecDir.z = flFalloff * sk_alien_slave_dispel_forcez.GetFloat();
				pBCC->ApplyAbsVelocityImpulse( vecDir );
			}
		}

		pEntity->TakeDamage( info );
	}
}

// Nothing calls this or NotifyAboutAlienControllerOwnerRelease: controllers only take over npc_xort.
void CNPC_AlienSlave::SetAlienControllerOwner( const CBaseEntity *pOwner )
{
	if ( m_bIsPossessed || m_hAlienControllerOwner.Get() )
		return;

	m_hAlienControllerOwner = const_cast< CBaseEntity * >( pOwner );
	m_bIsPossessed = true;
	CapabilitiesAdd( bits_CAP_FRIENDLY_DMG_IMMUNE );
}

void CNPC_AlienSlave::NotifyAboutAlienControllerOwnerRelease( const CBaseEntity *pOwner )
{
	if ( m_bIsInitiallyPassive && m_bIsPossessed && m_hAlienControllerOwner == pOwner && !m_hAlienControllerOwner->IsAlive() )
	{
		m_hAlienControllerOwner = NULL;

		if ( !sk_alien_slave_remain_possessed.GetBool() )
			m_bIsPossessed = false;

		CapabilitiesRemove( bits_CAP_FRIENDLY_DMG_IMMUNE );
	}
}

CNPC_AlienSlave::CBreakGlassFilter::CBreakGlassFilter( Ray_t &ray, CBaseEntity *pOwner, bool bDamageGlass )
{
	m_bDamageGlass = bDamageGlass;
	m_pRay = &ray;
	m_hOwner = pOwner;
}

CNPC_AlienSlave::CNPC_AlienSlave()
{
	m_flNextPainSoundTime = 0;
	m_bPlayTeleportAnimOnSpawn = false;
}
