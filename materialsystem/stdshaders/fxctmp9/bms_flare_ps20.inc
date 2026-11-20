#include "shaderlib/cshader.h"
class bms_flare_ps20_Static_Index
{
private:
	int m_nNSAMPLES;
#ifdef _DEBUG
	bool m_bNSAMPLES;
#endif
public:
	void SetNSAMPLES( int i )
	{
		Assert( i >= 0 && i <= 6 );
		m_nNSAMPLES = i;
#ifdef _DEBUG
		m_bNSAMPLES = true;
#endif
	}
	void SetNSAMPLES( bool i )
	{
		m_nNSAMPLES = i ? 1 : 0;
#ifdef _DEBUG
		m_bNSAMPLES = true;
#endif
	}
public:
	bms_flare_ps20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bNSAMPLES = false;
#endif // _DEBUG
		m_nNSAMPLES = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bNSAMPLES;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nNSAMPLES ) + 0;
	}
};
#define shaderStaticTest_bms_flare_ps20 psh_forgot_to_set_static_NSAMPLES + 0
class bms_flare_ps20_Dynamic_Index
{
public:
	bms_flare_ps20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_bms_flare_ps20 0

static const ShaderComboInformation_t s_StaticComboArray_bms_flare_ps20[1] = 
{
	{ "NSAMPLES", 0, 6 },
};
static const ShaderComboSemantics_t bms_flare_ps20_combos =
{
	"bms_flare_ps20", NULL, 0, s_StaticComboArray_bms_flare_ps20, 1 
};

class ConstructMe_bms_flare_ps20
{
public:
	ConstructMe_bms_flare_ps20()
	{
		GetShaderDLL()->AddShaderComboInformation( &bms_flare_ps20_combos );
	}
};

static ConstructMe_bms_flare_ps20 s_ConstructMe_bms_flare_ps20;
