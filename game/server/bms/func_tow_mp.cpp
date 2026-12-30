//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Multiplayer TOW launcher: like func_tow, but with no laser dot and it reloads by itself as soon
//			as it may fire again. The missile on the prop is only for show.
//
//=============================================================================//

#include "cbase.h"
#include "func_tank.h"
#include "props.h"
#include "bms_basedetenator.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Launches at the RPG's start speed, not the TOW's.
extern ConVar sk_detenator_rpg_intial_speed;

class CFuncTOWMP : public CFuncTank
{
public:
	DECLARE_CLASS( CFuncTOWMP, CFuncTank );
	DECLARE_DATADESC();

	CFuncTOWMP()
	{
		m_bMissileLoaded = true;
	}

	virtual void OnStartControlled()
	{
		EmitSound( "func_tow.Deploy" );
	}

	virtual void OnStopControlled()
	{
		EmitSound( "func_tow.Retire" );
	}

	virtual void Fire( int bulletCount, const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker, bool bIgnoreSpread );
	virtual void Precache();
	virtual void Spawn();
	virtual void Think();
	virtual void UpdateOnRemove();

private:
	void SetHasMissile( bool bHas )
	{
		if ( m_bMissileLoaded != bHas )
		{
			if ( m_hDynamicProp )
			{
				int iBodygroup = m_hDynamicProp->FindBodygroupByName( "missile" );
				if ( iBodygroup != -1 )
				{
					m_hDynamicProp->SetBodygroup( iBodygroup, bHas ? 0 : 1 );
					m_bMissileLoaded = bHas;
				}
			}
		}
	}

	CHandle< CDynamicProp > m_hDynamicProp;
	bool m_bMissileLoaded;
};

LINK_ENTITY_TO_CLASS( func_tow_mp, CFuncTOWMP );

BEGIN_DATADESC( CFuncTOWMP )
	DEFINE_FIELD( m_hDynamicProp, FIELD_EHANDLE ),
END_DATADESC()

void CFuncTOWMP::Fire( int bulletCount, const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker, bool bIgnoreSpread )
{
	if ( !m_hDynamicProp )
		return;

	Vector vecOrigin, vecForward;
	Vector vecSrc;
	if ( m_hDynamicProp->GetAttachment( m_hDynamicProp->LookupAttachment( "laser" ), vecOrigin, &vecForward, NULL, NULL ) )
	{
		trace_t tr;
		CTraceFilterSkipTwoEntities filter( m_hDynamicProp, this, COLLISION_GROUP_NONE );
		UTIL_TraceLine( vecOrigin, vecOrigin + vecForward * MAX_TRACE_LENGTH, MASK_SOLID, &filter, &tr );
		tr.DidHitNonWorldEntity();
		vecSrc = tr.endpos;
	}

	float flSpeed = sk_detenator_rpg_intial_speed.GetFloat();
	CBlackMesaBaseDetonator::Create( DETENATOR_TOW, vecSrc, flSpeed, (CBaseCombatCharacter *)pAttacker, m_hDynamicProp );

	SetHasMissile( false );

	EmitSound( "func_tow.Single" );

	BaseClass::Fire( bulletCount, barrelEnd, forward, pAttacker, bIgnoreSpread );
}

void CFuncTOWMP::Precache()
{
	PrecacheMaterial( "sprites/turret_laserbeam.vmt" );
	UTIL_PrecacheOther( "grenade_tow" );

	PrecacheScriptSound( "func_tow.Deploy" );
	PrecacheScriptSound( "func_tow.Reload" );
	PrecacheScriptSound( "func_tow.Retire" );
	PrecacheScriptSound( "func_tow.Single" );

	UTIL_PrecacheOther( DetenatorIDToClassname( DETENATOR_TOW ) );

	BaseClass::Precache();
}

void CFuncTOWMP::Spawn()
{
	Precache();

	m_hDynamicProp = dynamic_cast< CDynamicProp * >( GetParent() );
	if ( m_hDynamicProp )
	{
		m_hDynamicProp->AddSolidFlags( FSOLID_TRIGGER );
	}

	BaseClass::Spawn();
}

void CFuncTOWMP::Think()
{
	if ( m_hDynamicProp )
	{
		m_hDynamicProp->NotifyPositionChanged( GetParent() );
	}

	if ( gpGlobals->curtime > GetNextAttack() )
	{
		SetHasMissile( true );
	}

	BaseClass::Think();
}

void CFuncTOWMP::UpdateOnRemove()
{
	BaseClass::UpdateOnRemove();
}
