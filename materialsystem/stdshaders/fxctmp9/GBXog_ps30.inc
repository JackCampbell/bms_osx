#include "shaderlib/cshader.h"
class gbxog_ps30_Static_Index
{
private:
	int m_nXOG_TYPE;
#ifdef _DEBUG
	bool m_bXOG_TYPE;
#endif
public:
	void SetXOG_TYPE( int i )
	{
		Assert( i >= 0 && i <= 4 );
		m_nXOG_TYPE = i;
#ifdef _DEBUG
		m_bXOG_TYPE = true;
#endif
	}
	void SetXOG_TYPE( bool i )
	{
		m_nXOG_TYPE = i ? 1 : 0;
#ifdef _DEBUG
		m_bXOG_TYPE = true;
#endif
	}
private:
	int m_nNO_PCF;
#ifdef _DEBUG
	bool m_bNO_PCF;
#endif
public:
	void SetNO_PCF( int i )
	{
		Assert( i >= 0 && i <= 0 );
		m_nNO_PCF = i;
#ifdef _DEBUG
		m_bNO_PCF = true;
#endif
	}
	void SetNO_PCF( bool i )
	{
		m_nNO_PCF = i ? 1 : 0;
#ifdef _DEBUG
		m_bNO_PCF = true;
#endif
	}
public:
	gbxog_ps30_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bXOG_TYPE = false;
#endif // _DEBUG
		m_nXOG_TYPE = 0;
#ifdef _DEBUG
		m_bNO_PCF = false;
#endif // _DEBUG
		m_nNO_PCF = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bXOG_TYPE && m_bNO_PCF;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 18 * m_nXOG_TYPE ) + ( 90 * m_nNO_PCF ) + 0;
	}
};
#define shaderStaticTest_gbxog_ps30 psh_forgot_to_set_static_XOG_TYPE + psh_forgot_to_set_static_NO_PCF + 0
class gbxog_ps30_Dynamic_Index
{
private:
	int m_nGRAD_TEX;
#ifdef _DEBUG
	bool m_bGRAD_TEX;
#endif
public:
	void SetGRAD_TEX( int i )
	{
		Assert( i >= 0 && i <= 2 );
		m_nGRAD_TEX = i;
#ifdef _DEBUG
		m_bGRAD_TEX = true;
#endif
	}
	void SetGRAD_TEX( bool i )
	{
		m_nGRAD_TEX = i ? 1 : 0;
#ifdef _DEBUG
		m_bGRAD_TEX = true;
#endif
	}
private:
	int m_nVOL_HEIGHT;
#ifdef _DEBUG
	bool m_bVOL_HEIGHT;
#endif
public:
	void SetVOL_HEIGHT( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nVOL_HEIGHT = i;
#ifdef _DEBUG
		m_bVOL_HEIGHT = true;
#endif
	}
	void SetVOL_HEIGHT( bool i )
	{
		m_nVOL_HEIGHT = i ? 1 : 0;
#ifdef _DEBUG
		m_bVOL_HEIGHT = true;
#endif
	}
private:
	int m_nGBUFFER_QUALITY;
#ifdef _DEBUG
	bool m_bGBUFFER_QUALITY;
#endif
public:
	void SetGBUFFER_QUALITY( int i )
	{
		Assert( i >= 0 && i <= 2 );
		m_nGBUFFER_QUALITY = i;
#ifdef _DEBUG
		m_bGBUFFER_QUALITY = true;
#endif
	}
	void SetGBUFFER_QUALITY( bool i )
	{
		m_nGBUFFER_QUALITY = i ? 1 : 0;
#ifdef _DEBUG
		m_bGBUFFER_QUALITY = true;
#endif
	}
public:
	gbxog_ps30_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bGRAD_TEX = false;
#endif // _DEBUG
		m_nGRAD_TEX = 0;
#ifdef _DEBUG
		m_bVOL_HEIGHT = false;
#endif // _DEBUG
		m_nVOL_HEIGHT = 0;
#ifdef _DEBUG
		m_bGBUFFER_QUALITY = false;
#endif // _DEBUG
		m_nGBUFFER_QUALITY = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bGRAD_TEX && m_bVOL_HEIGHT && m_bGBUFFER_QUALITY;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nGRAD_TEX ) + ( 3 * m_nVOL_HEIGHT ) + ( 6 * m_nGBUFFER_QUALITY ) + 0;
	}
};
#define shaderDynamicTest_gbxog_ps30 psh_forgot_to_set_dynamic_GRAD_TEX + psh_forgot_to_set_dynamic_VOL_HEIGHT + psh_forgot_to_set_dynamic_GBUFFER_QUALITY + 0

static const ShaderComboInformation_t s_DynamicComboArray_GBXog_ps30[3] = 
{
	{ "GRAD_TEX", 0, 2 },
	{ "VOL_HEIGHT", 0, 1 },
	{ "GBUFFER_QUALITY", 0, 2 },
};

static const ShaderComboInformation_t s_StaticComboArray_GBXog_ps30[2] = 
{
	{ "XOG_TYPE", 0, 4 },
	{ "NO_PCF", 0, 0 },
};
static const ShaderComboSemantics_t GBXog_ps30_combos =
{
	"GBXog_ps30", s_DynamicComboArray_GBXog_ps30, 3, s_StaticComboArray_GBXog_ps30, 2 
};

class ConstructMe_GBXog_ps30
{
public:
	ConstructMe_GBXog_ps30()
	{
		GetShaderDLL()->AddShaderComboInformation( &GBXog_ps30_combos );
	}
};

static ConstructMe_GBXog_ps30 s_ConstructMe_GBXog_ps30;
