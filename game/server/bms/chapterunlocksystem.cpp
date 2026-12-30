//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Unlocks chapters in the new game menu. scripts/chapter_manifest.txt lists "<start of map name>"
//			"<chapter number>"; loading any map that starts that way unlocks the chapter, even from the console.
//
//=============================================================================//

#include "cbase.h"
#include "igamesystem.h"
#include "filesystem.h"
#include "KeyValues.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar sv_unlockedchapters;

class CChapterUnlockSystem : public CAutoGameSystem
{
public:
	CChapterUnlockSystem()
	{
		m_pChapters = new KeyValues( "chapter_manifest.txt" );
	}

	virtual ~CChapterUnlockSystem();

	virtual void PostInit();
	virtual void LevelInitPreEntity();

private:
	KeyValues *m_pChapters;
};

CChapterUnlockSystem g_ChapterUnlockSystem;

CChapterUnlockSystem::~CChapterUnlockSystem()
{
	m_pChapters->deleteThis();
}

void CChapterUnlockSystem::PostInit()
{
	m_pChapters->LoadFromFile( filesystem, "scripts/chapter_manifest.txt", "MOD" );
}

void CChapterUnlockSystem::LevelInitPreEntity()
{
	for ( KeyValues *pChapter = m_pChapters->GetFirstSubKey(); pChapter; pChapter = pChapter->GetNextKey() )
	{
		if ( strncmp( STRING( gpGlobals->mapname ), pChapter->GetName(), strlen( pChapter->GetName() ) ) )
			continue;

		if ( sv_unlockedchapters.GetInt() < pChapter->GetInt() )
		{
			sv_unlockedchapters.SetValue( pChapter->GetInt() );
		}
	}
}
