#include "shaderlib/cshader.h"
class csmshadowbuffer_vs30_Static_Index
{
public:
	csmshadowbuffer_vs30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_csmshadowbuffer_vs30 0
class csmshadowbuffer_vs30_Dynamic_Index
{
public:
	csmshadowbuffer_vs30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_csmshadowbuffer_vs30 0
static const ShaderComboSemantics_t csmshadowbuffer_vs30_combos =
{
	"csmshadowbuffer_vs30", NULL, 0, NULL, 0 
};

class ConstructMe_csmshadowbuffer_vs30
{
public:
	ConstructMe_csmshadowbuffer_vs30()
	{
		GetShaderDLL()->AddShaderComboInformation( &csmshadowbuffer_vs30_combos );
	}
};

static ConstructMe_csmshadowbuffer_vs30 s_ConstructMe_csmshadowbuffer_vs30;
