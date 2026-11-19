//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for VertexLitGeneric, debug variant (GBProp_debug shaders).
//
//=============================================================================

#include "BaseVSShader.h"
#include "vertexlitgeneric_dx9_helper.h"
#include "gbprop_helper.h"
#include "bms_shader_convars.h"

#include "GBProp_debug_vs30.inc"
#include "GBProp_debug_vs30_togl.inc"
#include "GBProp_debug_ps30.inc"
#include "GBProp_debug_ps30_togl.inc"
#include "GBProp_Gbuffer_vs30.inc"
#include "GBProp_Gbuffer_ps30.inc"
#include "GBProp_Gbuffer_ps30_togl.inc"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

void DrawGBProp_GBuffer_DX9_Debug( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
								   bool bVertexLitGeneric, VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
								   CBasePerMaterialContextData **pContextDataPtr, bool bNewContext )
{
}

void DrawGBProp_DX9_Debug( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
						   bool bVertexLitGeneric, bool bHasFlashlight, VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
						   int nGBufferMode, CBasePerMaterialContextData **pContextDataPtr, bool bNewContext )
{
}
