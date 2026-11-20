#include "shaderlib/cshader.h"
class grfinal_ps30_Static_Index
{
private:
	int m_nLIGHT_TYPE;
#ifdef _DEBUG
	bool m_bLIGHT_TYPE;
#endif
public:
	void SetLIGHT_TYPE( int i )
	{
		Assert( i >= 0 && i <= 3 );
		m_nLIGHT_TYPE = i;
#ifdef _DEBUG
		m_bLIGHT_TYPE = true;
#endif
	}
	void SetLIGHT_TYPE( bool i )
	{
		m_nLIGHT_TYPE = i ? 1 : 0;
#ifdef _DEBUG
		m_bLIGHT_TYPE = true;
#endif
	}
public:
	grfinal_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bLIGHT_TYPE = false;
#endif // _DEBUG
		m_nLIGHT_TYPE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bLIGHT_TYPE;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 2 * m_nLIGHT_TYPE ) + 0;
	}
};
#define shaderStaticTest_grfinal_ps30 psh_forgot_to_set_static_LIGHT_TYPE + 0
class grfinal_ps30_Dynamic_Index
{
private:
	int m_nWORLDSPACE;
#ifdef _DEBUG
	bool m_bWORLDSPACE;
#endif
public:
	void SetWORLDSPACE( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nWORLDSPACE = i;
#ifdef _DEBUG
		m_bWORLDSPACE = true;
#endif
	}
	void SetWORLDSPACE( bool i )
	{
		m_nWORLDSPACE = i ? 1 : 0;
#ifdef _DEBUG
		m_bWORLDSPACE = true;
#endif
	}
public:
	grfinal_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bWORLDSPACE = false;
#endif // _DEBUG
		m_nWORLDSPACE = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bWORLDSPACE;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nWORLDSPACE ) + 0;
	}
};
#define shaderDynamicTest_grfinal_ps30 psh_forgot_to_set_dynamic_WORLDSPACE + 0

static const ShaderComboInformation_t s_DynamicComboArray_grfinal_ps30[1] = 
{
	{ "WORLDSPACE", 0, 1 },
};

static const ShaderComboInformation_t s_StaticComboArray_grfinal_ps30[1] = 
{
	{ "LIGHT_TYPE", 0, 3 },
};
static const ShaderComboSemantics_t grfinal_ps30_combos =
{
	"grfinal_ps30", s_DynamicComboArray_grfinal_ps30, 1, s_StaticComboArray_grfinal_ps30, 1 
};

class ConstructMe_grfinal_ps30
{
public:
	ConstructMe_grfinal_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &grfinal_ps30_combos );
	}
};

static ConstructMe_grfinal_ps30 s_ConstructMe_grfinal_ps30;
