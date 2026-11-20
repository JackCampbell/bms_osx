#include "shaderlib/cshader.h"
class gbbrush_gbuffer_vs30_Static_Index
{
public:
	gbbrush_gbuffer_vs30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_gbbrush_gbuffer_vs30 0
class gbbrush_gbuffer_vs30_Dynamic_Index
{
public:
	gbbrush_gbuffer_vs30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_gbbrush_gbuffer_vs30 0
static const ShaderComboSemantics_t GBBrush_GBuffer_vs30_combos =
{
	"GBBrush_GBuffer_vs30", NULL, 0, NULL, 0 
};

class ConstructMe_GBBrush_GBuffer_vs30
{
public:
	ConstructMe_GBBrush_GBuffer_vs30()
	{
		GetShaderDLL()->AddShaderComboInformation( &GBBrush_GBuffer_vs30_combos );
	}
};

static ConstructMe_GBBrush_GBuffer_vs30 s_ConstructMe_GBBrush_GBuffer_vs30;
