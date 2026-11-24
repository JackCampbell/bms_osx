//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Multiplayer character presets (cfg/character_presets.txt): model,
//			skin, colors and face flex values per saved character.
//
//=============================================================================//

#ifndef CHARACTERFILE_H
#define CHARACTERFILE_H
#ifdef _WIN32
#pragma once
#endif

#include "Color.h"
#include "localflexcontroller.h"

class KeyValues;

//-----------------------------------------------------------------------------
// A character is a view onto one subkey of the preset file
//-----------------------------------------------------------------------------
class CCharacter
{
public:
	enum ECharacterColor
	{
		CHARACTER_COLOR_PRIMARY = 0,
		CHARACTER_COLOR_SECONDARY,
		CHARACTER_COLOR_TERTIARY,

		CHARACTER_COLOR_COUNT
	};

	CCharacter( KeyValues *pKv = NULL ) : m_pKv( pKv ) {}

	void		DeleteKv();

	const char	*GetName() const;
	const char	*GetType() const;
	int			GetSkin() const;
	Color		GetColor( ECharacterColor eColor ) const;
	int			GetComboBoxId() const;
	KeyValues	*GetRawKeyValues();
	float		GetFlexControl( LocalFlexController_t controller ) const;

	void		SetName( const char *pszName );
	void		SetType( const char *pszType );
	void		SetSkin( int nSkin );
	void		SetColor( ECharacterColor eColor, const Color &color );
	void		SetComboBoxId( int nId );
	void		SetRawKeyValues( KeyValues *pKv );
	void		SetFlexControl( LocalFlexController_t controller, float flValue );

	void		SetDefaults();

	static const char *COLOR_NAMES[CHARACTER_COLOR_COUNT];

private:
	KeyValues	*m_pKv;
};

//-----------------------------------------------------------------------------
// The preset file
//-----------------------------------------------------------------------------
class CCharacterFile
{
public:
	virtual ~CCharacterFile();

	virtual int			GetCharacterCount() = 0;
	virtual CCharacter	GetCharacterByName( const char *pszName ) = 0;
	virtual CCharacter	GetCharacterByIndex( int nIndex ) = 0;
	virtual CCharacter	CreateNewCharacter() = 0;
	virtual void		Add( CCharacter &character ) = 0;
	virtual void		ClearAll() = 0;
	virtual void		Write() = 0;
	virtual void		DeleteThis() = 0;

	static CCharacterFile *LoadCharacterFile();
};

class CLocalCharacterFile : public CCharacterFile
{
public:
	CLocalCharacterFile();
	virtual ~CLocalCharacterFile();

	virtual int			GetCharacterCount();
	virtual CCharacter	GetCharacterByName( const char *pszName );
	virtual CCharacter	GetCharacterByIndex( int nIndex );
	virtual CCharacter	CreateNewCharacter();
	virtual void		Add( CCharacter &character );
	virtual void		ClearAll();
	virtual void		Write();
	virtual void		DeleteThis();

	static const char *CHARACTER_FILE;

private:
	friend class CCharacterFile;

	void		CountCharacters();

	int			m_nCharacters;
	KeyValues	*m_pKv;
};

#endif // CHARACTERFILE_H
