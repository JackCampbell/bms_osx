//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//============================================================================//

#include "BaseVSShader.h"
#include "common_hlsl_cpp_consts.h"
#include "convar.h"

#include "Downsample_nohdr_ps20.inc"
#include "Downsample_nohdr_ps20b.inc"
#include "Downsample_nohdr_ps30.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


BEGIN_VS_SHADER_FLAGS( Downsample_nohdr, "Help for Downsample_nohdr", SHADER_NOT_EDITABLE )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( BLOOMTINTENABLE, SHADER_PARAM_TYPE_INTEGER, "1", "" )
		SHADER_PARAM( CSTRIKE, SHADER_PARAM_TYPE_INTEGER, "0", "" )
		SHADER_PARAM( SINGLE_SAMPLE, SHADER_PARAM_TYPE_INTEGER, "0", "" )
	END_SHADER_PARAMS

#if defined( __linux__ ) && defined( __i386__ ) && __GNUC__ == 4 && __GNUC_MINOR__ == 8
#define BMS_SCOUT_LATE_DOWNSAMPLE_PARAMS
#else
	SHADER_INIT_PARAMS()
	{
		if ( !params[ BLOOMTINTENABLE ]->IsDefined() )
		{
			params[ BLOOMTINTENABLE ]->SetIntValue( 1 );
		}
	}
#endif

	SHADER_INIT
	{
		LoadTexture( BASETEXTURE );
	}

	SHADER_FALLBACK
	{
		if ( g_pHardwareConfig->GetDXSupportLevel() < 90 )
		{
			return "Downsample_nohdr_DX80";
		}
		return 0;
	}

	SHADER_DRAW
	{
		int bSingleSample = GetIntParam( SINGLE_SAMPLE, params, 0 ) > 0;

		SHADOW_STATE
		{
			pShaderShadow->EnableDepthWrites( false );
			pShaderShadow->EnableAlphaWrites( true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );

			// Only Valve's older macOS ToGL pegs render targets as sRGB; the 64-bit port uses togl/linuxwin, as Linux does
			bool bForceSRGBReadAndWrite = IsOSX() && !IsPlatform64Bits() && g_pHardwareConfig->CanDoSRGBReadFromRTs();
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, bForceSRGBReadAndWrite );
			pShaderShadow->EnableSRGBWrite( bForceSRGBReadAndWrite );

			pShaderShadow->VertexShaderVertexFormat( VERTEX_POSITION, 1, 0, 0 );

			pShaderShadow->SetVertexShader( "Downsample_vs20", 0 );
			
			if( g_pHardwareConfig->SupportsPixelShaders_2_b() || g_pHardwareConfig->ShouldAlwaysUseShaderModel2bShaders() )
			{
				DECLARE_STATIC_PIXEL_SHADER( downsample_nohdr_ps30 );
				SET_STATIC_PIXEL_SHADER_COMBO( CSTRIKE, params[ CSTRIKE ]->GetIntValue() ? 1 : 0 );
				SET_STATIC_PIXEL_SHADER_COMBO( SINGLE_SAMPLE, bSingleSample );
#ifndef _X360
				SET_STATIC_PIXEL_SHADER_COMBO( SRGB_ADAPTER, bForceSRGBReadAndWrite );
#endif
				SET_STATIC_PIXEL_SHADER( downsample_nohdr_ps30 );
			}
			else
			{
				DECLARE_STATIC_PIXEL_SHADER( downsample_nohdr_ps20 );
#if defined( _MSC_VER ) && !defined( PLATFORM_64BITS )
				SET_STATIC_PIXEL_SHADER_COMBO( CSTRIKE, params[CSTRIKE]->GetIntValue() ? 1 : 0 );
#else
				SET_STATIC_PIXEL_SHADER_COMBO( CSTRIKE, params[ CSTRIKE ]->GetIntValue() ? 1 : 0 );
#endif
				SET_STATIC_PIXEL_SHADER( downsample_nohdr_ps20 );
			}
		}

		DYNAMIC_STATE
		{
			BindTexture( SHADER_SAMPLER0, BASETEXTURE, -1 );

			int width, height;
			pShaderAPI->GetBackBufferDimensions( width, height );

			float v[4][4];
			float dX = 1.0f/width;
			float dY = 1.0f/height;
			if ( !bSingleSample )
			{
				v[0][0] = .5*dX;
				v[0][1] = .5*dY;
				v[1][0] = 2.5*dX;
				v[1][1] = .5*dY;
				v[2][0] = .5*dX;
				v[2][1] = 2.5*dY;
				v[3][0] = 2.5*dX;
				v[3][1] = 2.5*dY;
			}
			else
			{
				memset( v, 0, sizeof( v ) );
			}
			pShaderAPI->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, &v[0][0], 4 );

			pShaderAPI->SetVertexShaderIndex( 0 );

			float flPixelShaderParams[4] = { r_bloomtintr.GetFloat(),
											 r_bloomtintg.GetFloat(),
											 r_bloomtintb.GetFloat(),
											 r_bloomtintexponent.GetFloat() };
			int nBloomTintEnable = params[ BLOOMTINTENABLE ]->GetIntValue();
			if ( nBloomTintEnable == 0 )
			{
				flPixelShaderParams[0] = 0.333f;
				flPixelShaderParams[1] = 0.333f;
				flPixelShaderParams[2] = 0.333f;
				flPixelShaderParams[3] = 1.0f;
			}
			else if ( nBloomTintEnable == 2 )
			{
				flPixelShaderParams[0] = r_bloomtintr_nextgen.GetFloat();
				flPixelShaderParams[1] = r_bloomtintg_nextgen.GetFloat();
				flPixelShaderParams[2] = r_bloomtintb_nextgen.GetFloat();
				flPixelShaderParams[3] = r_bloomtintexponent_nextgen.GetFloat();
			}
			GPU_NEXTGEN_BLOOM_t bloomState = pShaderAPI->GetNextGenBloomState();
			const NextGenBloomState_t &nextGenBloom = *( const NextGenBloomState_t * )&bloomState;
			if ( nextGenBloom.m_bUseCustomBloomNextGen_tintExponent )
			{
				flPixelShaderParams[0] = nextGenBloom.m_fCustomBloomNextGen_r;
				flPixelShaderParams[1] = nextGenBloom.m_fCustomBloomNextGen_g;
				flPixelShaderParams[2] = nextGenBloom.m_fCustomBloomNextGen_b;
				flPixelShaderParams[3] = nextGenBloom.m_fCustomBloomNextGen_exponent;
			}
			pShaderAPI->SetPixelShaderConstant( 0, flPixelShaderParams, 1 );

			float flThreshold[4] = { r_bloom_nextgen_threshold.GetFloat(), 0.0f, 0.0f, 0.0f };
			if ( nextGenBloom.m_bUseCustomBloomNextGen_Threshold )
			{
				flThreshold[0] = nextGenBloom.m_fCustomBloomNextGen_Threshold;
			}
			pShaderAPI->SetPixelShaderConstant( 1, flThreshold, 1 );
						
			if( g_pHardwareConfig->SupportsPixelShaders_2_b() || g_pHardwareConfig->ShouldAlwaysUseShaderModel2bShaders() )
			{
				DECLARE_DYNAMIC_PIXEL_SHADER( downsample_nohdr_ps30 );
				SET_DYNAMIC_PIXEL_SHADER( downsample_nohdr_ps30 );
			}
			else
			{
				DECLARE_DYNAMIC_PIXEL_SHADER( downsample_nohdr_ps20 );
				SET_DYNAMIC_PIXEL_SHADER( downsample_nohdr_ps20 );
			}
		}
		Draw();
	}

#ifdef BMS_SCOUT_LATE_DOWNSAMPLE_PARAMS
	SHADER_INIT_PARAMS()
	{
		if ( !params[ BLOOMTINTENABLE ]->IsDefined() )
		{
			params[ BLOOMTINTENABLE ]->SetIntValue( 1 );
		}
	}
#endif
END_SHADER
