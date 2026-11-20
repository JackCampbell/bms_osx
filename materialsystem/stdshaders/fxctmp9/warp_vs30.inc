#include "shaderlib/cshader.h"
class warp_vs30_Static_Index
{
public:
	warp_vs30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_warp_vs30 0
class warp_vs30_Dynamic_Index
{
public:
	warp_vs30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_warp_vs30 0
static const ShaderComboSemantics_t warp_vs30_combos =
{
	"warp_vs30", NULL, 0, NULL, 0 
};

class ConstructMe_warp_vs30
{
public:
	ConstructMe_warp_vs30()
	{
		GetShaderDLL()->AddShaderComboInformation( &warp_vs30_combos );
	}
};

static ConstructMe_warp_vs30 s_ConstructMe_warp_vs30;
