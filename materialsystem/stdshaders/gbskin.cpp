//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for the skin shader (GBSkin shaders).
//
//=============================================================================

#include "BaseVSShader.h"
#include "skin_dx9_helper.h"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

void DrawGBSkin_GBuffer_DX9( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
							 IShaderShadow* pShaderShadow,
							 VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
							 CBasePerMaterialContextData **pContextDataPtr )
{
}

void DrawGBSkin_DX9( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
					 IShaderShadow* pShaderShadow, bool bHasFlashlight,
					 VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
					 int nGBufferMode, CBasePerMaterialContextData **pContextDataPtr )
{
}
