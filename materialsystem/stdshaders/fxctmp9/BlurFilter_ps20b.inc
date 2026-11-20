#include "shaderlib/cshader.h"
class blurfilter_ps20b_Static_Index
{
private:
	int m_nCONVERT_TO_SRGB;
#ifdef _DEBUG
	bool m_bCONVERT_TO_SRGB;
#endif
public:
	void SetCONVERT_TO_SRGB( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nCONVERT_TO_SRGB = i;
#ifdef _DEBUG
		m_bCONVERT_TO_SRGB = true;
#endif
	}
	void SetCONVERT_TO_SRGB( bool i )
	{
		m_nCONVERT_TO_SRGB = i ? 1 : 0;
#ifdef _DEBUG
		m_bCONVERT_TO_SRGB = true;
#endif
	}
private:
	int m_nAPPROX_SRGB_ADAPTER;
#ifdef _DEBUG
	bool m_bAPPROX_SRGB_ADAPTER;
#endif
public:
	void SetAPPROX_SRGB_ADAPTER( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nAPPROX_SRGB_ADAPTER = i;
#ifdef _DEBUG
		m_bAPPROX_SRGB_ADAPTER = true;
#endif
	}
	void SetAPPROX_SRGB_ADAPTER( bool i )
	{
		m_nAPPROX_SRGB_ADAPTER = i ? 1 : 0;
#ifdef _DEBUG
		m_bAPPROX_SRGB_ADAPTER = true;
#endif
	}
public:
	blurfilter_ps20b_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bCONVERT_TO_SRGB = true;
#endif // _DEBUG
		m_nCONVERT_TO_SRGB = g_pHardwareConfig->NeedsShaderSRGBConversion();
#ifdef _DEBUG
		m_bAPPROX_SRGB_ADAPTER = false;
#endif // _DEBUG
		m_nAPPROX_SRGB_ADAPTER = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bCONVERT_TO_SRGB && m_bAPPROX_SRGB_ADAPTER;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 2 * m_nCONVERT_TO_SRGB ) + ( 4 * m_nAPPROX_SRGB_ADAPTER ) + 0;
	}
};
#define shaderStaticTest_blurfilter_ps20b psh_forgot_to_set_static_APPROX_SRGB_ADAPTER + 0
class blurfilter_ps20b_Dynamic_Index
{
private:
	int m_nNEW_BLOOM;
#ifdef _DEBUG
	bool m_bNEW_BLOOM;
#endif
public:
	void SetNEW_BLOOM( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nNEW_BLOOM = i;
#ifdef _DEBUG
		m_bNEW_BLOOM = true;
#endif
	}
	void SetNEW_BLOOM( bool i )
	{
		m_nNEW_BLOOM = i ? 1 : 0;
#ifdef _DEBUG
		m_bNEW_BLOOM = true;
#endif
	}
public:
	blurfilter_ps20b_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bNEW_BLOOM = false;
#endif // _DEBUG
		m_nNEW_BLOOM = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bNEW_BLOOM;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nNEW_BLOOM ) + 0;
	}
};
#define shaderDynamicTest_blurfilter_ps20b psh_forgot_to_set_dynamic_NEW_BLOOM + 0

static const ShaderComboInformation_t s_DynamicComboArray_BlurFilter_ps20b[1] = 
{
	{ "NEW_BLOOM", 0, 1 },
};

static const ShaderComboInformation_t s_StaticComboArray_BlurFilter_ps20b[2] = 
{
	{ "CONVERT_TO_SRGB", 0, 1 },
	{ "APPROX_SRGB_ADAPTER", 0, 1 },
};
static const ShaderComboSemantics_t BlurFilter_ps20b_combos =
{
	"BlurFilter_ps20b", s_DynamicComboArray_BlurFilter_ps20b, 1, s_StaticComboArray_BlurFilter_ps20b, 2 
};

class ConstructMe_BlurFilter_ps20b
{
public:
	ConstructMe_BlurFilter_ps20b()
	{
		GetShaderDLL()->AddShaderComboInformation( &BlurFilter_ps20b_combos );
	}
};

static ConstructMe_BlurFilter_ps20b s_ConstructMe_BlurFilter_ps20b;
