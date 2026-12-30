//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Mounted .50 cal machine gun: a func_tank driving the prop_dynamic it
//			is parented to. That parent is required: its "muzzle" attachment is read on every shot
//			without checking. It also supplies "eject" and the "fire" and "idle" sequences.
//
//=============================================================================//

#include "cbase.h"
#include "func_tank.h"
#include "props.h"
#include "ammodef.h"
#include "eventqueue.h"
#include "effect_dispatch_data.h"
#include "te_effect_dispatch.h"
#include "particle_parse.h"
#include "ipredictionsystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static ConVar bm_50cal_scale( "bm_50cal_scale", "1.5", FCVAR_HIDDEN );	// model size of the parent prop, set at spawn; shipped: 1.25 (skill.cfg)

// Picked with "firespread" 0 to 4, default 2 (5 degrees). 5 slips past the check in Spawn and reads beyond the list.
static Vector g50CalSpread[] =
{
	vec3_origin,
	VECTOR_CONE_3DEGREES,
	VECTOR_CONE_5DEGREES,
	VECTOR_CONE_10DEGREES,
	VECTOR_CONE_20DEGREES,
};
#define MAX_FIRING_SPREADS ARRAYSIZE( g50CalSpread )

#define FUNC50CAL_RETURN_SPEED	0.1f					// the gun is back at its rest angle at most 10 s after being let go

class CFunc50Cal : public CFuncTank
{
public:
	DECLARE_CLASS( CFunc50Cal, CFuncTank );
	DECLARE_DATADESC();

	CFunc50Cal()
	{
		m_spread = 2;
	}

	virtual void MakeTracer( const Vector &vecTracerSrc, const trace_t &tr, int iTracerType );
	void InputStopFiring( inputdata_t &inputdata );
	virtual void OnStartControlled();
	virtual void OnStopControlled();
	virtual void Fire( int bulletCount, const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker, bool bIgnoreSpread );
	virtual void StopControl();
	virtual void Precache();
	virtual void Spawn();
	virtual void Think();

private:
	int m_iFireSeq;
	int m_iIdleSeq;
	bool m_bReturning;
	float m_flReturnStartTime;
	QAngle m_angStartAngles;
	CHandle< CDynamicProp > m_hDynamicProp;
};

BEGIN_DATADESC( CFunc50Cal )
	DEFINE_FIELD( m_iFireSeq, FIELD_INTEGER ),
	DEFINE_FIELD( m_iIdleSeq, FIELD_INTEGER ),
	DEFINE_FIELD( m_hDynamicProp, FIELD_EHANDLE ),
	DEFINE_INPUTFUNC( FIELD_VOID, "StopFiring", InputStopFiring ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( func_50cal, CFunc50Cal );

void CFunc50Cal::MakeTracer( const Vector &vecTracerSrc, const trace_t &tr, int iTracerType )
{
	Vector vecOrigin;
	QAngle angAngles;
	m_hDynamicProp->GetAttachment( "muzzle", vecOrigin, angAngles );
	UTIL_ParticleTracer( "weapon_tracer_50cal", vecOrigin, tr.endpos, entindex(), -1, true );
}

void CFunc50Cal::InputStopFiring( inputdata_t &inputdata )
{
#ifdef _MSC_VER
	if ( m_hDynamicProp && m_iIdleSeq != -1 )
	{
		m_hDynamicProp->ResetSequence( m_iIdleSeq );
	}
#else
	CDynamicProp *pProp = m_hDynamicProp;
	if ( pProp && m_iIdleSeq != -1 )
	{
		pProp->ResetSequence( m_iIdleSeq );
	}
#endif
}

void CFunc50Cal::OnStartControlled()
{
#ifdef BMS_WIN32_SERVER
	BaseClass::OnStartControlled();
#endif
	EmitSound( "func_50cal.Deploy" );
	m_bReturning = false;
}

void CFunc50Cal::OnStopControlled()
{
#ifdef BMS_WIN32_SERVER
	BaseClass::OnStopControlled();
#endif
	EmitSound( "func_50cal.Retire" );
	m_bReturning = true;
	m_flReturnStartTime = gpGlobals->curtime;
}

void CFunc50Cal::Fire( int bulletCount, const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker, bool bIgnoreSpread )
{
	CDisablePredictionFiltering disabler;

	if ( m_hDynamicProp )
	{
		if ( m_iFireSeq != -1 )
		{
			m_hDynamicProp->ResetSequence( m_iFireSeq );
		}

		m_hDynamicProp->DoMuzzleFlash();
	}

	FireBulletsInfo_t info;
	info.m_iShots = bulletCount;
	info.m_vecSrc = barrelEnd;
	info.m_vecDirShooting = forward;
	info.m_vecSpread = g50CalSpread[m_spread];
	info.m_flDistance = 4096.0f;						// units; nothing further away is hit
	info.m_iAmmoType = GetAmmoDef()->Index( "50cal" );
	// With "bullet_damage" 0 a shot does the ammo's own damage, shipped: 6 (skill.cfg).
	info.m_flDamage = m_iBulletDamage;
	info.m_iPlayerDamage = m_iBulletDamageVsPlayer;
	info.m_pAttacker = pAttacker;
	info.m_pAdditionalIgnoreEnt = GetParent();
	info.m_iTracerFreq = 1;

	for ( int i = 0; i < bulletCount; i++ )
	{
		EmitSound( "func_50cal.Single" );

		if ( m_hDynamicProp )
		{
			CEffectData data;
			if ( m_hDynamicProp->GetAttachment( "eject", data.m_vOrigin, data.m_vAngles ) )
			{
				DispatchEffect( "ShellEject50CallFunTime", data );
			}
		}
	}

	trace_t tr;
	UTIL_TraceLine( barrelEnd, barrelEnd + info.m_vecDirShooting * MAX_TRACE_LENGTH, MASK_SHOT & ~CONTENTS_GRATE, this, COLLISION_GROUP_NONE, &tr );

	FireBullets( info );

	BaseClass::Fire( bulletCount, barrelEnd, forward, pAttacker, bIgnoreSpread );

	g_EventQueue.CancelEventOn( this, "StopFiring" );

	g_EventQueue.AddEvent( this, "StopFiring", variant_t(), 1.0f / m_fireRate, this, this );
}

void CFunc50Cal::StopControl()
{
	BaseClass::StopControl();
	SetNextThink( gpGlobals->curtime );
}

void CFunc50Cal::Precache()
{
	PrecacheModel( "models/props_marines/50cal_shell.mdl" );
	PrecacheParticleSystem( "func_50cal_impact" );
	PrecacheParticleSystem( "weapon_tracer_50cal" );

	PrecacheScriptSound( "func_50cal.Deploy" );
	PrecacheScriptSound( "func_50cal.Retire" );
	PrecacheScriptSound( "func_50cal.Single" );

	BaseClass::Precache();
}

void CFunc50Cal::Spawn()
{
	m_hDynamicProp = dynamic_cast< CDynamicProp * >( GetParent() );
	m_bReturning = false;
	m_angStartAngles = GetLocalAngles();

	if ( m_hDynamicProp )
	{
		m_hDynamicProp->SetModelScale( bm_50cal_scale.GetFloat() );
		m_iFireSeq = m_hDynamicProp->LookupSequence( "fire" );
		m_iIdleSeq = m_hDynamicProp->LookupSequence( "idle" );
	}

	if ( m_spread > MAX_FIRING_SPREADS )
	{
		m_spread = 0;
	}

	int nSpread = m_spread;
	BaseClass::Spawn();
	m_spread = nSpread;
}

void CFunc50Cal::Think()
{
	if ( m_hDynamicProp )
	{
		m_hDynamicProp->NotifyPositionChanged( GetParent() );
	}

	BaseClass::Think();

	if ( m_bReturning )
	{
		float flFraction = clamp( ( gpGlobals->curtime - m_flReturnStartTime ) * FUNC50CAL_RETURN_SPEED, 0.0f, 1.0f );
		SetLocalAngles( Lerp( flFraction, GetLocalAngles(), m_angStartAngles ) );

#ifdef _MSC_VER
		if ( flFraction == 1.0f )
		{
			m_bReturning = false;
		}
		else
		{
			SetNextThink( gpGlobals->curtime + gpGlobals->frametime );
		}
#else
		if ( flFraction != 1.0f )
		{
			SetNextThink( gpGlobals->curtime + gpGlobals->frametime );
		}
		else
		{
			m_bReturning = false;
		}
#endif
	}
}
