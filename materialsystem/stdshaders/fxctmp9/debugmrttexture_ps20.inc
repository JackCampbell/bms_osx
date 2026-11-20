#include "shaderlib/cshader.h"
class debugmrttexture_ps20_Static_Index
{
private:
	int m_nMRTINDEX;
#ifdef _DEBUG
	bool m_bMRTINDEX;
#endif
public:
	void SetMRTINDEX( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nMRTINDEX = i;
#ifdef _DEBUG
		m_bMRTINDEX = true;
#endif
	}
	void SetMRTINDEX( bool i )
	{
		m_nMRTINDEX = i ? 1 : 0;
#ifdef _DEBUG
		m_bMRTINDEX = true;
#endif
	}
public:
	debugmrttexture_ps20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bMRTINDEX = false;
#endif // _DEBUG
		m_nMRTINDEX = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bMRTINDEX;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nMRTINDEX ) + 0;
	}
};
#define shaderStaticTest_debugmrttexture_ps20 psh_forgot_to_set_static_MRTINDEX + 0
class debugmrttexture_ps20_Dynamic_Index
{
public:
	debugmrttexture_ps20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_debugmrttexture_ps20 0

static const ShaderComboInformation_t s_StaticComboArray_debugmrttexture_ps20[1] = 
{
	{ "MRTINDEX", 0, 1 },
};
static const ShaderComboSemantics_t debugmrttexture_ps20_combos =
{
	"debugmrttexture_ps20", NULL, 0, s_StaticComboArray_debugmrttexture_ps20, 1 
};

class ConstructMe_debugmrttexture_ps20
{
public:
	ConstructMe_debugmrttexture_ps20()
	{
		GetShaderDLL()->AddShaderComboInformation( &debugmrttexture_ps20_combos );
	}
};

static ConstructMe_debugmrttexture_ps20 s_ConstructMe_debugmrttexture_ps20;
