//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for VertexLitGeneric (GBProp shaders): the per-material context
//			shared with DrawVertexLitGeneric_DX9 and the mat_perf_test_shader debug draws.
//
//=============================================================================

#ifndef GBPROP_HELPER_H
#define GBPROP_HELPER_H
#ifdef _WIN32
#pragma once
#endif

#include "BaseVSShader.h"
#include "commandbuilder.h"
#include "vertexlitgeneric_dx9_helper.h"

extern int g_nSnapShots;

class CVertexLitGeneric_DX9_Context : public CBasePerMaterialContextData
{
public:
	CCommandBufferBuilder< CFixedCommandStorageBuffer< 800 > > m_SemiStaticCmdsOut;
	bool m_bForceMinimal;
	bool m_bOnePixelTextures;
	bool m_bTexturedPolys;
	bool m_bHasEnvmap;
	bool m_bFullyOpaque;
	bool m_bMorphing;
	bool m_bPom;
	bool m_bTreesSway;
	bool m_bHasAlpha2Map;
	bool m_bHasBump;

	CVertexLitGeneric_DX9_Context() : m_bForceMinimal( false ), m_bOnePixelTextures( false ), m_bTexturedPolys( false ), m_bHasEnvmap( false ),
		m_bFullyOpaque( false ), m_bMorphing( false ), m_bPom( false ), m_bTreesSway( false ), m_bHasAlpha2Map( false ), m_bHasBump( false ) {}
};

void DrawGBProp_GBuffer_DX9_Debug( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
								   bool bVertexLitGeneric, VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
								   CBasePerMaterialContextData **pContextDataPtr, bool bNewContext );

void DrawGBProp_DX9_Debug( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
						   bool bVertexLitGeneric, bool bHasFlashlight, VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
						   int nGBufferMode, CBasePerMaterialContextData **pContextDataPtr, bool bNewContext );

#endif // GBPROP_HELPER_H
