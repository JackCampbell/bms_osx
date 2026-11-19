//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for the skin shader (GBSkin shaders): the per-material context
//			shared with DrawSkin_DX9 and the mat_perf_test_shader debug draws.
//
//=============================================================================

#ifndef GBSKIN_HELPER_H
#define GBSKIN_HELPER_H
#ifdef _WIN32
#pragma once
#endif

#include "BaseVSShader.h"
#include "commandbuilder.h"
#include "skin_dx9_helper.h"

class CSkin_DX9_Context : public CBasePerMaterialContextData
{
public:
	CCommandBufferBuilder< CFixedCommandStorageBuffer< 800 > > m_SemiStaticCmdsOut;
	bool m_bFastPath;
	bool m_bForceMinimal;
	bool m_bOnePixelTextures;
	bool m_bTexturedPolys;
	bool m_bFullyOpaque;
	bool m_bHasWebShader;
	float m_flPhongExponentFactor;
	bool m_bHasPhongExponentFactor;
	float m_flRimMaskControl;

	CSkin_DX9_Context() : m_bFastPath( false ), m_bForceMinimal( false ), m_bOnePixelTextures( false ), m_bTexturedPolys( false ),
		m_bFullyOpaque( false ), m_bHasWebShader( false ), m_flPhongExponentFactor( 0 ), m_bHasPhongExponentFactor( false ), m_flRimMaskControl( 0 ) {}
};

void DrawGBSkin_GBuffer_DX9_Debug( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
								   IShaderShadow* pShaderShadow,
								   VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
								   CBasePerMaterialContextData **pContextDataPtr, bool bNewContext );

void DrawGBSkin_DX9_Debug( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
						   IShaderShadow* pShaderShadow, bool bHasFlashlight,
						   VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
						   int nGBufferMode, CBasePerMaterialContextData **pContextDataPtr, bool bNewContext );

#endif // GBSKIN_HELPER_H
