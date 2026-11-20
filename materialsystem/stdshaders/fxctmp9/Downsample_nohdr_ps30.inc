#include "shaderlib/cshader.h"
class downsample_nohdr_ps30_Static_Index
{
private:
	int m_nSRGB_ADAPTER;
#ifdef _DEBUG
	bool m_bSRGB_ADAPTER;
#endif
public:
	void SetSRGB_ADAPTER( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nSRGB_ADAPTER = i;
#ifdef _DEBUG
		m_bSRGB_ADAPTER = true;
#endif
	}
	void SetSRGB_ADAPTER( bool i )
	{
		m_nSRGB_ADAPTER = i ? 1 : 0;
#ifdef _DEBUG
		m_bSRGB_ADAPTER = true;
#endif
	}
private:
	int m_nSINGLE_SAMPLE;
#ifdef _DEBUG
	bool m_bSINGLE_SAMPLE;
#endif
public:
	void SetSINGLE_SAMPLE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nSINGLE_SAMPLE = i;
#ifdef _DEBUG
		m_bSINGLE_SAMPLE = true;
#endif
	}
	void SetSINGLE_SAMPLE( bool i )
	{
		m_nSINGLE_SAMPLE = i ? 1 : 0;
#ifdef _DEBUG
		m_bSINGLE_SAMPLE = true;
#endif
	}
private:
	int m_nCSTRIKE;
#ifdef _DEBUG
	bool m_bCSTRIKE;
#endif
public:
	void SetCSTRIKE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nCSTRIKE = i;
#ifdef _DEBUG
		m_bCSTRIKE = true;
#endif
	}
	void SetCSTRIKE( bool i )
	{
		m_nCSTRIKE = i ? 1 : 0;
#ifdef _DEBUG
		m_bCSTRIKE = true;
#endif
	}
public:
	downsample_nohdr_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bSRGB_ADAPTER = false;
#endif // _DEBUG
		m_nSRGB_ADAPTER = 0;
#ifdef _DEBUG
		m_bSINGLE_SAMPLE = false;
#endif // _DEBUG
		m_nSINGLE_SAMPLE = 0;
#ifdef _DEBUG
		m_bCSTRIKE = false;
#endif // _DEBUG
		m_nCSTRIKE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bSRGB_ADAPTER && m_bSINGLE_SAMPLE && m_bCSTRIKE;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nSRGB_ADAPTER ) + ( 2 * m_nSINGLE_SAMPLE ) + ( 4 * m_nCSTRIKE ) + 0;
	}
};
#define shaderStaticTest_downsample_nohdr_ps30 psh_forgot_to_set_static_SRGB_ADAPTER + psh_forgot_to_set_static_SINGLE_SAMPLE + psh_forgot_to_set_static_CSTRIKE + 0
class downsample_nohdr_ps30_Dynamic_Index
{
public:
	downsample_nohdr_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
#endif // _DEBUG
		return 0;
	}
};
#define shaderDynamicTest_downsample_nohdr_ps30 0

static const ShaderComboInformation_t s_StaticComboArray_Downsample_nohdr_ps30[3] = 
{
	{ "SRGB_ADAPTER", 0, 1 },
	{ "SINGLE_SAMPLE", 0, 1 },
	{ "CSTRIKE", 0, 1 },
};
static const ShaderComboSemantics_t Downsample_nohdr_ps30_combos =
{
	"Downsample_nohdr_ps30", NULL, 0, s_StaticComboArray_Downsample_nohdr_ps30, 3 
};

class ConstructMe_Downsample_nohdr_ps30
{
public:
	ConstructMe_Downsample_nohdr_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &Downsample_nohdr_ps30_combos );
	}
};

static ConstructMe_Downsample_nohdr_ps30 s_ConstructMe_Downsample_nohdr_ps30;
