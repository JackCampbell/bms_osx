#include "shaderlib/cshader.h"
class gbxog_vs30_Static_Index
{
private:
	int m_nMESH_TYPE;
#ifdef _DEBUG
	bool m_bMESH_TYPE;
#endif
public:
	void SetMESH_TYPE( int i )
	{
		Assert( i >= 0 && i <= 3 );
		m_nMESH_TYPE = i;
#ifdef _DEBUG
		m_bMESH_TYPE = true;
#endif
	}
	void SetMESH_TYPE( bool i )
	{
		m_nMESH_TYPE = i ? 1 : 0;
#ifdef _DEBUG
		m_bMESH_TYPE = true;
#endif
	}
public:
	gbxog_vs30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bMESH_TYPE = false;
#endif // _DEBUG
		m_nMESH_TYPE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bMESH_TYPE;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nMESH_TYPE ) + 0;
	}
};
#define shaderStaticTest_gbxog_vs30 vsh_forgot_to_set_static_MESH_TYPE + 0
class gbxog_vs30_Dynamic_Index
{
public:
	gbxog_vs30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_gbxog_vs30 0

static const ShaderComboInformation_t s_StaticComboArray_GBXog_vs30[1] = 
{
	{ "MESH_TYPE", 0, 3 },
};
static const ShaderComboSemantics_t GBXog_vs30_combos =
{
	"GBXog_vs30", NULL, 0, s_StaticComboArray_GBXog_vs30, 1 
};

class ConstructMe_GBXog_vs30
{
public:
	ConstructMe_GBXog_vs30()
	{
		GetShaderDLL()->AddShaderComboInformation( &GBXog_vs30_combos );
	}
};

static ConstructMe_GBXog_vs30 s_ConstructMe_GBXog_vs30;
