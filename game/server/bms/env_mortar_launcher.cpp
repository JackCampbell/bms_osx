//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Launches mortar grenades at a target position or entity.
//
//=============================================================================//

#include "cbase.h"
#include "soundent.h"
#include "eventqueue.h"
#include "bms_basedetenator.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar sk_grenade_mortar_gravity;

ConVar debug_mortar_launcher( "debug_mortar_launcher", 0, 0 );

class CMortarLauncher : public CBaseEntity
{
	DECLARE_CLASS( CMortarLauncher, CBaseEntity );
	DECLARE_DATADESC();

public:
	CMortarLauncher()
	{
		m_iDefaultFireShells = 1;
		m_iPathOption = 1;
		m_flRadius = 128.0f;
		m_flRateOfFire = 10.0f;
		m_flFireDelay = 1.0f;
		m_flApexHeightRatio = 1.0f;
		m_flOverrideDamage = m_flOverrideDamageRadius = -1.0f;
		m_vTargetPosition.x = m_vTargetPosition.y = m_vTargetPosition.z = 0.0f;
		m_strMortarEntityName = AllocPooledString( "grenade_mortar_small" );
	}

	virtual void Precache( void )
	{
		UTIL_PrecacheOther( STRING( m_strMortarEntityName ) );
	}

	virtual void Spawn( void )
	{
		Precache();
		SetSolid( SOLID_NONE );
	}

	void InputLaunch( inputdata_t &inputdata )
	{
		if ( inputdata.value.Int() <= 0 )
			return;

		float flDuration = inputdata.value.Int() / m_flRateOfFire;

		CBaseEntity *pTarget = GetNextTarget();
		if ( pTarget )
		{
			m_vTargetPosition = pTarget->GetAbsOrigin();
		}

		for ( int i = inputdata.value.Int(); i > 0; i-- )
		{
			g_EventQueue.AddEvent( this, "FireSingle", variant_t(), flDuration / i + 1.0f, inputdata.pActivator, inputdata.pCaller );
		}

		CSoundEnt::InsertSound( SOUND_DANGER | SOUND_CONTEXT_MORTAR | SOUND_CONTEXT_PLAYER_VEHICLE, m_vTargetPosition, m_flRadius * 2.0f, inputdata.value.Int() * m_flRateOfFire, this );
	}

	void InputLaunchDefault( inputdata_t &inputdata )
	{
		inputdata.value.SetInt( m_iDefaultFireShells );
		InputLaunch( inputdata );
	}

	bool IsSpecialMap() const
	{
		return FStrEq( STRING( gpGlobals->mapname ), "test_mortar_field" ) ||
			   FStrEq( STRING( gpGlobals->mapname ), "test_mortar_bounce_v2" ) ||
			   FStrEq( STRING( gpGlobals->mapname ), "bm_c2a5i" );
	}

	void ComputeVelocity( Vector &vecStart, Vector &vecEnd, Vector &vecVelocity )
	{
		switch ( m_iPathOption )
		{
		case 0:
		{
			Vector vecMidpoint = vecStart + ( vecEnd - vecStart ) * 0.5f;

			if ( debug_mortar_launcher.GetBool() )
			{
				NDebugOverlay::Box( vecStart, Vector( -4, -4, -4 ), Vector( 4, 4, 4 ), 255, 0, 0, 255, 10.0f );
				NDebugOverlay::Text( vecStart, "Start", false, 10.0f );
				NDebugOverlay::Line( vecStart, vecMidpoint, 0, 255, 0, true, 10.0f );
				NDebugOverlay::Box( vecMidpoint, Vector( -4, -4, -4 ), Vector( 4, 4, 4 ), 255, 0, 0, 255, 10.0f );
				NDebugOverlay::Text( vecMidpoint, "Midpoint", false, 10.0f );
				NDebugOverlay::Line( vecMidpoint, vecEnd, 0, 255, 0, true, 10.0f );
				NDebugOverlay::Box( vecEnd, Vector( -4, -4, -4 ), Vector( 4, 4, 4 ), 255, 0, 0, 255, 10.0f );
				NDebugOverlay::Text( vecEnd, "End", false, 10.0f );
			}

			trace_t tr;
			if ( !IsSpecialMap() )
			{
				UTIL_TraceLine( vecMidpoint, vecMidpoint + Vector( 0, 0, MAX_TRACE_LENGTH ), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr );
			}
			else
			{
				Vector vecTraceStart = vecMidpoint;
				do
				{
					UTIL_TraceLine( vecTraceStart, vecTraceStart + Vector( 0, 0, MAX_TRACE_LENGTH ), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr );
					if ( !( tr.surface.flags & SURF_SKY ) )
					{
						vecTraceStart += Vector( 0, 0, 256.0f );
					}
				}
				while ( !( tr.surface.flags & SURF_SKY ) );
			}

			if ( debug_mortar_launcher.GetBool() )
			{
				NDebugOverlay::Line( vecMidpoint, vecMidpoint + Vector( 0, 0, MAX_TRACE_LENGTH ), 0, 0, 255, true, 10.0f );
				NDebugOverlay::Text( vecMidpoint + Vector( 0, 0, 128 ), "Midpoint trace", false, 10.0f );
				NDebugOverlay::Box( tr.endpos, Vector( -4, -4, -4 ), Vector( 4, 4, 4 ), 128, 128, 128, 255, 10.0f );
				NDebugOverlay::Text( tr.endpos, "Trace #1 end position", false, 10.0f );
			}

			float flMaxHeight = tr.endpos.z;
			float flApexHeight = vecMidpoint.z + fabs( tr.startpos.z - flMaxHeight ) * m_flApexHeightRatio;

			Vector vecApex = vecMidpoint;
			for ( float flApexLerp = 0.0f; flApexLerp <= 1.0f; flApexLerp += 0.25f )
			{
				vecApex.z = RemapValClamped( flApexLerp, 0.0f, 1.0f, flApexHeight, flMaxHeight );

				trace_t trUp, trDown;
				UTIL_TraceLine( vecStart, vecApex, MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &trUp );
				UTIL_TraceLine( vecApex, vecEnd, MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &trDown );

				if ( trUp.fraction >= 1.0f - FLT_EPSILON && trDown.fraction >= 1.0f - FLT_EPSILON )
					break;
			}

			float flHeightUp = fabs( vecApex.z - vecStart.z );
			float flHeightDown = fabs( vecApex.z - vecEnd.z );
			float flGravity = sk_grenade_mortar_gravity.GetFloat();
#ifdef _MSC_VER
			float flTimeUp = FastSqrt( flHeightUp / ( 0.5f * flGravity ) );
			float flTimeDown = FastSqrt( flHeightDown / ( 0.5f * flGravity ) );
#else
			float flTimeUp = sqrt( flHeightUp / ( 0.5 * flGravity ) );
			float flTimeDown = sqrt( flHeightDown / ( 0.5 * flGravity ) );
#endif
			float flTime = flTimeUp + flTimeDown;

			vecVelocity = ( vecEnd - vecStart ) / flTime;
			vecVelocity.z = flGravity * flTimeUp;
			break;
		}
		case 1:
		{
			float flGravity = sk_grenade_mortar_gravity.GetFloat();
#ifdef _MSC_VER
			float flTime = FastSqrt( fabs( vecEnd.z - vecStart.z ) / ( 0.5f * flGravity ) );
#else
			float flTime = sqrt( fabs( vecEnd.z - vecStart.z ) / ( 0.5 * flGravity ) );
#endif

			vecVelocity = ( vecEnd - vecStart ) / flTime;
			vecVelocity.z += flGravity * 0.5f * flTime;
			break;
		}
		default:
		{
			vecVelocity = vecEnd - vecStart;
			VectorNormalize( vecVelocity );
			vecVelocity *= 4000.0f;
			break;
		}
		}
	}

	void InputFireSingle( inputdata_t &inputdata )
	{
		Vector vecTarget;
		Vector vecStart;
		if ( !IsSpecialMap() )
		{
			Vector vecRand( RandomFloat( -m_flRadius, m_flRadius ), RandomFloat( -m_flRadius, m_flRadius ), 0.0f );
			VectorAdd( m_vTargetPosition, vecRand, vecTarget );

			Vector vecOffset;
			vecOffset.Random( -m_flRadius, m_flRadius );
			vecOffset *= 0.5f;
			VectorAdd( GetAbsOrigin(), vecOffset, vecStart );
		}
		else
		{
			vecTarget = m_vTargetPosition;
			vecStart = GetAbsOrigin();
		}

		Vector vecVelocity;
		ComputeVelocity( vecStart, vecTarget, vecVelocity );

		QAngle angAngles;
		VectorAngles( vecVelocity, angAngles );

		Vector vecAngVelocity( 0, 0, 0 );
		BMDetenatorID iDetonatorID = DETENATOR_MORTAR_SMALL;
		if ( !strcmp( STRING( m_strMortarEntityName ), "grenade_mortar_large" ) )
			iDetonatorID = DETENATOR_MORTAR_LARGE;
		CBlackMesaBaseDetonator *pGrenade = CBlackMesaBaseDetonator::Create( iDetonatorID, vecStart, angAngles, vecVelocity, vecAngVelocity, (CBaseCombatCharacter *)this );
		if ( pGrenade )
		{
			if ( m_flOverrideDamage > 0.0f )
			{
				variant_t value;
				value.SetFloat( m_flOverrideDamage );
				pGrenade->AcceptInput( "overridedamage", this, this, value, 0 );
			}

			if ( m_flOverrideDamageRadius > 0.0f )
			{
				variant_t value;
				value.SetFloat( m_flOverrideDamageRadius );
				pGrenade->AcceptInput( "overridedamageradius", this, this, value, 0 );
			}
		}
	}

private:
	int			m_iDefaultFireShells;
	int			m_iPathOption;
	float		m_flRadius;
	float		m_flRateOfFire;
	float		m_flFireDelay;
	float		m_flApexHeightRatio;
	float		m_flOverrideDamage;
	float		m_flOverrideDamageRadius;
	Vector		m_vTargetPosition;
	string_t	m_strMortarEntityName;
};

BEGIN_DATADESC( CMortarLauncher )
	DEFINE_INPUTFUNC( FIELD_INTEGER, "Launch", InputLaunch ),
	DEFINE_INPUTFUNC( FIELD_VOID, "LaunchDefault", InputLaunchDefault ),
	DEFINE_INPUTFUNC( FIELD_VOID, "FireSingle", InputFireSingle ),
	DEFINE_KEYFIELD( m_vTargetPosition, FIELD_VECTOR, "vtarget" ),
	DEFINE_KEYFIELD( m_flRadius, FIELD_FLOAT, "radius" ),
	DEFINE_KEYFIELD( m_flRateOfFire, FIELD_FLOAT, "rateoffire" ),
	DEFINE_KEYFIELD( m_flFireDelay, FIELD_FLOAT, "firedelay" ),
	DEFINE_KEYFIELD( m_iPathOption, FIELD_INTEGER, "pathoption" ),
	DEFINE_KEYFIELD( m_flApexHeightRatio, FIELD_FLOAT, "apexheightratio" ),
	DEFINE_KEYFIELD( m_iDefaultFireShells, FIELD_INTEGER, "fireshellscount" ),
	DEFINE_KEYFIELD( m_flOverrideDamage, FIELD_FLOAT, "override_damage" ),
	DEFINE_KEYFIELD( m_flOverrideDamageRadius, FIELD_FLOAT, "override_damageradius" ),
	DEFINE_KEYFIELD( m_strMortarEntityName, FIELD_STRING, "grenadeentityname" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( env_mortar_launcher, CMortarLauncher );
