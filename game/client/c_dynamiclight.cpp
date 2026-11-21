//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:		Dynamic light
//
// $Workfile:     $
// $Date:         $
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "dlight.h"
#include "iefx.h"
#include "iviewrender.h"
#include "bms/bms_codelights.h"
#line 13
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


#if HL2_EPISODIC
// In Episodic we unify the NO_WORLD_ILLUMINATION lights to use 
// the more efficient elight structure instead. This should theoretically
// be extended to other projects but may have unintended consequences
// and bears more thorough testing.
//
// For an earlier iteration on this technique see changelist 214433,
// which had a specific flag for use of elights.
#define DLIGHT_NO_WORLD_USES_ELIGHT 1
#endif


//-----------------------------------------------------------------------------
// A dynamic light, with the goofy hack needed for spotlights
//-----------------------------------------------------------------------------
class C_DynamicLight : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_DynamicLight, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_DynamicLight();

public:
	void	OnDataChanged(DataUpdateType_t updateType);
	bool	ShouldDraw();
	void	ClientThink( void );
	void	Release( void );

	unsigned char	m_Flags;
	unsigned char	m_LightStyle;

	float	m_Radius;
	int		m_Exponent;
	float	m_InnerAngle;
	float	m_OuterAngle;
	float	m_SpotRadius;

private:
	newCodeLight_Point_t*	m_pDynamicLight;
	newCodeLight_Spot_t*	m_pDynamicSpotLight;
	newCodeLight_Point_t*	m_pSpotlightEnd;

	inline bool ShouldBeElight() { return (m_Flags & DLIGHT_NO_WORLD_ILLUMINATION); }
};

IMPLEMENT_CLIENTCLASS_DT(C_DynamicLight, DT_DynamicLight, CDynamicLight)
	RecvPropInt		(RECVINFO(m_Flags)),
	RecvPropInt		(RECVINFO(m_LightStyle)),
	RecvPropFloat	(RECVINFO(m_Radius)),
	RecvPropInt		(RECVINFO(m_Exponent)),
	RecvPropFloat	(RECVINFO(m_InnerAngle)),
	RecvPropFloat	(RECVINFO(m_OuterAngle)),
	RecvPropFloat	(RECVINFO(m_SpotRadius)),
END_RECV_TABLE()


//------------------------------------------------------------------------------
// Purpose :
//------------------------------------------------------------------------------
C_DynamicLight::C_DynamicLight(void) : m_pDynamicLight(0), m_pDynamicSpotLight(0), m_pSpotlightEnd(0)
{
}


//------------------------------------------------------------------------------
// Purpose :
//------------------------------------------------------------------------------
void C_DynamicLight::OnDataChanged(DataUpdateType_t updateType)
{
	if ( updateType == DATA_UPDATE_CREATED )
	{
		SetNextClientThink(gpGlobals->curtime + 0.05);
	}

	BaseClass::OnDataChanged( updateType );
}


//------------------------------------------------------------------------------
// Purpose :
//------------------------------------------------------------------------------
bool C_DynamicLight::ShouldDraw()
{
	return false;
}

//------------------------------------------------------------------------------
// Purpose : Disable drawing of this light when entity perishes
//------------------------------------------------------------------------------
void C_DynamicLight::Release()
{
	if (m_pDynamicLight)
	{
		g_NewRenderer.RemoveCodeLight( m_pDynamicLight );
		g_NewRenderer.FreeCodePointLight( m_pDynamicLight );
		m_pDynamicLight = 0;
	}

	if (m_pDynamicSpotLight)
	{
		g_NewRenderer.RemoveCodeSpotLight( m_pDynamicSpotLight );
		g_NewRenderer.FreeCodeSpotLight( m_pDynamicSpotLight );
		m_pDynamicSpotLight = 0;
	}

	if (m_pSpotlightEnd)
	{
		g_NewRenderer.RemoveCodeLight( m_pSpotlightEnd );
		g_NewRenderer.FreeCodePointLight( m_pSpotlightEnd );
		m_pSpotlightEnd = 0;
	}

	BaseClass::Release();
}


inline QAngle CodeLightForwardToAngles( Vector vecForward )
{
	QAngle angles;
	VectorAngles( vecForward, angles );
	return angles;
}

//------------------------------------------------------------------------------
// Purpose :
//------------------------------------------------------------------------------
void C_DynamicLight::ClientThink(void)
{
	Vector forward;
	AngleVectors( GetAbsAngles(), &forward );

	if ( (m_Flags & DLIGHT_NO_MODEL_ILLUMINATION) == 0 )
	{
		// Deal with the model light
 		if ( !m_pDynamicLight && !m_pDynamicSpotLight )
		{
			if ( m_OuterAngle <= 0.0f )
			{
				m_pDynamicLight = g_NewRenderer.CreateCodePointLight( 1 );
			}
			else
			{
				m_pDynamicSpotLight = g_NewRenderer.CreateCodeSpotLight( 1 );
			}

			if ( m_pDynamicLight )
			{
				g_NewRenderer.AddCodeLight( m_pDynamicLight );
			}
			if ( m_pDynamicSpotLight )
			{
				g_NewRenderer.AddCodeSpotLight( m_pDynamicSpotLight );
			}
		}

		if ( m_pDynamicLight )
		{
			m_pDynamicLight->m_bActive = true;
			m_pDynamicLight->m_nUnknown34[1] = 2;
			CodeLightStyle( m_pDynamicLight ) = m_LightStyle;
			m_pDynamicLight->m_flRange = m_Radius;
#ifdef _MSC_VER
			float flR = GammaToLinearFullRange( m_clrRender->r / 255.0f );
			m_pDynamicLight->m_vecColor.x = flR;
			float flG = GammaToLinearFullRange( m_clrRender->g / 255.0f );
			m_pDynamicLight->m_vecColor.y = flG;
			float flB = GammaToLinearFullRange( m_clrRender->b / 255.0f );
			m_pDynamicLight->m_vecColor.z = flB;
#else
			m_pDynamicLight->m_vecColor.x = GammaToLinearFullRange( (uint32)m_clrRender->r / 255.0f );
			m_pDynamicLight->m_vecColor.y = GammaToLinearFullRange( (uint32)m_clrRender->g / 255.0f );
			m_pDynamicLight->m_vecColor.z = GammaToLinearFullRange( (uint32)m_clrRender->b / 255.0f );
#endif
			m_pDynamicLight->m_flMaxDist = powf( 2.0f, m_Exponent + 2.0f );
			CodeLightSetOrigin( m_pDynamicLight, GetAbsOrigin() );
		}

		if ( m_pDynamicSpotLight )
		{
			CodeSpotLightActive( m_pDynamicSpotLight ) = true;
			CodeSpotLightUnknown60( m_pDynamicSpotLight ) = 2;
			CodeSpotLightStyle( m_pDynamicSpotLight ) = m_LightStyle;
			CodeSpotLightRange( m_pDynamicSpotLight ) = m_Radius;
#ifdef _MSC_VER
			float flR = GammaToLinearFullRange( m_clrRender->r / 255.0f );
			CodeSpotLightColor( m_pDynamicSpotLight ).x = flR;
			float flG = GammaToLinearFullRange( m_clrRender->g / 255.0f );
			CodeSpotLightColor( m_pDynamicSpotLight ).y = flG;
			float flB = GammaToLinearFullRange( m_clrRender->b / 255.0f );
			CodeSpotLightColor( m_pDynamicSpotLight ).z = flB;
#else
			CodeSpotLightColor( m_pDynamicSpotLight ).x = GammaToLinearFullRange( (uint32)m_clrRender->r / 255.0f );
			CodeSpotLightColor( m_pDynamicSpotLight ).y = GammaToLinearFullRange( (uint32)m_clrRender->g / 255.0f );
			CodeSpotLightColor( m_pDynamicSpotLight ).z = GammaToLinearFullRange( (uint32)m_clrRender->b / 255.0f );
#endif
			CodeSpotLightIntensity( m_pDynamicSpotLight ) = powf( 2.0f, m_Exponent + 2.0f );
			CodeSpotLightSetOriginAngles( m_pDynamicSpotLight, GetAbsOrigin(), CodeLightForwardToAngles( forward ) );
			CodeSpotLightUnknown4c( m_pDynamicSpotLight ) = m_OuterAngle;
		}
	}
	else
	{
		// In this case, the m_Flags could have changed; which is how we turn the light off
		if (m_pDynamicLight)
		{
			g_NewRenderer.RemoveCodeLight( m_pDynamicLight );
			g_NewRenderer.FreeCodePointLight( m_pDynamicLight );
			m_pDynamicLight = 0;
		}
		if (m_pDynamicSpotLight)
		{
			g_NewRenderer.RemoveCodeSpotLight( m_pDynamicSpotLight );
			g_NewRenderer.FreeCodeSpotLight( m_pDynamicSpotLight );
			m_pDynamicSpotLight = 0;
		}
	}
	
#if DLIGHT_NO_WORLD_USES_ELIGHT
	if (( m_OuterAngle > 0 ) && !ShouldBeElight())
#else
	if (( m_OuterAngle > 0 ) && ((m_Flags & DLIGHT_NO_WORLD_ILLUMINATION) == 0))
#endif
	{
		// Raycast to where the endpoint goes
		// Deal with the environment light
		if ( !m_pSpotlightEnd )
		{
			m_pSpotlightEnd = g_NewRenderer.CreateCodePointLight( 0 );
			if ( m_pSpotlightEnd )
			{
				g_NewRenderer.AddCodeLight( m_pSpotlightEnd );
			}
		}

		if ( m_pSpotlightEnd )
		{
			// Trace a line outward, don't use hitboxes (too slow)
			Vector end;
			VectorMA( GetAbsOrigin(), m_Radius, forward, end );

			trace_t		pm;
			C_BaseEntity::PushEnableAbsRecomputations( false );	 // HACK don't recompute positions while doing RayTrace
			UTIL_TraceLine( GetAbsOrigin(), end, MASK_NPCWORLDSTATIC, NULL, COLLISION_GROUP_NONE, &pm );
			C_BaseEntity::PopEnableAbsRecomputations();
			VectorCopy( pm.endpos, m_pSpotlightEnd->m_vecOrigin );
			
			if (pm.fraction == 1.0f)
			{
				g_NewRenderer.RemoveCodeLight( m_pSpotlightEnd );
				g_NewRenderer.FreeCodePointLight( m_pSpotlightEnd );
				m_pSpotlightEnd = 0;
			}
			else
			{
				float falloff = 1.0f - pm.fraction;
				falloff *= falloff;

				m_pSpotlightEnd->m_bActive = true;
				m_pSpotlightEnd->m_nUnknown34[1] = 2;
				CodeLightStyle( m_pSpotlightEnd ) = m_LightStyle;
				m_pSpotlightEnd->m_flRange = m_SpotRadius;
#ifdef _MSC_VER
				m_pSpotlightEnd->m_vecColor.x = GammaToLinearFullRange( ( m_clrRender->r * falloff ) / 255.0f );
				m_pSpotlightEnd->m_vecColor.y = GammaToLinearFullRange( ( m_clrRender->g * falloff ) / 255.0f );
				m_pSpotlightEnd->m_vecColor.z = GammaToLinearFullRange( ( m_clrRender->b * falloff ) / 255.0f );
#else
				m_pSpotlightEnd->m_vecColor.x = GammaToLinearFullRange( ( (uint32)m_clrRender->r / 255.0f ) * falloff );
				m_pSpotlightEnd->m_vecColor.y = GammaToLinearFullRange( ( (uint32)m_clrRender->g / 255.0f ) * falloff );
				m_pSpotlightEnd->m_vecColor.z = GammaToLinearFullRange( ( (uint32)m_clrRender->b / 255.0f ) * falloff );
#endif
				m_pSpotlightEnd->m_flMaxDist = powf( 2.0f, m_Exponent + 2.0f );
			}
		}
	}
	else
	{
		// In this case, the m_Flags could have changed; which is how we turn the light off
		if (m_pSpotlightEnd)
		{
			g_NewRenderer.RemoveCodeLight( m_pSpotlightEnd );
			g_NewRenderer.FreeCodePointLight( m_pSpotlightEnd );
			m_pSpotlightEnd = 0;
		}
	}

	SetNextClientThink(gpGlobals->curtime + 0.001);
}

