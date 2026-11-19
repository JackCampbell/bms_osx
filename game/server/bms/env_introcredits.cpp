//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Shows the per-map intro credits listed in scripts/credits.txt.
//
//=============================================================================//

#include "cbase.h"
#include "KeyValues.h"
#include "filesystem.h"
#include "saverestore_utlvector.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define CREDITS_FILE	"scripts/credits.txt"

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CCreditEntity : public CPointEntity
{
public:
	DECLARE_CLASS( CCreditEntity, CPointEntity );
	DECLARE_DATADESC();

	CCreditEntity()
	{
		m_totalTime = 120.0f;
	}

	virtual void Spawn()
	{
		if ( m_startactive )
		{
			KeyValues *pKV = new KeyValues( "credits.txt" );
			KeyValues::AutoDelete autodelete_pKV( pKV );

			if ( !pKV->LoadFromFile( filesystem, CREDITS_FILE ) )
			{
				Warning( "Missing %s!!!\n", CREDITS_FILE );
			}
			else
			{
				KeyValues *pIntroCredits = pKV->FindKey( "IntroCredits" );
				if ( !pIntroCredits )
				{
					Warning( "No intro credits entry in %s!!!\n", CREDITS_FILE );
				}
				else
				{
					for ( KeyValues *pMap = pIntroCredits->GetFirstSubKey(); pMap; pMap = pMap->GetNextKey() )
					{
						if ( strcmp( STRING( gpGlobals->mapname ), pMap->GetName() ) )
							continue;

						for ( KeyValues *pKey = pMap->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
						{
							if ( !strcmp( pKey->GetName(), "credits" ) )
							{
								for ( KeyValues *pName = pKey->GetFirstSubKey(); pName; pName = pName->GetNextKey() )
								{
									m_NameList.AddToTail( AllocPooledString( pName->GetName() ) );
									m_JobList.AddToTail( AllocPooledString( pName->GetString() ) );
								}
							}
							else if ( !strcmp( pKey->GetName(), "totaltime" ) )
							{
								m_totalTime = atof( pKey->GetString() );
							}
						}

						if ( m_NameList.Count() > 0 )
						{
							m_fadeDelay = m_totalTime / ( m_NameList.Count() * 3.0f );
							m_fadeTime = m_fadeDelay * 2.0f;
							m_shiftTime = m_fadeTime / 3.0f;

							CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
							CSingleUserRecipientFilter user( pPlayer );
							user.MakeReliable();

							UserMessageBegin( user, "IntroCredits" );
								WRITE_BYTE( 1 );
								WRITE_FLOAT( m_fadeDelay );
								WRITE_FLOAT( m_fadeTime );
								WRITE_FLOAT( m_shiftTime );
							MessageEnd();

							m_nextTick = m_fadeTime + m_fadeDelay;

							SetThink( &CCreditEntity::IntroCreditsThink );
							SetNextThink( gpGlobals->curtime );
						}

						break;
					}
				}
			}
		}

		BaseClass::Spawn();
	}

	virtual void OnRestore()
	{
		BaseClass::OnRestore();

		CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
		CSingleUserRecipientFilter user( pPlayer );
		user.MakeReliable();

		UserMessageBegin( user, "IntroCredits" );
			WRITE_BYTE( 1 );
			WRITE_FLOAT( m_fadeDelay );
			WRITE_FLOAT( m_fadeTime );
			WRITE_FLOAT( m_shiftTime );
		MessageEnd();
	}

	void InputStartActive( inputdata_t &inputdata )
	{
		KeyValues *pKV = new KeyValues( "credits.txt" );
		KeyValues::AutoDelete autodelete_pKV( pKV );

		if ( !pKV->LoadFromFile( filesystem, CREDITS_FILE ) )
		{
			Warning( "Missing %s!!!\n", CREDITS_FILE );
		}
		else
		{
			KeyValues *pIntroCredits = pKV->FindKey( "IntroCredits" );
			if ( !pIntroCredits )
			{
				Warning( "No intro credits entry in %s!!!\n", CREDITS_FILE );
			}
			else
			{
				for ( KeyValues *pMap = pIntroCredits->GetFirstSubKey(); pMap; pMap = pMap->GetNextKey() )
				{
					if ( strcmp( STRING( gpGlobals->mapname ), pMap->GetName() ) )
						continue;

					for ( KeyValues *pKey = pMap->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
					{
						if ( !strcmp( pKey->GetName(), "credits" ) )
						{
							for ( KeyValues *pName = pKey->GetFirstSubKey(); pName; pName = pName->GetNextKey() )
							{
								m_NameList.AddToTail( AllocPooledString( pName->GetName() ) );
								m_JobList.AddToTail( AllocPooledString( pName->GetString() ) );
							}
						}
						else if ( !strcmp( pKey->GetName(), "totaltime" ) )
						{
							m_totalTime = atof( pKey->GetString() );
						}
					}

					if ( m_NameList.Count() > 0 )
					{
						m_fadeDelay = m_totalTime / ( m_NameList.Count() * 3.0f );
						m_fadeTime = m_fadeDelay * 2.0f;
						m_shiftTime = m_fadeTime / 3.0f;

						CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
						CSingleUserRecipientFilter user( pPlayer );
						user.MakeReliable();

						UserMessageBegin( user, "IntroCredits" );
							WRITE_BYTE( 1 );
							WRITE_FLOAT( m_fadeDelay );
							WRITE_FLOAT( m_fadeTime );
							WRITE_FLOAT( m_shiftTime );
						MessageEnd();

						m_nextTick = m_fadeTime + m_fadeDelay;

						SetThink( &CCreditEntity::IntroCreditsThink );
						SetNextThink( gpGlobals->curtime );
					}

					break;
				}
			}
		}
	}

	void SendNextCreditMessage()
	{
		CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
		CSingleUserRecipientFilter user( pPlayer );
		user.MakeReliable();

		char szName[128];
		char szJob[128];
		Q_strncpy( szName, STRING( m_NameList[0] ), sizeof( szName ) );
		Q_strncpy( szJob, STRING( m_JobList[0] ), sizeof( szJob ) );

		UserMessageBegin( user, "IntroCredits" );
			WRITE_BYTE( 0 );
			WRITE_STRING( szName );
			WRITE_STRING( szJob );
		MessageEnd();

		m_NameList.Remove( 0 );
		m_JobList.Remove( 0 );
	}

	void IntroCreditsThink()
	{
		if ( m_NameList.Count() <= 0 )
		{
			SetThink( &CBaseEntity::SUB_Remove );
			SetNextThink( gpGlobals->curtime );
			return;
		}

		SendNextCreditMessage();
		SetNextThink( gpGlobals->curtime + m_nextTick );
	}

private:
	CUtlVector< string_t >	m_NameList;
	CUtlVector< string_t >	m_JobList;
	float	m_fadeDelay;
	float	m_totalTime;
	float	m_fadeTime;
	float	m_shiftTime;
	float	m_nextTick;
	bool	m_startactive;
};

BEGIN_DATADESC( CCreditEntity )
	DEFINE_FUNCTION( IntroCreditsThink ),
	DEFINE_UTLVECTOR( m_NameList, FIELD_STRING ),
	DEFINE_UTLVECTOR( m_JobList, FIELD_STRING ),
	DEFINE_FIELD( m_fadeDelay, FIELD_FLOAT ),
	DEFINE_FIELD( m_totalTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_fadeTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_shiftTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_nextTick, FIELD_FLOAT ),
	DEFINE_KEYFIELD( m_startactive, FIELD_BOOLEAN, "startactive" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "activate", InputStartActive ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( env_introcredits, CCreditEntity );
