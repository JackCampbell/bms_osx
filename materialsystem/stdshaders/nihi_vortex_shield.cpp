//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar Nihilanth vortex shield
//
//=============================================================================//

#include "BaseVSShader.h"

#include "nihi_vortex_shield_vs30.inc"
#include "nihi_vortex_shield_ps30.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static ConVar sk_nihi_vs_burn_col_boost( "sk_nihi_vs_burn_col_boost", "0.0" );
static ConVar sk_nihi_vs_burn_alpha_boost( "sk_nihi_vs_burn_alpha_boost", "0.0" );

BEGIN_VS_SHADER( nihi_vortex_Shield, "Help for nihi_vortex_Shield" )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( BURN_NOISE, SHADER_PARAM_TYPE_TEXTURE, "", "" )
		SHADER_PARAM( BURN_GRAD, SHADER_PARAM_TYPE_TEXTURE, "", "" )
	END_SHADER_PARAMS

#if defined( __linux__ ) && defined( __i386__ ) && __GNUC__ == 4 && __GNUC_MINOR__ == 8
#define BMS_SCOUT_LATE_SHIELD_PARAMS
#else
	SHADER_INIT_PARAMS()
	{
	}
#endif

	SHADER_FALLBACK
	{
		if ( g_pConfig->bEditMode || g_pHardwareConfig->GetDXSupportLevel() < 95 )
			return "UnlitGeneric";
		return 0;
	}

#ifdef BMS_SCOUT_LATE_SHIELD_PARAMS
	SHADER_INIT_PARAMS()
	{
	}
#endif

	SHADER_INIT
	{
		if ( params[BASETEXTURE]->IsDefined() )
			LoadTexture( BASETEXTURE );
		if ( BURN_NOISE != -1 && params[BURN_NOISE]->IsDefined() )
			LoadTexture( BURN_NOISE );
		if ( BURN_GRAD != -1 && params[BURN_GRAD]->IsDefined() )
			LoadTexture( BURN_GRAD );
	}

	SHADER_DRAW
	{
		if ( UsingGBuffer( params ) )
		{
			Draw( false );
			return;
		}

		SHADOW_STATE
		{
			int pTexCoordDim[1] = { 2 };
			pShaderShadow->VertexShaderVertexFormat( VERTEX_POSITION | VERTEX_NORMAL | VERTEX_FORMAT_COMPRESSED, 1, pTexCoordDim, 0 );

			pShaderShadow->EnableDepthTest( true );
			pShaderShadow->EnableAlphaTest( false );
			pShaderShadow->EnableAlphaWrites( false );
			pShaderShadow->EnableSRGBWrite( true );
			pShaderShadow->EnableColorWrites( true );
			SetAdditiveBlendingShadowState( BASETEXTURE, true );

			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER2, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, false );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER2, true );

			DECLARE_STATIC_VERTEX_SHADER( nihi_vortex_shield_vs30 );
			int vsh_forgot_to_set_static_VERTEXCOLOR = 0;
			SET_STATIC_VERTEX_SHADER( nihi_vortex_shield_vs30 );

			DECLARE_STATIC_PIXEL_SHADER( nihi_vortex_shield_ps30 );
			SET_STATIC_PIXEL_SHADER( nihi_vortex_shield_ps30 );
		}
		DYNAMIC_STATE
		{
			GPU_NIHI_SHIELD_DATA_t shieldState = pShaderAPI->GetNihiShieldState();
			shieldState.m_vecData1.x = sk_nihi_vs_burn_col_boost.GetFloat();
			shieldState.m_vecData1.y = sk_nihi_vs_burn_alpha_boost.GetFloat();

			DECLARE_DYNAMIC_VERTEX_SHADER( nihi_vortex_shield_vs30 );
			SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, ( int ) vertexCompression );
			int vsh_forgot_to_set_dynamic_DOWATERFOG = 0;
			int vsh_forgot_to_set_dynamic_SKINNING = 0;
			SET_DYNAMIC_VERTEX_SHADER( nihi_vortex_shield_vs30 );

			DECLARE_DYNAMIC_PIXEL_SHADER( nihi_vortex_shield_ps30 );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( SKIP_IMPACT_POINTS, shieldState.bSkipImpactPoints );
			SET_DYNAMIC_PIXEL_SHADER( nihi_vortex_shield_ps30 );

			SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, BASETEXTURE );

			pShaderAPI->SetPixelShaderConstant( 0, shieldState.m_vecData0.Base(), 23, true );
			pShaderAPI->SetPixelShaderConstant( 64, shieldState.m_vecData3[0].Base(), 20, true );

			if ( params[BASETEXTURE]->IsDefined() )
				BindTexture( SHADER_SAMPLER0, params[BASETEXTURE]->GetTextureValue(), 0 );
			else
				pShaderAPI->BindStandardTexture( SHADER_SAMPLER0, TEXTURE_WHITE );

			if ( params[BURN_NOISE]->IsDefined() )
				BindTexture( SHADER_SAMPLER1, params[BURN_NOISE]->GetTextureValue(), 0 );
			else
				pShaderAPI->BindStandardTexture( SHADER_SAMPLER1, TEXTURE_WHITE );

			if ( params[BURN_GRAD]->IsDefined() )
				BindTexture( SHADER_SAMPLER2, params[BURN_GRAD]->GetTextureValue(), 0 );
			else
				pShaderAPI->BindStandardTexture( SHADER_SAMPLER2, TEXTURE_WHITE );

			pShaderAPI->SetAutoConstantsEnabledDisabled( true );
		}
		Draw( !UsingFlashlight( params ) );
	}
END_SHADER
