//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen healing pool (env_xen_healpool) and healing shower (env_xen_healshower, broken: don't use it)
//
//=============================================================================//

#include "cbase.h"

#ifndef CLIENT_DLL
#include "particle_system.h"
#include "soundenvelope.h"
#include "ai_squadslot.h"
#include "npc_xort.h"
#else
#include "colorcorrectionmgr.h"
#endif
#line 15

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar mat_colcorrection_disableentities( "mat_colcorrection_disableentities", "0", 0, "Disable map color-correction entities" );

#ifndef CLIENT_DLL

class CPropXenHealPool : public CBaseAnimating
{
public:
	DECLARE_CLASS( CPropXenHealPool, CBaseAnimating );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CPropXenHealPool();
	virtual ~CPropXenHealPool();

	virtual void	Precache( void );
	virtual void	Spawn( void );

	virtual void Activate( void )
	{
		CPASAttenuationFilter filter( this );
		CSoundEnvelopeController &controller = CSoundEnvelopeController::GetController();
		m_sndIdle = controller.SoundCreate( filter, entindex(), "sfx.xen.healingpool.idle" );
		if ( m_sndIdle )
		{
			CSoundEnvelopeController::GetController().Play( m_sndIdle, 1.0f, 100 );
		}

		BaseClass::Activate();
	}

	virtual void	StartTouch( CBaseEntity *pOther );
	virtual void	Touch( CBaseEntity *pOther );
	virtual void	EndTouch( CBaseEntity *pOther );

protected:
	CNetworkVar( float, m_fHealRate );
	float			m_flHealAccumulator;
	float			m_flLastTouchTime;
	CParticleSystem	*m_pParticleSystem;
	CSoundPatch		*m_sndIdle;
};

class CPropXenHealShower : public CPropXenHealPool
{
public:
	DECLARE_CLASS( CPropXenHealShower, CPropXenHealPool );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void	Precache( void );
	virtual void	Spawn( void );

	virtual void	StartTouch( CBaseEntity *pOther );
	virtual void	Touch( CBaseEntity *pOther );
	virtual void	EndTouch( CBaseEntity *pOther );
};

void CPropXenHealPool::Touch( CBaseEntity *pOther )
{
	if ( pOther && pOther->IsPlayer() )
	{
		if ( m_flLastTouchTime > 0 && !engine->IsPaused() )
		{
			// "healRate" is health per second, 1 if the map doesn't set it. Players in the same pool share it.
			m_flHealAccumulator += ( gpGlobals->realtime - m_flLastTouchTime ) * m_fHealRate;
			if ( m_flHealAccumulator > 1.0f )
			{
				float flHeal = (int)m_flHealAccumulator;
				pOther->TakeHealth( flHeal, DMG_GENERIC );
				m_flHealAccumulator -= flHeal;
			}
		}

		m_flLastTouchTime = gpGlobals->realtime;
	}
}

IMPLEMENT_SERVERCLASS_ST( CPropXenHealPool, DT_PropXenHealPool )
	SendPropFloat( SENDINFO( m_fHealRate ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CPropXenHealPool )
	DEFINE_KEYFIELD( m_fHealRate, FIELD_FLOAT, "healRate" ),
	DEFINE_SOUNDPATCH( m_sndIdle ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( env_xen_healpool, CPropXenHealPool );

IMPLEMENT_SERVERCLASS_ST( CPropXenHealShower, DT_PropXenHealShower )
END_SEND_TABLE()

BEGIN_DATADESC( CPropXenHealShower )
END_DATADESC()

LINK_ENTITY_TO_CLASS( env_xen_healshower, CPropXenHealShower );

// Bug: this calls the pool's Spawn, which calls Precache again, without end. A shower crashes the game when it
// spawns. It also could not heal players: Touch and EndTouch below call the pool's StartTouch.
void CPropXenHealShower::Precache( void )
{
	BaseClass::Spawn();
}

void CPropXenHealShower::Spawn( void )
{
	BaseClass::Spawn();
}

void CPropXenHealShower::StartTouch( CBaseEntity *pOther )
{
	if ( !pOther )
		return;

	if ( ToBasePlayer( pOther ) )
	{
		BaseClass::StartTouch( pOther );
	}
	else if ( FClassnameIs( pOther, "npc_xort" ) )
	{
		inputdata_t inputdata;
		static_cast< CNPC_Xort * >( pOther )->InputEnableHealing( inputdata );
	}
}

void CPropXenHealShower::Touch( CBaseEntity *pOther )
{
	if ( !pOther )
		return;

	if ( ToBasePlayer( pOther ) )
	{
		BaseClass::StartTouch( pOther );
	}
	else if ( !FClassnameIs( pOther, "npc_xort" ) )
	{
		pOther->m_iHealth = pOther->m_iHealth + m_fHealRate * gpGlobals->frametime;
	}
}

void CPropXenHealShower::EndTouch( CBaseEntity *pOther )
{
	if ( !pOther )
		return;

	if ( ToBasePlayer( pOther ) )
	{
		BaseClass::StartTouch( pOther );
	}
	else if ( FClassnameIs( pOther, "npc_xort" ) )
	{
		inputdata_t inputdata;
		static_cast< CNPC_Xort * >( pOther )->InputDisableHealing( inputdata );
	}
}

CPropXenHealPool::CPropXenHealPool()
{
	m_fHealRate = 1.0f;
	m_flHealAccumulator = 0.0f;
	m_flLastTouchTime = -1.0f;
	m_pParticleSystem = NULL;
}

CPropXenHealPool::~CPropXenHealPool()
{
	CSoundEnvelopeController::GetController().SoundDestroy( m_sndIdle );
}

void CPropXenHealPool::Precache( void )
{
	if ( GetModelName() == NULL_STRING )
	{
		SetModelName( MAKE_STRING( "models/props_Xen/xen_healingpool.mdl" ) );
	}

	PrecacheModel( STRING( GetModelName() ) );
	PrecacheScriptSound( "sfx.xen.healingpool.idle" );
}

void CPropXenHealPool::Spawn( void )
{
	Precache();
	SetModel( STRING( GetModelName() ) );
	SetMoveType( MOVETYPE_NONE );
	SetSolid( SOLID_VPHYSICS );

	static Vector vecMin( -60, -60, 0 );
	static Vector vecMax( 60, 60, 60 );
	SetCollisionBounds( vecMin, vecMax );

	m_pParticleSystem = (CParticleSystem *)CreateEntityByName( "info_particle_system" );
	if ( m_pParticleSystem )
	{
		m_pParticleSystem->KeyValue( "start_active", "0" );
		m_pParticleSystem->KeyValue( "effect_name", "Healing_Pool_Charge" );
		m_pParticleSystem->SetParent( this );
		m_pParticleSystem->SetLocalOrigin( Vector( 0, 0, 30 ) );
		DispatchSpawn( m_pParticleSystem );
	}
}

void CPropXenHealPool::StartTouch( CBaseEntity *pOther )
{
	if ( !pOther )
		return;
	CBasePlayer *pPlayer = ToBasePlayer( pOther );
	if ( !pPlayer )
		return;

	m_flHealAccumulator = 0.0f;
	m_flLastTouchTime = -1.0f;

	CSingleUserRecipientFilter filter( pPlayer );
	filter.MakeReliable();
	// Shows the healing effect on the HUD (CHudHealPool on the client).
	UserMessageBegin( filter, "StartTouchPool" );
	MessageEnd();

	if ( m_pParticleSystem )
	{
		m_pParticleSystem->StartParticleSystem();
	}
}

void CPropXenHealPool::EndTouch( CBaseEntity *pOther )
{
	if ( !pOther || !pOther->IsPlayer() )
		return;

	m_flHealAccumulator = 0.0f;
	m_flLastTouchTime = -1.0f;

	CSingleUserRecipientFilter filter( (CBasePlayer *)pOther );
	filter.MakeReliable();
	UserMessageBegin( filter, "EndTouchPool" );
	MessageEnd();

	if ( m_pParticleSystem )
	{
		m_pParticleSystem->StopParticleSystem();
	}
}

#endif // !CLIENT_DLL

#ifdef CLIENT_DLL

class C_PropXenHealPool : public C_BaseAnimating
{
public:
	DECLARE_CLASS( C_PropXenHealPool, C_BaseAnimating );
	DECLARE_CLIENTCLASS();
	DECLARE_DATADESC();

	C_PropXenHealPool();
	virtual ~C_PropXenHealPool();

	virtual void	Precache( void ) {}
	virtual void	Spawn( void );
	virtual void	ClientThink( void );

	virtual void	StartTouch( C_BaseEntity *pOther )
	{
		if ( pOther && pOther->IsPlayer() )
		{
		}
	}

	virtual void	Touch( C_BaseEntity *pOther )
	{
		if ( pOther && pOther->IsPlayer() )
		{
		}
	}

	virtual void	EndTouch( C_BaseEntity *pOther )
	{
		if ( pOther && pOther->IsPlayer() )
		{
		}
	}

protected:
	CNetworkVar( float, m_fHealRate );
	ClientCCHandle_t	m_CCHandle;
};

class C_PropXenHealShower : public C_PropXenHealPool
{
public:
	DECLARE_CLASS( C_PropXenHealShower, C_PropXenHealPool );
	DECLARE_CLIENTCLASS();
	DECLARE_DATADESC();

	virtual void	Precache( void );
	virtual void	Spawn( void );
};

IMPLEMENT_CLIENTCLASS( C_PropXenHealPool, DT_PropXenHealPool, CPropXenHealPool )

BEGIN_RECV_TABLE( C_PropXenHealPool, DT_PropXenHealPool )
	RecvPropFloat( RECVINFO( m_fHealRate ) ),
END_RECV_TABLE()

#define CPropXenHealPool C_PropXenHealPool

BEGIN_DATADESC( CPropXenHealPool )
END_DATADESC()
#undef CPropXenHealPool

LINK_ENTITY_TO_CLASS( env_xen_healpool, C_PropXenHealPool );

IMPLEMENT_CLIENTCLASS( C_PropXenHealShower, DT_PropXenHealShower, CPropXenHealShower )

BEGIN_RECV_TABLE( C_PropXenHealShower, DT_PropXenHealShower )
END_RECV_TABLE()

#define CPropXenHealShower C_PropXenHealShower

BEGIN_DATADESC( CPropXenHealShower )
END_DATADESC()
#undef CPropXenHealShower

LINK_ENTITY_TO_CLASS( env_xen_healshower, C_PropXenHealShower );

C_PropXenHealPool::~C_PropXenHealPool()
{
	g_pColorCorrectionMgr->RemoveColorCorrection( m_CCHandle );
}

void C_PropXenHealPool::Spawn( void )
{
	Precache();
	SetModel( STRING( GetModelName() ) );
	SetMoveType( MOVETYPE_NONE );
	SetSolid( SOLID_VPHYSICS );

	static Vector vecMin( -60, -60, 0 );
	static Vector vecMax( 60, 60, 60 );
	SetCollisionBounds( vecMin, vecMax );

	if ( !m_CCHandle )
	{
		char szFile[MAX_PATH];
		V_strncpy( szFile, "materials/colorcorrection/healingpool_cc.raw", sizeof( szFile ) );
		m_CCHandle = g_pColorCorrectionMgr->AddColorCorrection( szFile );
		SetNextClientThink( m_CCHandle ? CLIENT_THINK_ALWAYS : CLIENT_THINK_NEVER );
	}
}

void C_PropXenHealShower::Precache( void )
{
#ifndef PLATFORM_64BITS
	BaseClass::Spawn();
#else
	// Pool spawn calls virtual Precache, so avoid re-entering it on 64-bit clients.
	BaseClass::Precache();
#endif
}

void C_PropXenHealShower::Spawn( void )
{
	BaseClass::Spawn();
}

C_PropXenHealPool::C_PropXenHealPool()
{
	m_fHealRate = 1.0f;
	m_CCHandle = 0;
}

void C_PropXenHealPool::ClientThink( void )
{
	if ( !m_CCHandle )
		return;

	if ( mat_colcorrection_disableentities.GetInt() )
	{
		g_pColorCorrectionMgr->SetColorCorrectionWeight( m_CCHandle, 0.0f );
		return;
	}

	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer )
		return;

	Vector vecPlayer = pPlayer->GetAbsOrigin();
	// Color correction: full within 10 units of the middle, gone at 100.
	float flDist = ( vecPlayer - GetAbsOrigin() ).Length();
#ifdef _MSC_VER
	float flWeight = ( flDist - 10.0f ) / 90.0f;
	if ( flWeight < 0.0f )
		flWeight = 0.0f;
	else if ( flWeight > 1.0f )
		flWeight = 1.0f;
#else
	float flWeight = Min( Max( ( flDist - 10.0f ) / 90.0f, 0.0f ), 1.0f );
#endif
	g_pColorCorrectionMgr->SetColorCorrectionWeight( m_CCHandle, 1.0f - flWeight );

	BaseClass::ClientThink();
}

#endif // CLIENT_DLL
