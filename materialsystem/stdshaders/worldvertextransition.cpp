//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $Header: $
// $NoKeywords: $
//=============================================================================//

#include "BaseVSShader.h"
#include "convar.h"

#include "worldvertextransition_dx8_helper.h"
#include "lightmappedgeneric_dx9_helper.h"

static LightmappedGeneric_DX9_Vars_t s_info;


DEFINE_FALLBACK_SHADER( WorldVertexTransition, WorldVertexTransition_DX9 )

BEGIN_VS_SHADER( WorldVertexTransition_DX9, "Help for WorldVertexTransition" )

	BEGIN_SHADER_PARAMS
	END_SHADER_PARAMS

	SHADER_FALLBACK
	{
		return 0;
	}

	SHADER_INIT_PARAMS()
	{
	}

	SHADER_INIT
	{
	}

	SHADER_DRAW
	{
		Msg( "WorldVertexTransition is not supported anymore. Use Lightmapgeneric instead." );
	}
END_SHADER

