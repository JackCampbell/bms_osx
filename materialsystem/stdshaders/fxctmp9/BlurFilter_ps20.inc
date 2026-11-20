#include "shaderlib/cshader.h"
class blurfilter_ps20_Static_Index
{
public:
	blurfilter_ps20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_blurfilter_ps20 0
class blurfilter_ps20_Dynamic_Index
{
public:
	blurfilter_ps20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_blurfilter_ps20 0
static const ShaderComboSemantics_t BlurFilter_ps20_combos =
{
	"BlurFilter_ps20", NULL, 0, NULL, 0 
};

class ConstructMe_BlurFilter_ps20
{
public:
	ConstructMe_BlurFilter_ps20()
	{
		GetShaderDLL()->AddShaderComboInformation( &BlurFilter_ps20_combos );
	}
};

static ConstructMe_BlurFilter_ps20 s_ConstructMe_BlurFilter_ps20;
