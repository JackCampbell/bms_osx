//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Hand grenade in flight. The weapon is weapon_frag.cpp.
//			Single player: a physics object. Multiplayer: simple movement and the bounce code below.
//
//=============================================================================//

#include "cbase.h"
#include "bms_basegrenade.h"
#include "player_pickup.h"
#include "particle_parse.h"
#include "te.h"
#include "ipredictionsystem.h"
#include "soundent.h"
#include "gamerules.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Gravity (units/s2) and friction only matter in multiplayer. In single player physics decides both.
ConVar sk_detenator_frag_gravity( "sk_detenator_frag_gravity", "400", FCVAR_NOTIFY );
ConVar sk_detenator_frag_friction( "sk_detenator_frag_friction", "0.2", FCVAR_NOTIFY );
ConVar sk_detenator_frag_elasticity( "sk_detenator_frag_elasticity", "0.45", FCVAR_NOTIFY );
// Shipped: player 100 within 250 units, NPC 60 within 200 (skill.cfg)
ConVar sk_detenator_frag_plr_dmg( "sk_detenator_frag_plr_dmg", "100", FCVAR_NOTIFY );
ConVar sk_detenator_frag_plr_dmg_radius( "sk_detenator_frag_plr_dmg_radius", "250", FCVAR_NOTIFY );
ConVar sk_detenator_frag_npc_dmg( "sk_detenator_frag_npc_dmg", "30", FCVAR_NOTIFY );
ConVar sk_detenator_frag_npc_dmg_radius( "sk_detenator_frag_npc_dmg_radius", "75", FCVAR_NOTIFY );

extern ConVar sk_detenator_frag_fuse_time;

#define FRAG_GRENADE_MODEL	"models/weapons/w_grenade.mdl"
#define FRAG_GRENADE_TRAIL	"sprites/fragtrail.vmt"

class CGrenade_Frag : public CBlackMesaBaseGrenade, public CDefaultPlayerPickupVPhysics
{
public:
	DECLARE_CLASS( CGrenade_Frag, CBlackMesaBaseGrenade );
	DECLARE_DATADESC();

	CGrenade_Frag()
	{
		m_bCanBePickedUp = true;
	}

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	ResolveFlyCollisionCustom( trace_t &trace, Vector &vecVelocity );
	virtual bool	CanBePickedUp( void ) const;
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
	virtual int		GetDangerSoundFlags( void ) const;

	virtual bool	HasPreferredCarryAnglesForPlayer( CBasePlayer *pPlayer );
	virtual float	GetCarryDistanceOffset( void );
	virtual QAngle	PreferredCarryAngles( void );
	virtual void	OnPhysGunPickup( CBasePlayer *pPhysGunUser, PhysGunPickup_t reason );

private:
	bool	m_bCanBePickedUp;
};

LINK_ENTITY_TO_CLASS( grenade_frag, CGrenade_Frag );

BEGIN_DATADESC( CGrenade_Frag )
	DEFINE_FIELD( m_bCanBePickedUp, FIELD_BOOLEAN ),
END_DATADESC()

bool CGrenade_Frag::CanBePickedUp( void ) const
{
	return m_bCanBePickedUp;
}

bool CGrenade_Frag::HasPreferredCarryAnglesForPlayer( CBasePlayer *pPlayer )
{
	return true;
}

float CGrenade_Frag::GetCarryDistanceOffset( void )
{
	return -30.0f;
}

QAngle CGrenade_Frag::PreferredCarryAngles( void )
{
	return QAngle( 90, 180, 0 );
}

void CGrenade_Frag::SelectModel( void )
{
	SetModel( FRAG_GRENADE_MODEL );
}

// First pickup with +use: restarts the fuse from full and makes it the player's grenade, with player damage.
// Trap: a frag placed in a map never explodes. Only Init() starts the think function that checks the fuse.
void CGrenade_Frag::OnPhysGunPickup( CBasePlayer *pPhysGunUser, PhysGunPickup_t reason )
{
	if ( reason != PICKED_UP_BY_PLAYER || !m_bCanBePickedUp )
		return;

	m_bCanBePickedUp = false;
	SetDetonateTimer( sk_detenator_frag_fuse_time.GetFloat() );
	SetThrower( pPhysGunUser );
	SetDamage( sk_detenator_frag_plr_dmg.GetFloat() );
	m_flDamageRadius = sk_detenator_frag_plr_dmg_radius.GetFloat();
}

// Multiplayer bounces. Breakables take 10 damage, and if that breaks them the grenade flies on.
void CGrenade_Frag::ResolveFlyCollisionCustom( trace_t &trace, Vector &vecVelocity )
{
	//Assume all surfaces have the same elasticity
	float flSurfaceElasticity = 1.0;

	//Don't bounce off of players with perfect elasticity
	if( trace.m_pEnt && trace.m_pEnt->IsPlayer() )
	{
		flSurfaceElasticity = 0.3;
	}

	// if its breakable glass and we kill it, don't bounce.
	// give some damage to the glass, and if it breaks, pass 
	// through it.
	bool breakthrough = false;

	if( trace.m_pEnt && FClassnameIs( trace.m_pEnt, "func_breakable" ) )
	{
		breakthrough = true;
	}

	if( trace.m_pEnt && FClassnameIs( trace.m_pEnt, "func_breakable_surf" ) )
	{
		breakthrough = true;
	}

	if (breakthrough)
	{
		CTakeDamageInfo info( this, this, 10, DMG_CLUB );
		trace.m_pEnt->DispatchTraceAttack( info, GetAbsVelocity(), &trace );

		ApplyMultiDamage();

		if( trace.m_pEnt->m_iHealth <= 0 )
		{
			// slow our flight a little bit
			Vector vel = GetAbsVelocity();

			vel *= 0.4;

			SetAbsVelocity( vel );
			return;
		}
	}
	
	float flTotalElasticity = GetElasticity() * flSurfaceElasticity;
	flTotalElasticity = clamp( flTotalElasticity, 0.0f, 0.9f );

	// NOTE: A backoff of 2.0f is a reflection
	Vector vecAbsVelocity;
	PhysicsClipVelocity( GetAbsVelocity(), trace.plane.normal, vecAbsVelocity, 2.0f );
	vecAbsVelocity *= flTotalElasticity;

	// Get the total velocity (player + conveyors, etc.)
	VectorAdd( vecAbsVelocity, GetBaseVelocity(), vecVelocity );
	float flSpeedSqr = DotProduct( vecVelocity, vecVelocity );

	// Stop if on ground.
	if ( trace.plane.normal.z > 0.7f )			// Floor
	{
		// Verify that we have an entity.
		CBaseEntity *pEntity = trace.m_pEnt;
		Assert( pEntity );

		SetAbsVelocity( vecAbsVelocity );

		if ( flSpeedSqr < ( 30 * 30 ) )
		{
			if ( pEntity->IsStandable() )
			{
				SetGroundEntity( pEntity );
			}

			// Reset velocities.
			SetAbsVelocity( vec3_origin );
			SetLocalAngularVelocity( vec3_angle );

			//align to the ground so we're not standing on end
			QAngle angle;
			VectorAngles( trace.plane.normal, angle );

			// rotate randomly in yaw
			angle[1] = random->RandomFloat( 0, 360 );

			// TODO: rotate around trace.plane.normal
			
			SetAbsAngles( angle );			
		}
		else
		{
			Vector vecDelta = GetBaseVelocity() - vecAbsVelocity;	
			Vector vecBaseDir = GetBaseVelocity();
			VectorNormalize( vecBaseDir );
			float flScale = vecDelta.Dot( vecBaseDir );

			VectorScale( vecAbsVelocity, ( 1.0f - trace.fraction ) * gpGlobals->frametime, vecVelocity ); 
			VectorMA( vecVelocity, ( 1.0f - trace.fraction ) * gpGlobals->frametime, GetBaseVelocity() * flScale, vecVelocity );
			PhysicsPushEntity( vecVelocity, &trace );
		}
	}
	else
	{
		// If we get *too* slow, we'll stick without ever coming to rest because
		// we'll get pushed down by gravity faster than we can escape from the wall.
		if ( flSpeedSqr < ( 30 * 30 ) )
		{
			// Reset velocities.
			SetAbsVelocity( vec3_origin );
			SetLocalAngularVelocity( vec3_angle );
		}
		else
		{
			SetAbsVelocity( vecAbsVelocity );
		}
	}

	EmitSound( "Grenade.ImpactHard" );
}

void CGrenade_Frag::Spawn( void )
{
	BaseClass::Spawn();

	SetCollisionGroup( COLLISION_GROUP_PROJECTILE );

	if ( g_pGameRules->IsMultiplayer() )
	{
		VPhysicsDestroyObject();
		SetMoveType( MOVETYPE_FLYGRAVITY, MOVECOLLIDE_FLY_CUSTOM );
	}
}

void CGrenade_Frag::Precache( void )
{
	PrecacheModel( FRAG_GRENADE_TRAIL );
	PrecacheModel( FRAG_GRENADE_MODEL );
	PrecacheParticleSystem( "handgrenade_spark" );

	BaseClass::Precache();
}

void CGrenade_Frag::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	if ( pThrower && pThrower->IsPlayer() )
	{
		SetDamage( sk_detenator_frag_plr_dmg.GetFloat() );
		m_flDamageRadius = sk_detenator_frag_plr_dmg_radius.GetFloat();
	}
	else
	{
		SetDamage( sk_detenator_frag_npc_dmg.GetFloat() );
		m_flDamageRadius = sk_detenator_frag_npc_dmg_radius.GetFloat();
	}

	SetDetonateTimer( sk_detenator_frag_fuse_time.GetFloat() );
	SetGravity( UTIL_ScaleForGravity( sk_detenator_frag_gravity.GetFloat() ) );
	SetFriction( sk_detenator_frag_friction.GetFloat() );
	SetElasticity( sk_detenator_frag_elasticity.GetFloat() );
	m_nDamageType = DMG_BLAST;

	CDisablePredictionFiltering disabler;
	DispatchParticleEffect( "handgrenade_spark", PATTACH_POINT_FOLLOW, this, LookupAttachment( "effect_attach" ) );

	CBroadcastRecipientFilter filter;
	te->BeamFollow( filter, 0.0f, entindex(), modelinfo->GetModelIndex( FRAG_GRENADE_TRAIL ), 0, 1.0f, 1.0f, 0.2f, 0.1f, 155, 155, 155, 10 );

	m_bCanBePickedUp = true;
}

int CGrenade_Frag::GetDangerSoundFlags( void ) const
{
	int nFlags = BaseClass::GetDangerSoundFlags();

	CBaseCombatCharacter *pThrower = GetThrower();
	// Soldiers do not run from grenades thrown by soldiers
	if ( pThrower && pThrower->Classify() == CLASS_HUMAN_MILITARY )
	{
		nFlags |= SOUND_CONTEXT_EXCLUDE_COMBINE;
	}

	return nFlags;
}
