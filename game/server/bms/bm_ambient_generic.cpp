//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's ambient_generic: sounds pause with the game unless
//			the "don't pause" spawn flag is set.
//
//=============================================================================//

#include "cbase.h"
#include "ambient_generic.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SF_AMBIENT_SOUND_DONT_PAUSE		64

class CBMS_AmbientGeneric : public CAmbientGeneric
{
public:
	DECLARE_CLASS( CBMS_AmbientGeneric, CAmbientGeneric );

	virtual void SendSound( SoundFlags_t flags )
	{
		const char *pszSound = STRING( m_iszSound );

		int nFlags;
		if ( !HasSpawnFlags( SF_AMBIENT_SOUND_DONT_PAUSE ) )
			nFlags = flags | SND_SHOULDPAUSE;
		else
			nFlags = flags & ~SND_SHOULDPAUSE;

		CBaseEntity *pSoundSource = m_hSoundSource;
		if ( pSoundSource )
		{
			if ( flags == SND_STOP )
			{
				UTIL_EmitAmbientSound( pSoundSource->GetSoundSourceIndex(), pSoundSource->GetAbsOrigin(), pszSound,
					0, SNDLVL_NONE, flags, 0 );
			}
			else
			{
				UTIL_EmitAmbientSound( pSoundSource->GetSoundSourceIndex(), pSoundSource->GetAbsOrigin(), pszSound,
					( m_dpv.vol * 0.01 ), m_iSoundLevel, nFlags, m_dpv.pitch );
			}
		}
		else
		{
			if ( ( flags == SND_STOP ) &&
				( m_nSoundSourceEntIndex != -1 ) )
			{
				UTIL_EmitAmbientSound( m_nSoundSourceEntIndex, GetAbsOrigin(), pszSound,
					0, SNDLVL_NONE, flags, 0 );
			}
		}
	}
};

LINK_ENTITY_TO_CLASS( ambient_generic, CBMS_AmbientGeneric );
