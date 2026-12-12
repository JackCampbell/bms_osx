# Lane bms-r13-soundhitch: explosion hitches in the sound update

Report: `/Volumes/Storage/sco/bms-survey/lane-bms-r13-soundhitch.md`. Lane files:
`/Volumes/Expansion/mac-ports/blackmesa-work/bms-r13-soundhitch/`.

- `stage.py <name> [--engine <dylib>]`: private stage (bundle id `com.crowbarcollective.sh*`), cloned from
  int39/mac-game/game (only read), with the lane's copies of the user's saves and its own APFS clones of the sound
  VPKs, so `evict.py` can drop them from the file cache without touching the depot files the user's game reads.
- `evict.py resident|evict <stage>`: file-cache state of the stage's own sound files.
- `boom.py <stage> <out> <save> ...`: explosions (env_explosion / explosive drum) and gunfire on a save, sound on
  but muted. Needs `<lane>/launch-sound.sh`: `playtest/nofocus/launch.sh` without `-nosound`, with
  `BMS_AUDIO_MUTE=1` (AudioQueue volume 0); a copy is `launch-sound.sh` here (boom.py runs `<lane>/launch-sound.sh`).
  `--capture` adds `BMS_AUDIO_CAPTURE` (the mix as a wav, kept in memory and written at shutdown). `--flush` runs
  `snd_async_flush` and evicts the stage's sound files before each explosion (cold sound data).
- `summary.py <run>`: per explosion, the worst `[frame]` sound segment, the `[sound] hitch` lines (count / queue ran
  dry / restarted / longest stop+start), forced async sound reads, and the mix's length.
- `aqprobe.c`: standalone, silent AudioQueue test of the engine's queue running dry: keep running vs stop+start.
- `build_step.sh [clone]`: build dir = APFS clone of int39/darwin-arm64, `waf build --targets=engine`, detached.
- `linux_step.sh`: Linux i386 proof of the two Linux-built files (`metal/linux_proof.sh`), detached.

Engine side (Mac-only file `engine/audio/private/snd_dev_mac_audioqueue.cpp`):
- `snd_hitch_ms` (default 20): a `[sound] hitch` line when one sound update (listener update to the end of
  PaintEnd) takes longer: spatialize, mix, device (AudioQueueStop, enqueue, AudioQueueStart), buffers in flight,
  whether the queue had run dry and was restarted. At shutdown, `[sound] AudioQueue ran dry N times; restarted M ...`.
- `snd_aq_restart_on_starve` (default 0): 1 restores the old stop+restart of a queue that ran dry. With 0 the queue
  keeps running; the first buffer after a dry spell is enqueued with a start host time 5 ms ahead
  (`AudioQueueEnqueueBufferWithParameters`), so the queue doesn't catch up by dropping the gap's worth of audio.

Mixer gate (Linux-built `snd_wave_source.cpp` / `snd_wave_mixer.cpp`, OSX blocks with `#line`): a memory wave mixing
from its `.sound.cache` prefix whose full data is still loading pauses for that update (`[sound] <file>: past its
N-byte cached prefix while its data loads: paused, not waiting` ... `data in after N ms, playing on`) instead of
blocking the main thread in `BlockingGetDataPointer` / `AsyncFinish`.
