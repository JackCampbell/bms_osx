#include "shaderlib/cshader.h"
class bms_flare_modulate_ps20b_Static_Index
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
	int m_nDIRT;
#ifdef _DEBUG
	bool m_bDIRT;
#endif
public:
	void SetDIRT( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nDIRT = i;
#ifdef _DEBUG
		m_bDIRT = true;
#endif
	}
	void SetDIRT( bool i )
	{
		m_nDIRT = i ? 1 : 0;
#ifdef _DEBUG
		m_bDIRT = true;
#endif
	}
public:
	bms_flare_modulate_ps20b_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bCONVERT_TO_SRGB = true;
#endif // _DEBUG
		m_nCONVERT_TO_SRGB = g_pHardwareConfig->NeedsShaderSRGBConversion();
#ifdef _DEBUG
		m_bDIRT = false;
#endif // _DEBUG
		m_nDIRT = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bCONVERT_TO_SRGB && m_bDIRT;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nCONVERT_TO_SRGB ) + ( 2 * m_nDIRT ) + 0;
	}
};
#define shaderStaticTest_bms_flare_modulate_ps20b psh_forgot_to_set_static_DIRT + 0
class bms_flare_modulate_ps20b_Dynamic_Index
{
public:
	bms_flare_modulate_ps20b_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_bms_flare_modulate_ps20b 0

static const ShaderComboInformation_t s_StaticComboArray_bms_flare_modulate_ps20b[2] = 
{
	{ "CONVERT_TO_SRGB", 0, 1 },
	{ "DIRT", 0, 1 },
};
static const ShaderComboSemantics_t bms_flare_modulate_ps20b_combos =
{
	"bms_flare_modulate_ps20b", NULL, 0, s_StaticComboArray_bms_flare_modulate_ps20b, 2 
};

class ConstructMe_bms_flare_modulate_ps20b
{
public:
	ConstructMe_bms_flare_modulate_ps20b()
	{
		GetShaderDLL()->AddShaderComboInformation( &bms_flare_modulate_ps20b_combos );
	}
};

static ConstructMe_bms_flare_modulate_ps20b s_ConstructMe_bms_flare_modulate_ps20b;
