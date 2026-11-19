//========= Copyright Valve Corporation, All rights reserved. ============//

#ifndef BMS_COLOR_MOD_PASS_HELPER_H
#define BMS_COLOR_MOD_PASS_HELPER_H
#ifdef _WIN32
#pragma once
#endif

#include <string.h>

//-----------------------------------------------------------------------------
// Forward declarations
//-----------------------------------------------------------------------------
class CBaseVSShader;
class IMaterialVar;
class IShaderDynamicAPI;
class IShaderShadow;

//-----------------------------------------------------------------------------
// Init params/ init/ draw methods
//-----------------------------------------------------------------------------
struct ColorModPassVars_t
{

	int m_nColorMaskTexture;
	int m_nPrimaryColor;
	int m_nSecondaryColor;
	int m_nTertiaryColor;
	int m_nBaseTextureTransform;
};

void InitParamsColorModPass( CBaseVSShader *pShader, IMaterialVar** params, const char *pMaterialName, ColorModPassVars_t &info );
void InitColorModPass( CBaseVSShader *pShader, IMaterialVar** params, ColorModPassVars_t &info );
void DrawColorModPass( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
					   IShaderShadow* pShaderShadow, ColorModPassVars_t &info, VertexCompressionType_t vertexCompression );

#endif // BMS_COLOR_MOD_PASS_HELPER_H
