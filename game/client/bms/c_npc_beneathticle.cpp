//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the beneathticle (predicted tongue, glow proxy).
//
//=============================================================================//

#include "cbase.h"
#include "c_ai_basenpc.h"
#include "functionproxy.h"
#include "gamerules.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define BENEATHTICLE_GLOW_FADE_TIME		4.0f			// Seconds, fading in at spawn and out at death

class C_NPC_Beneathticle : public C_AI_BaseNPC
{
public:
	DECLARE_CLASS( C_NPC_Beneathticle, C_AI_BaseNPC );
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

	C_NPC_Beneathticle() : m_bIsGlowing( false ), m_bWasGlowing( false ), m_flGlowChangeTime( -16384.0f )
	{
		m_flTongueLength = 0.0f;
		m_flBeneathiclePullSpeed = 0.0f;
		m_bPullingPrey = false;
		m_vWaterSurface.Init();
	}

	virtual void			OnDataChanged( DataUpdateType_t updateType );
	virtual void			ClientThink( void ) {}

	virtual C_BasePlayer	*GetPredictionOwner( void )
	{
		// Predicts the tongue in multiplayer only
		if ( g_pGameRules->IsMultiplayer() )
			return C_BasePlayer::GetLocalPlayer();

		return NULL;
	}

	virtual bool			PredictionErrorShouldResetLatchedForAllPredictables( void ) { return false; }
	virtual bool			ShouldPredict( void ) { return m_bPullingPrey; }

	float					GetChargeAmount( void );

private:
	bool					m_bIsGlowing;
	bool					m_bWasGlowing;
	float					m_flGlowChangeTime;
	float					m_flTongueLength;
	float					m_flBeneathiclePullSpeed;
	bool					m_bPullingPrey;
	Vector					m_vWaterSurface;
	EHANDLE					m_hPrey;

	friend class CMaterialProxyBeneathticleCharge;
};

IMPLEMENT_CLIENTCLASS_DT( C_NPC_Beneathticle, DT_Beneathticle, CNPC_Beneathticle )
	RecvPropBool( RECVINFO( m_bIsGlowing ) ),
	RecvPropFloat( RECVINFO( m_flTongueLength ) ),
	RecvPropBool( RECVINFO( m_bPullingPrey ) ),
	RecvPropVector( RECVINFO( m_vWaterSurface ) ),
	RecvPropFloat( RECVINFO( m_flBeneathiclePullSpeed ) ),
	RecvPropEHandle( RECVINFO( m_hPrey ) ),
END_RECV_TABLE()

BEGIN_PREDICTION_DATA( C_NPC_Beneathticle )
	DEFINE_PRED_FIELD( m_flTongueLength, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_vWaterSurface, FIELD_VECTOR, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_hPrey, FIELD_EHANDLE, FTYPEDESC_INSENDTABLE ),
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( npc_beneathticle, C_NPC_Beneathticle );

void C_NPC_Beneathticle::OnDataChanged( DataUpdateType_t updateType )
{
	float flCurTime = gpGlobals->curtime;
#ifdef _MSC_VER
	if ( m_bIsGlowing != m_bWasGlowing )
	{
		m_bWasGlowing = m_bIsGlowing;
		m_flGlowChangeTime = flCurTime;
	}
#else
	if ( m_bWasGlowing != m_bIsGlowing )
	{
		m_flGlowChangeTime = flCurTime;
		m_bWasGlowing = m_bIsGlowing;
	}
#endif

	if ( updateType == DATA_UPDATE_CREATED )
	{
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
}

float C_NPC_Beneathticle::GetChargeAmount( void )
{
	// Never quite dark while alive
	float flMin = IsAlive() ? 0.0625f : 0.0f;
	float flCurTime = gpGlobals->curtime;
	float flFraction;
	if ( m_bIsGlowing )
		flFraction = flCurTime - m_flGlowChangeTime;
	else
		flFraction = ( m_flGlowChangeTime - flCurTime ) + BENEATHTICLE_GLOW_FADE_TIME;

	flFraction *= ( 1.0f / BENEATHTICLE_GLOW_FADE_TIME );
	return Clamp( flFraction, flMin, 1.0f );
}

//-----------------------------------------------------------------------------
// Material proxy BeneathticleCharge: 0 to 1, the glow while it is alive. Pulling prey doesn't change it.
//-----------------------------------------------------------------------------
class CMaterialProxyBeneathticleCharge : public CResultProxy
{
public:
	virtual void OnBind( void *pC_BaseEntity );
};

void CMaterialProxyBeneathticleCharge::OnBind( void *pC_BaseEntity )
{
	C_BaseAnimating *pAnimating = BindArgToEntity( pC_BaseEntity )->GetBaseAnimating();
	if ( pAnimating && FClassnameIs( pAnimating, "npc_beneathticle" ) )
	{
		SetFloatResult( static_cast< C_NPC_Beneathticle * >( pAnimating )->GetChargeAmount() );
		return;
	}
	SetFloatResult( 0.0f );
}

EXPOSE_INTERFACE( CMaterialProxyBeneathticleCharge, IMaterialProxy, "BeneathticleCharge" IMATERIAL_PROXY_INTERFACE_VERSION );
