#include "shaderlib/cshader.h"
class gbcable_gbuffer_ps30_Static_Index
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
	gbcable_gbuffer_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
		bool bAllStaticVarsDefined = m_bALPHACLIP;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 4 * m_nALPHACLIP ) + 0;
	}
};
#define shaderStaticTest_gbcable_gbuffer_ps30 psh_forgot_to_set_static_ALPHACLIP + 0
class gbcable_gbuffer_ps30_Dynamic_Index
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
	gbcable_gbuffer_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_gbcable_gbuffer_ps30 psh_forgot_to_set_dynamic_GBUFFER_QUALITY + 0

static const ShaderComboInformation_t s_DynamicComboArray_GBCable_GBuffer_ps30[1] = 
{
	{ "GBUFFER_QUALITY", 0, 3 },
};

static const ShaderComboInformation_t s_StaticComboArray_GBCable_GBuffer_ps30[1] = 
{
	{ "ALPHACLIP", 0, 1 },
};
static const ShaderComboSemantics_t GBCable_GBuffer_ps30_combos =
{
	"GBCable_GBuffer_ps30", s_DynamicComboArray_GBCable_GBuffer_ps30, 1, s_StaticComboArray_GBCable_GBuffer_ps30, 1 
};

class ConstructMe_GBCable_GBuffer_ps30
{
public:
	ConstructMe_GBCable_GBuffer_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &GBCable_GBuffer_ps30_combos );
	}
};

static ConstructMe_GBCable_GBuffer_ps30 s_ConstructMe_GBCable_GBuffer_ps30;
