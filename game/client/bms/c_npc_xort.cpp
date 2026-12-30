//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the xort (Xen vortigaunt): arm and zap beams with
//			claw lights, possession eye glow, the alien controller's
//			telekinesis link and the love bands material proxy.
//
//=============================================================================//

#include "cbase.h"
#include "c_ai_basenpc.h"
#include "c_te_effect_dispatch.h"
#include "fx_quad.h"
#include "particle_property.h"
#include "particles_new.h"
#include "bms_codelights.h"
#include "c_npc_xort.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Green lights on the claws, for npc_xortEB too. skill.cfg sets colour, range and times. A slave reads on, colour,
// intensity and range only once, at its first charge, so changes show on slaves that haven't attacked yet.
ConVar cl_xort_light_on( "cl_xort_light_on", "1", FCVAR_CLIENTDLL, "" );
ConVar cl_xort_light_col_R( "cl_xort_light_col_R", "0", FCVAR_CLIENTDLL, "" );
ConVar cl_xort_light_col_G( "cl_xort_light_col_G", "255", FCVAR_CLIENTDLL, "" );
ConVar cl_xort_light_col_B( "cl_xort_light_col_B", "64", FCVAR_CLIENTDLL, "" );
ConVar cl_xort_light_intensity( "cl_xort_light_intensity", "4000", FCVAR_CLIENTDLL, "" );
ConVar cl_xort_light_range( "cl_xort_light_range", "512", FCVAR_CLIENTDLL, "" );
ConVar cl_xort_light_ttl_Zap( "cl_xort_light_ttl_Zap", "1.0", FCVAR_CLIENTDLL, "" );	// seconds the lights stay on after a zap
ConVar cl_xort_light_ttl_dispel( "cl_xort_light_ttl_dispel", "1.0", FCVAR_CLIENTDLL, "" );

#define XORT_LOVEBANDS_FADE_TIME	2.5f

enum
{
	// Misleading names: these numbers come from the server, where 1 is evil and 2 is possessed by a controller.
	XORT_STATE_NORMAL = 0,
	XORT_STATE_POSSESSED,
	XORT_STATE_DISPELLING,
};

class C_NPC_Xort : public C_AI_BaseNPC
{
	DECLARE_CLASS( C_NPC_Xort, C_AI_BaseNPC );
	DECLARE_CLIENTCLASS();

public:
	C_NPC_Xort() : m_bWasDispelling( false ), m_flDispelChangeTime( -7.5f ), m_pEyeEffect( NULL ), m_pTelekinesisEffect( NULL )
	{
	}

	virtual ~C_NPC_Xort()
	{
		if ( m_pLights[0] )
		{
			g_NewRenderer.RemoveCodeLight( m_pLights[0] );
			g_NewRenderer.FreeCodePointLight( m_pLights[0] );
			m_pLights[0] = NULL;
		}

		if ( m_pLights[1] )
		{
			g_NewRenderer.RemoveCodeLight( m_pLights[1] );
			g_NewRenderer.FreeCodePointLight( m_pLights[1] );
			m_pLights[1] = NULL;
		}
	}

	virtual void	OnDataChanged( DataUpdateType_t updateType );
	virtual void	ClientThink( void );
	virtual void	ReceiveMessage( int classID, bf_read &msg );

	// Really "not neutral": evil slaves have the glowing eyes too.
	bool IsPossessed( void ) const
	{
		return m_nXortState == XORT_STATE_DISPELLING || m_nXortState == XORT_STATE_POSSESSED;
	}

#ifdef _MSC_VER
	float GetLoveBandsFraction( void );
#else
	float GetLoveBandsFraction( void )
	{
		float flMin = IsAlive() ? 0.03125f : 0.0f;
		float flCurTime = gpGlobals->curtime;

		float flFraction;
		if ( m_nXortState == XORT_STATE_DISPELLING )
		{
			flFraction = flCurTime - m_flDispelChangeTime;
		}
		else
		{
			flFraction = ( m_flDispelChangeTime + XORT_LOVEBANDS_FADE_TIME ) - flCurTime;
		}

		flFraction /= XORT_LOVEBANDS_FADE_TIME;
		if ( flFraction < flMin )
		{
			flFraction = flMin;
		}
		else if ( flFraction > 1.0f )
		{
			flFraction = 1.0f;
		}

		return flFraction;
	}
#endif

private:
	// "Dispel" here means possessed by a controller, see the enum above.
	bool					m_bWasDispelling;
	float					m_flDispelChangeTime;
	int						m_iLeftHandAttachment;
	int						m_iRightHandAttachment;
	CNewParticleEffect		*m_pEyeEffect;
	CNewParticleEffect		*m_pTelekinesisEffect;
	newCodeLight_Point_t	*m_pLights[2];
	bool					m_bLightsOn;
	float					m_flLightDieTime;
	int						m_nXortState;
	EHANDLE					m_hXontrollerOwner;
};

IMPLEMENT_CLIENTCLASS_DT( C_NPC_Xort, DT_NPC_Xort, CNPC_Xort )
	RecvPropInt( RECVINFO( m_nXortState ) ),
	RecvPropEHandle( RECVINFO( m_hXontrollerOwner ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( npc_xort, C_NPC_Xort );

// Message types from the server (npc_xort.cpp).
#define XORTFX_ARMBEAM		0
#define XORTFX_ZAPBEAM		1
#define XORTFX_DISPEL		2
#define XORTFX_LIGHTSOFF	3

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : updateType - 
//-----------------------------------------------------------------------------
void C_NPC_Xort::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	m_iLeftHandAttachment = LookupAttachment( "leftclaw" );
	m_iRightHandAttachment = LookupAttachment( "rightclaw" );

	if ( IsPossessed() )
	{
		if ( !m_pEyeEffect )
		{
			m_pEyeEffect = ParticleProp()->Create( "vortigaunt_evil_eye_test", PATTACH_POINT_FOLLOW, LookupAttachment( "eyes" ) );
		}
	}

	if ( !IsPossessed() && m_pEyeEffect )
	{
		ParticleProp()->StopEmission( m_pEyeEffect );
		m_pEyeEffect = NULL;
	}

	// beam from the controller's brain to the slave's eyes
	if ( m_hXontrollerOwner && m_hXontrollerOwner->IsAlive() && !m_pTelekinesisEffect )
	{
		m_pTelekinesisEffect = ParticleProp()->Create( "telekinesis", PATTACH_CUSTOMORIGIN, LookupAttachment( "eyes" ) );
	}

	if ( !( m_hXontrollerOwner && m_hXontrollerOwner->IsAlive() ) && m_pTelekinesisEffect )
	{
		ParticleProp()->StopEmission( m_pTelekinesisEffect );
		m_pTelekinesisEffect = NULL;
	}

	float flCurTime = gpGlobals->curtime;
	bool bDispelling = ( m_nXortState == XORT_STATE_DISPELLING );
	if ( bDispelling != m_bWasDispelling )
	{
		m_bWasDispelling = bDispelling;
		m_flDispelChangeTime = flCurTime;
	}

	SetNextClientThink( CLIENT_THINK_ALWAYS );
}

//-----------------------------------------------------------------------------
// Purpose: Receive messages from the server
//-----------------------------------------------------------------------------
inline void C_NPC_Xort::ReceiveMessage( int classID, bf_read &msg )
{
	// Is the message for a sub-class?
	if ( classID != GetClientClass()->m_ClassID )
	{
		BaseClass::ReceiveMessage( classID, msg );
		return;
	}

	if ( m_iLeftHandAttachment <= 0 || m_iRightHandAttachment <= 0 )
		return;

	int messageType = msg.ReadByte();
	switch( messageType )
	{
	case XORTFX_ARMBEAM:
		{
			int nIndex = msg.ReadLong();
			C_BaseEntity *pEnt = ClientEntityList().GetBaseEntityFromHandle( ClientEntityList().EntIndexToHandle( nIndex ) );
			if ( !pEnt )
				break;

			if ( !m_pLights[0] )
			{
				if ( cl_xort_light_on.GetBool() )
				{
					for ( int i = 0; i < 2; i++ )
					{
						m_pLights[i] = g_NewRenderer.CreateCodePointLight( 1 );
						if ( m_pLights[i] )
						{
							m_pLights[i]->m_bActive = false;
							m_pLights[i]->m_nUnknown34[1] = 2;
							m_pLights[i]->m_vecColor.x = GammaToLinearFullRange( cl_xort_light_col_R.GetFloat() / 255.0f );
							m_pLights[i]->m_vecColor.y = GammaToLinearFullRange( cl_xort_light_col_G.GetFloat() / 255.0f );
							m_pLights[i]->m_vecColor.z = GammaToLinearFullRange( cl_xort_light_col_B.GetFloat() / 255.0f );
							m_pLights[i]->m_flMaxDist = cl_xort_light_intensity.GetFloat();
							m_pLights[i]->m_flRange = cl_xort_light_range.GetFloat();
							CodeLightStyle( m_pLights[i] ) = 0;
							m_pLights[i]->m_nQualityLevel = 2;
							g_NewRenderer.AddCodeLight( m_pLights[i] );
						}
					}
				}
			}

			for ( int i = 0; i < 2; i++ )
			{
				int nAttachment = ( i ) ? m_iLeftHandAttachment : m_iRightHandAttachment;
				int nSide = ( i == 0 ) ? 1 : -1;

				Vector forward, right, up;
				AngleVectors( GetAbsAngles(), &forward, &right, &up );
				Vector vecSrc = GetAbsOrigin() + ( up * 36 + right * nSide * 16 + forward * 32 );

				if ( m_pLights[i] )
				{
					m_pLights[i]->m_bActive = true;
					CodeLightSetOrigin( m_pLights[i], vecSrc );
				}

				float flDist = 1.0f;
				trace_t tr;
				trace_t *pBestTrace = NULL;
				for ( int j = 0; j < 4; j++ )
				{
					// Four random tries to the side and down, up to 256 units per axis. The nearest hit gets the beam.
					Vector vecAim = forward * random->RandomFloat( -1, 1 ) + right * nSide * random->RandomFloat( 0, 1 ) + up * random->RandomFloat( -1, -0.25 );
					UTIL_TraceLine( vecSrc, vecSrc + vecAim * 256, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );

					if ( tr.DidHit() && !( tr.surface.flags & SURF_SKY ) && tr.fraction <= flDist )
					{
						pBestTrace = &tr;
						flDist = tr.fraction;
					}
				}

				// When the right claw finds nothing to hit, the left claw gets no beam or light either.
				if ( !pBestTrace || !pBestTrace->DidHit() )
					break;

				CNewParticleEffect *pEffect = pEnt->ParticleProp()->Create( "vortigaunt_beam_charge", PATTACH_POINT_FOLLOW, nAttachment );
				if ( pEffect )
				{
					Vector vecRight, vecUp;
					VectorVectors( pBestTrace->plane.normal, vecRight, vecUp );
					pEffect->SetControlPointOrientation( 1, pBestTrace->plane.normal, vecRight, vecUp );
					pEffect->SetControlPoint( 1, pBestTrace->endpos );
					UTIL_DecalTrace( pBestTrace, "ZapScorch" );
				}
			}
		}
		break;

	case XORTFX_ZAPBEAM:
		{
			int nIndex = msg.ReadLong();
			C_BaseEntity *pEnt = ClientEntityList().GetBaseEntityFromHandle( ClientEntityList().EntIndexToHandle( nIndex ) );
			if ( !pEnt )
				break;

			Vector vecEndPos;
			msg.ReadBitVec3Coord( vecEndPos );

			m_bLightsOn = true;
			m_flLightDieTime = gpGlobals->curtime + cl_xort_light_ttl_Zap.GetFloat();

			for ( int i = 0; i < 2; i++ )
			{
				int nAttachment = ( i ) ? m_iLeftHandAttachment : m_iRightHandAttachment;

				Vector vecStart;
				QAngle vecAngles;
				GetAttachment( nAttachment, vecStart, vecAngles );

				Vector vecForward;
				vecForward = vecEndPos - vecStart;
				VectorNormalize( vecForward );

				Vector vecRight, vecUp;
				VectorVectors( vecForward, vecRight, vecUp );

				CNewParticleEffect *pEffect = ParticleProp()->Create( "vortigaunt_beam", PATTACH_POINT_FOLLOW, nAttachment );
				if ( pEffect )
				{
					pEffect->SetControlPoint( 0, vecStart );
					pEffect->SetControlPoint( 1, vecEndPos );
					pEffect->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );
					pEffect->SetControlPointOrientation( 1, -vecForward, -vecRight, -vecUp );
				}
			}
		}
		break;

	case XORTFX_DISPEL:
		m_bLightsOn = true;
		m_flLightDieTime = gpGlobals->curtime + cl_xort_light_ttl_dispel.GetFloat();
		break;

	case XORTFX_LIGHTSOFF:
		m_bLightsOn = false;
		if ( m_pLights[0] )
			m_pLights[0]->m_bActive = false;
		if ( m_pLights[1] )
			m_pLights[1]->m_bActive = false;
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void XortDispelCallback( const CEffectData &data )
{
	// Kaboom!
	Vector startPos = data.m_vOrigin + Vector(0,0,16);
	Vector endPos = data.m_vOrigin + Vector(0,0,-64);

	trace_t tr;
	UTIL_TraceLine( startPos, endPos, MASK_SOLID_BRUSHONLY, NULL, COLLISION_GROUP_NONE, &tr );

	if ( tr.fraction < 1.0f )
	{
		//Add a ripple quad to the surface
		FX_AddQuad( tr.endpos + ( tr.plane.normal * 8.0f ), 
			Vector( 0, 0, 1 ), 
			64.0f, 
			600.0f, 
			0.8f,
			1.0f,	// start alpha
			0.0f,	// end alpha
			0.3f,
			random->RandomFloat( 0, 360 ),
			0.0f,
			Vector( 0.5f, 1.0f, 0.5f ), 
			0.75f, 
			"effects/ar2_altfire1b", 
			(FXQUAD_BIAS_SCALE|FXQUAD_BIAS_ALPHA|FXQUAD_COLOR_FADE) );
		
		//Add a ripple quad to the surface
		FX_AddQuad( tr.endpos + ( tr.plane.normal * 8.0f ), 
			Vector( 0, 0, 1 ), 
			16.0f, 
			300.0f,
			0.9f,
			1.0f,	// start alpha
			0.0f,	// end alpha
			0.9f,
			random->RandomFloat( 0, 360 ),
			0.0f,
			Vector( 0.5f, 1.0f, 0.5f ), 
			1.25f, 
			"effects/rollerglow", 
			(FXQUAD_BIAS_SCALE|FXQUAD_BIAS_ALPHA) );
	}
}

// Never dispatched: the server sends "VortDispel", which is in c_npc_alien_slave.cpp. Edit that one.
DECLARE_CLIENT_EFFECT( "XortDispel", XortDispelCallback );

#ifdef _MSC_VER
float C_NPC_Xort::GetLoveBandsFraction( void )
{
	float flMin = IsAlive() ? 0.03125f : 0.0f;
	float flCurTime = gpGlobals->curtime;
	float flFraction = ( m_nXortState == XORT_STATE_DISPELLING )
		? ( flCurTime - m_flDispelChangeTime )
		: ( ( m_flDispelChangeTime - flCurTime ) + XORT_LOVEBANDS_FADE_TIME );
	flFraction /= XORT_LOVEBANDS_FADE_TIME;
	return flFraction < flMin ? flMin : ( flFraction > 1.0f ? 1.0f : flFraction );
}
#endif

void CMaterialProxyXortLoveBands::OnBind( void *pC_BaseEntity )
{
	C_BaseAnimating *pAnimating = BindArgToEntity( pC_BaseEntity )->GetBaseAnimating();
	if ( pAnimating && FClassnameIs( pAnimating, "npc_xort" ) )
	{
		SetFloatResult( static_cast< C_NPC_Xort * >( pAnimating )->GetLoveBandsFraction() );
	}
	else
	{
		SetFloatResult( 0.0f );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void C_NPC_Xort::ClientThink( void )
{
	if ( IsAlive() && m_hXontrollerOwner && m_hXontrollerOwner->IsAlive() )
	{
		if ( !m_pTelekinesisEffect || !m_pTelekinesisEffect->IsValid() || m_pTelekinesisEffect->IsFinished() )
		{
			m_pTelekinesisEffect = NULL;
		}
		else
		{
			int iEyes = LookupAttachment( "eyes" );
			int iBrain = m_hXontrollerOwner->LookupAttachment( "brain" );
			if ( iEyes != -1 && iBrain != -1 )
			{
				Vector vecEyes, vecBrain;
				GetAttachment( iEyes, vecEyes );
				m_hXontrollerOwner->GetAttachment( iBrain, vecBrain );

				Vector vecForward;
				vecForward = vecEyes - vecBrain;
				VectorNormalize( vecForward );

				Vector vecRight, vecUp;
				VectorVectors( vecForward, vecRight, vecUp );

				m_pTelekinesisEffect->SetControlPoint( 0, vecBrain );
				m_pTelekinesisEffect->SetControlPoint( 1, vecEyes );
				m_pTelekinesisEffect->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );
				m_pTelekinesisEffect->SetControlPointOrientation( 1, -vecForward, -vecRight, -vecUp );
			}
		}
	}

	if ( m_bLightsOn && gpGlobals->curtime > m_flLightDieTime )
	{
		if ( m_pLights[0] )
			m_pLights[0]->m_bActive = false;
		if ( m_pLights[1] )
			m_pLights[1]->m_bActive = false;
		m_bLightsOn = false;
		return;
	}

	if ( m_pLights[0] )
	{
		Vector vecOrigin;
		QAngle vecAngles;
		GetAttachment( m_iLeftHandAttachment, vecOrigin, vecAngles );
		CodeLightSetOrigin( m_pLights[0], vecOrigin );
	}

	if ( m_pLights[1] )
	{
		Vector vecOrigin;
		QAngle vecAngles;
		GetAttachment( m_iRightHandAttachment, vecOrigin, vecAngles );
		CodeLightSetOrigin( m_pLights[1], vecOrigin );
	}
}

EXPOSE_INTERFACE( CMaterialProxyXortLoveBands, IMaterialProxy, "XortLoveBands" IMATERIAL_PROXY_INTERFACE_VERSION );
