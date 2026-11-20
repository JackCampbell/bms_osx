#include "shaderlib/cshader.h"
class screenspaceeffect_vs30_Static_Index
{
private:
	int m_nVERTEXCOLOR;
#ifdef _DEBUG
	bool m_bVERTEXCOLOR;
#endif
public:
	void SetVERTEXCOLOR( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nVERTEXCOLOR = i;
#ifdef _DEBUG
		m_bVERTEXCOLOR = true;
#endif
	}
	void SetVERTEXCOLOR( bool i )
	{
		m_nVERTEXCOLOR = i ? 1 : 0;
#ifdef _DEBUG
		m_bVERTEXCOLOR = true;
#endif
	}
private:
	int m_nX360APPCHOOSER;
#ifdef _DEBUG
	bool m_bX360APPCHOOSER;
#endif
public:
	void SetX360APPCHOOSER( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nX360APPCHOOSER = i;
#ifdef _DEBUG
		m_bX360APPCHOOSER = true;
#endif
	}
	void SetX360APPCHOOSER( bool i )
	{
		m_nX360APPCHOOSER = i ? 1 : 0;
#ifdef _DEBUG
		m_bX360APPCHOOSER = true;
#endif
	}
public:
	screenspaceeffect_vs30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bVERTEXCOLOR = false;
#endif // _DEBUG
		m_nVERTEXCOLOR = 0;
#ifdef _DEBUG
		m_bX360APPCHOOSER = true;
#endif // _DEBUG
		m_nX360APPCHOOSER = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bVERTEXCOLOR && m_bX360APPCHOOSER;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nVERTEXCOLOR ) + ( 2 * m_nX360APPCHOOSER ) + 0;
	}
};
#define shaderStaticTest_screenspaceeffect_vs30 0
class screenspaceeffect_vs30_Dynamic_Index
{
public:
	screenspaceeffect_vs30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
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
#define shaderDynamicTest_screenspaceeffect_vs30 0

static const ShaderComboInformation_t s_StaticComboArray_screenspaceeffect_vs30[2] = 
{
	{ "VERTEXCOLOR", 0, 1 },
	{ "X360APPCHOOSER", 0, 1 },
};
static const ShaderComboSemantics_t screenspaceeffect_vs30_combos =
{
	"screenspaceeffect_vs30", NULL, 0, s_StaticComboArray_screenspaceeffect_vs30, 2 
};

class ConstructMe_screenspaceeffect_vs30
{
public:
	ConstructMe_screenspaceeffect_vs30()
	{
		GetShaderDLL()->AddShaderComboInformation( &screenspaceeffect_vs30_combos );
	}
};

static ConstructMe_screenspaceeffect_vs30 s_ConstructMe_screenspaceeffect_vs30;
