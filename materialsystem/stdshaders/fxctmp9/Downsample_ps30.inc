#include "shaderlib/cshader.h"
class downsample_ps30_Static_Index
{
private:
	int m_nNEW_VER;
#ifdef _DEBUG
	bool m_bNEW_VER;
#endif
public:
	void SetNEW_VER( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nNEW_VER = i;
#ifdef _DEBUG
		m_bNEW_VER = true;
#endif
	}
	void SetNEW_VER( bool i )
	{
		m_nNEW_VER = i ? 1 : 0;
#ifdef _DEBUG
		m_bNEW_VER = true;
#endif
	}
public:
	downsample_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bNEW_VER = false;
#endif // _DEBUG
		m_nNEW_VER = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bNEW_VER;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nNEW_VER ) + 0;
	}
};
#define shaderStaticTest_downsample_ps30 psh_forgot_to_set_static_NEW_VER + 0
class downsample_ps30_Dynamic_Index
{
public:
	downsample_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_downsample_ps30 0

static const ShaderComboInformation_t s_StaticComboArray_Downsample_ps30[1] = 
{
	{ "NEW_VER", 0, 1 },
};
static const ShaderComboSemantics_t Downsample_ps30_combos =
{
	"Downsample_ps30", NULL, 0, s_StaticComboArray_Downsample_ps30, 1 
};

class ConstructMe_Downsample_ps30
{
public:
	ConstructMe_Downsample_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &Downsample_ps30_combos );
	}
};

static ConstructMe_Downsample_ps30 s_ConstructMe_Downsample_ps30;
