#include "shaderlib/cshader.h"
class bms_flare_threshold_ps20b_Static_Index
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
public:
	bms_flare_threshold_ps20b_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bCONVERT_TO_SRGB = true;
#endif // _DEBUG
		m_nCONVERT_TO_SRGB = g_pHardwareConfig->NeedsShaderSRGBConversion();
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bCONVERT_TO_SRGB;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nCONVERT_TO_SRGB ) + 0;
	}
};
#define shaderStaticTest_bms_flare_threshold_ps20b 0
class bms_flare_threshold_ps20b_Dynamic_Index
{
public:
	bms_flare_threshold_ps20b_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_bms_flare_threshold_ps20b 0

static const ShaderComboInformation_t s_StaticComboArray_bms_flare_threshold_ps20b[1] = 
{
	{ "CONVERT_TO_SRGB", 0, 1 },
};
static const ShaderComboSemantics_t bms_flare_threshold_ps20b_combos =
{
	"bms_flare_threshold_ps20b", NULL, 0, s_StaticComboArray_bms_flare_threshold_ps20b, 1 
};

class ConstructMe_bms_flare_threshold_ps20b
{
public:
	ConstructMe_bms_flare_threshold_ps20b()
	{
		GetShaderDLL()->AddShaderComboInformation( &bms_flare_threshold_ps20b_combos );
	}
};

static ConstructMe_bms_flare_threshold_ps20b s_ConstructMe_bms_flare_threshold_ps20b;
