#include "shaderlib/cshader.h"
class bms_scanlines_ps20_Static_Index
{
public:
	bms_scanlines_ps20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_bms_scanlines_ps20 0
class bms_scanlines_ps20_Dynamic_Index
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
	bms_scanlines_ps20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_bms_scanlines_ps20 psh_forgot_to_set_dynamic_DARKPASS + 0

static const ShaderComboInformation_t s_DynamicComboArray_bms_scanlines_ps20[1] = 
{
	{ "DARKPASS", 0, 1 },
};
static const ShaderComboSemantics_t bms_scanlines_ps20_combos =
{
	"bms_scanlines_ps20", s_DynamicComboArray_bms_scanlines_ps20, 1, NULL, 0 
};

class ConstructMe_bms_scanlines_ps20
{
public:
	ConstructMe_bms_scanlines_ps20()
	{
		GetShaderDLL()->AddShaderComboInformation( &bms_scanlines_ps20_combos );
	}
};

static ConstructMe_bms_scanlines_ps20 s_ConstructMe_bms_scanlines_ps20;
