//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Snark, thrown by the player or by grunts.
//			1 health, lives 15 seconds, bites its enemy for 8 (player's snark) or 4 (all others) at most twice a
//			second (skill.cfg). It leaps at enemies within 256 units and drowns in water.
//			It isn't loyal: the player who threw it is an enemy too, only NPCs come first when it can see both.
//
//=============================================================================//

#include "cbase.h"
#include "ai_basenpc.h"
#include "ai_behavior.h"
#include "ai_behavior_drown.h"
#include "ai_behavior_jump.h"
#include "soundent.h"
#include "gamerules.h"
#include "particle_parse.h"
#include "hl2_shareddefs.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SNARK_MODEL		"models/xenians/snark.mdl"

// plr = thrown by a player, npc = any other. skill.cfg sets the first four; the rest keep these defaults.
ConVar sk_weapon_snark_plr_dmg_bite( "sk_weapon_snark_plr_dmg_bite", "8", FCVAR_NOTIFY | FCVAR_REPLICATED );
// The pop's radius is 2.5 times its damage in units. With 1 damage that reaches 2.5 units, so it hits nearly nothing.
ConVar sk_weapon_snark_plr_dmg_pop( "sk_weapon_snark_plr_dmg_pop", "1", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_snark_npc_dmg_bite( "sk_weapon_snark_npc_dmg_bite", "4", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_snark_npc_dmg_pop( "sk_weapon_snark_npc_dmg_pop", "1", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_snark_lifetime( "sk_weapon_snark_lifetime", "14.5", FCVAR_NOTIFY | FCVAR_REPLICATED );	// seconds until the warning squeak; it pops 0.5 s later
ConVar sk_weapon_snark_jumpspeed( "sk_weapon_snark_jumpspeed", "320", FCVAR_NOTIFY | FCVAR_REPLICATED );	// units/s
ConVar sk_weapon_snark_jumprange( "sk_weapon_snark_jumprange", "256", FCVAR_NOTIFY | FCVAR_REPLICATED );	// units

//=============================================================================
class CNPC_Snark : public CAI_BehaviorHost<CAI_BaseNPC>
{
	DECLARE_CLASS( CNPC_Snark, CAI_BehaviorHost<CAI_BaseNPC> );
	DECLARE_DATADESC();

public:
	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual Class_T	Classify( void );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual void	Touch( CBaseEntity *pOther );
	virtual int		SelectSchedule( void );
	virtual bool	OnBehaviorChangeStatus( CAI_BehaviorBase *pBehavior, bool fCanFinishSchedule );
	virtual bool	IsValidEnemy( CBaseEntity *pEnemy );
	virtual void	AlertSound( void );
	virtual bool	CreateBehaviors( void );

	void			SnarkPreExplode( void );
	void			SnarkExplode( void );

private:
	CAI_DrowningBehavior	m_DrowningBehavior;
	CAI_JumpBehavior		m_JumpBehavior;

	float			m_fLifeTime;
	EHANDLE			m_hOwner;
};

#line 60

BEGIN_DATADESC( CNPC_Snark )
	DEFINE_THINKFUNC( SnarkExplode ),
	DEFINE_THINKFUNC( SnarkPreExplode ),
	DEFINE_FIELD( m_hOwner, FIELD_EHANDLE ),
	DEFINE_FIELD( m_fLifeTime, FIELD_FLOAT ),
END_DATADESC()
#line 59
LINK_ENTITY_TO_CLASS( npc_snark, CNPC_Snark );
#line 67

//-----------------------------------------------------------------------------
Class_T CNPC_Snark::Classify( void )
{
	return CLASS_SNARK;
}

//-----------------------------------------------------------------------------
void CNPC_Snark::Precache( void )
{
	PrecacheModel( SNARK_MODEL );

	PrecacheScriptSound( "npc_snark.Bite" );
	PrecacheScriptSound( "npc_snark.Die" );
	PrecacheScriptSound( "npc_snark.Deploy" );
	PrecacheScriptSound( "npc_snark.Explode" );
	PrecacheScriptSound( "npc_snark.Hunt" );

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
void CNPC_Snark::Spawn( void )
{
	Precache();

	SetModel( SNARK_MODEL );

	SetMoveType( MOVETYPE_STEP );
	SetHullType( HULL_TINY );
	SetHullSizeNormal();

	AddSpawnFlags( SF_NPC_FALL_TO_GROUND );

	CapabilitiesClear();
	CapabilitiesAdd( bits_CAP_MOVE_GROUND | bits_CAP_MOVE_JUMP );

	SetCollisionBounds( Vector( -4, -4, 0 ), Vector( 4, 4, 8 ) );

	SetBloodColor( BLOOD_COLOR_GREEN );
	SetHealth( 1 );

	if ( m_fLifeTime <= 0.1 )
	{
		m_fLifeTime = sk_weapon_snark_lifetime.GetFloat();
	}

	float flLifeTime = m_fLifeTime;
	SetContextThink( &CNPC_Snark::SnarkPreExplode, gpGlobals->curtime + flLifeTime, "SnarkPreExplode" );
	SetContextThink( &CNPC_Snark::SnarkExplode, gpGlobals->curtime + flLifeTime + 0.5f, "SnarkExplode" );

	m_flFieldOfView = -1.0f;
	SetState( NPC_STATE_COMBAT );

	EmitSound( "npc_snark.Deploy" );

	CollisionProp()->SetSolid( SOLID_BBOX );
	SetCollisionGroup( BMSCOLLISION_GROUP_PROJECTILE );
	if ( CollisionProp() )
	{
		CollisionProp()->UseTriggerBounds( true, 120.0f );
	}
}

//-----------------------------------------------------------------------------
bool CNPC_Snark::CreateBehaviors( void )
{
	AddBehavior( &m_DrowningBehavior );
	AddBehavior( &m_JumpBehavior );

	m_JumpBehavior.SetJumpRange( sk_weapon_snark_jumprange.GetFloat() );
	m_JumpBehavior.SetJumpSpeed( sk_weapon_snark_jumpspeed.GetFloat() );

	return BaseClass::CreateBehaviors();
}

//-----------------------------------------------------------------------------
bool CNPC_Snark::OnBehaviorChangeStatus( CAI_BehaviorBase *pBehavior, bool fCanFinishSchedule )
{
	if ( dynamic_cast<CAI_DrowningBehavior *>( pBehavior ) )
		return true;
	return false;
}

//-----------------------------------------------------------------------------
int CNPC_Snark::SelectSchedule( void )
{
	if ( !BehaviorSelectSchedule() )
	{
		if ( GetEnemy() )
			return SCHED_CHASE_ENEMY;
	}

	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
bool CNPC_Snark::IsValidEnemy( CBaseEntity *pEnemy )
{
	if ( g_pGameRules && pEnemy )
	{
		if ( g_pGameRules->IsTeamplay() )
			return pEnemy->GetTeamNumber() != GetTeamNumber();
	}

	return BaseClass::IsValidEnemy( pEnemy );
}

//-----------------------------------------------------------------------------
void CNPC_Snark::AlertSound( void )
{
	EmitSound( "npc_snark.Deploy" );
}

//-----------------------------------------------------------------------------
void CNPC_Snark::Touch( CBaseEntity *pOther )
{
	if ( pOther->IsSolidFlagSet( FSOLID_TRIGGER | FSOLID_VOLUME_CONTENTS ) && pOther->m_takedamage == DAMAGE_NO )
		return;

	// The AI only starts at the first thing it touches after being thrown. Until then it is a plain projectile.
	if ( !( GetFlags() & FL_NPC ) )
	{
		QAngle angles;
		VectorAngles( BodyDirection2D(), angles );
		SetAbsAngles( angles );
		SetLocalAngularVelocity( vec3_angle );

		NPCInit();

		m_hOwner = GetOwnerEntity();
		SetOwnerEntity( NULL );

		StopParticleEffects( this );
	}

	if ( pOther == GetEnemy() )
	{
		if ( GetShotRegulator()->ShouldShoot() )
		{
			// Time between two bites
			GetShotRegulator()->FireNoEarlierThan( gpGlobals->curtime + 0.5f );

			float flDamage = sk_weapon_snark_npc_dmg_bite.GetFloat();
			if ( m_hOwner && m_hOwner->IsPlayer() )
			{
				flDamage = sk_weapon_snark_plr_dmg_bite.GetFloat();
			}

			CTakeDamageInfo info( this, m_hOwner ? m_hOwner : this, flDamage, DMG_SLASH );
			pOther->TakeDamage( info );

			EmitSound( "npc_snark.Bite" );
			CSoundEnt::InsertSound( SOUND_COMBAT | SOUND_DANGER, GetAbsOrigin(), 512, 0.1f );
		}
	}

	EmitSound( "npc_snark.Hunt" );
}

//-----------------------------------------------------------------------------
void CNPC_Snark::SnarkPreExplode( void )
{
	EmitSound( "npc_snark.Die" );
}

//-----------------------------------------------------------------------------
void CNPC_Snark::SnarkExplode( void )
{
	EmitSound( "npc_snark.Explode" );

	float flDamage = sk_weapon_snark_npc_dmg_pop.GetFloat();
	if ( m_hOwner && m_hOwner->IsPlayer() )
	{
		flDamage = sk_weapon_snark_plr_dmg_pop.GetFloat();
	}

	CTakeDamageInfo info( this, m_hOwner ? m_hOwner : this, flDamage, DMG_BLAST );
	RadiusDamage( info, WorldSpaceCenter(), info.GetDamage() * 2.5f, CLASS_SNARK, this );

	UTIL_BloodImpact( WorldSpaceCenter(), Vector( 0, 0, -1 ), BloodColor(), 1 );

	UTIL_Remove( this );
}

//-----------------------------------------------------------------------------
void CNPC_Snark::Event_Killed( const CTakeDamageInfo &inputInfo )
{
#ifdef _MSC_VER
	SnarkExplode();
#else
	EmitSound( "npc_snark.Explode" );

	float flDamage = sk_weapon_snark_npc_dmg_pop.GetFloat();
	if ( m_hOwner && m_hOwner->IsPlayer() )
	{
		flDamage = sk_weapon_snark_plr_dmg_pop.GetFloat();
	}

	CTakeDamageInfo info( this, m_hOwner ? m_hOwner : this, flDamage, DMG_BLAST );
	RadiusDamage( info, WorldSpaceCenter(), info.GetDamage() * 2.5f, CLASS_SNARK, this );

	UTIL_BloodImpact( WorldSpaceCenter(), Vector( 0, 0, -1 ), BloodColor(), 1 );

	UTIL_Remove( this );
#endif
}
