#include "shaderlib/cshader.h"
class color_projection_vs20_Static_Index
{
public:
	color_projection_vs20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_color_projection_vs20 0
class color_projection_vs20_Dynamic_Index
{
public:
	color_projection_vs20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_color_projection_vs20 0
static const ShaderComboSemantics_t color_projection_vs20_combos =
{
	"color_projection_vs20", NULL, 0, NULL, 0 
};

class ConstructMe_color_projection_vs20
{
public:
	ConstructMe_color_projection_vs20()
	{
		GetShaderDLL()->AddShaderComboInformation( &color_projection_vs20_combos );
	}
};

static ConstructMe_color_projection_vs20 s_ConstructMe_color_projection_vs20;
