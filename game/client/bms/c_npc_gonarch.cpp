//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Gonarch (cavern light, bleeding particles)
//
//=============================================================================//

#include "cbase.h"
#include "c_ai_basenpc.h"
#include "bms_codelights.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_NPC_Gonarch : public C_AI_BaseNPC
{
public:
	DECLARE_CLASS( C_NPC_Gonarch, C_AI_BaseNPC );
	DECLARE_CLIENTCLASS();
	DECLARE_DATADESC();

	C_NPC_Gonarch()
	{
		m_pLight = NULL;
	}

	virtual ~C_NPC_Gonarch()
	{
		RemoveLight();
	}

	virtual void ClientThink( void );
	virtual void OnDataChanged( DataUpdateType_t updateType );
	virtual void UpdateBleedingEffect( void );

	void RemoveLight( void );

private:
	bool m_bCavernBreed;
	bool m_bInCavern;
	newCodeLight_Point_t *m_pLight;
	unsigned char m_iBleedingLevel;
	unsigned char m_iLastBleedingLevel;
	CNewParticleEffect *m_pBleedEffect;
};

BEGIN_DATADESC( C_NPC_Gonarch )
END_DATADESC()

IMPLEMENT_CLIENTCLASS_DT( C_NPC_Gonarch, DT_NPC_Gonarch, CNPC_Gonarch )
	RecvPropBool( RECVINFO( m_bCavernBreed ) ),
	RecvPropBool( RECVINFO( m_bInCavern ) ),
	RecvPropInt( RECVINFO( m_iBleedingLevel ) ),
END_RECV_TABLE()

void C_NPC_Gonarch::UpdateBleedingEffect( void )
{
	CParticleProperty *pProp = ParticleProp();

	if ( m_pBleedEffect )
	{
		pProp->StopEmission( m_pBleedEffect );
		m_pBleedEffect = NULL;
	}

	switch ( m_iBleedingLevel )
	{
	case 1:
		m_pBleedEffect = pProp->Create( "blood_Gonarch_injured_light", PATTACH_ABSORIGIN_FOLLOW, 0 );
		if ( m_pBleedEffect )
		{
			pProp->AddControlPoint( m_pBleedEffect, 1, this, PATTACH_ABSORIGIN_FOLLOW );
		}
		break;

	case 2:
		m_pBleedEffect = pProp->Create( "blood_Gonarch_injured_heavy", PATTACH_ABSORIGIN_FOLLOW, 0 );
		if ( m_pBleedEffect )
		{
			pProp->AddControlPoint( m_pBleedEffect, 1, this, PATTACH_ABSORIGIN_FOLLOW );
		}
		break;
	}

	m_iLastBleedingLevel = m_iBleedingLevel;
}

void C_NPC_Gonarch::ClientThink( void )
{
	if ( !m_pLight )
	{
		m_pLight = g_NewRenderer.CreateCodePointLight( 1 );
		if ( m_pLight )
		{
			m_pLight->m_bActive = true;
			m_pLight->m_nUnknown34[1] = 2;
			m_pLight->m_vecColor.x = GammaToLinearFullRange( 220.0f / 255.0f );
			m_pLight->m_vecColor.y = GammaToLinearFullRange( 255.0f / 255.0f );
			m_pLight->m_vecColor.z = GammaToLinearFullRange( 80.0f / 255.0f );
			m_pLight->m_flMaxDist = 256.0f;
			m_pLight->m_flRange = 180.0f;
			g_NewRenderer.AddCodeLight( m_pLight );
		}
	}

	if ( m_pLight )
	{
		CodeLightSetOrigin( m_pLight, GetAbsOrigin() );
	}

	BaseClass::ClientThink();
}

void C_NPC_Gonarch::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( updateType == DATA_UPDATE_CREATED && m_bCavernBreed && m_bInCavern )
	{
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}

	if ( m_iBleedingLevel != m_iLastBleedingLevel )
	{
		UpdateBleedingEffect();
	}
}

void C_NPC_Gonarch::RemoveLight( void )
{
	if ( m_pLight )
	{
		g_NewRenderer.RemoveCodeLight( m_pLight );
		g_NewRenderer.FreeCodePointLight( m_pLight );
		m_pLight = NULL;
	}
}
