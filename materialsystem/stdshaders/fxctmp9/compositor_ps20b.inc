#include "shaderlib/cshader.h"
class compositor_ps20b_Static_Index
{
private:
	int m_nCOMBINE_MODE;
#ifdef _DEBUG
	bool m_bCOMBINE_MODE;
#endif
public:
	void SetCOMBINE_MODE( int i )
	{
		Assert( i >= 0 && i <= 6 );
		m_nCOMBINE_MODE = i;
#ifdef _DEBUG
		m_bCOMBINE_MODE = true;
#endif
	}
	void SetCOMBINE_MODE( bool i )
	{
		m_nCOMBINE_MODE = i ? 1 : 0;
#ifdef _DEBUG
		m_bCOMBINE_MODE = true;
#endif
	}
public:
	compositor_ps20b_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bCOMBINE_MODE = false;
#endif // _DEBUG
		m_nCOMBINE_MODE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bCOMBINE_MODE;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 2 * m_nCOMBINE_MODE ) + 0;
	}
};
#define shaderStaticTest_compositor_ps20b psh_forgot_to_set_static_COMBINE_MODE + 0
class compositor_ps20b_Dynamic_Index
{
private:
	int m_nDEBUG_MODE;
#ifdef _DEBUG
	bool m_bDEBUG_MODE;
#endif
public:
	void SetDEBUG_MODE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nDEBUG_MODE = i;
#ifdef _DEBUG
		m_bDEBUG_MODE = true;
#endif
	}
	void SetDEBUG_MODE( bool i )
	{
		m_nDEBUG_MODE = i ? 1 : 0;
#ifdef _DEBUG
		m_bDEBUG_MODE = true;
#endif
	}
public:
	compositor_ps20b_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bDEBUG_MODE = false;
#endif // _DEBUG
		m_nDEBUG_MODE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bDEBUG_MODE;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nDEBUG_MODE ) + 0;
	}
};
#define shaderDynamicTest_compositor_ps20b psh_forgot_to_set_dynamic_DEBUG_MODE + 0

static const ShaderComboInformation_t s_DynamicComboArray_compositor_ps20b[1] = 
{
	{ "DEBUG_MODE", 0, 1 },
};

static const ShaderComboInformation_t s_StaticComboArray_compositor_ps20b[1] = 
{
	{ "COMBINE_MODE", 0, 6 },
};
static const ShaderComboSemantics_t compositor_ps20b_combos =
{
	"compositor_ps20b", s_DynamicComboArray_compositor_ps20b, 1, s_StaticComboArray_compositor_ps20b, 1 
};

class ConstructMe_compositor_ps20b
{
public:
	ConstructMe_compositor_ps20b()
	{
		GetShaderDLL()->AddShaderComboInformation( &compositor_ps20b_combos );
	}
};

static ConstructMe_compositor_ps20b s_ConstructMe_compositor_ps20b;
