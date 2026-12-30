//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Singleplayer TOW launcher: a func_tank that paints a laser dot and fires TOW
//			missiles at it from the prop_dynamic it is parented to. The prop needs a "laser" attachment
//			and a "missile" bodygroup (0 loaded, 1 empty). One shot, then it needs the ReloadTOW input.
//
//=============================================================================//

#include "cbase.h"
#include "func_tank.h"
#include "props.h"
#include "bms_basedetenator.h"
#include "env_laser_dot.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar sk_detenator_tow_intial_speed;			// shipped: 1500 units/s (skill.cfg)

class CFuncTOW : public CFuncTank
{
public:
	DECLARE_CLASS( CFuncTOW, CFuncTank );
	DECLARE_DATADESC();

	CFuncTOW() { m_hDynamicProp = NULL; }

	virtual void OnStopControlled()
	{
		EmitSound( "func_tow.Retire" );
		RemoveLaserDot();
	}

private:
	void RemoveLaserDot()
	{
		if ( m_hLaserDot )
		{
			UTIL_Remove( m_hLaserDot );
			m_hLaserDot = NULL;
		}
	}

	void CreateLaserDot();

public:
	virtual bool AcceptInput( const char *szInputName, CBaseEntity *pActivator, CBaseEntity *pCaller, variant_t Value, int outputID );
	virtual void OnStartControlled();
	virtual void Fire( int bulletCount, const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker, bool bIgnoreSpread );
	virtual void Precache();
	virtual void Spawn();
	virtual void Think();
	virtual void UpdateOnRemove();

private:
	void SetHasMissile( bool bHas )
	{
		if ( m_hDynamicProp )
		{
			int iBodygroup = m_hDynamicProp->FindBodygroupByName( "missile" );
			if ( iBodygroup != -1 )
			{
				m_hDynamicProp->SetBodygroup( iBodygroup, bHas ? 0 : 1 );
			}
		}
	}

	bool HasMissile()
	{
		if ( m_hDynamicProp )
		{
			int iBodygroup = m_hDynamicProp->FindBodygroupByName( "missile" );
			if ( iBodygroup != -1 )
			{
				return m_hDynamicProp->GetBodygroup( iBodygroup ) == 0;
			}
		}
		return false;
	}

	void UpdateLaserDot()
	{
		if ( m_hDynamicProp )
		{
			if ( m_hLaserDot )
			{
				Vector vecOrigin, vecForward;
				if ( m_hDynamicProp->GetAttachment( m_hDynamicProp->LookupAttachment( "laser" ), vecOrigin, &vecForward, NULL, NULL ) )
				{
					trace_t tr;
					CTraceFilterSkipTwoEntities filter( m_hDynamicProp, this, COLLISION_GROUP_NONE );
					UTIL_TraceLine( vecOrigin, vecOrigin + vecForward * MAX_TRACE_LENGTH, MASK_SOLID, &filter, &tr );

					CBaseEntity *pTarget = NULL;
					if ( tr.DidHitNonWorldEntity() )
					{
						pTarget = tr.m_pEnt;
						if ( !pTarget || pTarget->m_takedamage == DAMAGE_NO )
							pTarget = NULL;
					}

					m_hLaserDot->Update( pTarget, tr.endpos, tr.plane.normal );
				}
			}
		}
	}

	CHandle< CDynamicProp > m_hDynamicProp;
	CHandle< CEnvLaserDot > m_hLaserDot;
};

#ifdef BMS_WIN32_SERVER
// VC12 emits the allocation and PostConstructor call in the factory helper.
template __declspec(noinline) CFuncTOW *_CreateEntityTemplate( CFuncTOW *, const char * );
#endif

LINK_ENTITY_TO_CLASS( func_tow, CFuncTOW );

BEGIN_DATADESC( CFuncTOW )
	DEFINE_FIELD( m_hDynamicProp, FIELD_EHANDLE ),
END_DATADESC()

bool CFuncTOW::AcceptInput( const char *szInputName, CBaseEntity *pActivator, CBaseEntity *pCaller, variant_t Value, int outputID )
{
	if ( FStrEq( szInputName, "ReloadTOW" ) && !HasMissile() )
	{
		EmitSound( "func_tow.Reload" );
		SetHasMissile( true );
		return true;
	}

	return BaseClass::AcceptInput( szInputName, pActivator, pCaller, Value, outputID );
}

void CFuncTOW::OnStartControlled()
{
	EmitSound( "func_tow.Deploy" );
	if ( HasMissile() )
		CreateLaserDot();
}

inline void CFuncTOW::CreateLaserDot()
{
	if ( !m_hDynamicProp )
		return;

	if ( !m_hLaserDot )
	{
		m_hLaserDot = CEnvLaserDot::Create( GetAbsOrigin(), m_hDynamicProp );
	}

	UpdateLaserDot();
}

void CFuncTOW::Fire( int bulletCount, const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker, bool bIgnoreSpread )
{
	if ( !m_hDynamicProp )
		return;

	if ( !HasMissile() )
		return;

	if ( !m_hLaserDot )
		return;

	UpdateLaserDot();

	Vector vecSrc = m_hLaserDot->GetAbsOrigin();
	float flSpeed = sk_detenator_tow_intial_speed.GetFloat();
	CBlackMesaBaseDetonator::Create( DETENATOR_TOW, vecSrc, flSpeed, (CBaseCombatCharacter *)pAttacker, m_hDynamicProp );

	SetHasMissile( false );

	EmitSound( "func_tow.Single" );

	BaseClass::Fire( bulletCount, barrelEnd, forward, pAttacker, bIgnoreSpread );
}

void CFuncTOW::Precache()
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

void CFuncTOW::Spawn()
{
	Precache();

	m_hDynamicProp = dynamic_cast< CDynamicProp * >( GetParent() );
	if ( m_hDynamicProp )
	{
		m_hDynamicProp->AddSolidFlags( FSOLID_TRIGGER );
	}

	BaseClass::Spawn();
}

void CFuncTOW::Think()
{
	if ( m_hDynamicProp )
	{
		m_hDynamicProp->NotifyPositionChanged( GetParent() );
		UpdateLaserDot();
	}

	BaseClass::Think();
}

void CFuncTOW::UpdateOnRemove()
{
	RemoveLaserDot();
	BaseClass::UpdateOnRemove();
}
