#include "shaderlib/cshader.h"
class blurcombine_final_ps30_Static_Index
{
public:
	blurcombine_final_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_blurcombine_final_ps30 0
class blurcombine_final_ps30_Dynamic_Index
{
public:
	blurcombine_final_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_blurcombine_final_ps30 0
static const ShaderComboSemantics_t blurcombine_final_ps30_combos =
{
	"blurcombine_final_ps30", NULL, 0, NULL, 0 
};

class ConstructMe_blurcombine_final_ps30
{
public:
	ConstructMe_blurcombine_final_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &blurcombine_final_ps30_combos );
	}
};

static ConstructMe_blurcombine_final_ps30 s_ConstructMe_blurcombine_final_ps30;
