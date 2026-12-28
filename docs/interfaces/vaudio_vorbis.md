# vaudio_vorbis

Interfaces provided by `vaudio_vorbis.dll` on Windows and `vaudio_vorbis.so` on Linux. [Back to the index](README.md).

## IVAudio

- **Version name:** `VAudio002`
- **Declared in:** [public/vaudio/ivaudio.h](../../public/vaudio/ivaudio.h#L54)
- **Provided by:** `CVAudio` in [vaudio_vorbis/VorbisStream.cpp](../../vaudio_vorbis/VorbisStream.cpp#L379)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IVAudio()` |  |
| 2 | 1 | `IAudioStream *CreateMP3StreamDecoder( IAudioStreamEvent *pEventHandler )` |  |
| 3 | 2 | `void DestroyMP3StreamDecoder( IAudioStream *pDecoder )` |  |
