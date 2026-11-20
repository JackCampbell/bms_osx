#include "shaderlib/cshader.h"
class gbprop_gbuffer_ps30_togl_Static_Index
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
private:
	int m_nNEW_SPECMAP;
#ifdef _DEBUG
	bool m_bNEW_SPECMAP;
#endif
public:
	void SetNEW_SPECMAP( int i )
	{
		Assert( i >= 0 && i <= 2 );
		m_nNEW_SPECMAP = i;
#ifdef _DEBUG
		m_bNEW_SPECMAP = true;
#endif
	}
	void SetNEW_SPECMAP( bool i )
	{
		m_nNEW_SPECMAP = i ? 1 : 0;
#ifdef _DEBUG
		m_bNEW_SPECMAP = true;
#endif
	}
private:
	int m_nALPHATEST2;
#ifdef _DEBUG
	bool m_bALPHATEST2;
#endif
public:
	void SetALPHATEST2( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nALPHATEST2 = i;
#ifdef _DEBUG
		m_bALPHATEST2 = true;
#endif
	}
	void SetALPHATEST2( bool i )
	{
		m_nALPHATEST2 = i ? 1 : 0;
#ifdef _DEBUG
		m_bALPHATEST2 = true;
#endif
	}
public:
	gbprop_gbuffer_ps30_togl_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bALPHACLIP = true;
#endif // _DEBUG
		m_nALPHACLIP = 0;
#ifdef _DEBUG
		m_bNEW_SPECMAP = false;
#endif // _DEBUG
		m_nNEW_SPECMAP = 0;
#ifdef _DEBUG
		m_bALPHATEST2 = false;
#endif // _DEBUG
		m_nALPHATEST2 = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bALPHACLIP && m_bNEW_SPECMAP && m_bALPHATEST2;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 8 * m_nALPHACLIP ) + ( 16 * m_nNEW_SPECMAP ) + ( 48 * m_nALPHATEST2 ) + 0;
	}
};
#define shaderStaticTest_gbprop_gbuffer_ps30_togl psh_forgot_to_set_static_NEW_SPECMAP + psh_forgot_to_set_static_ALPHATEST2 + psh_forgot_to_set_static_ALPHACLIP + 0
class gbprop_gbuffer_ps30_togl_Dynamic_Index
{
private:
	int m_nPOM;
#ifdef _DEBUG
	bool m_bPOM;
#endif
public:
	void SetPOM( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nPOM = i;
#ifdef _DEBUG
		m_bPOM = true;
#endif
	}
	void SetPOM( bool i )
	{
		m_nPOM = i ? 1 : 0;
#ifdef _DEBUG
		m_bPOM = true;
#endif
	}
private:
	int m_nGBUFFER_QUALITY;
#ifdef _DEBUG
	bool m_bGBUFFER_QUALITY;
#endif
public:
	void SetGBUFFER_QUALITY( int i )
	{
		Assert( i >= 0 && i <= 3 );
		m_nGBUFFER_QUALITY = i;
#ifdef _DEBUG
		m_bGBUFFER_QUALITY = true;
#endif
	}
	void SetGBUFFER_QUALITY( bool i )
	{
		m_nGBUFFER_QUALITY = i ? 1 : 0;
#ifdef _DEBUG
		m_bGBUFFER_QUALITY = true;
#endif
	}
public:
	gbprop_gbuffer_ps30_togl_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bPOM = false;
#endif // _DEBUG
		m_nPOM = 0;
#ifdef _DEBUG
		m_bGBUFFER_QUALITY = false;
#endif // _DEBUG
		m_nGBUFFER_QUALITY = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bPOM && m_bGBUFFER_QUALITY;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nPOM ) + ( 2 * m_nGBUFFER_QUALITY ) + 0;
	}
};
#define shaderDynamicTest_gbprop_gbuffer_ps30_togl psh_forgot_to_set_dynamic_POM + psh_forgot_to_set_dynamic_GBUFFER_QUALITY + 0

static const ShaderComboInformation_t s_DynamicComboArray_GBProp_Gbuffer_ps30_togl[2] = 
{
	{ "POM", 0, 1 },
	{ "GBUFFER_QUALITY", 0, 3 },
};

static const ShaderComboInformation_t s_StaticComboArray_GBProp_Gbuffer_ps30_togl[3] = 
{
	{ "ALPHACLIP", 0, 1 },
	{ "NEW_SPECMAP", 0, 2 },
	{ "ALPHATEST2", 0, 1 },
};
static const ShaderComboSemantics_t GBProp_Gbuffer_ps30_togl_combos =
{
	"GBProp_Gbuffer_ps30_togl", s_DynamicComboArray_GBProp_Gbuffer_ps30_togl, 2, s_StaticComboArray_GBProp_Gbuffer_ps30_togl, 3 
};

class ConstructMe_GBProp_Gbuffer_ps30_togl
{
public:
	ConstructMe_GBProp_Gbuffer_ps30_togl()
	{
		GetShaderDLL()->AddShaderComboInformation( &GBProp_Gbuffer_ps30_togl_combos );
	}
};

static ConstructMe_GBProp_Gbuffer_ps30_togl s_ConstructMe_GBProp_Gbuffer_ps30_togl;
