#include "shaderlib/cshader.h"
class gb4way_gbuffer_ps30_togl_Static_Index
{
private:
	int m_nMINIMAL_MODE;
#ifdef _DEBUG
	bool m_bMINIMAL_MODE;
#endif
public:
	void SetMINIMAL_MODE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nMINIMAL_MODE = i;
#ifdef _DEBUG
		m_bMINIMAL_MODE = true;
#endif
	}
	void SetMINIMAL_MODE( bool i )
	{
		m_nMINIMAL_MODE = i ? 1 : 0;
#ifdef _DEBUG
		m_bMINIMAL_MODE = true;
#endif
	}
private:
	int m_nFORCE_SINLGE_BUMP;
#ifdef _DEBUG
	bool m_bFORCE_SINLGE_BUMP;
#endif
public:
	void SetFORCE_SINLGE_BUMP( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nFORCE_SINLGE_BUMP = i;
#ifdef _DEBUG
		m_bFORCE_SINLGE_BUMP = true;
#endif
	}
	void SetFORCE_SINLGE_BUMP( bool i )
	{
		m_nFORCE_SINLGE_BUMP = i ? 1 : 0;
#ifdef _DEBUG
		m_bFORCE_SINLGE_BUMP = true;
#endif
	}
private:
	int m_nSEAMLESS;
#ifdef _DEBUG
	bool m_bSEAMLESS;
#endif
public:
	void SetSEAMLESS( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nSEAMLESS = i;
#ifdef _DEBUG
		m_bSEAMLESS = true;
#endif
	}
	void SetSEAMLESS( bool i )
	{
		m_nSEAMLESS = i ? 1 : 0;
#ifdef _DEBUG
		m_bSEAMLESS = true;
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
public:
	gb4way_gbuffer_ps30_togl_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bMINIMAL_MODE = false;
#endif // _DEBUG
		m_nMINIMAL_MODE = 0;
#ifdef _DEBUG
		m_bFORCE_SINLGE_BUMP = false;
#endif // _DEBUG
		m_nFORCE_SINLGE_BUMP = 0;
#ifdef _DEBUG
		m_bSEAMLESS = false;
#endif // _DEBUG
		m_nSEAMLESS = 0;
#ifdef _DEBUG
		m_bNEW_SPECMAP = false;
#endif // _DEBUG
		m_nNEW_SPECMAP = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bMINIMAL_MODE && m_bFORCE_SINLGE_BUMP && m_bSEAMLESS && m_bNEW_SPECMAP;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 4 * m_nMINIMAL_MODE ) + ( 8 * m_nFORCE_SINLGE_BUMP ) + ( 16 * m_nSEAMLESS ) + ( 32 * m_nNEW_SPECMAP ) + 0;
	}
};
#define shaderStaticTest_gb4way_gbuffer_ps30_togl psh_forgot_to_set_static_MINIMAL_MODE + psh_forgot_to_set_static_FORCE_SINLGE_BUMP + psh_forgot_to_set_static_SEAMLESS + psh_forgot_to_set_static_NEW_SPECMAP + 0
class gb4way_gbuffer_ps30_togl_Dynamic_Index
{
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
	gb4way_gbuffer_ps30_togl_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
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
		bool bAllDynamicVarsDefined = m_bGBUFFER_QUALITY;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nGBUFFER_QUALITY ) + 0;
	}
};
#define shaderDynamicTest_gb4way_gbuffer_ps30_togl psh_forgot_to_set_dynamic_GBUFFER_QUALITY + 0

static const ShaderComboInformation_t s_DynamicComboArray_GB4way_GBuffer_ps30_togl[1] = 
{
	{ "GBUFFER_QUALITY", 0, 3 },
};

static const ShaderComboInformation_t s_StaticComboArray_GB4way_GBuffer_ps30_togl[4] = 
{
	{ "MINIMAL_MODE", 0, 1 },
	{ "FORCE_SINLGE_BUMP", 0, 1 },
	{ "SEAMLESS", 0, 1 },
	{ "NEW_SPECMAP", 0, 2 },
};
static const ShaderComboSemantics_t GB4way_GBuffer_ps30_togl_combos =
{
	"GB4way_GBuffer_ps30_togl", s_DynamicComboArray_GB4way_GBuffer_ps30_togl, 1, s_StaticComboArray_GB4way_GBuffer_ps30_togl, 4 
};

class ConstructMe_GB4way_GBuffer_ps30_togl
{
public:
	ConstructMe_GB4way_GBuffer_ps30_togl()
	{
		GetShaderDLL()->AddShaderComboInformation( &GB4way_GBuffer_ps30_togl_combos );
	}
};

static ConstructMe_GB4way_GBuffer_ps30_togl s_ConstructMe_GB4way_GBuffer_ps30_togl;
