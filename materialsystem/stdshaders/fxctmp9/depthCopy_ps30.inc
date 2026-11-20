#include "shaderlib/cshader.h"
class depthcopy_ps30_Static_Index
{
private:
	int m_nWRITE_HARDCODED_COLOR;
#ifdef _DEBUG
	bool m_bWRITE_HARDCODED_COLOR;
#endif
public:
	void SetWRITE_HARDCODED_COLOR( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nWRITE_HARDCODED_COLOR = i;
#ifdef _DEBUG
		m_bWRITE_HARDCODED_COLOR = true;
#endif
	}
	void SetWRITE_HARDCODED_COLOR( bool i )
	{
		m_nWRITE_HARDCODED_COLOR = i ? 1 : 0;
#ifdef _DEBUG
		m_bWRITE_HARDCODED_COLOR = true;
#endif
	}
public:
	depthcopy_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bWRITE_HARDCODED_COLOR = false;
#endif // _DEBUG
		m_nWRITE_HARDCODED_COLOR = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bWRITE_HARDCODED_COLOR;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nWRITE_HARDCODED_COLOR ) + 0;
	}
};
#define shaderStaticTest_depthcopy_ps30 psh_forgot_to_set_static_WRITE_HARDCODED_COLOR + 0
class depthcopy_ps30_Dynamic_Index
{
public:
	depthcopy_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_depthcopy_ps30 0

static const ShaderComboInformation_t s_StaticComboArray_depthCopy_ps30[1] = 
{
	{ "WRITE_HARDCODED_COLOR", 0, 1 },
};
static const ShaderComboSemantics_t depthCopy_ps30_combos =
{
	"depthCopy_ps30", NULL, 0, s_StaticComboArray_depthCopy_ps30, 1 
};

class ConstructMe_depthCopy_ps30
{
public:
	ConstructMe_depthCopy_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &depthCopy_ps30_combos );
	}
};

static ConstructMe_depthCopy_ps30 s_ConstructMe_depthCopy_ps30;
