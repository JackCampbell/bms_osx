//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Material proxy RenderColor: the entity's render color (vector result) or its
//			luminance (scalar result), 0 to 1 times scale.
//			Parameters: resultVar, scale (default 1).
//
//=============================================================================//

#include "cbase.h"
#include "functionproxy.h"
#include "materialsystem/imaterialvar.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CMaterialProxyRenderColor : public CFunctionProxy
{
public:
	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues );
	virtual void OnBind( void *pC_BaseEntity );

private:
	float m_flScale;
};

bool CMaterialProxyRenderColor::Init( IMaterial *pMaterial, KeyValues *pKeyValues )
{
	m_flScale = pKeyValues->GetFloat( "scale", 1.0f );
	return CResultProxy::Init( pMaterial, pKeyValues );
}

void CMaterialProxyRenderColor::OnBind( void *pC_BaseEntity )
{
	C_BaseEntity *pEntity = BindArgToEntity( pC_BaseEntity );
	if ( !pEntity )
	{
		SetFloatResult( 0.0f );
		return;
	}

	color32 clr = pEntity->GetRenderColor();
	unsigned int r = clr.r;
	unsigned int g = clr.g;
	unsigned int b = clr.b;

	Vector vecColor( r, g, b );
	vecColor = vecColor * ( 1.0f / 255.0f ) * m_flScale;

	if ( m_pResult->GetType() == MATERIAL_VAR_TYPE_VECTOR )
	{
		m_pResult->SetVecValue( vecColor.x, vecColor.y, vecColor.z );
	}
	else
	{
		m_pResult->SetFloatValue( vecColor.x * 0.2125f + vecColor.y * 0.7154f + vecColor.z * 0.0721f );
	}
}

EXPOSE_INTERFACE( CMaterialProxyRenderColor, IMaterialProxy, "RenderColor" IMATERIAL_PROXY_INTERFACE_VERSION );
