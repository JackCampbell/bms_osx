#include "shaderlib/cshader.h"
class sfm_integercombine_ps20_Static_Index
{
public:
	sfm_integercombine_ps20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_sfm_integercombine_ps20 0
class sfm_integercombine_ps20_Dynamic_Index
{
public:
	sfm_integercombine_ps20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_sfm_integercombine_ps20 0
static const ShaderComboSemantics_t sfm_integercombine_ps20_combos =
{
	"sfm_integercombine_ps20", NULL, 0, NULL, 0 
};

class ConstructMe_sfm_integercombine_ps20
{
public:
	ConstructMe_sfm_integercombine_ps20()
	{
		GetShaderDLL()->AddShaderComboInformation( &sfm_integercombine_ps20_combos );
	}
};

static ConstructMe_sfm_integercombine_ps20 s_ConstructMe_sfm_integercombine_ps20;
