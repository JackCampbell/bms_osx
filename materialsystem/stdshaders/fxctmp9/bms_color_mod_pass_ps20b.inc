#include "shaderlib/cshader.h"
class bms_color_mod_pass_ps20b_Static_Index
{
private:
	int m_nCOLORMASKTEXTURE;
#ifdef _DEBUG
	bool m_bCOLORMASKTEXTURE;
#endif
public:
	void SetCOLORMASKTEXTURE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nCOLORMASKTEXTURE = i;
#ifdef _DEBUG
		m_bCOLORMASKTEXTURE = true;
#endif
	}
	void SetCOLORMASKTEXTURE( bool i )
	{
		m_nCOLORMASKTEXTURE = i ? 1 : 0;
#ifdef _DEBUG
		m_bCOLORMASKTEXTURE = true;
#endif
	}
public:
	bms_color_mod_pass_ps20b_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bCOLORMASKTEXTURE = false;
#endif // _DEBUG
		m_nCOLORMASKTEXTURE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bCOLORMASKTEXTURE;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nCOLORMASKTEXTURE ) + 0;
	}
};
#define shaderStaticTest_bms_color_mod_pass_ps20b psh_forgot_to_set_static_COLORMASKTEXTURE + 0
class bms_color_mod_pass_ps20b_Dynamic_Index
{
public:
	bms_color_mod_pass_ps20b_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_bms_color_mod_pass_ps20b 0

static const ShaderComboInformation_t s_StaticComboArray_bms_color_mod_pass_ps20b[1] = 
{
	{ "COLORMASKTEXTURE", 0, 1 },
};
static const ShaderComboSemantics_t bms_color_mod_pass_ps20b_combos =
{
	"bms_color_mod_pass_ps20b", NULL, 0, s_StaticComboArray_bms_color_mod_pass_ps20b, 1 
};

class ConstructMe_bms_color_mod_pass_ps20b
{
public:
	ConstructMe_bms_color_mod_pass_ps20b()
	{
		GetShaderDLL()->AddShaderComboInformation( &bms_color_mod_pass_ps20b_combos );
	}
};

static ConstructMe_bms_color_mod_pass_ps20b s_ConstructMe_bms_color_mod_pass_ps20b;
