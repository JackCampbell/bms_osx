//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $Workfile:     $
// $Date:         $
// $NoKeywords: $
//===========================================================================//

#ifdef BMS_WIN32
// VC12 uses the first declarations in this header to order the audio globals.
// Keep the mixer clock after the spatial and ducking state.
extern bool g_ssp_init;
extern struct das_node_t *g_pdas_last_node;
extern bool g_bdas_room_init;
extern bool g_bdas_init_nodes;
extern bool g_bdas_create_new_node;
extern int g_debug_mxr_displaycount;
extern double g_mxr_ducktime;
extern int g_paintedtime;
extern bool snd_initialized;
#endif

#include "platform.h"

#if !defined( _X360 ) && defined( WIN32 )
#define WIN32_LEAN_AND_MEAN
#pragma warning(push, 1)
#pragma warning(disable: 4005)
#include <windows.h>
#include <mmsystem.h>
#pragma warning(pop)
#include <mmreg.h>
#endif

#include "basetypes.h"
#include "commonmacros.h"
#include "mathlib/mathlib.h"
#include "tier0/dbg.h"
#include "tier0/vprof.h"
#include "tier0/icommandline.h"
#include "tier1/strtools.h"

#include "tier2/riff.h"
#include "sound.h"
#include "Color.h"
#include "convar.h"
#include "soundservice.h"
#include "voice_sound_engine_interface.h"
#include "soundflags.h"
#include "filesystem.h"
#include "../filesystem_engine.h"

#include "snd_device.h"
#ifdef BMS_WIN32
extern float DSP_ROOM_MIX;
extern float DSP_NOROOM_MIX;
extern int g_isoundmixer;
#endif
#include "sound_private.h"
#include "snd_mix_buf.h"
#include "snd_env_fx.h"
#ifdef BMS_WIN32
extern int g_soundtime;
extern float g_ReplaySoundTimeFracAccumulator;
extern float g_ClockSyncArray[];
extern int g_SoundClockPaintTime[];
extern bool s_bOnLoadScreen;
extern class CActiveChannels g_ActiveChannels;
extern int total_channels;
#include "snd_audio_source.h"
#endif
#include "snd_channels.h"
#ifndef BMS_WIN32
#include "snd_audio_source.h"
#endif
#include "snd_convars.h"
#include "snd_dev_common.h"
#include "snd_dev_direct.h"
#include "snd_dev_wave.h"
#include "snd_dev_xaudio.h"
#include "snd_sfx.h"
#include "snd_audio_source.h"
#include "snd_wave_source.h"
#include "snd_wave_temp.h"
#include "snd_wave_data.h"
#include "snd_wave_mixer_private.h"
#include "snd_wave_mixer_adpcm.h"
#include "snd_io.h"

#include "snd_wave_mixer_xma.h"
#if defined( _X360 )
#include "xbox/xbox_win32stubs.h"
#include <xhv2.h>
#elif POSIX
#include "audio/private/posix_stubs.h"
#endif
