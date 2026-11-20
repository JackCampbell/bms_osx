#include "shaderlib/cshader.h"
class gblight_vs30_Static_Index
{
private:
	int m_nINSIDE_TYPE;
#ifdef _DEBUG
	bool m_bINSIDE_TYPE;
#endif
public:
	void SetINSIDE_TYPE( int i )
	{
		Assert( i >= 0 && i <= 2 );
		m_nINSIDE_TYPE = i;
#ifdef _DEBUG
		m_bINSIDE_TYPE = true;
#endif
	}
	void SetINSIDE_TYPE( bool i )
	{
		m_nINSIDE_TYPE = i ? 1 : 0;
#ifdef _DEBUG
		m_bINSIDE_TYPE = true;
#endif
	}
public:
	gblight_vs30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bINSIDE_TYPE = false;
#endif // _DEBUG
		m_nINSIDE_TYPE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bINSIDE_TYPE;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nINSIDE_TYPE ) + 0;
	}
};
#define shaderStaticTest_gblight_vs30 vsh_forgot_to_set_static_INSIDE_TYPE + 0
class gblight_vs30_Dynamic_Index
{
public:
	gblight_vs30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_gblight_vs30 0

static const ShaderComboInformation_t s_StaticComboArray_GBLight_vs30[1] = 
{
	{ "INSIDE_TYPE", 0, 2 },
};
static const ShaderComboSemantics_t GBLight_vs30_combos =
{
	"GBLight_vs30", NULL, 0, s_StaticComboArray_GBLight_vs30, 1 
};

class ConstructMe_GBLight_vs30
{
public:
	ConstructMe_GBLight_vs30()
	{
		GetShaderDLL()->AddShaderComboInformation( &GBLight_vs30_combos );
	}
};

static ConstructMe_GBLight_vs30 s_ConstructMe_GBLight_vs30;
