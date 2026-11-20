#include "shaderlib/cshader.h"
class grportal_ps30_Static_Index
{
private:
	int m_nPS_MODE;
#ifdef _DEBUG
	bool m_bPS_MODE;
#endif
public:
	void SetPS_MODE( int i )
	{
		Assert( i >= 0 && i <= 3 );
		m_nPS_MODE = i;
#ifdef _DEBUG
		m_bPS_MODE = true;
#endif
	}
	void SetPS_MODE( bool i )
	{
		m_nPS_MODE = i ? 1 : 0;
#ifdef _DEBUG
		m_bPS_MODE = true;
#endif
	}
public:
	grportal_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bPS_MODE = false;
#endif // _DEBUG
		m_nPS_MODE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bPS_MODE;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nPS_MODE ) + 0;
	}
};
#define shaderStaticTest_grportal_ps30 psh_forgot_to_set_static_PS_MODE + 0
class grportal_ps30_Dynamic_Index
{
public:
	grportal_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_grportal_ps30 0

static const ShaderComboInformation_t s_StaticComboArray_grportal_ps30[1] = 
{
	{ "PS_MODE", 0, 3 },
};
static const ShaderComboSemantics_t grportal_ps30_combos =
{
	"grportal_ps30", NULL, 0, s_StaticComboArray_grportal_ps30, 1 
};

class ConstructMe_grportal_ps30
{
public:
	ConstructMe_grportal_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &grportal_ps30_combos );
	}
};

static ConstructMe_grportal_ps30 s_ConstructMe_grportal_ps30;
