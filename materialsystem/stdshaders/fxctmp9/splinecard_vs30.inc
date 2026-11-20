#include "shaderlib/cshader.h"
class splinecard_vs30_Static_Index
{
public:
	splinecard_vs30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_splinecard_vs30 0
class splinecard_vs30_Dynamic_Index
{
public:
	splinecard_vs30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_splinecard_vs30 0
static const ShaderComboSemantics_t splinecard_vs30_combos =
{
	"splinecard_vs30", NULL, 0, NULL, 0 
};

class ConstructMe_splinecard_vs30
{
public:
	ConstructMe_splinecard_vs30()
	{
		GetShaderDLL()->AddShaderComboInformation( &splinecard_vs30_combos );
	}
};

static ConstructMe_splinecard_vs30 s_ConstructMe_splinecard_vs30;
