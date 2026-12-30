// The Source audio-stream ABI uses MP3 names for the Vorbis decoder too.
#include "vaudio/ivaudio.h"
#include "tier1/interface.h"

#if defined( _MSC_VER ) && defined( _M_IX86 )
#define VORBIS_MSVC_X86
#endif
#include <algorithm>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <vorbis/codec.h>

#if defined( BMS_SCOUT_VORBIS ) && defined( __linux__ ) && defined( __i386__ )
#define VORBIS_SCOUT_I386
#endif

class CVorbisStream : public IAudioStream
{
public:
	CVorbisStream();
	~CVorbisStream() override;

	bool Init( IAudioStreamEvent *event );
	int Decode( void *buffer, unsigned int bufferSize ) override;
	int GetOutputBits() override;
	int GetOutputRate() override;
	int GetOutputChannels() override;
	unsigned int GetPosition() override;
	void SetPosition( unsigned int position ) override;

private:
	static const int ReadSize = 4096;
#ifdef PLATFORM_64BITS
	bool ReadMore( int offset );
#endif

	IAudioStreamEvent *m_event;
	ogg_sync_state m_sync;
	ogg_stream_state m_stream;
	ogg_page m_page;
	ogg_packet m_packet;
	vorbis_info m_info;
	vorbis_comment m_comment;
	vorbis_dsp_state m_dsp;
	vorbis_block m_block;
	int m_phase;
	bool m_pendingPCM;
	ogg_int64_t m_position;
};

CVorbisStream::CVorbisStream()
	: m_event( NULL ), m_phase( 0 ), m_pendingPCM( false ), m_position( 0 )
{
}

CVorbisStream::~CVorbisStream()
{
	if ( m_phase >= 3 )
	{
		vorbis_block_clear( &m_block );
		vorbis_dsp_clear( &m_dsp );
	}
	if ( m_phase >= 2 )
	{
		ogg_stream_clear( &m_stream );
		vorbis_comment_clear( &m_comment );
		vorbis_info_clear( &m_info );
	}
	if ( m_phase >= 1 )
		ogg_sync_clear( &m_sync );
}

// The retail ABI reports bits as eight times the channel count.
int CVorbisStream::GetOutputBits() { return m_info.channels * 8; }
int CVorbisStream::GetOutputRate() { return m_info.rate; }
int CVorbisStream::GetOutputChannels() { return m_info.channels; }
unsigned int CVorbisStream::GetPosition() { return m_position; }
void CVorbisStream::SetPosition( unsigned int position ) { m_position = position; }

#ifndef PLATFORM_64BITS

bool CVorbisStream::Init( IAudioStreamEvent *event )
{
	m_event = event;
	ogg_sync_init( &m_sync );
	m_phase = 1;

	char *buffer = ogg_sync_buffer( &m_sync, ReadSize );
	int bytes = m_event->StreamRequestData( buffer, ReadSize, 0 );
	if ( bytes == 0 )
		return false;
	ogg_sync_wrote( &m_sync, bytes );

	if ( ogg_sync_pageout( &m_sync, &m_page ) != 1 )
		return false;

	ogg_stream_init( &m_stream, ogg_page_serialno( &m_page ) );
	vorbis_info_init( &m_info );
	vorbis_comment_init( &m_comment );
	m_phase = 2;

	if ( ogg_stream_pagein( &m_stream, &m_page ) < 0 )
		return false;
	if ( ogg_stream_packetout( &m_stream, &m_packet ) != 1 )
		return false;
	if ( vorbis_synthesis_headerin( &m_info, &m_comment, &m_packet ) < 0 )
		return false;

	// The comment and codebook headers can span several pages.
	int headers = 0;
	while ( headers < 2 )
	{
		while ( headers < 2 )
		{
			int result = ogg_sync_pageout( &m_sync, &m_page );
			if ( result == 0 )
				break;
			if ( result == 1 )
			{
				ogg_stream_pagein( &m_stream, &m_page );
				while ( headers < 2 )
				{
					result = ogg_stream_packetout( &m_stream, &m_packet );
					if ( result == 0 )
						break;
					if ( result < 0 )
						return false;
					if ( vorbis_synthesis_headerin( &m_info, &m_comment, &m_packet ) < 0 )
						return false;
					++headers;
				}
			}
		}

		buffer = ogg_sync_buffer( &m_sync, ReadSize );
		bytes = m_event->StreamRequestData( buffer, ReadSize, -1 );
		if ( bytes == 0 && headers < 2 )
			return false;
		ogg_sync_wrote( &m_sync, bytes );
	}

	if ( vorbis_synthesis_init( &m_dsp, &m_info ) == 0 )
		vorbis_block_init( &m_dsp, &m_block );
	m_phase = 3;
	return true;
}

int CVorbisStream::Decode( void *buffer, unsigned int bufferSize )
{
	int16_t *output = static_cast<int16_t *>( buffer );
	float **pcm;
	int samples;
	const int blockFrames = ReadSize / m_info.channels;
	int frames = 0;
	unsigned int written = 0;
	const bool fromStart = m_position == 0;
	bool reachedPosition = false;

	bool eos = false;
	while ( !eos )
	{
		while ( !eos )
		{
			int result = 1;
			if ( !m_pendingPCM )
				result = ogg_sync_pageout( &m_sync, &m_page );
			if ( result == 0 )
				break;
			if ( result < 0 )
				continue;

			// After a seek m_position holds the requested granule. Skip pages until it comes up.
			ogg_int64_t pagePosition = ogg_page_granulepos( &m_page );
			if ( !fromStart )
			{
				if ( !reachedPosition )
				{
					if ( pagePosition != m_position )
						continue;
					reachedPosition = true;
				}
			}
			m_position = pagePosition;
			if ( !m_pendingPCM )
				ogg_stream_pagein( &m_stream, &m_page );

			while ( true )
			{
				int packet = 1;
				if ( !m_pendingPCM )
					packet = ogg_stream_packetout( &m_stream, &m_packet );
				if ( packet == 0 )
					break;
				if ( packet < 0 )
					continue;

				if ( !m_pendingPCM && vorbis_synthesis( &m_block, &m_packet ) == 0 )
					vorbis_synthesis_blockin( &m_dsp, &m_block );

				while ( ( samples = vorbis_synthesis_pcmout( &m_dsp, &pcm ) ) > 0 )
				{
					const int count = samples < blockFrames ? samples : blockFrames;
					for ( int frame = 0; frame < count; ++frame )
					{
						for ( int channel = 0; channel < m_info.channels; ++channel )
						{
							int value = floorf( pcm[channel][frame] * 32767.0f + 0.5f );
							if ( value > 32767 )
								value = 32767;
							else if ( value < -32768 )
								value = -32768;
							*output = value;
							++output;
						}
					}

					frames += count;
					written += 2 * m_info.channels * count;
					vorbis_synthesis_read( &m_dsp, count );

					// A full buffer returns a byte count, the end of the stream a frame count.
					if ( written + ReadSize > bufferSize )
					{
						m_pendingPCM = true;
						return written;
					}
				}
				m_pendingPCM = false;
			}

			if ( ogg_page_eos( &m_page ) )
				eos = true;
		}

		if ( !eos )
		{
			char *data = ogg_sync_buffer( &m_sync, ReadSize );
			int bytes = m_event->StreamRequestData( data, ReadSize, -1 );
			ogg_sync_wrote( &m_sync, bytes );
			if ( bytes == 0 )
				eos = true;
		}
	}
	return frames;
}

#else

bool CVorbisStream::ReadMore( int offset )
{
	char *buffer = ogg_sync_buffer( &m_sync, ReadSize );
	if ( !buffer )
		return false;
	int bytes = m_event->StreamRequestData( buffer, ReadSize, offset );
	return bytes > 0 && bytes <= ReadSize && ogg_sync_wrote( &m_sync, bytes ) == 0;
}

bool CVorbisStream::Init( IAudioStreamEvent *event )
{
	if ( !event )
		return false;
	m_event = event;
	ogg_sync_init( &m_sync );
	m_phase = 1;
	if ( !ReadMore( 0 ) || ogg_sync_pageout( &m_sync, &m_page ) != 1 )
		return false;

	if ( ogg_stream_init( &m_stream, ogg_page_serialno( &m_page ) ) != 0 )
		return false;
	vorbis_info_init( &m_info );
	vorbis_comment_init( &m_comment );
	m_phase = 2;

	if ( ogg_stream_pagein( &m_stream, &m_page ) < 0 ||
	     ogg_stream_packetout( &m_stream, &m_packet ) != 1 ||
	     vorbis_synthesis_headerin( &m_info, &m_comment, &m_packet ) < 0 )
		return false;

	int headers = 1;
	while ( headers < 3 )
	{
		int page = ogg_sync_pageout( &m_sync, &m_page );
		if ( page == 0 && !ReadMore( -1 ) )
			return false;
		if ( page != 1 )
			continue;

		ogg_stream_pagein( &m_stream, &m_page );
		while ( headers < 3 )
		{
			int packet = ogg_stream_packetout( &m_stream, &m_packet );
			if ( packet == 0 )
				break;
			if ( packet < 0 || vorbis_synthesis_headerin( &m_info, &m_comment, &m_packet ) < 0 )
				return false;
			++headers;
		}
	}

	ReadMore( -1 );
	if ( vorbis_synthesis_init( &m_dsp, &m_info ) != 0 )
		return false;
	if ( vorbis_block_init( &m_dsp, &m_block ) != 0 )
	{
		vorbis_dsp_clear( &m_dsp );
		return false;
	}
	m_phase = 3;
	return true;
}

int CVorbisStream::Decode( void *buffer, unsigned int bufferSize )
{
	const unsigned int frameBytes = m_info.channels * sizeof( int16_t );
	if ( bufferSize < frameBytes )
		return 0;

	char *output = static_cast<char *>( buffer );
	unsigned int written = 0;
	int frames = 0;
	const ogg_int64_t seekPosition = m_position;
	bool reachedPosition = seekPosition == 0;

	while ( true )
	{
		if ( !m_pendingPCM )
		{
			int page = ogg_sync_pageout( &m_sync, &m_page );
			if ( page == 0 && !ReadMore( -1 ) )
				return frames;
			if ( page != 1 )
				continue;
		}

		ogg_int64_t pagePosition = ogg_page_granulepos( &m_page );
		if ( !reachedPosition && pagePosition != seekPosition )
		{
			// A forward seek skips pages until it sees the requested granule.
			if ( m_pendingPCM )
			{
				vorbis_synthesis_read( &m_dsp, vorbis_synthesis_pcmout( &m_dsp, NULL ) );
				m_pendingPCM = false;
			}
			continue;
		}
		reachedPosition = true;
		m_position = pagePosition;
		if ( !m_pendingPCM )
			ogg_stream_pagein( &m_stream, &m_page );

		while ( true )
		{
			if ( !m_pendingPCM )
			{
				int packet = ogg_stream_packetout( &m_stream, &m_packet );
				if ( packet == 0 )
					break;
				if ( packet < 0 || vorbis_synthesis( &m_block, &m_packet ) != 0 )
					continue;
				vorbis_synthesis_blockin( &m_dsp, &m_block );
			}

			float **pcm;
			int samples;
			while ( ( samples = vorbis_synthesis_pcmout( &m_dsp, &pcm ) ) > 0 )
			{
				const unsigned int bytesLeft = bufferSize - written;
				const int maxFrames = bytesLeft / frameBytes;
				samples = (std::min)( samples, (std::min)( ReadSize / m_info.channels, maxFrames ) );
				for ( int frame = 0; frame < samples; ++frame )
				{
					for ( int channel = 0; channel < m_info.channels; ++channel )
					{
						const float scaled = pcm[channel][frame] * 32767.0f + 0.5f;
						int value = static_cast<int>( scaled );
						value -= value > scaled;
						const int16_t sample = (std::max)( -32768, (std::min)( value, 32767 ) );
						memcpy( output + written, &sample, sizeof( sample ) );
						written += sizeof( sample );
					}
				}
				frames += samples;
				vorbis_synthesis_read( &m_dsp, samples );
				// Retail returns a byte count for a full block and a frame count at EOF.
				if ( bufferSize - written < ReadSize )
				{
					m_pendingPCM = true;
					return written;
				}
			}
			m_pendingPCM = false;
		}

		if ( ogg_page_eos( &m_page ) )
			return frames;
	}
}

#endif // PLATFORM_64BITS

class CVAudio : public IVAudio
{
public:
#ifdef VORBIS_SCOUT_I386
	// Scout emits this destructor before DestroyMP3StreamDecoder.
	~CVAudio() override {}
#endif

	IAudioStream *CreateMP3StreamDecoder( IAudioStreamEvent *event ) override
	{
		CVorbisStream *stream = new CVorbisStream;
		if ( !stream->Init( event ) )
		{
			delete stream;
			return NULL;
		}
		return stream;
	}

	void DestroyMP3StreamDecoder( IAudioStream *stream ) override { delete stream; }
};

#ifdef VORBIS_MSVC_X86
static void *CreateVAudio()
{
	return static_cast<IVAudio *>( new CVAudio );
}

EXPOSE_INTERFACE_FN( CreateVAudio, CVAudio, VAUDIO_INTERFACE_VERSION );
#else
EXPOSE_INTERFACE( CVAudio, IVAudio, VAUDIO_INTERFACE_VERSION );
#endif
