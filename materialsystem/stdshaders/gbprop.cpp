//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for VertexLitGeneric (GBProp shaders).
//
//=============================================================================

#include "BaseVSShader.h"
#include "vertexlitgeneric_dx9_helper.h"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

void DrawGBProp_GBuffer_DX9( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
							 bool bVertexLitGeneric, VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
							 CBasePerMaterialContextData **pContextDataPtr )
{
}

void DrawGBProp_DX9( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
					 bool bVertexLitGeneric, bool bHasFlashlight, VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
					 int nGBufferMode, CBasePerMaterialContextData **pContextDataPtr )
{
}
