#include "shaderlib/cshader.h"
class bms_flare_threshold_ps20_Static_Index
{
public:
	bms_flare_threshold_ps20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_bms_flare_threshold_ps20 0
class bms_flare_threshold_ps20_Dynamic_Index
{
public:
	bms_flare_threshold_ps20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_bms_flare_threshold_ps20 0
static const ShaderComboSemantics_t bms_flare_threshold_ps20_combos =
{
	"bms_flare_threshold_ps20", NULL, 0, NULL, 0 
};

class ConstructMe_bms_flare_threshold_ps20
{
public:
	ConstructMe_bms_flare_threshold_ps20()
	{
		GetShaderDLL()->AddShaderComboInformation( &bms_flare_threshold_ps20_combos );
	}
};

static ConstructMe_bms_flare_threshold_ps20 s_ConstructMe_bms_flare_threshold_ps20;
