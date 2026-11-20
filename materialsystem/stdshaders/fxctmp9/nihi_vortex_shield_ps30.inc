#include "shaderlib/cshader.h"
class nihi_vortex_shield_ps30_Static_Index
{
public:
	nihi_vortex_shield_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_nihi_vortex_shield_ps30 0
class nihi_vortex_shield_ps30_Dynamic_Index
{
private:
	int m_nSKIP_IMPACT_POINTS;
#ifdef _DEBUG
	bool m_bSKIP_IMPACT_POINTS;
#endif
public:
	void SetSKIP_IMPACT_POINTS( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nSKIP_IMPACT_POINTS = i;
#ifdef _DEBUG
		m_bSKIP_IMPACT_POINTS = true;
#endif
	}
	void SetSKIP_IMPACT_POINTS( bool i )
	{
		m_nSKIP_IMPACT_POINTS = i ? 1 : 0;
#ifdef _DEBUG
		m_bSKIP_IMPACT_POINTS = true;
#endif
	}
public:
	nihi_vortex_shield_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bSKIP_IMPACT_POINTS = false;
#endif // _DEBUG
		m_nSKIP_IMPACT_POINTS = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bSKIP_IMPACT_POINTS;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nSKIP_IMPACT_POINTS ) + 0;
	}
};
#define shaderDynamicTest_nihi_vortex_shield_ps30 psh_forgot_to_set_dynamic_SKIP_IMPACT_POINTS + 0

static const ShaderComboInformation_t s_DynamicComboArray_nihi_vortex_shield_ps30[1] = 
{
	{ "SKIP_IMPACT_POINTS", 0, 1 },
};
static const ShaderComboSemantics_t nihi_vortex_shield_ps30_combos =
{
	"nihi_vortex_shield_ps30", s_DynamicComboArray_nihi_vortex_shield_ps30, 1, NULL, 0 
};

class ConstructMe_nihi_vortex_shield_ps30
{
public:
	ConstructMe_nihi_vortex_shield_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &nihi_vortex_shield_ps30_combos );
	}
};

static ConstructMe_nihi_vortex_shield_ps30 s_ConstructMe_nihi_vortex_shield_ps30;
