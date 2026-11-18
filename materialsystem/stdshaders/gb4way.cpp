//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for Lightmapped_4WayBlend (GB4way shaders).
//
//=============================================================================

#include "BaseVSShader.h"
#include "lightmapped_4wayblend_dx9_helper.h"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

void DrawGB4Way_GBuffer( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
						 Lightmapped_4WayBlend_DX9_Vars_t &info, CBasePerMaterialContextData **pContextDataPtr )
{
}

void DrawGB4Way( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
				 Lightmapped_4WayBlend_DX9_Vars_t &info, int nGBufferMode, CBasePerMaterialContextData **pContextDataPtr )
{
}
