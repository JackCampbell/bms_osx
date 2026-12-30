//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Pickups with a small code light (battery, ammo box, ammo canister). Color, brightness and flicker come from
//			the presets "ItemBattery" and "ItemAmmoBox" in cfg/dynlightscript.txt; the range is 48 units.
//
//=============================================================================//

#include "cbase.h"
#include "c_baseanimating.h"
#include "gamerules.h"
#include "bms_codelights.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_BasePickup : public C_BaseAnimating
{
public:
	DECLARE_CLASS( C_BasePickup, C_BaseAnimating );
	DECLARE_CLIENTCLASS();

	C_BasePickup();
};

IMPLEMENT_CLIENTCLASS_DT( C_BasePickup, DT_BasePickup, CBasePickup )
	RecvPropVector( RECVINFO_NAME( m_vecNetworkOrigin, m_vecOrigin ) ),
	RecvPropVector( RECVINFO_NAME( m_angNetworkAngles, m_angRotation ) ),
END_RECV_TABLE()

C_BasePickup::C_BasePickup()
{
}

ConVar cl_battery_dlights( "cl_battery_dlights", "1", FCVAR_ARCHIVE );	// single player only, no light in multiplayer

class C_Item_Battery : public C_BasePickup
{
public:
	DECLARE_CLASS( C_Item_Battery, C_BasePickup );
	DECLARE_CLIENTCLASS();

	C_Item_Battery() : m_pLight( NULL )
	{
		g_NewRenderer.GetLightPreset( "ItemBattery", (color32 *)&m_LightColor, &m_flLightIntensity, &m_nLightStyle );
	}

	virtual ~C_Item_Battery()
	{
		if ( m_pLight )
		{
			g_NewRenderer.RemoveCodeLight( m_pLight );
			g_NewRenderer.FreeCodePointLight( m_pLight );
			m_pLight = NULL;
		}
	}

	virtual void CreateLightEffects( void );

private:
	newCodeLight_Point_t *m_pLight;
	Color m_LightColor;
	float m_flLightIntensity;
	int m_nLightStyle;
};

IMPLEMENT_CLIENTCLASS_DT( C_Item_Battery, DT_Item_Battery, CItem_Battery )
END_RECV_TABLE()

void C_Item_Battery::CreateLightEffects( void )
{
	if ( !cl_battery_dlights.GetBool() || g_pGameRules->IsMultiplayer() )
		return;

	if ( !m_pLight )
	{
		m_pLight = g_NewRenderer.CreateCodePointLight( 1 );
		if ( m_pLight )
		{
			m_pLight->m_bActive = true;
			m_pLight->m_nUnknown34[1] = 2;
			m_pLight->m_vecColor.x = GammaToLinearFullRange( m_LightColor.r() / 255.0f );
			m_pLight->m_vecColor.y = GammaToLinearFullRange( m_LightColor.g() / 255.0f );
			m_pLight->m_vecColor.z = GammaToLinearFullRange( m_LightColor.b() / 255.0f );
			m_pLight->m_flMaxDist = m_flLightIntensity;
			CodeLightStyle( m_pLight ) = m_nLightStyle;
			m_pLight->m_bHasCookie = true;
			m_pLight->m_CookieTexture.Init( materials->FindTexture( "lights/lightcookie_battery.vtf", TEXTURE_GROUP_CLIENT_EFFECTS ) );
			m_pLight->m_flRange = 48.0f;
			g_NewRenderer.AddCodeLight( m_pLight );
		}
	}

	if ( m_pLight )
	{
		CodeLightSetOrigin( m_pLight, GetAbsOrigin() );
		VMatrix matLight = SetupMatrixOrgAngles( GetAbsOrigin(), GetAbsAngles() );
		matLight.InverseGeneral( m_pLight->m_matCookie );
	}

	SetNextClientThink( CLIENT_THINK_ALWAYS );
}

ConVar cl_ammo_box_dlights( "cl_ammo_box_dlights", "1", FCVAR_ARCHIVE );	// ammo canisters too

class C_AmmoBox : public C_BasePickup
{
public:
	DECLARE_CLASS( C_AmmoBox, C_BasePickup );
	DECLARE_CLIENTCLASS();

	C_AmmoBox() : m_pLight( NULL )
	{
		g_NewRenderer.GetLightPreset( "ItemAmmoBox", (color32 *)&m_LightColor, &m_flLightIntensity, &m_nLightStyle );
	}

	virtual ~C_AmmoBox()
	{
		if ( m_pLight )
		{
			g_NewRenderer.RemoveCodeLight( m_pLight );
			g_NewRenderer.FreeCodePointLight( m_pLight );
			m_pLight = NULL;
		}
	}

	virtual void CreateLightEffects( void );

private:
	newCodeLight_Point_t *m_pLight;
	Color m_LightColor;
	float m_flLightIntensity;
	int m_nLightStyle;
};

IMPLEMENT_CLIENTCLASS_DT( C_AmmoBox, DT_AmmoBox, CAmmoBox )
END_RECV_TABLE()

void C_AmmoBox::CreateLightEffects( void )
{
	if ( !cl_ammo_box_dlights.GetBool() )
		return;

	if ( !m_pLight )
	{
		m_pLight = g_NewRenderer.CreateCodePointLight( 1 );
		if ( m_pLight )
		{
			m_pLight->m_bActive = true;
			m_pLight->m_nUnknown34[1] = 2;
			m_pLight->m_vecColor.x = GammaToLinearFullRange( m_LightColor.r() / 255.0f );
			m_pLight->m_vecColor.y = GammaToLinearFullRange( m_LightColor.g() / 255.0f );
			m_pLight->m_vecColor.z = GammaToLinearFullRange( m_LightColor.b() / 255.0f );
			m_pLight->m_flMaxDist = m_flLightIntensity;
			CodeLightStyle( m_pLight ) = m_nLightStyle;
			m_pLight->m_flRange = 48.0f;
			g_NewRenderer.AddCodeLight( m_pLight );
		}
	}

	if ( m_pLight )
	{
		Vector vecOrigin;
		GetAttachment( "w_weaponbox_dlight", vecOrigin );
		CodeLightSetOrigin( m_pLight, vecOrigin );
	}

	SetNextClientThink( CLIENT_THINK_ALWAYS );
}

class C_AmmoCanister final : public C_AmmoBox
{
public:
	DECLARE_CLASS( C_AmmoCanister, C_BasePickup );
	DECLARE_CLIENTCLASS();
};

IMPLEMENT_CLIENTCLASS_DT( C_AmmoCanister, DT_Item_Ammo_Canister, CAmmoCanister )
END_RECV_TABLE()
