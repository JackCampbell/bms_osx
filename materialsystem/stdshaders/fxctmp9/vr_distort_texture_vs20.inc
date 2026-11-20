#include "shaderlib/cshader.h"
class vr_distort_texture_vs20_Static_Index
{
public:
	vr_distort_texture_vs20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_vr_distort_texture_vs20 0
class vr_distort_texture_vs20_Dynamic_Index
{
public:
	vr_distort_texture_vs20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_vr_distort_texture_vs20 0
static const ShaderComboSemantics_t vr_distort_texture_vs20_combos =
{
	"vr_distort_texture_vs20", NULL, 0, NULL, 0 
};

class ConstructMe_vr_distort_texture_vs20
{
public:
	ConstructMe_vr_distort_texture_vs20()
	{
		GetShaderDLL()->AddShaderComboInformation( &vr_distort_texture_vs20_combos );
	}
};

static ConstructMe_vr_distort_texture_vs20 s_ConstructMe_vr_distort_texture_vs20;
