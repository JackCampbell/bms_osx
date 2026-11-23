//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: workshop importer interface: reloads the particle manifests, close captions and
//			localization files after workshop content was mounted.
//
//			Retail's TU sorts between basepresence.cpp and beamdraw.cpp (baseworkshopimporter.cpp);
//			beamdraw.cpp's code follows it in client.so.
//
//=============================================================================//

#include "cbase.h"
#include "particle_parse.h"
#include "bms_proxyui.h"
#include "vgui/ILocalize.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// hud_closecaption.cpp: reloads the caption dictionary for cc_lang's language.
void OnCaptionLanguageChanged( IConVar *pConVar, bool bForce );

abstract_class IWorkshopImporter
{
public:
	virtual void ReloadResources() = 0;
};

#define WORKSHOPIMPORTER_INTERFACE_VERSION "WorkshopImporter001"

class CBaseWorkshopImporter : public IWorkshopImporter
{
public:
	virtual void ReloadResources();
};

EXPOSE_SINGLE_INTERFACE( CBaseWorkshopImporter, IWorkshopImporter, WORKSHOPIMPORTER_INTERFACE_VERSION );

void CBaseWorkshopImporter::ReloadResources()
{
	ParseParticleEffects( true, false );

	IConVar *pLanguage = g_pCVar->FindVar( "cc_lang" );
	if ( pLanguage )
	{
		OnCaptionLanguageChanged( pLanguage, true );
	}

	ILocalize *pLocalize = BMSGameUI()->GetLocalize();
	if ( pLocalize )
	{
		pLocalize->AddFile( "resource/gameui_%language%.txt", "GAME", true );
		pLocalize->AddFile( "resource/bms_%language%.txt", "GAME", true );
		pLocalize->AddFile( "resource/crowbarcollective_%language%.txt", "GAME", true );
		pLocalize->AddFile( "resource/valve_%language%.txt", "GAME", true );
	}
}
