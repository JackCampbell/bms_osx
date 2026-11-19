//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Retired four-way blend shader; Lightmapped_4WayBlend replaces it
//
//=============================================================================//

#include "BaseVSShader.h"

#include "bms_Lightmapped_4WayBlend_vs20.inc"
#include "bms_Lightmapped_4WayBlend_ps20b.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER( BMS_Lightmapped_4WayBlend, "Help for BMS_Lightmapped_4WayBlend" )

	BEGIN_SHADER_PARAMS
	END_SHADER_PARAMS

	SHADER_INIT_PARAMS()
	{
	}

	SHADER_FALLBACK
	{
		return 0;
	}

	SHADER_INIT
	{
	}

	SHADER_DRAW
	{
		Msg( "BMS_Lightmapped_4WayBlend is not supported anymore" );
	}
END_SHADER
