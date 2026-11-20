#include "shaderlib/cshader.h"
class gbskin_gbuffer_ps30_togl_Static_Index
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
	int m_nWRINKLEMAP;
#ifdef _DEBUG
	bool m_bWRINKLEMAP;
#endif
public:
	void SetWRINKLEMAP( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nWRINKLEMAP = i;
#ifdef _DEBUG
		m_bWRINKLEMAP = true;
#endif
	}
	void SetWRINKLEMAP( bool i )
	{
		m_nWRINKLEMAP = i ? 1 : 0;
#ifdef _DEBUG
		m_bWRINKLEMAP = true;
#endif
	}
private:
	int m_nWEBBURN;
#ifdef _DEBUG
	bool m_bWEBBURN;
#endif
public:
	void SetWEBBURN( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nWEBBURN = i;
#ifdef _DEBUG
		m_bWEBBURN = true;
#endif
	}
	void SetWEBBURN( bool i )
	{
		m_nWEBBURN = i ? 1 : 0;
#ifdef _DEBUG
		m_bWEBBURN = true;
#endif
	}
public:
	gbskin_gbuffer_ps30_togl_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bALPHACLIP = true;
#endif // _DEBUG
		m_nALPHACLIP = 0;
#ifdef _DEBUG
		m_bWRINKLEMAP = false;
#endif // _DEBUG
		m_nWRINKLEMAP = 0;
#ifdef _DEBUG
		m_bWEBBURN = false;
#endif // _DEBUG
		m_nWEBBURN = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bALPHACLIP && m_bWRINKLEMAP && m_bWEBBURN;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 8 * m_nALPHACLIP ) + ( 16 * m_nWRINKLEMAP ) + ( 32 * m_nWEBBURN ) + 0;
	}
};
#define shaderStaticTest_gbskin_gbuffer_ps30_togl psh_forgot_to_set_static_WRINKLEMAP + psh_forgot_to_set_static_WEBBURN + psh_forgot_to_set_static_ALPHACLIP + 0
class gbskin_gbuffer_ps30_togl_Dynamic_Index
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
	gbskin_gbuffer_ps30_togl_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_gbskin_gbuffer_ps30_togl psh_forgot_to_set_dynamic_POM + psh_forgot_to_set_dynamic_GBUFFER_QUALITY + 0

static const ShaderComboInformation_t s_DynamicComboArray_GBSkin_GBuffer_ps30_togl[2] = 
{
	{ "POM", 0, 1 },
	{ "GBUFFER_QUALITY", 0, 3 },
};

static const ShaderComboInformation_t s_StaticComboArray_GBSkin_GBuffer_ps30_togl[3] = 
{
	{ "ALPHACLIP", 0, 1 },
	{ "WRINKLEMAP", 0, 1 },
	{ "WEBBURN", 0, 1 },
};
static const ShaderComboSemantics_t GBSkin_GBuffer_ps30_togl_combos =
{
	"GBSkin_GBuffer_ps30_togl", s_DynamicComboArray_GBSkin_GBuffer_ps30_togl, 2, s_StaticComboArray_GBSkin_GBuffer_ps30_togl, 3 
};

class ConstructMe_GBSkin_GBuffer_ps30_togl
{
public:
	ConstructMe_GBSkin_GBuffer_ps30_togl()
	{
		GetShaderDLL()->AddShaderComboInformation( &GBSkin_GBuffer_ps30_togl_combos );
	}
};

static ConstructMe_GBSkin_GBuffer_ps30_togl s_ConstructMe_GBSkin_GBuffer_ps30_togl;
