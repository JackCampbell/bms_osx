#include "shaderlib/cshader.h"
class water_gbuffer_vs30_Static_Index
{
public:
	water_gbuffer_vs30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_water_gbuffer_vs30 0
class water_gbuffer_vs30_Dynamic_Index
{
public:
	water_gbuffer_vs30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_water_gbuffer_vs30 0
static const ShaderComboSemantics_t water_gbuffer_vs30_combos =
{
	"water_gbuffer_vs30", NULL, 0, NULL, 0 
};

class ConstructMe_water_gbuffer_vs30
{
public:
	ConstructMe_water_gbuffer_vs30()
	{
		GetShaderDLL()->AddShaderComboInformation( &water_gbuffer_vs30_combos );
	}
};

static ConstructMe_water_gbuffer_vs30 s_ConstructMe_water_gbuffer_vs30;
