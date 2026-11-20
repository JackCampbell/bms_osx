#include "shaderlib/cshader.h"
class downsample_nohdr_ps20_Static_Index
{
private:
	int m_nCSTRIKE;
#ifdef _DEBUG
	bool m_bCSTRIKE;
#endif
public:
	void SetCSTRIKE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nCSTRIKE = i;
#ifdef _DEBUG
		m_bCSTRIKE = true;
#endif
	}
	void SetCSTRIKE( bool i )
	{
		m_nCSTRIKE = i ? 1 : 0;
#ifdef _DEBUG
		m_bCSTRIKE = true;
#endif
	}
public:
	downsample_nohdr_ps20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bCSTRIKE = false;
#endif // _DEBUG
		m_nCSTRIKE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bCSTRIKE;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nCSTRIKE ) + 0;
	}
};
#define shaderStaticTest_downsample_nohdr_ps20 psh_forgot_to_set_static_CSTRIKE + 0
class downsample_nohdr_ps20_Dynamic_Index
{
public:
	downsample_nohdr_ps20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_downsample_nohdr_ps20 0

static const ShaderComboInformation_t s_StaticComboArray_Downsample_nohdr_ps20[1] = 
{
	{ "CSTRIKE", 0, 1 },
};
static const ShaderComboSemantics_t Downsample_nohdr_ps20_combos =
{
	"Downsample_nohdr_ps20", NULL, 0, s_StaticComboArray_Downsample_nohdr_ps20, 1 
};

class ConstructMe_Downsample_nohdr_ps20
{
public:
	ConstructMe_Downsample_nohdr_ps20()
	{
		GetShaderDLL()->AddShaderComboInformation( &Downsample_nohdr_ps20_combos );
	}
};

static ConstructMe_Downsample_nohdr_ps20 s_ConstructMe_Downsample_nohdr_ps20;
