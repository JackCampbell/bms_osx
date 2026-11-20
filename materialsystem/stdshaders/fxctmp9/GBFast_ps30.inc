#include "shaderlib/cshader.h"
class gbfast_ps30_Static_Index
{
private:
	int m_nGBUFFER_MODE;
#ifdef _DEBUG
	bool m_bGBUFFER_MODE;
#endif
public:
	void SetGBUFFER_MODE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nGBUFFER_MODE = i;
#ifdef _DEBUG
		m_bGBUFFER_MODE = true;
#endif
	}
	void SetGBUFFER_MODE( bool i )
	{
		m_nGBUFFER_MODE = i ? 1 : 0;
#ifdef _DEBUG
		m_bGBUFFER_MODE = true;
#endif
	}
public:
	gbfast_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bGBUFFER_MODE = false;
#endif // _DEBUG
		m_nGBUFFER_MODE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bGBUFFER_MODE;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 2 * m_nGBUFFER_MODE ) + 0;
	}
};
#define shaderStaticTest_gbfast_ps30 psh_forgot_to_set_static_GBUFFER_MODE + 0
class gbfast_ps30_Dynamic_Index
{
private:
	int m_nALPHACLIP;
#ifdef _DEBUG
	bool m_bALPHACLIP;
#endif
public:
	void SetALPHACLIP( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nALPHACLIP = i;
#ifdef _DEBUG
		m_bALPHACLIP = true;
#endif
	}
	void SetALPHACLIP( bool i )
	{
		m_nALPHACLIP = i ? 1 : 0;
#ifdef _DEBUG
		m_bALPHACLIP = true;
#endif
	}
public:
	gbfast_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bALPHACLIP = false;
#endif // _DEBUG
		m_nALPHACLIP = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bALPHACLIP;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nALPHACLIP ) + 0;
	}
};
#define shaderDynamicTest_gbfast_ps30 psh_forgot_to_set_dynamic_ALPHACLIP + 0

static const ShaderComboInformation_t s_DynamicComboArray_GBFast_ps30[1] = 
{
	{ "ALPHACLIP", 0, 1 },
};

static const ShaderComboInformation_t s_StaticComboArray_GBFast_ps30[1] = 
{
	{ "GBUFFER_MODE", 0, 1 },
};
static const ShaderComboSemantics_t GBFast_ps30_combos =
{
	"GBFast_ps30", s_DynamicComboArray_GBFast_ps30, 1, s_StaticComboArray_GBFast_ps30, 1 
};

class ConstructMe_GBFast_ps30
{
public:
	ConstructMe_GBFast_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &GBFast_ps30_combos );
	}
};

static ConstructMe_GBFast_ps30 s_ConstructMe_GBFast_ps30;
