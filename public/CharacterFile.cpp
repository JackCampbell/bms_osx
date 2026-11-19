//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Multiplayer character presets (cfg/character_presets.txt): model,
//			skin, colors and face flex values per saved character.
//
//=============================================================================//

#include "CharacterFile.h"
#include "KeyValues.h"
#include "filesystem.h"
#include "tier1/convar.h"
#include "tier1/strtools.h"
#include "studio.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#if defined( CLIENT_DLL ) || defined( GAME_DLL )
#define CHARACTER_FLEX_CONVAR( name ) \
	static ConVar cl_flex##name( "cl_flex_" #name, "0", FCVAR_USERINFO, "Flex value for " #name );

CHARACTER_FLEX_CONVAR( brow_h )
CHARACTER_FLEX_CONVAR( cheek_depth )
CHARACTER_FLEX_CONVAR( cheek_fat_max )
CHARACTER_FLEX_CONVAR( cheek_fat_min )
CHARACTER_FLEX_CONVAR( chin_butt )
CHARACTER_FLEX_CONVAR( chin_width )
CHARACTER_FLEX_CONVAR( chin_height )
CHARACTER_FLEX_CONVAR( face_d_min )
CHARACTER_FLEX_CONVAR( face_d_max )
CHARACTER_FLEX_CONVAR( head_height )
CHARACTER_FLEX_CONVAR( head_w_min )
CHARACTER_FLEX_CONVAR( head_w_max )
CHARACTER_FLEX_CONVAR( neck_size )
CHARACTER_FLEX_CONVAR( ears_angle )
CHARACTER_FLEX_CONVAR( ears_height )
CHARACTER_FLEX_CONVAR( eyes_ang_min )
CHARACTER_FLEX_CONVAR( eyes_ang_max )
CHARACTER_FLEX_CONVAR( eyes_height )
CHARACTER_FLEX_CONVAR( jaw_depth )
CHARACTER_FLEX_CONVAR( lowlip_size )
CHARACTER_FLEX_CONVAR( uplip_size )
CHARACTER_FLEX_CONVAR( mouth_w_min )
CHARACTER_FLEX_CONVAR( mouth_w_max )
CHARACTER_FLEX_CONVAR( mouth_h_min )
CHARACTER_FLEX_CONVAR( mouth_h_max )
CHARACTER_FLEX_CONVAR( mouth_depth )
CHARACTER_FLEX_CONVAR( nose_w_min )
CHARACTER_FLEX_CONVAR( nose_w_max )
CHARACTER_FLEX_CONVAR( nose_h_min )
CHARACTER_FLEX_CONVAR( nose_h_max )
CHARACTER_FLEX_CONVAR( nose_angle )
CHARACTER_FLEX_CONVAR( nose_d_max )
CHARACTER_FLEX_CONVAR( nost_height )
CHARACTER_FLEX_CONVAR( nost_width )
CHARACTER_FLEX_CONVAR( nose_tip )
CHARACTER_FLEX_CONVAR( hairline_puff )
#endif

const char *CCharacter::COLOR_NAMES[CHARACTER_COLOR_COUNT] =
{
	"primary_color",
	"secondary_color",
	"tertiary_color",
};

const char *CLocalCharacterFile::CHARACTER_FILE = "cfg/character_presets.txt";

//-----------------------------------------------------------------------------
// CCharacter
//-----------------------------------------------------------------------------
void CCharacter::DeleteKv()
{
	if ( m_pKv )
	{
		m_pKv->deleteThis();
	}
}

const char *CCharacter::GetName() const
{
	if ( !m_pKv )
		return "Invalid Player";

	return m_pKv->GetName();
}

const char *CCharacter::GetType() const
{
	if ( !m_pKv )
		return "mp_scientist_hev";

	return m_pKv->GetString( "character", "mp_scientist_hev" );
}

int CCharacter::GetSkin() const
{
	if ( !m_pKv )
		return 0;

	return m_pKv->GetInt( "skin", 0 );
}

Color CCharacter::GetColor( ECharacterColor eColor ) const
{
	if ( m_pKv )
		return m_pKv->GetColor( COLOR_NAMES[eColor] );

	return Color( 255, 255, 255, 255 );
}

int CCharacter::GetComboBoxId() const
{
	if ( !m_pKv )
		return 0;

	return m_pKv->GetInt( "_combobox_id", 0 );
}

KeyValues *CCharacter::GetRawKeyValues()
{
	return m_pKv;
}

float CCharacter::GetFlexControl( LocalFlexController_t controller ) const
{
	if ( !m_pKv )
		return 0.0f;

	char szController[16];
	V_snprintf( szController, sizeof( szController ), "%d", controller );

	KeyValues *pFace = m_pKv->FindKey( "face" );
	if ( !pFace )
		return 0.0f;

	return pFace->GetFloat( szController, 0.0f );
}

void CCharacter::SetName( const char *pszName )
{
	if ( m_pKv )
	{
		m_pKv->SetName( pszName );
	}
}

void CCharacter::SetType( const char *pszType )
{
	if ( m_pKv )
	{
		m_pKv->SetString( "character", pszType );
	}
}

void CCharacter::SetSkin( int nSkin )
{
	if ( m_pKv )
	{
		m_pKv->SetInt( "skin", nSkin );
	}
}

void CCharacter::SetColor( ECharacterColor eColor, const Color &color )
{
	if ( m_pKv )
	{
		m_pKv->SetColor( COLOR_NAMES[eColor], color );
	}
}

void CCharacter::SetComboBoxId( int nId )
{
	if ( m_pKv )
	{
		m_pKv->SetInt( "_combobox_id", nId );
	}
}

void CCharacter::SetRawKeyValues( KeyValues *pKv )
{
	m_pKv = pKv;
}

void CCharacter::SetFlexControl( LocalFlexController_t controller, float flValue )
{
	if ( m_pKv )
	{
		char szController[16];
		V_snprintf( szController, sizeof( szController ), "%d", controller );

		KeyValues *pFace = m_pKv->FindKey( "face" );
		if ( pFace )
		{
			pFace->SetFloat( szController, flValue );
		}
	}
}

void CCharacter::SetDefaults()
{
	SetName( "Default Player" );
	SetType( "mp_scientist_hev" );
	SetSkin( 0 );
	SetColor( CHARACTER_COLOR_PRIMARY, Color( 255, 255, 255, 255 ) );
	SetColor( CHARACTER_COLOR_SECONDARY, Color( 255, 255, 255, 255 ) );
	SetColor( CHARACTER_COLOR_TERTIARY, Color( 255, 255, 255, 255 ) );

	KeyValues *pFace = new KeyValues( "face" );
	for ( int i = 0; i < MAXSTUDIOFLEXCTRL; i++ )
	{
		char szController[16];
		V_snprintf( szController, sizeof( szController ), "%d", i );
		pFace->SetFloat( szController, 0.0f );
	}

	m_pKv->AddSubKey( pFace );
}

//-----------------------------------------------------------------------------
// CCharacterFile
//-----------------------------------------------------------------------------
inline CLocalCharacterFile::CLocalCharacterFile()
{
	m_pKv = new KeyValues( CHARACTER_FILE );
}

CCharacterFile *CCharacterFile::LoadCharacterFile()
{
	CLocalCharacterFile *pFile = new CLocalCharacterFile();
	if ( pFile->m_pKv->LoadFromFile( g_pFullFileSystem, CLocalCharacterFile::CHARACTER_FILE ) )
	{
		pFile->m_nCharacters = 0;
		for ( KeyValues *pCharacter = pFile->m_pKv->GetFirstTrueSubKey(); pCharacter; pCharacter = pCharacter->GetNextTrueSubKey() )
		{
			pFile->m_nCharacters++;
		}

		if ( !pFile->m_nCharacters )
		{
			pFile->CLocalCharacterFile::CreateNewCharacter();
			pFile->m_nCharacters = 1;
		}
	}
	else
	{
		pFile->CLocalCharacterFile::CreateNewCharacter();
		pFile->m_nCharacters = 1;
	}

	return pFile;
}

CCharacterFile::~CCharacterFile()
{
}

//-----------------------------------------------------------------------------
// CLocalCharacterFile
//-----------------------------------------------------------------------------
int CLocalCharacterFile::GetCharacterCount()
{
	return m_nCharacters;
}

void CLocalCharacterFile::DeleteThis()
{
	delete this;
}

CLocalCharacterFile::~CLocalCharacterFile()
{
	m_pKv->deleteThis();
}

CCharacter CLocalCharacterFile::GetCharacterByIndex( int nIndex )
{
	int i = 0;
	for ( KeyValues *pCharacter = m_pKv->GetFirstTrueSubKey(); pCharacter; pCharacter = pCharacter->GetNextTrueSubKey() )
	{
		if ( i == nIndex )
			return CCharacter( pCharacter );

		i++;
	}

	return CCharacter( NULL );
}

CCharacter CLocalCharacterFile::GetCharacterByName( const char *pszName )
{
	for ( KeyValues *pCharacter = m_pKv->GetFirstTrueSubKey(); pCharacter; pCharacter = pCharacter->GetNextTrueSubKey() )
	{
		if ( !V_strcmp( pszName, pCharacter->GetName() ) )
			return CCharacter( pCharacter );
	}

	return CCharacter( NULL );
}

void CLocalCharacterFile::Add( CCharacter &character )
{
	if ( character.GetRawKeyValues() )
	{
		m_pKv->AddSubKey( character.GetRawKeyValues()->MakeCopy() );
	}
}

void CLocalCharacterFile::ClearAll()
{
	m_pKv->Clear();
}

void CLocalCharacterFile::Write()
{
	m_pKv->SaveToFile( g_pFullFileSystem, CHARACTER_FILE );
}

CCharacter CLocalCharacterFile::CreateNewCharacter()
{
	KeyValues *pKv = new KeyValues( "" );
	CCharacter character( pKv );
	character.SetDefaults();
	m_pKv->AddSubKey( pKv );
	return character;
}
