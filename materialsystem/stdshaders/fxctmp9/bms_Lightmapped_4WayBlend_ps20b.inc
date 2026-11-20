#include "shaderlib/cshader.h"
class bms_lightmapped_4wayblend_ps20b_Static_Index
{
public:
	bms_lightmapped_4wayblend_ps20b_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_bms_lightmapped_4wayblend_ps20b 0
class bms_lightmapped_4wayblend_ps20b_Dynamic_Index
{
private:
	int m_nPIXELFOGTYPE;
#ifdef _DEBUG
	bool m_bPIXELFOGTYPE;
#endif
public:
	void SetPIXELFOGTYPE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nPIXELFOGTYPE = i;
#ifdef _DEBUG
		m_bPIXELFOGTYPE = true;
#endif
	}
	void SetPIXELFOGTYPE( bool i )
	{
		m_nPIXELFOGTYPE = i ? 1 : 0;
#ifdef _DEBUG
		m_bPIXELFOGTYPE = true;
#endif
	}
public:
	bms_lightmapped_4wayblend_ps20b_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bPIXELFOGTYPE = false;
#endif // _DEBUG
		m_nPIXELFOGTYPE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bPIXELFOGTYPE;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nPIXELFOGTYPE ) + 0;
	}
};
#define shaderDynamicTest_bms_lightmapped_4wayblend_ps20b psh_forgot_to_set_dynamic_PIXELFOGTYPE + 0

static const ShaderComboInformation_t s_DynamicComboArray_bms_Lightmapped_4WayBlend_ps20b[1] = 
{
	{ "PIXELFOGTYPE", 0, 1 },
};
static const ShaderComboSemantics_t bms_Lightmapped_4WayBlend_ps20b_combos =
{
	"bms_Lightmapped_4WayBlend_ps20b", s_DynamicComboArray_bms_Lightmapped_4WayBlend_ps20b, 1, NULL, 0 
};

class ConstructMe_bms_Lightmapped_4WayBlend_ps20b
{
public:
	ConstructMe_bms_Lightmapped_4WayBlend_ps20b()
	{
		GetShaderDLL()->AddShaderComboInformation( &bms_Lightmapped_4WayBlend_ps20b_combos );
	}
};

static ConstructMe_bms_Lightmapped_4WayBlend_ps20b s_ConstructMe_bms_Lightmapped_4WayBlend_ps20b;
