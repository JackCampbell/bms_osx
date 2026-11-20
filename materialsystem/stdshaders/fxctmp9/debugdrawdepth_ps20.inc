#include "shaderlib/cshader.h"
class debugdrawdepth_ps20_Static_Index
{
public:
	debugdrawdepth_ps20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_debugdrawdepth_ps20 0
class debugdrawdepth_ps20_Dynamic_Index
{
public:
	debugdrawdepth_ps20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_debugdrawdepth_ps20 0
static const ShaderComboSemantics_t DebugDrawDepth_ps20_combos =
{
	"DebugDrawDepth_ps20", NULL, 0, NULL, 0 
};

class ConstructMe_DebugDrawDepth_ps20
{
public:
	ConstructMe_DebugDrawDepth_ps20()
	{
		GetShaderDLL()->AddShaderComboInformation( &DebugDrawDepth_ps20_combos );
	}
};

static ConstructMe_DebugDrawDepth_ps20 s_ConstructMe_DebugDrawDepth_ps20;
