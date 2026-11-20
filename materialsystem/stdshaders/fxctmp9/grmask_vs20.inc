#include "shaderlib/cshader.h"
class grmask_vs20_Static_Index
{
public:
	grmask_vs20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_grmask_vs20 0
class grmask_vs20_Dynamic_Index
{
public:
	grmask_vs20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_grmask_vs20 0
static const ShaderComboSemantics_t grmask_vs20_combos =
{
	"grmask_vs20", NULL, 0, NULL, 0 
};

class ConstructMe_grmask_vs20
{
public:
	ConstructMe_grmask_vs20()
	{
		GetShaderDLL()->AddShaderComboInformation( &grmask_vs20_combos );
	}
};

static ConstructMe_grmask_vs20 s_ConstructMe_grmask_vs20;
