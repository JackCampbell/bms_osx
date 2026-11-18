//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for the eyes and eyerefract shaders (GBEyes shaders).
//
//=============================================================================

#include "BaseVSShader.h"
#include "eyes_dx8_dx9_helper.h"
#include "eye_refract_helper.h"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

void DrawGBEyes_GBuffer( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
						 IShaderShadow* pShaderShadow, Eyes_DX8_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
						 int nGBufferMode )
{
}

void DrawGBEyes( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
				 IShaderShadow* pShaderShadow, Eyes_DX8_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
				 int nGBufferMode )
{
}

void DrawGBEyesRefract_GBuffer( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
								IShaderShadow* pShaderShadow, bool bHasFlashlight, Eye_Refract_Vars_t &info,
								VertexCompressionType_t vertexCompression, int nGBufferMode )
{
}

void DrawGBEyesRefract( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
						IShaderShadow* pShaderShadow, bool bHasFlashlight, Eye_Refract_Vars_t &info,
						VertexCompressionType_t vertexCompression, int nGBufferMode )
{
}
