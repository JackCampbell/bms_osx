#include "shaderlib/cshader.h"
class copyshader_vs30_Static_Index
{
private:
	int m_nCOPY_PARTIAL;
#ifdef _DEBUG
	bool m_bCOPY_PARTIAL;
#endif
public:
	void SetCOPY_PARTIAL( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nCOPY_PARTIAL = i;
#ifdef _DEBUG
		m_bCOPY_PARTIAL = true;
#endif
	}
	void SetCOPY_PARTIAL( bool i )
	{
		m_nCOPY_PARTIAL = i ? 1 : 0;
#ifdef _DEBUG
		m_bCOPY_PARTIAL = true;
#endif
	}
public:
	copyshader_vs30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bCOPY_PARTIAL = false;
#endif // _DEBUG
		m_nCOPY_PARTIAL = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bCOPY_PARTIAL;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nCOPY_PARTIAL ) + 0;
	}
};
#define shaderStaticTest_copyshader_vs30 vsh_forgot_to_set_static_COPY_PARTIAL + 0
class copyshader_vs30_Dynamic_Index
{
public:
	copyshader_vs30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_copyshader_vs30 0

static const ShaderComboInformation_t s_StaticComboArray_copyshader_vs30[1] = 
{
	{ "COPY_PARTIAL", 0, 1 },
};
static const ShaderComboSemantics_t copyshader_vs30_combos =
{
	"copyshader_vs30", NULL, 0, s_StaticComboArray_copyshader_vs30, 1 
};

class ConstructMe_copyshader_vs30
{
public:
	ConstructMe_copyshader_vs30()
	{
		GetShaderDLL()->AddShaderComboInformation( &copyshader_vs30_combos );
	}
};

static ConstructMe_copyshader_vs30 s_ConstructMe_copyshader_vs30;
