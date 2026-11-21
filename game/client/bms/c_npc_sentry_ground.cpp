//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Ground sentry gun (muzzle flash particle and light)
//
//=============================================================================//

#include "cbase.h"
#include "c_ai_basenpc.h"
#include "particles_new.h"
#include "bms_codelights.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar muzzleflash_light;

ConVar sk_npc_sentry_gun_muzzle_flash_time( "sk_npc_sentry_gun_muzzle_flash_time", "0.2", FCVAR_CHEAT );

class C_NPC_Sentry_Ground : public C_AI_BaseNPC
{
public:
	DECLARE_CLASS( C_NPC_Sentry_Ground, C_AI_BaseNPC );
	DECLARE_CLIENTCLASS();
	DECLARE_DATADESC();

	C_NPC_Sentry_Ground();

	virtual void Precache( void );
	virtual void Spawn( void );
	virtual void ProcessMuzzleFlashEvent( void );
	virtual void ClientThink( void );

private:
	void StartMuzzleFlash( void );
	void StopMuzzleFlash( void )
	{
		if ( m_pMuzzleFlash )
		{
			m_pMuzzleFlash->StopEmission();
			m_pMuzzleFlash->SetRemoveFlag();
			m_pMuzzleFlash = NULL;
		}
	}

	int m_iMuzzleAttachment;
	float m_flMuzzleFlashEndTime;
	CNewParticleEffect *m_pMuzzleFlash;
	Color m_LightColor;
	float m_flLightIntensity;
	int m_nLightStyle;
};

BEGIN_DATADESC( C_NPC_Sentry_Ground )
END_DATADESC()

IMPLEMENT_CLIENTCLASS_DT( C_NPC_Sentry_Ground, DT_NPC_Sentry_Ground, CNPC_Sentry_Ground )
END_RECV_TABLE()

C_NPC_Sentry_Ground::C_NPC_Sentry_Ground()
{
	m_iMuzzleAttachment = -1;
	m_pMuzzleFlash = NULL;
	m_flMuzzleFlashEndTime = 0;
	g_NewRenderer.GetLightPreset( "SentryGround", (color32 *)&m_LightColor, &m_flLightIntensity, &m_nLightStyle );
}

void C_NPC_Sentry_Ground::Precache( void )
{
	BaseClass::Precache();

	PrecacheParticleSystem( "npc_sentry_ground_muzzleflash" );
	PrecacheModel( "models/NPCs/sentry_ground.mdl" );
}

void C_NPC_Sentry_Ground::Spawn( void )
{
	BaseClass::Spawn();

	SetModel( "models/NPCs/sentry_ground.mdl" );
	m_iMuzzleAttachment = LookupAttachment( "muzzle" );
	SetNextClientThink( CLIENT_THINK_ALWAYS );
}

void C_NPC_Sentry_Ground::StartMuzzleFlash( void )
{
	m_flMuzzleFlashEndTime = gpGlobals->curtime + sk_npc_sentry_gun_muzzle_flash_time.GetFloat();
	m_pMuzzleFlash = ParticleProp()->Create( "npc_sentry_ground_muzzleflash", PATTACH_POINT_FOLLOW, m_iMuzzleAttachment );
	if ( m_pMuzzleFlash )
	{
		m_pMuzzleFlash->SetControlPointEntity( 0, this );
	}
}

void C_NPC_Sentry_Ground::ProcessMuzzleFlashEvent( void )
{
	Vector vecOrigin;
	if ( m_iMuzzleAttachment == -1 )
		return;

	StopMuzzleFlash();
	StartMuzzleFlash();

	if ( muzzleflash_light.GetBool() )
	{
		QAngle angAngles;
		GetAttachment( m_iMuzzleAttachment, vecOrigin, angAngles );

		newCodeLight_Point_t *pLight = g_NewRenderer.CreateCodePointLight( 1 );
		if ( pLight )
		{
			pLight->m_bActive = true;
			pLight->m_nUnknown34[1] = 0;
			CodeLightSetOrigin( pLight, vecOrigin );
			pLight->m_flRange = random->RandomInt( 32, 64 );
			pLight->m_vecColor.x = GammaToLinearFullRange( m_LightColor.r() / 255.0f );
			pLight->m_vecColor.y = GammaToLinearFullRange( m_LightColor.g() / 255.0f );
			pLight->m_vecColor.z = GammaToLinearFullRange( m_LightColor.b() / 255.0f );
			pLight->m_flMaxDist = m_flLightIntensity;
			CodeLightStyle( pLight ) = m_nLightStyle;
			CodeLightDieTime( pLight ) = m_flMuzzleFlashEndTime;
			g_NewRenderer.AddCodeLight( pLight );
		}
	}
}

void C_NPC_Sentry_Ground::ClientThink( void )
{
	if ( m_flMuzzleFlashEndTime <= gpGlobals->curtime )
	{
		StopMuzzleFlash();
	}
}
