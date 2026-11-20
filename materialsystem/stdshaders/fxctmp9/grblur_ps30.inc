#include "shaderlib/cshader.h"
class grblur_ps30_Static_Index
{
public:
	grblur_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_grblur_ps30 0
class grblur_ps30_Dynamic_Index
{
private:
	int m_nNUM_SAMPLES_COUNT_COMBO;
#ifdef _DEBUG
	bool m_bNUM_SAMPLES_COUNT_COMBO;
#endif
public:
	void SetNUM_SAMPLES_COUNT_COMBO( int i )
	{
		Assert( i >= 0 && i <= 4 );
		m_nNUM_SAMPLES_COUNT_COMBO = i;
#ifdef _DEBUG
		m_bNUM_SAMPLES_COUNT_COMBO = true;
#endif
	}
	void SetNUM_SAMPLES_COUNT_COMBO( bool i )
	{
		m_nNUM_SAMPLES_COUNT_COMBO = i ? 1 : 0;
#ifdef _DEBUG
		m_bNUM_SAMPLES_COUNT_COMBO = true;
#endif
	}
public:
	grblur_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bNUM_SAMPLES_COUNT_COMBO = false;
#endif // _DEBUG
		m_nNUM_SAMPLES_COUNT_COMBO = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bNUM_SAMPLES_COUNT_COMBO;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nNUM_SAMPLES_COUNT_COMBO ) + 0;
	}
};
#define shaderDynamicTest_grblur_ps30 psh_forgot_to_set_dynamic_NUM_SAMPLES_COUNT_COMBO + 0

static const ShaderComboInformation_t s_DynamicComboArray_grblur_ps30[1] = 
{
	{ "NUM_SAMPLES_COUNT_COMBO", 0, 4 },
};
static const ShaderComboSemantics_t grblur_ps30_combos =
{
	"grblur_ps30", s_DynamicComboArray_grblur_ps30, 1, NULL, 0 
};

class ConstructMe_grblur_ps30
{
public:
	ConstructMe_grblur_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &grblur_ps30_combos );
	}
};

static ConstructMe_grblur_ps30 s_ConstructMe_grblur_ps30;
