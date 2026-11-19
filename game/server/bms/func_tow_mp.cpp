//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Multiplayer TOW launcher: a func_tank that fires TOW missiles from
//			the dynamic prop it is parented to
//
//=============================================================================//

#include "cbase.h"
#include "func_tank.h"
#include "props.h"
#include "bms_basedetenator.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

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

	int iAttachment = m_hDynamicProp->LookupAttachment( "laser" );

	Vector vecOrigin, vecForward;
	Vector vecSrc;
	if ( m_hDynamicProp->GetAttachment( iAttachment, vecOrigin, &vecForward, NULL, NULL ) )
	{
		trace_t tr;
		CTraceFilterSkipTwoEntities filter( m_hDynamicProp, this, COLLISION_GROUP_NONE );
		UTIL_TraceLine( vecOrigin, vecOrigin + vecForward * MAX_TRACE_LENGTH, MASK_SOLID, &filter, &tr );
		tr.DidHitNonWorldEntity();
		vecSrc = tr.endpos;
	}

	float flSpeed = sk_detenator_rpg_intial_speed.GetFloat();
	CBlackMesaBaseDetonator::Create( DETENATOR_TOW, vecSrc, flSpeed, (CBaseCombatCharacter *)pAttacker, m_hDynamicProp );

	if ( m_bMissileLoaded && m_hDynamicProp )
	{
		int iBodygroup = m_hDynamicProp->FindBodygroupByName( "missile" );
		if ( iBodygroup != -1 )
		{
			m_hDynamicProp->SetBodygroup( iBodygroup, 1 );
			m_bMissileLoaded = false;
		}
	}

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

	if ( gpGlobals->curtime <= GetNextAttack() || m_bMissileLoaded || !m_hDynamicProp )
	{
		BaseClass::Think();
		return;
	}

	int iBodygroup = m_hDynamicProp->FindBodygroupByName( "missile" );
	if ( iBodygroup != -1 )
	{
		m_hDynamicProp->SetBodygroup( iBodygroup, 0 );
		m_bMissileLoaded = true;
	}

	BaseClass::Think();
}

void CFuncTOWMP::UpdateOnRemove()
{
	BaseClass::UpdateOnRemove();
}
