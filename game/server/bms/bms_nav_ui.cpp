//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa NavUI panel factory (SERVER_USES_VGUI). Not in server_bms.vpc, so it is never compiled.
//
//=============================================================================//

#include "cbase.h"

#ifdef SERVER_USES_VGUI

#include "NavUI/NavUI.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CBlackMesaNavUIBasePanel : public CNavUIBasePanel
{
	DECLARE_CLASS_SIMPLE( CBlackMesaNavUIBasePanel, CNavUIBasePanel );

public:
	CBlackMesaNavUIBasePanel() : BaseClass() {}

	virtual CNavUIToolPanel *CreateTool( const char *toolName, vgui::Panel *toolParent )
	{
		return BaseClass::CreateTool( toolName, toolParent );
	}
};

CNavUIBasePanel *CreateNavUI( void )
{
	return new CBlackMesaNavUIBasePanel();
}

#endif // SERVER_USES_VGUI
