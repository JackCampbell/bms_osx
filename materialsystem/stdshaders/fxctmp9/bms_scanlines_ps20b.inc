#include "shaderlib/cshader.h"
class bms_scanlines_ps20b_Static_Index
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
	bms_scanlines_ps20b_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
		return ( 2 * m_nCONVERT_TO_SRGB ) + 0;
	}
};
#define shaderStaticTest_bms_scanlines_ps20b 0
class bms_scanlines_ps20b_Dynamic_Index
{
private:
	int m_nDARKPASS;
#ifdef _DEBUG
	bool m_bDARKPASS;
#endif
public:
	void SetDARKPASS( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nDARKPASS = i;
#ifdef _DEBUG
		m_bDARKPASS = true;
#endif
	}
	void SetDARKPASS( bool i )
	{
		m_nDARKPASS = i ? 1 : 0;
#ifdef _DEBUG
		m_bDARKPASS = true;
#endif
	}
public:
	bms_scanlines_ps20b_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bDARKPASS = false;
#endif // _DEBUG
		m_nDARKPASS = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bDARKPASS;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nDARKPASS ) + 0;
	}
};
#define shaderDynamicTest_bms_scanlines_ps20b psh_forgot_to_set_dynamic_DARKPASS + 0

static const ShaderComboInformation_t s_DynamicComboArray_bms_scanlines_ps20b[1] = 
{
	{ "DARKPASS", 0, 1 },
};

static const ShaderComboInformation_t s_StaticComboArray_bms_scanlines_ps20b[1] = 
{
	{ "CONVERT_TO_SRGB", 0, 1 },
};
static const ShaderComboSemantics_t bms_scanlines_ps20b_combos =
{
	"bms_scanlines_ps20b", s_DynamicComboArray_bms_scanlines_ps20b, 1, s_StaticComboArray_bms_scanlines_ps20b, 1 
};

class ConstructMe_bms_scanlines_ps20b
{
public:
	ConstructMe_bms_scanlines_ps20b()
	{
		GetShaderDLL()->AddShaderComboInformation( &bms_scanlines_ps20b_combos );
	}
};

static ConstructMe_bms_scanlines_ps20b s_ConstructMe_bms_scanlines_ps20b;
