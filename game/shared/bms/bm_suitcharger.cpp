//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Wall-mounted HEV suit charger (item_suitcharger). Speed, refill and keyvalues are in bm_basecharger.cpp.
//
//=============================================================================//

#include "cbase.h"
#include "bm_basecharger.h"

#ifndef CLIENT_DLL
#include "player.h"
#else
#include "newrenderer.h"
#include "bms_codelights.h"
#include "debugoverlay_shared.h"
#endif
#line 13

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

// Speed multiplier, 1 shipped (skill.cfg). A higher rate also empties it faster, so the total stays the same.
ConVar sk_charger_suit_rate( "sk_charger_suit_rate", "1", 0 );
ConVar sk_charger_suit_maxarmor( "sk_charger_suit_maxarmor", "100", 0 );	// stops at this much armor; not in skill.cfg

class CItem_SuitCharger : public CBaseCharger
{
public:
	DECLARE_CLASS( CItem_SuitCharger, CBaseCharger );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CItem_SuitCharger()
	{
		m_flPartialCharge = 0.0f;
	}

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual bool	ChargeEntity( CBaseEntity *pEntity );
	virtual void	ChargeSound( void );
	virtual void	DenySound( void );
	virtual void	SelectModel( void );

private:
	float			m_flPartialCharge;
};

LINK_ENTITY_TO_CLASS( item_suitcharger, CItem_SuitCharger );

BEGIN_DATADESC( CItem_SuitCharger )
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CItem_SuitCharger, DT_Item_SuitCharger )
END_SEND_TABLE()

void CItem_SuitCharger::Precache( void )
{
	BaseClass::Precache();

	PrecacheScriptSound( "item_suitcharger.Deny" );
	PrecacheScriptSound( "item_suitcharger.Start" );
}

bool CItem_SuitCharger::ChargeEntity( CBaseEntity *pEntity )
{
	CBasePlayer *pPlayer = ToBasePlayer( pEntity );
	if ( pPlayer && pPlayer->IsSuitEquipped() && pPlayer->ArmorValue() < sk_charger_suit_maxarmor.GetInt() )
	{
#ifdef _MSC_VER
		float flAmount = sk_charger_suit_rate.GetFloat() * m_flChargeRate * 0.5f;
#else
		float flAmount = m_flChargeRate * 0.5f * sk_charger_suit_rate.GetFloat();
#endif
		ChargeDecrement( flAmount );

		m_flPartialCharge += flAmount;
		if ( m_flPartialCharge > 0.9999f )
		{
			int nArmor = (int)m_flPartialCharge;
			m_flPartialCharge -= nArmor;
			pPlayer->IncrementArmorValue( nArmor, sk_charger_suit_maxarmor.GetInt() );
		}

		return true;
	}

	return false;
}

void CItem_SuitCharger::ChargeSound( void )
{
	EmitSound( "item_suitcharger.Start" );
}

void CItem_SuitCharger::DenySound( void )
{
	StopSound( "item_suitcharger.Start" );
	EmitSound( "item_suitcharger.Deny" );
}

void CItem_SuitCharger::Spawn( void )
{
	BaseClass::Spawn();
}

void CItem_SuitCharger::SelectModel( void )
{
	if ( UseCleanSkin() )
	{
		SetModelName( AllocPooledString( "models/props_blackmesa/hev_charger_clean.mdl" ) );
	}
	else
	{
		SetModelName( AllocPooledString( "models/props_blackmesa/hev_charger.mdl" ) );
	}
}

#else // !CLIENT_DLL

// The glow at the "dlight" attachment. Read when the light is made, so changes show after a map load.
ConVar cl_suitcharg_light_on( "cl_suitcharg_light_on", "1", 0, "" );
ConVar cl_suitcharg_light_col_R( "cl_suitcharg_light_col_R", "0", 0, "" );
ConVar cl_suitcharg_light_col_G( "cl_suitcharg_light_col_G", "225", 0, "" );
ConVar cl_suitcharg_light_col_B( "cl_suitcharg_light_col_B", "225", 0, "" );
ConVar cl_suitcharg_light_intensity( "cl_suitcharg_light_intensity", "32", 0, "" );
ConVar cl_suitcharg_light_range( "cl_suitcharg_light_range", "64", 0, "" );
ConVar cl_suitcharg_light_debug( "cl_suitcharg_light_debug", "0", 0, "" );

class C_Item_SuitCharger : public C_BaseCharger
{
public:
	DECLARE_CLASS( C_Item_SuitCharger, C_BaseCharger );
	DECLARE_CLIENTCLASS();
	DECLARE_DATADESC();

	C_Item_SuitCharger()
	{
		m_pLight = NULL;
	}

	virtual ~C_Item_SuitCharger();

	virtual void	Spawn( void );
	virtual void	OnRestore( void );
	virtual void	PostDataUpdate( DataUpdateType_t updateType );
	virtual void	OnDataChanged( DataUpdateType_t updateType );

	virtual float	GetFullChargeCycle( void ) { return 0.0f; }
	virtual float	GetEmptyChargeCycle( void ) { return 0.8333333f; }

private:
	inline void CreateLight( void );
	FORCEINLINE void UpdateLightPosition( void );

	newCodeLight_Point_t *m_pLight;
};

inline void C_Item_SuitCharger::CreateLight( void )
{
	if ( !cl_suitcharg_light_on.GetBool() || m_pLight )
		return;

	newCodeLight_Point_t *pLight = g_NewRenderer.CreateCodePointLight( 1 );
	if ( pLight )
	{
		pLight->m_bActive = true;
		pLight->m_nUnknown34[1] = 2;
		CodeLightSetOrigin( pLight, GetAbsOrigin() );
		pLight->m_vecColor.x = GammaToLinearFullRange( cl_suitcharg_light_col_R.GetFloat() / 255.0f );
		pLight->m_vecColor.y = GammaToLinearFullRange( cl_suitcharg_light_col_G.GetFloat() / 255.0f );
		pLight->m_vecColor.z = GammaToLinearFullRange( cl_suitcharg_light_col_B.GetFloat() / 255.0f );
		pLight->m_flMaxDist = cl_suitcharg_light_intensity.GetFloat();
		pLight->m_flRange = cl_suitcharg_light_range.GetFloat();
		pLight->m_nLightStyle = 0;
		pLight->m_nQualityLevel = 2;
		g_NewRenderer.AddCodeLight( pLight );
		m_pLight = pLight;
	}

	if ( cl_suitcharg_light_debug.GetBool() )
	{
		Vector vecOrigin = vec3_origin;
		QAngle angles;
		GetAttachment( LookupAttachment( "dlight" ), vecOrigin, angles );
		NDebugOverlay::Sphere( vecOrigin, 8.0f, 255, 0, 0, false, 15.0f );
	}
}

FORCEINLINE void C_Item_SuitCharger::UpdateLightPosition( void )
{
	Vector vecOrigin = vec3_origin;
	QAngle angles;
	GetAttachment( LookupAttachment( "dlight" ), vecOrigin, angles );

	CodeLightSetOrigin( m_pLight, vecOrigin );
}

C_Item_SuitCharger::~C_Item_SuitCharger()
{
	if ( m_pLight )
	{
		g_NewRenderer.RemoveCodeLight( m_pLight );
		g_NewRenderer.FreeCodePointLight( m_pLight );
		m_pLight = NULL;
	}
}

void C_Item_SuitCharger::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( m_pLight )
	{
		m_pLight->m_bActive = m_bOn;
		UpdateLightPosition();
	}
}

void C_Item_SuitCharger::PostDataUpdate( DataUpdateType_t updateType )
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

void C_Item_SuitCharger::OnRestore( void )
{
	BaseClass::OnRestore();

	CreateLight();
}

void C_Item_SuitCharger::Spawn( void )
{
	BaseClass::Spawn();

	CreateLight();
}

#define CItem_SuitCharger C_Item_SuitCharger

BEGIN_DATADESC( CItem_SuitCharger )
END_DATADESC()
#undef CItem_SuitCharger

IMPLEMENT_CLIENTCLASS( C_Item_SuitCharger, DT_Item_SuitCharger, CItem_SuitCharger )
BEGIN_RECV_TABLE( C_Item_SuitCharger, DT_Item_SuitCharger )
END_RECV_TABLE()

#endif // !CLIENT_DLL
