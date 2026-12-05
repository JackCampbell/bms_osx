//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//===========================================================================//

#include "audio_pch.h"
#include <AudioToolbox/AudioQueue.h>
#include <AudioToolbox/AudioFile.h>
#include <AudioToolbox/AudioFormat.h>
#include <stdio.h>
#include <stdlib.h>
#include <mach/mach_time.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern bool snd_firsttime;
extern bool MIX_ScaleChannelVolume( paintbuffer_t *ppaint, channel_t *pChannel, int volume[CCHANVOLUMES], int mixchans );
extern void S_SpatializeChannel( int volume[6], int master_vol, const Vector *psourceDir, float gain, float mono );

#define NUM_BUFFERS_SOURCES		128
#define	BUFF_MASK				(NUM_BUFFERS_SOURCES - 1 )
#define	BUFFER_SIZE			0x0400

// Test-only mix dump. Off unless BMS_AUDIO_CAPTURE is set. BMS_AUDIO_MUTE=1
// zeros the AudioQueue gain so the mix still runs but nothing hits the speakers.
// The capture keeps the mix in memory and writes the file when the device closes: writing it from PaintEnd
// stalled the main thread's sound update on a busy disk (lane bms-r13-soundhitch).

// Lane bms-r13-soundhitch: the queue holds only 16 buffers (93 ms) ahead of the device. A main-thread frame longer
// than that lets it run dry. PaintEnd used to answer that with AudioQueueStop( immediate ) and AudioQueueStart on
// the main thread: synchronous calls into the audio server that wait for the device's IO cycle and, when the game
// is the device's only client, for the output to stop and start again. Those calls took hundreds of ms, the frame
// that made them starved the queue again, and explosions (long frames) turned into chains of second-long hitches.
// A dry output queue keeps running and plays the next buffers as they arrive, so the queue is now only started
// when it isn't running (first start, unpause, or a stop by the system). Left alone, though, its timeline keeps
// going while it is dry and it then catches up by discarding about as much of the following audio as the gap
// lasted (the start of the explosion that caused the long frame). So the first buffer after a dry spell is
// scheduled by host time, 5 ms ahead, and the buffers after it follow on: nothing is dropped, and nothing waits
// for the audio server. snd_aq_restart_on_starve 1 restores the old behaviour for comparison.
static ConVar snd_aq_restart_on_starve( "snd_aq_restart_on_starve", "0", 0,
	"Mac AudioQueue: 1 = stop and restart the queue when it ran dry (the old behaviour; blocks the main thread)" );
static ConVar snd_hitch_ms( "snd_hitch_ms", "20", 0,
	"Mac AudioQueue: log a sound update (listener update to the end of PaintEnd) longer than this (ms), and every "
	"update that found the queue run dry; 0 = off" );

// Where one sound update's time went (UpdateListener -> PaintBegin -> PaintEnd), for the [sound] hitch line.
static double s_flListenerTime, s_flPaintBeginTime, s_flSpatialMs, s_flMixMs;
static int s_nStarved, s_nRestarts, s_nStarts;
static double s_flFirstStartTime;
static double s_flMaxStopMs, s_flMaxStartMs;
static void CaptureWriteU16( FILE *f, uint16 v )
{
	fwrite( &v, 1, 2, f );
}

static void CaptureWriteU32( FILE *f, uint32 v )
{
	fwrite( &v, 1, 4, f );
}

static void CaptureWriteWavHeader( FILE *f, uint32 dataBytes )
{
	uint32 riffSize = 36 + dataBytes;
	uint32 fmtSize = 16;
	uint16 format = 1;
	uint16 channels = 2;
	uint32 sampleRate = SOUND_DMA_SPEED;
	uint32 byteRate = sampleRate * 4;
	uint16 blockAlign = 4;
	uint16 bits = 16;
	fwrite( "RIFF", 1, 4, f );
	CaptureWriteU32( f, riffSize );
	fwrite( "WAVEfmt ", 1, 8, f );
	CaptureWriteU32( f, fmtSize );
	CaptureWriteU16( f, format );
	CaptureWriteU16( f, channels );
	CaptureWriteU32( f, sampleRate );
	CaptureWriteU32( f, byteRate );
	CaptureWriteU16( f, blockAlign );
	CaptureWriteU16( f, bits );
	fwrite( "data", 1, 4, f );
	CaptureWriteU32( f, dataBytes );
}


//-----------------------------------------------------------------------------
//
// NOTE: This only allows 16-bit, stereo wave out
//
//-----------------------------------------------------------------------------
class CAudioDeviceAudioQueue : public CAudioDeviceBase
{
public:
	~CAudioDeviceAudioQueue( void ) { CloseCaptureFile(); }
	bool		IsActive( void );
	bool		Init( void );
	void		Shutdown( void );
	void		PaintEnd( void );
	int			GetOutputPosition( void );
	void		ChannelReset( int entnum, int channelIndex, float distanceMod );
	void		Pause( void );
	void		UnPause( void );
	float		MixDryVolume( void );
	bool		Should3DMix( void );
	void		StopAllSounds( void );

	int			PaintBegin( float mixAheadTime, int soundtime, int paintedtime );
	void		ClearBuffer( void );
	void		UpdateListener( const Vector& position, const Vector& forward, const Vector& right, const Vector& up );
	void		MixBegin( int sampleCount );
	void		MixUpsample( int sampleCount, int filtertype );
	void		Mix8Mono( channel_t *pChannel, char *pData, int outputOffset, int inputOffset, fixedint rateScaleFix, int outCount, int timecompress );
	void		Mix8Stereo( channel_t *pChannel, char *pData, int outputOffset, int inputOffset, fixedint rateScaleFix, int outCount, int timecompress );
	void		Mix16Mono( channel_t *pChannel, short *pData, int outputOffset, int inputOffset, fixedint rateScaleFix, int outCount, int timecompress );
	void		Mix16Stereo( channel_t *pChannel, short *pData, int outputOffset, int inputOffset, fixedint rateScaleFix, int outCount, int timecompress );

	void		TransferSamples( int end );
	void		SpatializeChannel( int volume[CCHANVOLUMES/2], int master_vol, const Vector& sourceDir, float gain, float mono);
	void		ApplyDSPEffects( int idsp, portable_samplepair_t *pbuffront, portable_samplepair_t *pbufrear, portable_samplepair_t *pbufcenter, int samplecount );

	const char *DeviceName( void )			{ return "AudioQueue"; }
	int			DeviceChannels( void )		{ return 2; }
	int			DeviceSampleBits( void )	{ return 16; }
	int			DeviceSampleBytes( void )	{ return 2; }
	int			DeviceDmaSpeed( void )		{ return SOUND_DMA_SPEED; }
	int			DeviceSampleCount( void )	{ return m_deviceSampleCount; }

	void BufferCompleted() { m_buffersCompleted++; }
	void SetRunning( bool bState ) { m_bRunning = bState; }
	
private:
	void	OpenWaveOut( void );
	void	CloseWaveOut( void );
	bool	ValidWaveOut( void ) const;
	bool	BIsPlaying();

	AudioStreamBasicDescription m_DataFormat;
	AudioQueueRef               m_Queue;
	AudioQueueBufferRef         m_Buffers[NUM_BUFFERS_SOURCES];
	
	int		m_SndBufSize;
	
	void *m_sndBuffers;
	
	CInterlockedInt	m_deviceSampleCount;

	int			m_buffersSent;
	int			m_buffersCompleted;
	int			m_pauseCount;
	bool		m_bSoundsShutdown;
	
	bool m_bFailed;
	bool m_bRunning;

	FILE		*m_pCaptureFile;
	unsigned int	m_nCaptureBytes;
	char		*m_pCaptureMem;
	unsigned int	m_nCaptureCap;
	void		CloseCaptureFile( void );
	void		CaptureAppend( const void *pData, unsigned int nBytes );
};

CAudioDeviceAudioQueue *wave = NULL;


static void AudioCallback(void *pContext, AudioQueueRef pQueue, AudioQueueBufferRef pBuffer)
{
	if ( wave )
		wave->BufferCompleted();
}


IAudioDevice *Audio_CreateMacAudioQueueDevice( void )
{
	wave = new CAudioDeviceAudioQueue;
	if ( wave->Init() )
		return wave;
	
	delete wave;
	wave = NULL;
	
	return NULL;
}


void OnSndSurroundCvarChanged2( IConVar *pVar, const char *pOldString, float flOldValue );
void OnSndSurroundLegacyChanged2( IConVar *pVar, const char *pOldString, float flOldValue );

//-----------------------------------------------------------------------------
// Init, shutdown
//-----------------------------------------------------------------------------
bool CAudioDeviceAudioQueue::Init( void )
{
	m_SndBufSize = 0;
	m_sndBuffers = NULL;
	m_pauseCount = 0;

	m_bSurround = false;
	m_bSurroundCenter = false;
	m_bHeadphone = false;
	m_buffersSent = 0;
	m_buffersCompleted = 0;
	m_pauseCount = 0;
	m_bSoundsShutdown = false;
	m_bFailed = false;
	m_bRunning = false;
	m_pCaptureFile = NULL;
	m_nCaptureBytes = 0;
	m_pCaptureMem = NULL;
	m_nCaptureCap = 0;

	m_Queue = NULL;
	
	static bool first = true;
	if ( first )
	{
		snd_surround.SetValue( 2 );
		snd_surround.InstallChangeCallback( &OnSndSurroundCvarChanged2 );
		snd_legacy_surround.InstallChangeCallback( &OnSndSurroundLegacyChanged2 );
		first = false;
	}
	
	OpenWaveOut();

	if ( snd_firsttime )
	{
		DevMsg( "Wave sound initialized\n" );
	}
	return ValidWaveOut() && !m_bFailed;
}

void CAudioDeviceAudioQueue::Shutdown( void )
{
	CloseWaveOut();
}


//-----------------------------------------------------------------------------
// WAV out device
//-----------------------------------------------------------------------------
inline bool CAudioDeviceAudioQueue::ValidWaveOut( void ) const 
{ 
	return m_sndBuffers != 0 && m_Queue; 
}


//-----------------------------------------------------------------------------
// called by the mac audioqueue code when we run out of playback buffers
//-----------------------------------------------------------------------------
void AudioQueueIsRunningCallback( void* inClientData, AudioQueueRef inAQ, AudioQueuePropertyID inID)
{
    CAudioDeviceAudioQueue* audioqueue = (CAudioDeviceAudioQueue*)inClientData;
	
	UInt32 running = 0;
	UInt32 size = sizeof( running );
	OSStatus err = AudioQueueGetProperty(inAQ, kAudioQueueProperty_IsRunning, &running, &size);
	audioqueue->SetRunning( running != 0 );
	//DevWarning( "AudioQueueStart %d\n", running );
}




void CAudioDeviceAudioQueue::CloseCaptureFile( void )
{
	if ( !m_pCaptureFile )
		return;
	fseek( m_pCaptureFile, 0, SEEK_SET );
	CaptureWriteWavHeader( m_pCaptureFile, m_nCaptureBytes );
	if ( m_nCaptureBytes )
		fwrite( m_pCaptureMem, 1, m_nCaptureBytes, m_pCaptureFile );
	fclose( m_pCaptureFile );
	m_pCaptureFile = NULL;
	free( m_pCaptureMem );
	m_pCaptureMem = NULL;
	m_nCaptureCap = 0;
}

void CAudioDeviceAudioQueue::CaptureAppend( const void *pData, unsigned int nBytes )
{
	if ( m_nCaptureBytes + nBytes > m_nCaptureCap )
	{
		const unsigned int nMax = 1024u * 1024u * 1024u;	// about 100 minutes of 44.1 kHz stereo
		if ( m_nCaptureBytes + nBytes > nMax )
			return;
		unsigned int nCap = m_nCaptureCap ? m_nCaptureCap * 2 : 16u * 1024u * 1024u;
		if ( nCap > nMax )
			nCap = nMax;
		char *pMem = (char *)realloc( m_pCaptureMem, nCap );
		if ( !pMem )
			return;
		m_pCaptureMem = pMem;
		m_nCaptureCap = nCap;
	}
	memcpy( m_pCaptureMem + m_nCaptureBytes, pData, nBytes );
	m_nCaptureBytes += nBytes;
}

//-----------------------------------------------------------------------------
// Opens the windows wave out device
//-----------------------------------------------------------------------------
void CAudioDeviceAudioQueue::OpenWaveOut( void )
{
	if ( m_Queue ) 
		return;
		
	m_buffersSent = 0;
	m_buffersCompleted = 0;
		
    m_DataFormat.mSampleRate       = 44100;
    m_DataFormat.mFormatID         = kAudioFormatLinearPCM;
    m_DataFormat.mFormatFlags      = kAudioFormatFlagIsSignedInteger|kAudioFormatFlagIsPacked;
    m_DataFormat.mBytesPerPacket   = 4; // 16-bit samples * 2 channels
    m_DataFormat.mFramesPerPacket  = 1;
    m_DataFormat.mBytesPerFrame    = 4; // 16-bit samples * 2 channels
    m_DataFormat.mChannelsPerFrame = 2;
    m_DataFormat.mBitsPerChannel   = 16;
    m_DataFormat.mReserved         = 0;
	
    // Create the audio queue that will be used to manage the array of audio
    // buffers used to queue samples.
    OSStatus err = AudioQueueNewOutput(&m_DataFormat, AudioCallback, this, NULL, NULL, 0, &m_Queue);	
	if ( err != noErr) 
	{
		DevMsg( "Failed to create AudioQueue output %d\n", (int)err );
		m_bFailed = true;
		return;
	}

	const char *capturePath = getenv( "BMS_AUDIO_CAPTURE" );
	const char *muteEnv = getenv( "BMS_AUDIO_MUTE" );
	bool bMute = ( muteEnv && muteEnv[0] && muteEnv[0] != '0' ) || ( capturePath && capturePath[0] );
	AudioQueueSetParameter( m_Queue, kAudioQueueParam_Volume, bMute ? 0.0 : 1.0 );
	if ( capturePath && capturePath[0] )
	{
		m_pCaptureFile = fopen( capturePath, "wb" );
		if ( m_pCaptureFile )
		{
			CaptureWriteWavHeader( m_pCaptureFile, 0 );
			m_nCaptureBytes = 0;
			Msg( "AudioQueue mix capture: %s (output muted)\n", capturePath );
		}
		else
		{
			Warning( "AudioQueue mix capture failed to open %s\n", capturePath );
		}
	}
	else if ( bMute )
	{
		Msg( "AudioQueue output muted (BMS_AUDIO_MUTE)\n" );
	}
		
    for ( int i = 0; i < NUM_BUFFERS_SOURCES; ++i) 
	{
        err = AudioQueueAllocateBuffer( m_Queue, BUFFER_SIZE,&(m_Buffers[i]));
		if ( err != noErr) 
		{
			DevMsg( "Failed to AudioQueueAllocateBuffer output %d (%i)\n",(int)err,i );
			m_bFailed = true;
		}
		
        m_Buffers[i]->mAudioDataByteSize = BUFFER_SIZE;        
        Q_memset( m_Buffers[i]->mAudioData, 0, BUFFER_SIZE );
    }
	
    err = AudioQueuePrime( m_Queue, 0, NULL);
	if ( err != noErr) 
	{
		DevMsg( "Failed to create AudioQueue output %d\n", (int)err );
		m_bFailed = true;
		return;
	}

	if ( !bMute )
		AudioQueueSetParameter( m_Queue, kAudioQueueParam_Volume, 1.0);
	
	err = AudioQueueAddPropertyListener( m_Queue, kAudioQueueProperty_IsRunning, AudioQueueIsRunningCallback, this );
	if ( err != noErr) 
	{
		DevMsg( "Failed to create AudioQueue output %d\n", (int)err );
		m_bFailed = true;
		return;
	}
	
	m_SndBufSize = NUM_BUFFERS_SOURCES*BUFFER_SIZE;
	m_deviceSampleCount = m_SndBufSize / DeviceSampleBytes();
	
	if ( !m_sndBuffers )
	{
		m_sndBuffers = malloc( m_SndBufSize );
		memset( m_sndBuffers, 0x0, m_SndBufSize );
	}
}


//-----------------------------------------------------------------------------
// Closes the windows wave out device
//-----------------------------------------------------------------------------
void CAudioDeviceAudioQueue::CloseWaveOut( void ) 
{ 
	if ( ValidWaveOut() )
	{
		if ( s_nStarved || s_nRestarts )
		{
			// Played no faster than real time (pauses and dry spells make it slower): no audio was discarded.
			const double flSecs = s_flFirstStartTime > 0.0 ? Plat_FloatTime() - s_flFirstStartTime : 0.0;
			Msg( "[sound] AudioQueue ran dry %d times; restarted %d times (longest stop %.1f ms, start %.1f ms); started %d times; "
				"%d buffers played in %.1f s (%.1f s of audio)\n",
				s_nStarved, s_nRestarts, s_flMaxStopMs, s_flMaxStartMs, s_nStarts, m_buffersCompleted, flSecs,
				m_buffersCompleted * (double)BUFFER_SIZE / ( 4.0 * SOUND_DMA_SPEED ) );
		}
		AudioQueueStop(m_Queue, true);
		m_bRunning = false;
		
		AudioQueueRemovePropertyListener( m_Queue, kAudioQueueProperty_IsRunning, AudioQueueIsRunningCallback, this );
		
		for ( int i = 0; i < NUM_BUFFERS_SOURCES; i++ )
			AudioQueueFreeBuffer( m_Queue, m_Buffers[i]);

		AudioQueueDispose( m_Queue, true);
		
		m_Queue = NULL;
	}

	CloseCaptureFile();
	
	if ( m_sndBuffers )
	{
		free( m_sndBuffers );
		m_sndBuffers = NULL;
	}
}



//-----------------------------------------------------------------------------
// Mixing setup
//-----------------------------------------------------------------------------
int CAudioDeviceAudioQueue::PaintBegin( float mixAheadTime, int soundtime, int paintedtime )
{
	//  soundtime - total samples that have been played out to hardware at dmaspeed
	//  paintedtime - total samples that have been mixed at speed
	//  endtime - target for samples in mixahead buffer at speed

	unsigned int endtime = soundtime + mixAheadTime * DeviceDmaSpeed();
	
	int samps = DeviceSampleCount() >> (DeviceChannels()-1);

	if ((int)(endtime - soundtime) > samps)
		endtime = soundtime + samps;

	if ((endtime - paintedtime) & 0x3)
	{
		// The difference between endtime and painted time should align on 
		// boundaries of 4 samples.  This is important when upsampling from 11khz -> 44khz.
		endtime -= (endtime - paintedtime) & 0x3;
	}

	// S_Update_Guts mixes between here and PaintEnd; S_Update spatialized the channels since UpdateListener.
	s_flPaintBeginTime = Plat_FloatTime();
	s_flSpatialMs = s_flListenerTime > 0.0 ? ( s_flPaintBeginTime - s_flListenerTime ) * 1000.0 : 0.0;

	return endtime;
}


//-----------------------------------------------------------------------------
// Actually performs the mixing
//-----------------------------------------------------------------------------
void CAudioDeviceAudioQueue::PaintEnd( void )
{
	int	cblocks = 4 << 1; 
	const double flStart = Plat_FloatTime();
	const double flMixMs = s_flPaintBeginTime > 0.0 ? ( flStart - s_flPaintBeginTime ) * 1000.0 : 0.0;
	const int nInFlight = m_buffersSent - m_buffersCompleted;
	double flStopMs = 0.0, flStartMs = 0.0;
	bool bStarved = false, bRestarted = false;

	if ( m_bRunning && m_buffersSent == m_buffersCompleted )
	{
		// We are running the audio queue but have become starved of buffers.
		bStarved = true;
		s_nStarved++;
		if ( snd_aq_restart_on_starve.GetBool() )
		{
			// Stop the audio queue so we force a restart of it.
			AudioQueueStop( m_Queue, true );
			m_bRunning = false;
			bRestarted = true;
			s_nRestarts++;
			flStopMs = ( Plat_FloatTime() - flStart ) * 1000.0;
		}
		// Otherwise keep it running: the buffers queued below play as soon as they arrive.
	}

	//
	// submit a few new sound blocks
	//
	// 44K sound support
	const double flEnqueueStart = Plat_FloatTime();
	int nEnqueued = 0;
	while (((m_buffersSent - m_buffersCompleted) >> SAMPLE_16BIT_SHIFT) < cblocks)
	{	
		int iBuf = m_buffersSent&BUFF_MASK; 
		
		m_Buffers[iBuf]->mAudioDataByteSize = BUFFER_SIZE;
		Q_memcpy( m_Buffers[iBuf]->mAudioData, (char *)m_sndBuffers + iBuf*BUFFER_SIZE, BUFFER_SIZE);

		if ( m_pCaptureFile )
		{
			CaptureAppend( m_Buffers[iBuf]->mAudioData, BUFFER_SIZE );
		}
		
		// Queue the buffer for playback.
		OSStatus err;
		if ( bStarved && !bRestarted && nEnqueued == 0 )
		{
			// The queue ran dry: restart its timeline at now + 5 ms instead of letting it catch up (see the top).
			static mach_timebase_info_data_t s_timebase;
			if ( !s_timebase.denom )
				mach_timebase_info( &s_timebase );
			AudioTimeStamp startAt;
			memset( &startAt, 0, sizeof( startAt ) );
			startAt.mFlags = kAudioTimeStampHostTimeValid;
			startAt.mHostTime = mach_absolute_time() + (uint64)( 5000000.0 * s_timebase.denom / s_timebase.numer );
			err = AudioQueueEnqueueBufferWithParameters( m_Queue, m_Buffers[iBuf], 0, NULL, 0, 0, 0, NULL, &startAt, NULL );
		}
		else
		{
			err = AudioQueueEnqueueBuffer( m_Queue, m_Buffers[iBuf], 0, NULL);
		}
		if ( err != noErr) 
		{
			DevMsg( "Failed to AudioQueueEnqueueBuffer output %d\n", (int)err );
		}
		
		m_buffersSent++;
		nEnqueued++;
	}
	const double flEnqueueMs = ( Plat_FloatTime() - flEnqueueStart ) * 1000.0;

	
	if ( !m_bRunning )
	{
		DevMsg( "Restarting sound playback\n" );
		m_bRunning = true;
		const double flStartStart = Plat_FloatTime();
		AudioQueueStart( m_Queue, NULL);
		flStartMs = ( Plat_FloatTime() - flStartStart ) * 1000.0;
		if ( s_flFirstStartTime == 0.0 )
			s_flFirstStartTime = flStartStart;
		s_nStarts++;
	}

	if ( flStopMs > s_flMaxStopMs )
		s_flMaxStopMs = flStopMs;
	if ( flStartMs > s_flMaxStartMs )
		s_flMaxStartMs = flStartMs;
	const double flEnd = Plat_FloatTime();
	const double flFrom = s_flListenerTime > 0.0 ? s_flListenerTime : ( s_flPaintBeginTime > 0.0 ? s_flPaintBeginTime : flStart );
	const double flTotalMs = ( flEnd - flFrom ) * 1000.0;
	if ( snd_hitch_ms.GetFloat() > 0.0f && ( flTotalMs > snd_hitch_ms.GetFloat() || bStarved ) )
	{
		Msg( "[sound] hitch %.1f ms (listener update to the end of PaintEnd): spatialize %.1f, mix %.1f, device %.1f "
			"(stop %.1f, %d buffers queued %.1f, start %.1f); %d buffers were in flight%s%s\n",
			flTotalMs, s_flListenerTime > 0.0 ? s_flSpatialMs : 0.0, flMixMs, ( flEnd - flStart ) * 1000.0,
			flStopMs, nEnqueued, flEnqueueMs, flStartMs, nInFlight, bStarved ? ", the queue had run dry" : "",
			bRestarted ? " (stopped and restarted)" : "" );
	}
	s_flListenerTime = s_flPaintBeginTime = 0.0;
}

int CAudioDeviceAudioQueue::GetOutputPosition( void )
{
	int s = m_buffersSent * BUFFER_SIZE;

	s >>= SAMPLE_16BIT_SHIFT;

	s &= (DeviceSampleCount()-1);

	return s / DeviceChannels();
}


//-----------------------------------------------------------------------------
// Pausing
//-----------------------------------------------------------------------------
void CAudioDeviceAudioQueue::Pause( void )
{
	m_pauseCount++;
	if (m_pauseCount == 1)
	{
		if ( ValidWaveOut() )
		{
			AudioQueuePause( m_Queue );
		}
	}
}


void CAudioDeviceAudioQueue::UnPause( void )
{
	if ( m_pauseCount > 0 )
	{
		m_pauseCount--;
	}
	
	if ( m_pauseCount == 0 && ValidWaveOut() )
	{ 
		m_bRunning = true;
		AudioQueueStart( m_Queue, NULL );
	}
}

bool CAudioDeviceAudioQueue::IsActive( void )
{
	return ( m_pauseCount == 0 );
}

float CAudioDeviceAudioQueue::MixDryVolume( void )
{
	return 0;
}


bool CAudioDeviceAudioQueue::Should3DMix( void )
{
	return false;
}


void CAudioDeviceAudioQueue::ClearBuffer( void )
{
	if ( !m_sndBuffers )
		return;

	Q_memset( m_sndBuffers, 0x0, DeviceSampleCount() * DeviceSampleBytes() );
}

void CAudioDeviceAudioQueue::UpdateListener( const Vector& position, const Vector& forward, const Vector& right, const Vector& up )
{
	// S_Update calls this with the sound mutex held, before it spatializes the channels.
	s_flListenerTime = Plat_FloatTime();
}


bool CAudioDeviceAudioQueue::BIsPlaying()
{
	UInt32 isRunning;  
	UInt32 propSize = sizeof(isRunning);  
  
    OSStatus result = AudioQueueGetProperty( m_Queue, kAudioQueueProperty_IsRunning, &isRunning, &propSize);  
	return isRunning != 0;
}


void CAudioDeviceAudioQueue::MixBegin( int sampleCount )
{
	MIX_ClearAllPaintBuffers( sampleCount, false );
}


void CAudioDeviceAudioQueue::MixUpsample( int sampleCount, int filtertype )
{
	paintbuffer_t *ppaint = MIX_GetCurrentPaintbufferPtr();
	int ifilter = ppaint->ifilter;
	
	Assert (ifilter < CPAINTFILTERS);

	S_MixBufferUpsample2x( sampleCount, ppaint->pbuf, &(ppaint->fltmem[ifilter][0]), CPAINTFILTERMEM, filtertype );

	ppaint->ifilter++;
}

void CAudioDeviceAudioQueue::Mix8Mono( channel_t *pChannel, char *pData, int outputOffset, int inputOffset, fixedint rateScaleFix, int outCount, int timecompress )
{
	int volume[CCHANVOLUMES];
	paintbuffer_t *ppaint = MIX_GetCurrentPaintbufferPtr();

	if (!MIX_ScaleChannelVolume( ppaint, pChannel, volume, 1))
		return;

	Mix8MonoWavtype( pChannel, ppaint->pbuf + outputOffset, volume, (byte *)pData, inputOffset, rateScaleFix, outCount );
}


void CAudioDeviceAudioQueue::Mix8Stereo( channel_t *pChannel, char *pData, int outputOffset, int inputOffset, fixedint rateScaleFix, int outCount, int timecompress )
{
	int volume[CCHANVOLUMES];
	paintbuffer_t *ppaint = MIX_GetCurrentPaintbufferPtr();

	if (!MIX_ScaleChannelVolume( ppaint, pChannel, volume, 2 ))
		return;

	Mix8StereoWavtype( pChannel, ppaint->pbuf + outputOffset, volume, (byte *)pData, inputOffset, rateScaleFix, outCount );
}


void CAudioDeviceAudioQueue::Mix16Mono( channel_t *pChannel, short *pData, int outputOffset, int inputOffset, fixedint rateScaleFix, int outCount, int timecompress )
{
	int volume[CCHANVOLUMES];
	paintbuffer_t *ppaint = MIX_GetCurrentPaintbufferPtr();

	if (!MIX_ScaleChannelVolume( ppaint, pChannel, volume, 1 ))
		return;

	Mix16MonoWavtype( pChannel, ppaint->pbuf + outputOffset, volume, pData, inputOffset, rateScaleFix, outCount );
}


void CAudioDeviceAudioQueue::Mix16Stereo( channel_t *pChannel, short *pData, int outputOffset, int inputOffset, fixedint rateScaleFix, int outCount, int timecompress )
{
	int volume[CCHANVOLUMES];
	paintbuffer_t *ppaint = MIX_GetCurrentPaintbufferPtr();

	if (!MIX_ScaleChannelVolume( ppaint, pChannel, volume, 2 ))
		return;

	Mix16StereoWavtype( pChannel, ppaint->pbuf + outputOffset, volume, pData, inputOffset, rateScaleFix, outCount );
}


void CAudioDeviceAudioQueue::ChannelReset( int entnum, int channelIndex, float distanceMod )
{
}


void CAudioDeviceAudioQueue::TransferSamples( int end )
{
	int		lpaintedtime = g_paintedtime;
	int		endtime = end;
	
	// resumes playback...

	if ( m_sndBuffers )
	{
		S_TransferStereo16( m_sndBuffers, PAINTBUFFER, lpaintedtime, endtime );
	}
}

void CAudioDeviceAudioQueue::SpatializeChannel( int volume[CCHANVOLUMES/2], int master_vol, const Vector& sourceDir, float gain, float mono )
{
	VPROF("CAudioDeviceAudioQueue::SpatializeChannel");
	S_SpatializeChannel( volume, master_vol, &sourceDir, gain, mono );
}

void CAudioDeviceAudioQueue::StopAllSounds( void )
{
	m_bSoundsShutdown = true;
	m_bRunning = false;
	AudioQueueStop(m_Queue, true);
}



void CAudioDeviceAudioQueue::ApplyDSPEffects( int idsp, portable_samplepair_t *pbuffront, portable_samplepair_t *pbufrear, portable_samplepair_t *pbufcenter, int samplecount )
{
	//SX_RoomFX( endtime, filter, timefx );
	DSP_Process( idsp, pbuffront, pbufrear, pbufcenter, samplecount );
}


static uint32 GetOSXSpeakerConfig()
{
	return 2;
}

static uint32 GetSpeakerConfigForSurroundMode( int surroundMode, const char **pConfigDesc )
{
	uint32 newSpeakerConfig = 2;
	*pConfigDesc = "stereo speaker";
	return newSpeakerConfig;
}



void OnSndSurroundCvarChanged2( IConVar *pVar, const char *pOldString, float flOldValue )
{
	// if the old value is -1, we're setting this from the detect routine for the first time
	// no need to reset the device
	if ( flOldValue == -1 )
		return;
	
	// get the user's previous speaker config
	uint32 speaker_config = GetOSXSpeakerConfig();
	
	// get the new config
	uint32 newSpeakerConfig = 0;
	const char *speakerConfigDesc = "";
	
	ConVarRef var( pVar );
	newSpeakerConfig = GetSpeakerConfigForSurroundMode( var.GetInt(), &speakerConfigDesc );
	// make sure the config has changed
	if (newSpeakerConfig == speaker_config)
		return;
	
	// set new configuration
	//SetWindowsSpeakerConfig(newSpeakerConfig);
	
	Msg("Speaker configuration has been changed to %s.\n", speakerConfigDesc);
	
	// restart sound system so it takes effect
	//g_pSoundServices->RestartSoundSystem();
}

void OnSndSurroundLegacyChanged2( IConVar *pVar, const char *pOldString, float flOldValue )
{
}


