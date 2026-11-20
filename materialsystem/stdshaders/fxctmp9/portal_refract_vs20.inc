#include "shaderlib/cshader.h"
class portal_refract_vs20_Static_Index
{
private:
	int m_nSTAGE;
#ifdef _DEBUG
	bool m_bSTAGE;
#endif
public:
	void SetSTAGE( int i )
	{
		Assert( i >= 0 && i <= 2 );
		m_nSTAGE = i;
#ifdef _DEBUG
		m_bSTAGE = true;
#endif
	}
	void SetSTAGE( bool i )
	{
		m_nSTAGE = i ? 1 : 0;
#ifdef _DEBUG
		m_bSTAGE = true;
#endif
	}
public:
	portal_refract_vs20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bSTAGE = false;
#endif // _DEBUG
		m_nSTAGE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bSTAGE;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nSTAGE ) + 0;
	}
};
#define shaderStaticTest_portal_refract_vs20 vsh_forgot_to_set_static_STAGE + 0
class portal_refract_vs20_Dynamic_Index
{
public:
	portal_refract_vs20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_portal_refract_vs20 0

static const ShaderComboInformation_t s_StaticComboArray_portal_refract_vs20[1] = 
{
	{ "STAGE", 0, 2 },
};
static const ShaderComboSemantics_t portal_refract_vs20_combos =
{
	"portal_refract_vs20", NULL, 0, s_StaticComboArray_portal_refract_vs20, 1 
};

class ConstructMe_portal_refract_vs20
{
public:
	ConstructMe_portal_refract_vs20()
	{
		GetShaderDLL()->AddShaderComboInformation( &portal_refract_vs20_combos );
	}
};

static ConstructMe_portal_refract_vs20 s_ConstructMe_portal_refract_vs20;
