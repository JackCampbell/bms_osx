#include "shaderlib/cshader.h"
class vr_distort_texture_ps20b_Static_Index
{
public:
	vr_distort_texture_ps20b_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_vr_distort_texture_ps20b 0
class vr_distort_texture_ps20b_Dynamic_Index
{
private:
	int m_nCMBO_USERENDERTARGET;
#ifdef _DEBUG
	bool m_bCMBO_USERENDERTARGET;
#endif
public:
	void SetCMBO_USERENDERTARGET( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nCMBO_USERENDERTARGET = i;
#ifdef _DEBUG
		m_bCMBO_USERENDERTARGET = true;
#endif
	}
	void SetCMBO_USERENDERTARGET( bool i )
	{
		m_nCMBO_USERENDERTARGET = i ? 1 : 0;
#ifdef _DEBUG
		m_bCMBO_USERENDERTARGET = true;
#endif
	}
public:
	vr_distort_texture_ps20b_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bCMBO_USERENDERTARGET = false;
#endif // _DEBUG
		m_nCMBO_USERENDERTARGET = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bCMBO_USERENDERTARGET;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nCMBO_USERENDERTARGET ) + 0;
	}
};
#define shaderDynamicTest_vr_distort_texture_ps20b psh_forgot_to_set_dynamic_CMBO_USERENDERTARGET + 0

static const ShaderComboInformation_t s_DynamicComboArray_vr_distort_texture_ps20b[1] = 
{
	{ "CMBO_USERENDERTARGET", 0, 1 },
};
static const ShaderComboSemantics_t vr_distort_texture_ps20b_combos =
{
	"vr_distort_texture_ps20b", s_DynamicComboArray_vr_distort_texture_ps20b, 1, NULL, 0 
};

class ConstructMe_vr_distort_texture_ps20b
{
public:
	ConstructMe_vr_distort_texture_ps20b()
	{
		GetShaderDLL()->AddShaderComboInformation( &vr_distort_texture_ps20b_combos );
	}
};

static ConstructMe_vr_distort_texture_ps20b s_ConstructMe_vr_distort_texture_ps20b;
