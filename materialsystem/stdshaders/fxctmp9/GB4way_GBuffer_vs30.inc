#include "shaderlib/cshader.h"
class gb4way_gbuffer_vs30_Static_Index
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
public:
	gb4way_gbuffer_vs30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bMINIMAL_MODE && m_bFORCE_SINLGE_BUMP && m_bSEAMLESS;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nMINIMAL_MODE ) + ( 2 * m_nFORCE_SINLGE_BUMP ) + ( 4 * m_nSEAMLESS ) + 0;
	}
};
#define shaderStaticTest_gb4way_gbuffer_vs30 vsh_forgot_to_set_static_MINIMAL_MODE + vsh_forgot_to_set_static_FORCE_SINLGE_BUMP + vsh_forgot_to_set_static_SEAMLESS + 0
class gb4way_gbuffer_vs30_Dynamic_Index
{
public:
	gb4way_gbuffer_vs30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_gb4way_gbuffer_vs30 0

static const ShaderComboInformation_t s_StaticComboArray_GB4way_GBuffer_vs30[3] = 
{
	{ "MINIMAL_MODE", 0, 1 },
	{ "FORCE_SINLGE_BUMP", 0, 1 },
	{ "SEAMLESS", 0, 1 },
};
static const ShaderComboSemantics_t GB4way_GBuffer_vs30_combos =
{
	"GB4way_GBuffer_vs30", NULL, 0, s_StaticComboArray_GB4way_GBuffer_vs30, 3 
};

class ConstructMe_GB4way_GBuffer_vs30
{
public:
	ConstructMe_GB4way_GBuffer_vs30()
	{
		GetShaderDLL()->AddShaderComboInformation( &GB4way_GBuffer_vs30_combos );
	}
};

static ConstructMe_GB4way_GBuffer_vs30 s_ConstructMe_GB4way_GBuffer_vs30;
