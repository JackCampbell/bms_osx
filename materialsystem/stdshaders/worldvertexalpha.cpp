//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $Header: $
// $NoKeywords: $
//=============================================================================//

#include "BaseVSShader.h"

#include "WorldVertexAlpha.inc"
#include "worldvertexalpha_ps20.inc"
#include "worldvertexalpha_ps20b.inc"

BEGIN_VS_SHADER( WorldVertexAlpha, 
			  "Help for WorldVertexAlpha" )

	BEGIN_SHADER_PARAMS
	END_SHADER_PARAMS

	SHADER_INIT_PARAMS()
	{
	}
	SHADER_INIT
	{
	}

	SHADER_FALLBACK
	{
		return 0;
	}

	SHADER_DRAW
	{
		Msg( "WorldVertexAlpha is not supported anymore" );
	}
END_SHADER
