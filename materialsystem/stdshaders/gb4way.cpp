//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for Lightmapped_4WayBlend (GB4way shaders).
//
//=============================================================================

#include "BaseVSShader.h"
#include "lightmapped_4wayblend_dx9_helper.h"

static ConVar mat_fullbright( "mat_fullbright", "0", FCVAR_CHEAT );
#include "bms_shader_convars.h"

#include "GB4way_vs30.inc"
#include "GB4way_ps30.inc"
#include "GB4way_ps30_togl.inc"
#include "GB4way_GBuffer_vs30.inc"
#include "GB4way_GBuffer_ps30.inc"
#include "GB4way_GBuffer_ps30_togl.inc"
#include "gb4way_linux_ps30.inc"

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
