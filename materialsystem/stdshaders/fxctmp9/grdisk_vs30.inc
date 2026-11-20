#include "shaderlib/cshader.h"
class grdisk_vs30_Static_Index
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
	grdisk_vs30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
		bool bAllStaticVarsDefined = m_bWORLDSPACE;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nWORLDSPACE ) + 0;
	}
};
#define shaderStaticTest_grdisk_vs30 vsh_forgot_to_set_static_WORLDSPACE + 0
class grdisk_vs30_Dynamic_Index
{
public:
	grdisk_vs30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_grdisk_vs30 0

static const ShaderComboInformation_t s_StaticComboArray_grdisk_vs30[1] = 
{
	{ "WORLDSPACE", 0, 1 },
};
static const ShaderComboSemantics_t grdisk_vs30_combos =
{
	"grdisk_vs30", NULL, 0, s_StaticComboArray_grdisk_vs30, 1 
};

class ConstructMe_grdisk_vs30
{
public:
	ConstructMe_grdisk_vs30()
	{
		GetShaderDLL()->AddShaderComboInformation( &grdisk_vs30_combos );
	}
};

static ConstructMe_grdisk_vs30 s_ConstructMe_grdisk_vs30;
