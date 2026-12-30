//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Wall-mounted health charger (item_healthcharger). Speed, refill and keyvalues are in bm_basecharger.cpp.
//
//=============================================================================//

#include "cbase.h"
#include "bm_basecharger.h"
#ifdef CLIENT_DLL
#include "newrenderer.h"
#include "bms_codelights.h"
#include "debugoverlay_shared.h"
#endif
#line 9

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

// Speed multiplier, 1 shipped (skill.cfg). A higher rate also empties it faster, so the total stays the same.
ConVar sk_charger_health_rate( "sk_charger_health_rate", "1", 0 );

class CItem_HealthCharger : public CBaseCharger
{
public:
	DECLARE_CLASS( CItem_HealthCharger, CBaseCharger );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CItem_HealthCharger()
	{
		m_flPartialCharge = 0.0f;
	}

	virtual void	Precache( void );
	virtual bool	ChargeEntity( CBaseEntity *pEntity );
	virtual void	ChargeSound( void );
	virtual void	DenySound( void );
	virtual void	SelectModel( void );

private:
	float			m_flPartialCharge;
};

LINK_ENTITY_TO_CLASS( item_healthcharger, CItem_HealthCharger );

BEGIN_DATADESC( CItem_HealthCharger )
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CItem_HealthCharger, DT_Item_HealthCharger )
END_SEND_TABLE()

void CItem_HealthCharger::Precache( void )
{
	BaseClass::Precache();

	PrecacheScriptSound( "item_healthcharger.Deny" );
	PrecacheScriptSound( "item_healthcharger.Start" );
}

bool CItem_HealthCharger::ChargeEntity( CBaseEntity *pEntity )
{
	CBasePlayer *pPlayer = ToBasePlayer( pEntity );
	if ( pPlayer && pPlayer->GetHealth() < pPlayer->GetMaxHealth() )
	{
#ifdef _MSC_VER
		float flAmount = sk_charger_health_rate.GetFloat() * m_flChargeRate * 0.5f;
#else
		float flAmount = m_flChargeRate * 0.5f * sk_charger_health_rate.GetFloat();
#endif
		ChargeDecrement( flAmount );

		m_flPartialCharge += flAmount;
		if ( m_flPartialCharge > 0.9999f )
		{
			int nHealth = (int)m_flPartialCharge;
			m_flPartialCharge -= nHealth;
			pPlayer->TakeHealth( nHealth, DMG_GENERIC );
		}

		return true;
	}

	return false;
}

void CItem_HealthCharger::ChargeSound( void )
{
	EmitSound( "item_healthcharger.Start" );
}

void CItem_HealthCharger::DenySound( void )
{
	StopSound( "item_healthcharger.Start" );
	EmitSound( "item_healthcharger.Deny" );
}

void CItem_HealthCharger::SelectModel( void )
{
	if ( UseCleanSkin() )
	{
		SetModelName( AllocPooledString( "models/props_blackmesa/health_charger_clean.mdl" ) );
	}
	else
	{
		SetModelName( AllocPooledString( "models/props_blackmesa/health_charger.mdl" ) );
	}
}

#else // !CLIENT_DLL

// The glow at the "dlight" attachment. Read when the light is made, so changes show after a map load.
ConVar cl_hpcharg_light_on( "cl_hpcharg_light_on", "1", FCVAR_CLIENTDLL, "" );
ConVar cl_hpcharg_light_col_R( "cl_hpcharg_light_col_R", "225", FCVAR_CLIENTDLL, "" );
ConVar cl_hpcharg_light_col_G( "cl_hpcharg_light_col_G", "0", FCVAR_CLIENTDLL, "" );
ConVar cl_hpcharg_light_col_B( "cl_hpcharg_light_col_B", "0", FCVAR_CLIENTDLL, "" );
ConVar cl_hpcharg_light_intensity( "cl_hpcharg_light_intensity", "32", FCVAR_CLIENTDLL, "" );
ConVar cl_hpcharg_light_range( "cl_hpcharg_light_range", "64", FCVAR_CLIENTDLL, "" );
ConVar cl_hpcharg_light_debug( "cl_hpcharg_light_debug", "0", 0, "" );

class C_Item_HealthCharger : public C_BaseCharger
{
public:
	DECLARE_CLASS( C_Item_HealthCharger, C_BaseCharger );
	DECLARE_CLIENTCLASS();
	DECLARE_DATADESC();

	C_Item_HealthCharger()
	{
		m_pLight = NULL;
	}

	virtual ~C_Item_HealthCharger();

	virtual void	Spawn( void );
	virtual void	OnRestore( void );
	virtual void	PostDataUpdate( DataUpdateType_t updateType );
	virtual void	OnDataChanged( DataUpdateType_t updateType );

	virtual float	GetFullChargeCycle( void ) { return 0.0f; }
	virtual float	GetEmptyChargeCycle( void ) { return 0.71428573f; }

private:
	inline void CreateLight( void );
	FORCEINLINE void UpdateLightPosition( void );

	newCodeLight_Point_t *m_pLight;
};

inline void C_Item_HealthCharger::CreateLight( void )
{
	if ( !cl_hpcharg_light_on.GetBool() || m_pLight )
		return;

	newCodeLight_Point_t *pLight = g_NewRenderer.CreateCodePointLight( 1 );
	if ( pLight )
	{
		pLight->m_bActive = true;
		pLight->m_nUnknown34[1] = 2;
		pLight->m_vecColor.x = GammaToLinearFullRange( cl_hpcharg_light_col_R.GetFloat() / 255.0f );
		pLight->m_vecColor.y = GammaToLinearFullRange( cl_hpcharg_light_col_G.GetFloat() / 255.0f );
		pLight->m_vecColor.z = GammaToLinearFullRange( cl_hpcharg_light_col_B.GetFloat() / 255.0f );
		pLight->m_flMaxDist = cl_hpcharg_light_intensity.GetFloat();
		pLight->m_flRange = cl_hpcharg_light_range.GetFloat();
		pLight->m_nLightStyle = 0;
		pLight->m_nQualityLevel = 2;
		g_NewRenderer.AddCodeLight( pLight );
		m_pLight = pLight;
	}

	if ( cl_hpcharg_light_debug.GetBool() )
	{
		Vector vecOrigin = vec3_origin;
		QAngle angles;
		GetAttachment( LookupAttachment( "dlight" ), vecOrigin, angles );
		NDebugOverlay::Sphere( vecOrigin, 8.0f, 255, 0, 0, false, 15.0f );
	}
}

FORCEINLINE void C_Item_HealthCharger::UpdateLightPosition( void )
{
	Vector vecOrigin = vec3_origin;
	QAngle angles;
	GetAttachment( LookupAttachment( "dlight" ), vecOrigin, angles );

	CodeLightSetOrigin( m_pLight, vecOrigin );
}

C_Item_HealthCharger::~C_Item_HealthCharger()
{
	if ( m_pLight )
	{
		g_NewRenderer.RemoveCodeLight( m_pLight );
		g_NewRenderer.FreeCodePointLight( m_pLight );
		m_pLight = NULL;
	}
}

void C_Item_HealthCharger::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( m_pLight )
	{
		m_pLight->m_bActive = m_bOn;
		UpdateLightPosition();
	}
}

void C_Item_HealthCharger::PostDataUpdate( DataUpdateType_t updateType )
{
	BaseClass::PostDataUpdate( updateType );

	CreateLight();
	if ( !m_pLight )
		return;

	Vector vecOrigin = vec3_origin;
	QAngle angles;
	GetAttachment( LookupAttachment( "dlight" ), vecOrigin, angles );

	CodeLightSetOrigin( m_pLight, vecOrigin );
}

void C_Item_HealthCharger::OnRestore( void )
{
	BaseClass::OnRestore();

	CreateLight();
}

void C_Item_HealthCharger::Spawn( void )
{
	BaseClass::Spawn();

	CreateLight();
}

#define CItem_HealthCharger C_Item_HealthCharger

BEGIN_DATADESC( CItem_HealthCharger )
END_DATADESC()
#undef CItem_HealthCharger

IMPLEMENT_CLIENTCLASS( C_Item_HealthCharger, DT_Item_HealthCharger, CItem_HealthCharger )
BEGIN_RECV_TABLE( C_Item_HealthCharger, DT_Item_HealthCharger )
END_RECV_TABLE()

#endif // !CLIENT_DLL
