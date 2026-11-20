#include "shaderlib/cshader.h"
class grmask_ps30_Static_Index
{
public:
	grmask_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_grmask_ps30 0
class grmask_ps30_Dynamic_Index
{
public:
	grmask_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_grmask_ps30 0
static const ShaderComboSemantics_t grmask_ps30_combos =
{
	"grmask_ps30", NULL, 0, NULL, 0 
};

class ConstructMe_grmask_ps30
{
public:
	ConstructMe_grmask_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &grmask_ps30_combos );
	}
};

static ConstructMe_grmask_ps30 s_ConstructMe_grmask_ps30;
