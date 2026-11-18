//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for LightmappedGeneric (GBBrush shaders).
//
//=============================================================================

#include "BaseVSShader.h"
#include "lightmappedgeneric_dx9_helper.h"
#include "bms_shader_convars.h"

#include "GBBrush_vs30.inc"
#include "GBBrush_ps30.inc"
#include "GBBrush_ps30_togl.inc"
#include "GBBrush_GBuffer_vs30.inc"
#include "GBBrush_GBuffer_ps30.inc"
#include "GBBrush_GBuffer_ps30_togl.inc"
#include "gbbrush_linux_ps30.inc"

static ConVar r_nr_deferred_AA_fix_multiplier( "r_nr_deferred_AA_fix_multiplier", "1" );

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

void DrawGBBrush_GBuffer_DX9( CBaseVSShader *pShader, IMaterialVar** params,
							  IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
							  LightmappedGeneric_DX9_Vars_t &info, CBasePerMaterialContextData **pContextDataPtr )
{
}

void DrawGBBrush_DX9( CBaseVSShader *pShader, IMaterialVar** params, bool hasFlashlight,
					  IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
					  LightmappedGeneric_DX9_Vars_t &info, int nGBufferMode, CBasePerMaterialContextData **pContextDataPtr )
{
}

// Retail has this in lightmappedgeneric_dx9_helper.cpp (0xbe6d0); kept out of line here until it is written.
void DrawLightmappedGeneric_DX9_New( CBaseVSShader *pShader, IMaterialVar** params, bool hasFlashlight,
									 IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
									 LightmappedGeneric_DX9_Vars_t &info, CBasePerMaterialContextData **pContextDataPtr )
{
}
