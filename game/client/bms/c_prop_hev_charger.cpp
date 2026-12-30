//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen HEV and radiation charger crystals (prop_hev_charger.cpp on the server): idle particles,
//			one charge beam per player being charged, screen overlay and color correction.
//
//=============================================================================//

#include "cbase.h"
#include "particles_new.h"
#include "colorcorrectionmgr.h"
#include "iviewrender.h"
#include "view.h"
#include "dt_utlvector_recv.h"
#include "materialsystem/imaterial.h"
#include "bms_codelights.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

enum
{
	CHARGER_STATE_NONE = 0,
	CHARGER_STATE_IDLE,
	CHARGER_STATE_COOLING,
	CHARGER_STATE_CHARGING,
	CHARGER_STATE_WARMING,
};

enum
{
	CHARGER_PARTICLE_CHARGE = 0,
	CHARGER_PARTICLE_GLOW,
	CHARGER_PARTICLE_IDLE,
	CHARGER_PARTICLE_IDLE_GLOW,
	CHARGER_PARTICLE_SPARK,
	CHARGER_PARTICLE_SPARK_B,
};

#define CHARGER_NUM_PARTICLES	6
#define CHARGER_NUM_ATTACHMENTS	1

class C_PropChargerBase;

class C_PropChargerBase : public C_BaseAnimating
{
public:
	DECLARE_CLASS( C_PropChargerBase, C_BaseAnimating );
	DECLARE_CLIENTCLASS();

	C_PropChargerBase() :
		m_flCCFadeInTime( 2.0f ),
		m_flCCFadeOutTime( 1.0f ),
		m_flCCWeight( 0.0f )
	{
		m_CCHandle = INVALID_CLIENT_CCHANDLE;
		m_flWarmUpTime = 0.0f;
		m_flCoolDownTime = 0.0f;
		m_flTransitionStart = 0.0f;
		m_flTransitionEnd = 0.0f;
		m_flLerp = 0.0f;
		m_bChargingPlayers = false;
		m_bOldChargingPlayers = false;
		m_iState = CHARGER_STATE_IDLE;
		SetDefLessFunc( m_Attachments );
		SetDefLessFunc( m_ChargeBeams );
		m_pLight = NULL;
	}

	virtual void Spawn();
	virtual void Precache();
	virtual void ClientThink();
	virtual void OnRestore();
	virtual void OnDataChanged( DataUpdateType_t updateType );
	virtual void UpdateOnRemove();

	virtual const char **GetParticleEffects() { return NULL; }
	virtual const char *GetOverlayMaterial() { return NULL; }
	virtual const char *GetColorCorrectionFile() { return NULL; }

	virtual bool CreateDynamicLight();
	virtual bool DestroyDynamicLight();
	virtual bool CreateParticles();
	virtual bool DestroyParticles();
	virtual void Initialize();
	virtual void Cleanup();
	virtual void StopChargingPlayers();
	virtual void UpdateChargingPlayers();
	virtual void AddChargingPlayer( EHANDLE &hPlayer );
	virtual void RemoveChargingPlayer( EHANDLE &hPlayer );


private:
	newCodeLight_Point_t *m_pLight;
	float				m_flWarmUpTime;
	float				m_flCoolDownTime;
	color32				m_WarmLightColor;
	color32				m_CoolLightColor;
	Vector				m_LightPosition;
	float				m_flLightIntensity;
	float				m_flLightRange;
	float				m_flLerp;
	Vector				m_vecStartColor;
	Vector				m_vecEndColor;
	float				m_flTransitionStart;
	float				m_flTransitionEnd;
	int					m_iState;
	bool				m_bChargingPlayers;
	bool				m_bOldChargingPlayers;
	CUtlVector<EHANDLE>	m_hChargingPlayers;
	CUtlMap<EHANDLE, CNewParticleEffect *> m_ChargeBeams;
	CUtlVector<CNewParticleEffect *> m_Effects;
	CUtlMap<int, int>	m_Attachments;
	ClientCCHandle_t	m_CCHandle;
	float				m_flCCFadeInTime;
	float				m_flCCFadeOutTime;
	float				m_flCCWeight;

	void ColorToLinear( const color32 &clr, Vector &vecOut );
	bool SetupAttachments();
};

void C_PropChargerBase::ColorToLinear( const color32 &clr, Vector &vecOut )
{
	vecOut.Init();
	vecOut.x = GammaToLinearFullRange( clr.r * ( 1.0f / 255.0f ) );
	vecOut.y = GammaToLinearFullRange( clr.g * ( 1.0f / 255.0f ) );
	vecOut.z = GammaToLinearFullRange( clr.b * ( 1.0f / 255.0f ) );
}

IMPLEMENT_CLIENTCLASS_DT( C_PropChargerBase, DT_PropChargerBase, CPropChargerBase )
	RecvPropVector( RECVINFO_NAME( m_vecNetworkOrigin, m_vecOrigin ) ),
	RecvPropVector( RECVINFO_NAME( m_angNetworkAngles, m_angRotation ) ),
	RecvPropFloat( RECVINFO( m_flWarmUpTime ) ),
	RecvPropFloat( RECVINFO( m_flCoolDownTime ) ),
	RecvPropInt( RECVINFO( m_WarmLightColor ) ),
	RecvPropInt( RECVINFO( m_CoolLightColor ) ),
	RecvPropBool( RECVINFO( m_bChargingPlayers ) ),
	RecvPropVector( RECVINFO( m_LightPosition ) ),
	RecvPropFloat( RECVINFO( m_flLightIntensity ) ),
	RecvPropFloat( RECVINFO( m_flLightRange ) ),
	RecvPropUtlVector( RECVINFO_UTLVECTOR( m_hChargingPlayers ), MAX_PLAYERS, RecvPropEHandle( NULL, 0, 0 ) ),
END_RECV_TABLE()

class C_PropHevCharger : public C_PropChargerBase
{
public:
	DECLARE_CLASS( C_PropHevCharger, C_PropChargerBase );
	DECLARE_CLIENTCLASS();

	virtual void Precache();

	virtual const char **GetParticleEffects();
	virtual const char *GetOverlayMaterial() { return "effects/xen_charger_hev_overlay"; }
	virtual const char *GetColorCorrectionFile() { return "materials/colorcorrection/xen_hevcharger_cc.raw"; }
};

IMPLEMENT_CLIENTCLASS_DT( C_PropHevCharger, DT_PropHevCharger, CPropHevCharger )
END_RECV_TABLE()

class C_PropRadiationCharger : public C_PropChargerBase
{
public:
	DECLARE_CLASS( C_PropRadiationCharger, C_PropChargerBase );
	DECLARE_CLIENTCLASS();

	virtual void Precache();

	virtual const char **GetParticleEffects();
	virtual const char *GetOverlayMaterial() { return "effects/xen_charger_radiation_overlay"; }
	virtual const char *GetColorCorrectionFile() { return "materials/colorcorrection/xen_radiationcharger_cc.raw"; }
};

IMPLEMENT_CLIENTCLASS_DT( C_PropRadiationCharger, DT_PropRadiationCharger, CPropRadiationCharger )
END_RECV_TABLE()

#ifdef LINUX
namespace EChargerSounds
{
	enum
	{
		CHARGER_SOUND_HUM = 0,
		CHARGER_SOUND_CHARGING,
		CHARGER_SOUND_CHARGED,

		NUM_CHARGER_SOUNDS
	};

	const char *CHARGING_SOUNDS_HEV[NUM_CHARGER_SOUNDS] =
	{
		"sfx.xen.crystal.hev_hum01",
		"sfx.xen.crystal.hev_charging01",
		"sfx.xen.crystal.hev_charged01",
	};

	const char *CHARGING_SOUNDS_RADIATION[NUM_CHARGER_SOUNDS] =
	{
		"sfx.xen.crystal.radiation_hum01",
		"sfx.xen.crystal.radiation_charging01",
		"sfx.xen.crystal.radiation_charged01",
	};
}
#endif

static const char *s_pszHevChargerParticles[CHARGER_NUM_PARTICLES] =
{
	"hev_crystal_charge",
	"hev_crystal_glow",
	"hev_crystal_idle",
	"hev_crystal_idle_glow",
	"hev_crystal_spark",
	"hev_crystal_spark_b",
};

static const char *s_pszRadiationChargerParticles[CHARGER_NUM_PARTICLES] =
{
	"uranium_crystal_charge",
	"uranium_crystal_glow",
	"uranium_crystal_idle",
	"uranium_crystal_idle_glow",
	"uranium_crystal_spark",
	"uranium_crystal_spark_b",
};

const char **C_PropHevCharger::GetParticleEffects()
{
	return s_pszHevChargerParticles;
}

const char **C_PropRadiationCharger::GetParticleEffects()
{
	return s_pszRadiationChargerParticles;
}


bool C_PropChargerBase::DestroyDynamicLight()
{
	if ( m_pLight )
	{
		g_NewRenderer.RemoveCodeLight( m_pLight );
		g_NewRenderer.FreeCodePointLight( m_pLight );
		m_pLight = NULL;
	}

	return true;
}

void C_PropChargerBase::Cleanup()
{
	if ( m_CCHandle )
	{
		g_pColorCorrectionMgr->RemoveColorCorrection( m_CCHandle );
		m_CCHandle = INVALID_CLIENT_CCHANDLE;
	}

	DestroyDynamicLight();
	DestroyParticles();
}

void C_PropChargerBase::ClientThink()
{
	if ( gpGlobals->frametime <= 0.0f )
		return;

	if ( m_iState != CHARGER_STATE_IDLE && m_iState != CHARGER_STATE_CHARGING )
	{
		float flDuration = 0.0f;
		int iNextState = CHARGER_STATE_NONE;
		if ( m_iState == CHARGER_STATE_COOLING )
		{
			flDuration = m_flCoolDownTime;
			iNextState = CHARGER_STATE_IDLE;
		}
		else if ( m_iState == CHARGER_STATE_WARMING )
		{
			flDuration = m_flWarmUpTime;
			iNextState = CHARGER_STATE_CHARGING;
		}

		float flLerp = m_flLerp;
		Vector vecColor = Lerp( flLerp, m_vecStartColor, m_vecEndColor );
		if ( m_pLight )
		{
			m_pLight->m_vecColor = vecColor;
		}

		m_flLerp = ( gpGlobals->curtime - m_flTransitionStart ) / flDuration;
		if ( gpGlobals->curtime >= m_flTransitionEnd )
		{
			m_iState = iNextState;
			m_flLerp = 0.0f;
		}
	}

	if ( m_iState == CHARGER_STATE_WARMING || m_iState == CHARGER_STATE_CHARGING )
	{
		if ( m_flCCWeight < 1.0f )
		{
			m_flCCWeight += gpGlobals->frametime / m_flCCFadeInTime;
			if ( m_flCCWeight >= 1.0f )
				m_flCCWeight = 1.0f;
			if ( m_CCHandle )
				g_pColorCorrectionMgr->SetColorCorrectionWeight( m_CCHandle, m_flCCWeight );
		}
		else
		{
			g_pColorCorrectionMgr->SetColorCorrectionWeight( m_CCHandle, m_flCCWeight );
		}
	}
	else if ( m_flCCWeight > 0.0f )
	{
		m_flCCWeight -= gpGlobals->frametime / m_flCCFadeOutTime;
		if ( m_flCCWeight < 0.0f )
			m_flCCWeight = 0.0f;
		if ( m_CCHandle )
			g_pColorCorrectionMgr->SetColorCorrectionWeight( m_CCHandle, m_flCCWeight );
	}
}

// Bug: only sets up a light that already exists, and nothing ever makes one. So the crystals give no light, and the
// keys lightintensity, lightrange, lightpos, warmlightcolor and coollightcolor do nothing.
bool C_PropChargerBase::CreateDynamicLight()
{
	if ( m_pLight )
	{
		m_pLight->m_bActive = true;
		CodeLightStyle( m_pLight ) = 5;
		ColorToLinear( m_CoolLightColor, m_pLight->m_vecColor );
		m_pLight->m_flMaxDist = m_flLightIntensity;
		CodeLightUnknown34( m_pLight ) = 1.0f;
		m_pLight->m_flRange = m_flLightRange;
		m_pLight->m_nUnknown34[1] = 1;
		g_NewRenderer.AddCodeLight( m_pLight );

		CodeLightSetOrigin( m_pLight, GetAbsOrigin() + m_LightPosition );
	}

	return m_pLight != NULL;
}

bool C_PropChargerBase::DestroyParticles()
{
	for ( int i = 0; i < m_Effects.Count(); i++ )
	{
		if ( m_Effects[i] )
		{
			ParticleProp()->StopEmissionAndDestroyImmediately( m_Effects[i] );
			m_Effects[i] = NULL;
		}
	}

	m_Effects.Purge();
	return true;
}

void C_PropChargerBase::UpdateChargingPlayers()
{
	for ( unsigned short i = m_ChargeBeams.FirstInorder(); i != m_ChargeBeams.LastInorder(); i = m_ChargeBeams.NextInorder( i ) )
	{
		EHANDLE hPlayer = m_ChargeBeams.Key( i );
		if ( m_hChargingPlayers.Find( hPlayer ) != -1 )
			continue;
		RemoveChargingPlayer( hPlayer );
	}

	for ( CUtlVector<EHANDLE>::iterator it = m_hChargingPlayers.begin(); it != m_hChargingPlayers.end(); ++it )
	{
		EHANDLE hPlayer = it->Get();
		if ( m_ChargeBeams.Find( hPlayer ) == m_ChargeBeams.InvalidIndex() )
		{
			AddChargingPlayer( hPlayer );
		}
	}
}

void C_PropChargerBase::StopChargingPlayers()
{
	m_hChargingPlayers.Purge();

	for ( unsigned short i = m_ChargeBeams.FirstInorder(); i != m_ChargeBeams.InvalidIndex(); i = m_ChargeBeams.NextInorder( i ) )
	{
		if ( m_ChargeBeams[i] )
		{
			m_ChargeBeams[i]->StopEmission( false, true, false );
		}
	}

	m_ChargeBeams.Purge();
}

bool C_PropChargerBase::CreateParticles()
{
	const char **ppszEffects = GetParticleEffects();
#ifdef _MSC_VER
	if ( !ppszEffects )
		return false;

	Vector vecOrigin;
	QAngle angles;
	GetAttachment( m_Attachments[0], vecOrigin, angles );

	for ( int i = 0; i < CHARGER_NUM_PARTICLES; i++ )
	{
		if ( i == CHARGER_PARTICLE_CHARGE )
			continue;

		const char *pszEffect = ppszEffects[i];
		if ( !pszEffect )
			continue;

		CNewParticleEffect *pEffect = ParticleProp()->Create( pszEffect, PATTACH_CUSTOMORIGIN, 0 );
		if ( pEffect )
		{
			pEffect->StopEmission( false, true, false );
			pEffect->SetControlPoint( 0, vecOrigin );
			m_Effects.AddToTail( pEffect );
		}
	}

	Vector vecForward, vecRight, vecUp;
	AngleVectors( angles, &vecForward, &vecRight, &vecUp );
	vecOrigin += vecUp * 64.0f;

	if ( m_Effects.Count() > 2 && m_Effects[2] )
	{
		m_Effects[2]->SetControlPoint( 0, vecOrigin );
	}

	return true;
#else
	if ( ppszEffects )
	{
		Vector vecOrigin;
		QAngle angles;
		GetAttachment( m_Attachments[0], vecOrigin, angles );

		for ( int i = 0; i < CHARGER_NUM_PARTICLES; i++ )
		{
			if ( i == CHARGER_PARTICLE_CHARGE )
				continue;

			const char *pszEffect = ppszEffects[i];
			if ( !pszEffect )
				continue;

			CNewParticleEffect *pEffect = ParticleProp()->Create( pszEffect, PATTACH_CUSTOMORIGIN, 0 );
			if ( pEffect )
			{
				pEffect->StopEmission( false, true, false );
				pEffect->SetControlPoint( 0, vecOrigin );
				m_Effects.AddToTail( pEffect );
			}
		}

		Vector vecForward, vecRight, vecUp;
		AngleVectors( angles, &vecForward, &vecRight, &vecUp );
		vecOrigin += vecUp * 64.0f;

		if ( m_Effects.Count() > 2 && m_Effects[2] )
		{
			m_Effects[2]->SetControlPoint( 0, vecOrigin );
		}

		return true;
	}

	return false;
#endif
}

void C_PropChargerBase::AddChargingPlayer( EHANDLE &hPlayer )
{
	const char *pszEffect = GetParticleEffects()[CHARGER_PARTICLE_CHARGE];
	CNewParticleEffect *pEffect = ParticleProp()->Create( pszEffect, PATTACH_CUSTOMORIGIN, 0 );
	if ( pEffect )
	{
		Vector vecOrigin;
		QAngle angles;
		GetAttachment( m_Attachments[0], vecOrigin, angles );
		pEffect->SetControlPoint( 0, vecOrigin );
		pEffect->SetControlPointEntity( 1, hPlayer.Get() );
		m_ChargeBeams.Insert( hPlayer, pEffect );
	}
}

void C_PropChargerBase::RemoveChargingPlayer( EHANDLE &hPlayer )
{
	unsigned short i = m_ChargeBeams.Find( hPlayer );
	if ( i != m_ChargeBeams.InvalidIndex() )
	{
		CNewParticleEffect *pEffect = m_ChargeBeams[i];
		pEffect->StopEmission( false, true, false );
		delete pEffect;
		m_ChargeBeams.Remove( hPlayer );
	}
}

bool C_PropChargerBase::SetupAttachments()
{
	static const char *s_pszAttachments[CHARGER_NUM_ATTACHMENTS] = { "beam" };
	for ( int i = 0; i < CHARGER_NUM_ATTACHMENTS; i++ )
	{
		const char *pszAttachment = s_pszAttachments[i];
		if ( !pszAttachment )
			continue;

		int iAttachment = LookupAttachment( pszAttachment );
		if ( iAttachment == -1 )
		{
			Warning( "Could not find attachment %s for charger.\n", pszAttachment );
			return false;
		}

		m_Attachments.Insert( i, iAttachment );
	}

	return true;
}

void C_PropChargerBase::Initialize()
{
	SetupAttachments();
	CreateDynamicLight();
	CreateParticles();

	if ( m_Effects.Count() )
	{
		// This is "idle_glow": the charge beam isn't in the list. The glow, idle and spark effects are made but never started.
		if ( m_Effects[2] )
		{
			m_Effects[2]->StartEmission();
		}

		if ( !m_CCHandle )
		{
			const char *pszFile = GetColorCorrectionFile();
			if ( pszFile )
			{
				char filename[MAX_PATH];
				Q_strncpy( filename, pszFile, MAX_PATH );

				m_CCHandle = g_pColorCorrectionMgr->AddColorCorrection( filename );
				SetNextClientThink( ( m_CCHandle != INVALID_CLIENT_CCHANDLE ) ? CLIENT_THINK_ALWAYS : CLIENT_THINK_NEVER );
			}
		}
	}
}

void C_PropChargerBase::OnRestore()
{
	BaseClass::OnRestore();

	OnDataChanged( DATA_UPDATE_CREATED );
	OnDataChanged( DATA_UPDATE_DATATABLE_CHANGED );
}

void C_PropChargerBase::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	// Win32 retail tests DATA_UPDATE_CREATED first; the Linux Scout client keeps the switch.
#ifdef _MSC_VER
	if ( updateType == DATA_UPDATE_CREATED )
	{
		Initialize();
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
	else if ( updateType == DATA_UPDATE_DATATABLE_CHANGED )
#else
	switch ( updateType )
	{
	case DATA_UPDATE_CREATED:
		Initialize();
		SetNextClientThink( CLIENT_THINK_ALWAYS );
		break;

	case DATA_UPDATE_DATATABLE_CHANGED:
#endif
	{
		if ( m_bChargingPlayers != m_bOldChargingPlayers )
		{
			int iOldState = m_iState;
			float flDuration;

			if ( m_bChargingPlayers )
			{
				m_iState = CHARGER_STATE_WARMING;
				flDuration = m_flWarmUpTime;
				ColorToLinear( m_CoolLightColor, m_vecStartColor );
				ColorToLinear( m_WarmLightColor, m_vecEndColor );

				const char *pszOverlay = GetOverlayMaterial();
				if ( pszOverlay )
				{
					IMaterial *pMaterial = materials->FindMaterial( pszOverlay, TEXTURE_GROUP_CLIENT_EFFECTS, false );
					if ( pMaterial && !pMaterial->IsErrorMaterial() )
					{
						view->SetScreenOverlayMaterial( pMaterial );
					}
				}
			}
			else
			{
				m_iState = CHARGER_STATE_COOLING;
				flDuration = m_flCoolDownTime;
				ColorToLinear( m_WarmLightColor, m_vecStartColor );
				ColorToLinear( m_CoolLightColor, m_vecEndColor );
				StopChargingPlayers();
				view->SetScreenOverlayMaterial( NULL );
			}

			m_bOldChargingPlayers = m_bChargingPlayers;
			m_flTransitionStart = gpGlobals->curtime;
			m_flTransitionEnd = gpGlobals->curtime + flDuration;

			if ( ( iOldState == CHARGER_STATE_WARMING && m_iState == CHARGER_STATE_COOLING ) ||
				( iOldState == CHARGER_STATE_COOLING && m_iState == CHARGER_STATE_WARMING ) )
			{
				m_vecStartColor = Lerp( 1.0f - m_flLerp, m_vecStartColor, m_vecEndColor );
				m_flTransitionEnd = gpGlobals->curtime + m_flLerp * flDuration;
			}

			m_flLerp = 0.0f;
		}

		if ( m_bChargingPlayers )
		{
			UpdateChargingPlayers();
		}
	}
#ifndef _MSC_VER
		break;
	}
#endif
}

void C_PropChargerBase::UpdateOnRemove()
{
	Cleanup();
	BaseClass::UpdateOnRemove();
}

void C_PropChargerBase::Spawn()
{
	BaseClass::Spawn();
	Precache();
}

void C_PropChargerBase::Precache()
{
	BaseClass::Precache();

	const char **ppszEffects = GetParticleEffects();
	for ( int i = 0; i < CHARGER_NUM_PARTICLES; i++ )
	{
		PrecacheParticleSystem( ppszEffects[i] );
	}

	PrecacheMaterial( GetOverlayMaterial() );
}

void C_PropHevCharger::Precache()
{
	BaseClass::Precache();

	const char **ppszEffects = GetParticleEffects();
	for ( int i = 0; i < CHARGER_NUM_PARTICLES; i++ )
	{
		PrecacheParticleSystem( ppszEffects[i] );
	}

	PrecacheMaterial( GetOverlayMaterial() );
	PrecacheMaterial( GetColorCorrectionFile() );
}

void C_PropRadiationCharger::Precache()
{
	BaseClass::Precache();

	const char **ppszEffects = GetParticleEffects();
	for ( int i = 0; i < CHARGER_NUM_PARTICLES; i++ )
	{
		PrecacheParticleSystem( ppszEffects[i] );
	}

	PrecacheMaterial( GetOverlayMaterial() );
	PrecacheMaterial( GetColorCorrectionFile() );
}
