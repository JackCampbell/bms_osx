//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "hudelement.h"
#include <vgui_controls/Panel.h>
#include <vgui/ISurface.h>
#include <vgui/ILocalize.h>
#include "c_baseplayer.h"
#include "voice_status.h"
#include "clientmode_shared.h"
#include "c_playerresource.h"
#include "voice_common.h"
#include "vgui_avatarimage.h"
#include <vgui_controls/StaticImage.h>
#line 18
ConVar *sv_alltalk = NULL;

//=============================================================================
// Icon for the local player using voice
//=============================================================================
class CHudVoiceSelfStatus : public CHudElement, public vgui::Panel
{
public:
	DECLARE_CLASS_SIMPLE( CHudVoiceSelfStatus, vgui::Panel );

	CHudVoiceSelfStatus( const char *name );

	virtual bool ShouldDraw();	
	virtual void Paint();
	virtual void VidInit() {}
	virtual void ApplySchemeSettings(vgui::IScheme *pScheme);

private:
	StaticImage *m_pVoiceIcon;
};


DECLARE_HUDELEMENT( CHudVoiceSelfStatus );


CHudVoiceSelfStatus::CHudVoiceSelfStatus( const char *pName ) :
	vgui::Panel( NULL, "HudVoiceSelfStatus" ), CHudElement( pName )
{
	SetParent( g_pClientMode->GetViewport() );

	m_pVoiceIcon = new StaticImage( "vgui/icons/icon_voice_chat", true );

	SetHiddenBits( 0 );
}

void CHudVoiceSelfStatus::ApplySchemeSettings(vgui::IScheme *pScheme)
{
	BaseClass::ApplySchemeSettings( pScheme );

#ifdef HL2MP
	SetBgColor( Color( 0, 0, 0, 0 ) );
#endif
}

bool CHudVoiceSelfStatus::ShouldDraw()
{
	return GetClientVoiceMgr()->IsLocalPlayerSpeaking();
}

void CHudVoiceSelfStatus::Paint()
{
	if ( !m_pVoiceIcon )
		return;

	m_pVoiceIcon->Paint();
}


//=============================================================================
// Icons for other players using voice
//=============================================================================
class CHudVoiceStatus : public CHudElement, public vgui::Panel
{
public:
	DECLARE_CLASS_SIMPLE( CHudVoiceStatus, vgui::Panel );

	CHudVoiceStatus( const char *name );
	~CHudVoiceStatus( void );

	virtual bool ShouldDraw();	
	virtual void Paint();
	virtual void VidInit() {}
	virtual void Init();
	virtual void OnThink();
	virtual void ApplySchemeSettings(vgui::IScheme *pScheme);

protected:
	void ClearActiveList();
	int FindActiveSpeaker( int playerId );

private:
	StaticImage *m_pVoiceIcon;
	int m_iDeadImageID;

	Color	m_clrIcon;

	struct ActiveSpeaker
	{
		int					playerId;
		CAvatarImage*		pAvatar;
		bool				bSpeaking;
		float				fAlpha;
	};

	CUtlLinkedList< ActiveSpeaker > m_SpeakingList;
	// CUtlLinkedList< CAvatarImagePanel* > m_SpeakingListAvatar;

	CPanelAnimationVar( vgui::HFont, m_NameFont, "Default", "Default" );

	CPanelAnimationVar( float, item_tall, "item_tall", "32" );
	CPanelAnimationVar( float, item_wide, "item_wide", "240" );
	CPanelAnimationVar( float, item_spacing, "item_spacing", "8" );

	CPanelAnimationVar( bool, show_voice_icon, "show_voice_icon", "1" );
	CPanelAnimationVar( float, voice_icon_ypos, "voice_icon_ypos", "0" );
	CPanelAnimationVar( float, voice_icon_xpos, "voice_icon_xpos", "0" );
	CPanelAnimationVar( float, voice_icon_tall, "voice_icon_tall", "32" );
	CPanelAnimationVar( float, voice_icon_wide, "voice_icon_wide", "32" );

	CPanelAnimationVar( bool, show_avatar, "show_avatar", "1" );
	CPanelAnimationVar( bool, show_friend, "show_friend", "1" );
	CPanelAnimationVar( float, avatar_tall, "avatar_tall", "32" );
	CPanelAnimationVar( float, avatar_wide, "avatar_wide", "32" );

	CPanelAnimationVar( bool, show_dead_icon, "show_dead_icon", "0" );
	CPanelAnimationVarAliasType( float, dead_icon_ypos, "dead_ypos", "0", "float" );
	CPanelAnimationVarAliasType( float, dead_icon_xpos, "dead_xpos", "0", "float" );
	CPanelAnimationVarAliasType( float, dead_icon_tall, "dead_tall", "32", "float" );
	CPanelAnimationVarAliasType( float, dead_icon_wide, "dead_wide", "32", "float" );

	CPanelAnimationVar( float, text_xpos, "text_xpos", "80" );

	CPanelAnimationVar( float, fade_in_time, "fade_in_time", "0.0" );
	CPanelAnimationVar( float, fade_out_time, "fade_out_time", "0.0" );
};


DECLARE_HUDELEMENT( CHudVoiceStatus );


CHudVoiceStatus::CHudVoiceStatus( const char *pName ) :
	vgui::Panel( NULL, "HudVoiceStatus" ), CHudElement( pName )
{
	SetParent( g_pClientMode->GetViewport() );

	m_pVoiceIcon = new StaticImage( "vgui/icons/icon_voice_chat", true );

	SetHiddenBits( 0 );

	m_clrIcon = Color(255,255,255,255);

	m_iDeadImageID = surface()->DrawGetTextureId( "hud/leaderboard_dead" );
	if ( m_iDeadImageID == -1 ) // we didn't find it, so create a new one
	{
		m_iDeadImageID = surface()->CreateNewTextureID();
		surface()->DrawSetTextureFile( m_iDeadImageID, "hud/leaderboard_dead", true, false );
	}
}

CHudVoiceStatus::~CHudVoiceStatus()
{
	ClearActiveList();
}

void CHudVoiceStatus::ApplySchemeSettings(vgui::IScheme *pScheme)
{
	BaseClass::ApplySchemeSettings( pScheme );

#ifdef HL2MP
	SetBgColor( Color( 0, 0, 0, 0 ) );
#endif
}

void CHudVoiceStatus::Init( void )
{
	ClearActiveList();
}

void CHudVoiceStatus::OnThink( void )
{
	for ( int iPlayerIndex=1; iPlayerIndex<=gpGlobals->maxClients; iPlayerIndex++ )
	{
		int activeSpeakerIndex = FindActiveSpeaker(iPlayerIndex);
		bool bSpeaking = GetClientVoiceMgr()->IsPlayerSpeaking(iPlayerIndex);

		if (activeSpeakerIndex != m_SpeakingList.InvalidIndex() )
		{
			// update their speaking status
			m_SpeakingList[activeSpeakerIndex].bSpeaking = bSpeaking;
		}
		else
		{
			//=============================================================================
			// HPE_BEGIN:
			// [Forrest] Don't use UTIL_PlayerByIndex here.  It may be null for some players when
			// a match starts because the server only passes full player info as it affects
			// the client.
			//=============================================================================
			// if they are talking and not in the list, add them to the end
			if( bSpeaking )
			{
				ActiveSpeaker activeSpeaker;
				activeSpeaker.playerId = iPlayerIndex;
				activeSpeaker.bSpeaking = true;
				activeSpeaker.fAlpha = 0.0f;
				activeSpeaker.pAvatar = NULL;

				//=============================================================================
				// HPE_BEGIN:
				// [pfreese] If a player is now talking set up their avatar
				//=============================================================================

				activeSpeaker.pAvatar = new CAvatarImage();
#ifdef CSTRIKE_DLL
				// [jpaquin] this allows counter strike to display default avatars for bots.  It can't be a virtual function on
				// C_BasePlayer because there would be no way to get a game specific default image if the player is null.
				extern vgui::IImage* GetDefaultAvatarImage( C_BasePlayer *pPlayer );
				activeSpeaker.pAvatar->SetDefaultImage( GetDefaultAvatarImage( UTIL_PlayerByIndex( activeSpeaker.playerId ) ) );
#endif
				activeSpeaker.pAvatar->SetDrawFriend(show_friend);
				player_info_t pi;
				if ( engine->GetPlayerInfo( iPlayerIndex, &pi ) )
				{
					if ( steamapicontext != NULL && steamapicontext->SteamUtils() != NULL )
					{
						CSteamID steamIDForPlayer( pi.friendsID, 1, steamapicontext->SteamUtils()->GetConnectedUniverse(), k_EAccountTypeIndividual );
						activeSpeaker.pAvatar->SetAvatarSteamID(steamIDForPlayer, k_EAvatarSize32x32);
						activeSpeaker.pAvatar->SetSize( 32, 32 );
						activeSpeaker.pAvatar->SetAvatarSize( 32, 32 );
						activeSpeaker.pAvatar->SetDrawFriend( false );
					}
				}

				//=============================================================================
				// HPE_END
				//=============================================================================

				m_SpeakingList.AddToTail(activeSpeaker);
			}
			//=============================================================================
			// HPE_END
			//=============================================================================
		}
	}

	float fTime = gpGlobals->frametime;

	for ( int i = m_SpeakingList.Head(); i != m_SpeakingList.InvalidIndex(); )
	{
		ActiveSpeaker& activeSpeaker = m_SpeakingList[i];

		if (activeSpeaker.bSpeaking)
		{
			if ( fade_in_time > 0.0f )
			{
				activeSpeaker.fAlpha += fTime / fade_in_time;
				if ( activeSpeaker.fAlpha > 1.0f )
					activeSpeaker.fAlpha = 1.0f;
			}
			else
			{
				activeSpeaker.fAlpha = 1.0f;
			}
		}
		else
		{
			if ( fade_out_time > 0.0f )
			{
				activeSpeaker.fAlpha -= fTime / fade_out_time;
			}
			else
			{
				activeSpeaker.fAlpha = 0.0f;
			}

			if ( activeSpeaker.fAlpha <= 0.0f )
			{
				// completely faded, remove them them from the list
				delete activeSpeaker.pAvatar;
				int iNext = m_SpeakingList.Next(i);
				m_SpeakingList.Remove(i);
				i = iNext;
				continue;
			}
		}
		i = m_SpeakingList.Next(i);
	}
}

bool CHudVoiceStatus::ShouldDraw()
{
	if ( IsInFreezeCam() == true )
		return false;

	return true;
}

void CHudVoiceStatus::Paint()
{
   	if( !m_pVoiceIcon )
		return;
	
	int x, y, w, h;
	GetBounds( x, y, w, h );

	// Heights to draw the current voice item at
	int ypos = h - item_tall;

	int length = m_SpeakingList.Count();

	int iFontHeight = 0;

	if( length > 0 )
	{
		surface()->DrawSetTextFont( m_NameFont );
		surface()->DrawSetTextColor( Color(255,255,255,255) );
		iFontHeight = surface()->GetFontTall( m_NameFont );
	}

	if ( !sv_alltalk )
		sv_alltalk = cvar->FindVar( "sv_alltalk" );

	//draw everyone in the list!
	FOR_EACH_LL(m_SpeakingList, i)
	{
		int playerId = m_SpeakingList[i].playerId;

		float oldAlphaMultiplier = surface()->DrawGetAlphaMultiplier();
		surface()->DrawSetAlphaMultiplier(oldAlphaMultiplier * m_SpeakingList[i].fAlpha);

		const char *pName = g_PR ? g_PR->GetPlayerName(playerId) : "unknown";
		wchar_t szconverted[ 64 ];
		g_pVGuiLocalize->ConvertANSIToUnicode( pName, szconverted, sizeof( szconverted ) );

		// Draw the voice icon
		if ( show_voice_icon )
		{
			m_pVoiceIcon->SetSize( voice_icon_wide, voice_icon_tall );
			m_pVoiceIcon->SetPos( voice_icon_xpos, ypos );
			m_pVoiceIcon->Paint();
		}

		// Draw the players icon
		if ( show_avatar && m_SpeakingList[i].pAvatar )
		{
			m_SpeakingList[i].pAvatar->SetPos( voice_icon_xpos + voice_icon_wide + item_spacing, ypos );
			m_SpeakingList[i].pAvatar->Paint();
		}

		// Draw the player's name
		surface()->DrawSetTextColor( Color( 255, 178, 0, 255 ) );

		float flIconRight = voice_icon_xpos + voice_icon_wide;
		float flItemWide = item_wide;
#ifdef _MSC_VER
		int iTextSpace = flItemWide - ( item_spacing + flIconRight + avatar_wide );
		int iTextX = ( item_spacing * 2 ) + flIconRight + avatar_wide;
		if ( show_avatar && m_SpeakingList[i].pAvatar )
		{
			iTextSpace = flItemWide - iTextX - avatar_wide;
			surface()->DrawSetTextPos( iTextX, ypos + ( item_tall / 2 ) - ( iFontHeight / 2 ) );
		}
		else
		{
			surface()->DrawSetTextPos( iTextX - ( avatar_wide + item_spacing ), ypos + ( item_tall / 2 ) - ( iFontHeight / 2 ) );
		}
#else
		int iTextX = flIconRight + ( item_spacing + item_spacing ) + avatar_wide;
		int iTextSpace;
		if ( show_avatar && m_SpeakingList[i].pAvatar )
		{
			iTextSpace = flItemWide - iTextX - avatar_wide;
			surface()->DrawSetTextPos( iTextX, ypos + ( item_tall / 2 ) - ( iFontHeight / 2 ) );
		}
		else
		{
			iTextSpace = flItemWide - ( avatar_wide + item_spacing ) - flIconRight;
			surface()->DrawSetTextPos( iTextX - ( avatar_wide + item_spacing ), ypos + ( item_tall / 2 ) - ( iFontHeight / 2 ) );
		}
#endif

		// write as much of the name as will fit, truncate the rest and add ellipses
		int iNameLength = wcslen(szconverted);
		const wchar_t *pszconverted = szconverted;
		int iTextWidthCounter = 0;
		for( int j=0;j<iNameLength;j++ )
		{
			iTextWidthCounter += surface()->GetCharacterWidth( m_NameFont, pszconverted[j] );

			if( iTextWidthCounter > iTextSpace )
			{	
				if( j > 3 )
				{
					szconverted[j-2] = '.';
					szconverted[j-1] = '.';
					szconverted[j] = '\0';
				}
				break;
			}
		}

		surface()->DrawPrintText( szconverted, wcslen(szconverted) );
			
		ypos -= ( item_tall + item_spacing );

		surface()->DrawSetAlphaMultiplier(oldAlphaMultiplier);
	}
}

int CHudVoiceStatus::FindActiveSpeaker( int playerId )
{
	FOR_EACH_LL(m_SpeakingList, i)
	{
		if (m_SpeakingList[i].playerId == playerId)
			return i;
	}
	return m_SpeakingList.InvalidIndex();
}

void CHudVoiceStatus::ClearActiveList()
{
	FOR_EACH_LL(m_SpeakingList, i)
	{
		delete m_SpeakingList[i].pAvatar;
	}

	m_SpeakingList.RemoveAll();
}