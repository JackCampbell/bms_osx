//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Per-material context shared by LightmappedGeneric and the Crowbar G-buffer brush draws
//			(GBBrush shaders, mat_perf_test_shader flags in the last three bools).
//
//=============================================================================

#ifndef GBBRUSH_HELPER_H
#define GBBRUSH_HELPER_H
#ifdef _WIN32
#pragma once
#endif

#include "BaseVSShader.h"
#include "commandbuilder.h"

class CLightmappedGeneric_DX9_Context : public CBasePerMaterialContextData
{
public:
	uint8 *m_pStaticCmds;
	CCommandBufferBuilder< CFixedCommandStorageBuffer< 1000 > > m_SemiStaticCmdsOut;

	bool m_bVertexShaderFastPath;
	bool m_bPixelShaderFastPath;
	bool m_bPixelShaderForceFastPathBecauseOutline;
	bool m_bFullyOpaque;
	bool m_bFullyOpaqueWithoutAlphaTest;
	bool m_bForceMinimal;
	bool m_bOnePixelTextures;
	bool m_bTexturedPolys;

	void ResetStaticCmds( void )
	{
		if ( m_pStaticCmds )
		{
			delete[] m_pStaticCmds;
			m_pStaticCmds = NULL;
		}
	}

	CLightmappedGeneric_DX9_Context( void )
	{
		m_pStaticCmds = NULL;
		m_bForceMinimal = false;
		m_bOnePixelTextures = false;
		m_bTexturedPolys = false;
	}

	~CLightmappedGeneric_DX9_Context( void )
	{
		ResetStaticCmds();
	}

};

#endif // GBBRUSH_HELPER_H
