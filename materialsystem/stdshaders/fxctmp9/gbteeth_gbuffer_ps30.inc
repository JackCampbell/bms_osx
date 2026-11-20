#include "shaderlib/cshader.h"
class gbteeth_gbuffer_ps30_Static_Index
{
public:
	gbteeth_gbuffer_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_gbteeth_gbuffer_ps30 0
class gbteeth_gbuffer_ps30_Dynamic_Index
{
private:
	int m_nGBUFFER_QUALITY;
#ifdef _DEBUG
	bool m_bGBUFFER_QUALITY;
#endif
public:
	void SetGBUFFER_QUALITY( int i )
	{
		Assert( i >= 0 && i <= 3 );
		m_nGBUFFER_QUALITY = i;
#ifdef _DEBUG
		m_bGBUFFER_QUALITY = true;
#endif
	}
	void SetGBUFFER_QUALITY( bool i )
	{
		m_nGBUFFER_QUALITY = i ? 1 : 0;
#ifdef _DEBUG
		m_bGBUFFER_QUALITY = true;
#endif
	}
public:
	gbteeth_gbuffer_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bGBUFFER_QUALITY = false;
#endif // _DEBUG
		m_nGBUFFER_QUALITY = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bGBUFFER_QUALITY;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nGBUFFER_QUALITY ) + 0;
	}
};
#define shaderDynamicTest_gbteeth_gbuffer_ps30 psh_forgot_to_set_dynamic_GBUFFER_QUALITY + 0

static const ShaderComboInformation_t s_DynamicComboArray_gbteeth_gbuffer_ps30[1] = 
{
	{ "GBUFFER_QUALITY", 0, 3 },
};
static const ShaderComboSemantics_t gbteeth_gbuffer_ps30_combos =
{
	"gbteeth_gbuffer_ps30", s_DynamicComboArray_gbteeth_gbuffer_ps30, 1, NULL, 0 
};

class ConstructMe_gbteeth_gbuffer_ps30
{
public:
	ConstructMe_gbteeth_gbuffer_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &gbteeth_gbuffer_ps30_combos );
	}
};

static ConstructMe_gbteeth_gbuffer_ps30 s_ConstructMe_gbteeth_gbuffer_ps30;
