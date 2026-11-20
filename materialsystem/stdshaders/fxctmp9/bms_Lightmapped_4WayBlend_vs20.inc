#include "shaderlib/cshader.h"
class bms_lightmapped_4wayblend_vs20_Static_Index
{
private:
	int m_nSEAMLESS;
#ifdef _DEBUG
	bool m_bSEAMLESS;
#endif
public:
	void SetSEAMLESS( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nSEAMLESS = i;
#ifdef _DEBUG
		m_bSEAMLESS = true;
#endif
	}
	void SetSEAMLESS( bool i )
	{
		m_nSEAMLESS = i ? 1 : 0;
#ifdef _DEBUG
		m_bSEAMLESS = true;
#endif
	}
public:
	bms_lightmapped_4wayblend_vs20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bSEAMLESS = false;
#endif // _DEBUG
		m_nSEAMLESS = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bSEAMLESS;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nSEAMLESS ) + 0;
	}
};
#define shaderStaticTest_bms_lightmapped_4wayblend_vs20 vsh_forgot_to_set_static_SEAMLESS + 0
class bms_lightmapped_4wayblend_vs20_Dynamic_Index
{
public:
	bms_lightmapped_4wayblend_vs20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_bms_lightmapped_4wayblend_vs20 0

static const ShaderComboInformation_t s_StaticComboArray_bms_Lightmapped_4WayBlend_vs20[1] = 
{
	{ "SEAMLESS", 0, 1 },
};
static const ShaderComboSemantics_t bms_Lightmapped_4WayBlend_vs20_combos =
{
	"bms_Lightmapped_4WayBlend_vs20", NULL, 0, s_StaticComboArray_bms_Lightmapped_4WayBlend_vs20, 1 
};

class ConstructMe_bms_Lightmapped_4WayBlend_vs20
{
public:
	ConstructMe_bms_Lightmapped_4WayBlend_vs20()
	{
		GetShaderDLL()->AddShaderComboInformation( &bms_Lightmapped_4WayBlend_vs20_combos );
	}
};

static ConstructMe_bms_Lightmapped_4WayBlend_vs20 s_ConstructMe_bms_Lightmapped_4WayBlend_vs20;
