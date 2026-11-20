#include "shaderlib/cshader.h"
class blurcombine_ps30_Static_Index
{
private:
	int m_nTAKE_AVG;
#ifdef _DEBUG
	bool m_bTAKE_AVG;
#endif
public:
	void SetTAKE_AVG( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nTAKE_AVG = i;
#ifdef _DEBUG
		m_bTAKE_AVG = true;
#endif
	}
	void SetTAKE_AVG( bool i )
	{
		m_nTAKE_AVG = i ? 1 : 0;
#ifdef _DEBUG
		m_bTAKE_AVG = true;
#endif
	}
public:
	blurcombine_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bTAKE_AVG = false;
#endif // _DEBUG
		m_nTAKE_AVG = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bTAKE_AVG;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nTAKE_AVG ) + 0;
	}
};
#define shaderStaticTest_blurcombine_ps30 psh_forgot_to_set_static_TAKE_AVG + 0
class blurcombine_ps30_Dynamic_Index
{
public:
	blurcombine_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_blurcombine_ps30 0

static const ShaderComboInformation_t s_StaticComboArray_blurcombine_ps30[1] = 
{
	{ "TAKE_AVG", 0, 1 },
};
static const ShaderComboSemantics_t blurcombine_ps30_combos =
{
	"blurcombine_ps30", NULL, 0, s_StaticComboArray_blurcombine_ps30, 1 
};

class ConstructMe_blurcombine_ps30
{
public:
	ConstructMe_blurcombine_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &blurcombine_ps30_combos );
	}
};

static ConstructMe_blurcombine_ps30 s_ConstructMe_blurcombine_ps30;
