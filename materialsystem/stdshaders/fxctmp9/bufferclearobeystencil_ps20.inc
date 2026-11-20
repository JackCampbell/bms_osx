#include "shaderlib/cshader.h"
class bufferclearobeystencil_ps20_Static_Index
{
public:
	bufferclearobeystencil_ps20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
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
#define shaderStaticTest_bufferclearobeystencil_ps20 0
class bufferclearobeystencil_ps20_Dynamic_Index
{
public:
	bufferclearobeystencil_ps20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_bufferclearobeystencil_ps20 0
static const ShaderComboSemantics_t bufferclearobeystencil_ps20_combos =
{
	"bufferclearobeystencil_ps20", NULL, 0, NULL, 0 
};

class ConstructMe_bufferclearobeystencil_ps20
{
public:
	ConstructMe_bufferclearobeystencil_ps20()
	{
		GetShaderDLL()->AddShaderComboInformation( &bufferclearobeystencil_ps20_combos );
	}
};

static ConstructMe_bufferclearobeystencil_ps20 s_ConstructMe_bufferclearobeystencil_ps20;
