//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The gargantua's flame thrower: every 0.1 s it hurts everything near the line in
//			front of it until it's extinguished or its owner is gone.
//
//=============================================================================//

#include "cbase.h"
#include "soundenvelope.h"
#include "particle_parse.h"
#include "igameevents.h"
#include "eventqueue.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_gargantua_flame_dmg( "sk_gargantua_flame_dmg", "9", 0 );	// per 0.1 s; shipped: 2, so 20 per second (skill.cfg)
ConVar sk_gargantua_flame_dmg_falloff_perc_dist( "sk_gargantua_flame_dmg_falloff_perc_dist", "9", 0 );	// full damage this close to the flame's centre line; shipped: 64 units
ConVar sk_gargantua_flame_dmg_falloff_perc( "sk_gargantua_flame_dmg_falloff_perc", "0", 0 );	// damage lost per unit beyond that; shipped: 0.1, so nothing past 84 units

//-----------------------------------------------------------------------------
// Purpose: Must be parented to its owner: the parent gets the kill credit, and without one the flame
//			removes itself.
//-----------------------------------------------------------------------------
class CEnvGargantuaFlame : public CBaseEntity
{
public:
	DECLARE_CLASS( CEnvGargantuaFlame, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Precache()
	{
		PrecacheScriptSound( "npc_sounds_gargantua.FlameRun" );
		PrecacheScriptSound( "npc_sounds_gargantua.FlameOff" );
		PrecacheParticleSystem( "gargantua_flame" );
	}

	virtual void Spawn()
	{
		BaseClass::Spawn();

		Precache();

		SetSolid( SOLID_NONE );
		SetCollisionGroup( COLLISION_GROUP_NONE );
		AddEFlags( EFL_FORCE_CHECK_TRANSMIT | EFL_DIRTY_ABSTRANSFORM );
		AddEffects( EF_NOSHADOW | EF_NORECEIVESHADOW );
		SetSolidFlags( FSOLID_NOT_SOLID );
		SetMoveType( MOVETYPE_NONE );
		UTIL_SetSize( this, Vector( -2, -2, -2 ), Vector( 2, 2, 2 ) );

		SetThink( &CEnvGargantuaFlame::FlameUpdate );
		SetNextThink( gpGlobals->curtime );

		CPASAttenuationFilter filter( this, "npc_sounds_gargantua.FlameRun" );
		m_pFlameSound = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), "npc_sounds_gargantua.FlameRun" );

		m_takedamage = DAMAGE_NO;

		if ( m_pFlameSound )
		{
			CSoundEnvelopeController::GetController().Play( m_pFlameSound, 1.0f, 100.0f );
		}
	}

	virtual void UpdateOnRemove()
	{
		if ( m_pFlameSound )
		{
			CSoundEnvelopeController::GetController().Shutdown( m_pFlameSound );
			m_pFlameSound = NULL;

			EmitSound( "npc_sounds_gargantua.FlameOff" );
		}

		BaseClass::UpdateOnRemove();
	}

	void FlameUpdate()
	{
		static ConVarRef sk_gargantua_flame_length( "sk_gargantua_flame_length" );

		if ( !GetParent() )
		{
			SetNextThink( TICK_NEVER_THINK );
			UTIL_Remove( this );
			return;
		}

		CBaseEntity *pEntity = NULL;
		while ( ( pEntity = gEntList.FindEntityInSphere( pEntity, GetAbsOrigin(), sk_gargantua_flame_length.GetFloat() ) ) != NULL )
		{
			if ( pEntity->m_takedamage == DAMAGE_YES && pEntity != GetParent() && pEntity->GetParent() != GetParent() )
			{
				ComputeFlameDamage( pEntity );
			}
		}

		SetNextThink( gpGlobals->curtime + 0.1f );
	}

	void ComputeFlameDamage( CBaseEntity *pEntity )
	{
		// The flame stops at the first solid thing straight ahead, up to 450 units (sk_gargantua_flame_length).
		static ConVarRef sk_gargantua_flame_length( "sk_gargantua_flame_length" );

		Vector vecDir;
		AngleVectors( GetAbsAngles(), &vecDir );

		trace_t tr;
		UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + vecDir * sk_gargantua_flame_length.GetFloat(), MASK_SOLID, GetParent(), COLLISION_GROUP_NONE, &tr );

		vecDir = tr.endpos - tr.startpos;
		Vector vecFlameCenter = VectorLerp( tr.startpos, tr.endpos, 0.5f );
		VectorNormalize( vecDir );

		Vector vecTarget;
		vecTarget = pEntity->BodyTarget( vecFlameCenter );

		Vector vecClosest;
		float t;
		CalcClosestPointOnLine( vecTarget, tr.startpos, tr.endpos, vecClosest, &t );
		// behind the nozzle
		if ( t <= 0.0f )
			return;

		UTIL_TraceLine( GetAbsOrigin(), vecTarget, MASK_SOLID, GetParent(), COLLISION_GROUP_NONE, &tr );

		if ( tr.m_pEnt == pEntity && tr.m_pEnt->m_takedamage == DAMAGE_YES )
		{
			Vector vecFlameDir = vecDir;
			vecDir = vecClosest - tr.endpos;
			float flDist = VectorNormalize( vecDir );

			float flDamage = sk_gargantua_flame_dmg.GetFloat();
			if ( flDist > sk_gargantua_flame_dmg_falloff_perc_dist.GetFloat() )
			{
				flDamage -= ( flDist - sk_gargantua_flame_dmg_falloff_perc_dist.GetFloat() ) * sk_gargantua_flame_dmg_falloff_perc.GetFloat();
			}

			if ( flDamage <= 0.0f )
				return;

			ClearMultiDamage();

			CTakeDamageInfo info( GetParent(), GetParent(), flDamage, DMG_BURN | DMG_NEVERGIB );
			info.SetDamagePosition( tr.endpos );
			info.SetDamageForce( vecFlameDir );

			if ( !tr.m_pEnt->IsNPC() && !tr.m_pEnt->IsPlayer() )
			{
				if ( tr.m_pEnt->VPhysicsGetObject() )
				{
					tr.m_pEnt->VPhysicsGetObject()->ApplyForceCenter( info.GetDamageForce() * ( flDamage * 12000.0f ) );
				}

				// Props and breakables take five times the damage.
				info.ScaleDamage( 5.0f );
			}

			if ( tr.m_pEnt->IsNPC() )
			{
				// NPCs that can catch fire take half from the flame itself.
				if ( tr.m_pEnt->AcceptInput( "Ignite", this, this, variant_t(), 0 ) )
				{
					info.ScaleDamage( 0.5f );
				}
			}

			if ( tr.m_pEnt->IsPlayer() )
			{
				// Getting burned at all fails the BMS_DECATHLON_WIN achievement.
				IGameEvent *event = gameeventmanager->CreateEvent( "npc_garg_damaged_player" );
				if ( event )
				{
					event->SetInt( "entindex", entindex() );
					event->SetInt( "victim", tr.m_pEnt->entindex() );
					gameeventmanager->FireEvent( event );
				}
			}

			tr.m_pEnt->DispatchTraceAttack( info, vecDir, &tr );
			ApplyMultiDamage();
		}
	}

	// Seconds until the flame goes out. A new call replaces the old one.
	void InputSetLife( inputdata_t &inputdata )
	{
		g_EventQueue.CancelEventOn( this, "Extinguish" );

		float flLife = max( inputdata.value.Float(), 0.0f );

		g_EventQueue.AddEvent( this, "Extinguish", variant_t(), flLife, this, this );
	}

	void InputExtinguish( inputdata_t &inputdata )
	{
		UTIL_Remove( this );
	}

private:
	CSoundPatch	*m_pFlameSound;
};

LINK_ENTITY_TO_CLASS( env_gargantua_flame, CEnvGargantuaFlame );

IMPLEMENT_SERVERCLASS_ST( CEnvGargantuaFlame, DT_EnvGargantuaFlame )
END_SEND_TABLE()

BEGIN_DATADESC( CEnvGargantuaFlame )
	DEFINE_SOUNDPATCH( m_pFlameSound ),
	DEFINE_FUNCTION( FlameUpdate ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetLife", InputSetLife ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Extinguish", InputExtinguish ),
END_DATADESC()
