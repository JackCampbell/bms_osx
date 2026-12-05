// Lane bms-r13-soundhitch: what the engine's AudioQueue output does when it runs dry (test tool, silent).
// build: clang -O2 -o aqprobe aqprobe.c -framework AudioToolbox -framework CoreAudio -framework CoreFoundation
// usage: aqprobe <rounds> <dry-ms> | aqprobe rate <dry-ms> [resync|hostresync] | aqprobe check (prints 1 if the default output device runs for any client)
// The engine's format and depth: 44.1 kHz 16-bit stereo, 1 KB buffers, 16 in flight. The queue's volume is 0 and
// every buffer holds zeros. Each round lets the queue run dry for <dry-ms>, then
//   A) the engine's new path: queue 16 buffers without stopping or starting; the buffers must complete again
//      (the queue still plays), and the time until the first completion is printed;
//   B) the old path: AudioQueueStop( immediate ) + queue 16 buffers + AudioQueueStart, timed.
#include <AudioToolbox/AudioQueue.h>
#include <CoreAudio/CoreAudio.h>
#include <mach/mach_time.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define NBUF 128
#define BUFSZ 1024
static atomic_int completed;
static AudioQueueBufferRef bufs[NBUF];
static int sent;

// Whether the default output device is running for any client (another app keeps it on: then starting the queue
// does not have to start the device's IO).
static int device_running(void)
{
	AudioObjectPropertyAddress a = { kAudioHardwarePropertyDefaultOutputDevice, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
	AudioDeviceID dev = 0; UInt32 sz = sizeof(dev);
	if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &a, 0, NULL, &sz, &dev)) return -1;
	UInt32 running = 0; sz = sizeof(running);
	a.mSelector = kAudioDevicePropertyDeviceIsRunningSomewhere;
	if (AudioObjectGetPropertyData(dev, &a, 0, NULL, &sz, &running)) return -1;
	return running != 0;
}

static double now_ms(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec * 1e3 + ts.tv_nsec / 1e6; }
static void cb(void *ctx, AudioQueueRef q, AudioQueueBufferRef b) { atomic_fetch_add(&completed, 1); }

static int resync;		// rate mode with "resync": the engine's fix, see fill()
static double resync_ms_max;
static void fill(AudioQueueRef q)
{
	int dry = sent == atomic_load(&completed);
	while ((sent - atomic_load(&completed)) < 16) {
		AudioQueueBufferRef b = bufs[sent % NBUF];
		b->mAudioDataByteSize = BUFSZ;
		memset(b->mAudioData, 0, BUFSZ);
		if (dry && resync) {
			// The queue ran dry: start the next buffer at the queue's current time (plus a little), so the queue
			// does not catch up the time it was dry by discarding what comes next.
			double t0 = now_ms();
			AudioTimeStamp cur = {0}, at = {0};
			Boolean disc = 0;
			if (resync == 1) {
				AudioQueueGetCurrentTime(q, NULL, &cur, &disc);
				at.mFlags = kAudioTimeStampSampleTimeValid;
				at.mSampleTime = cur.mSampleTime + 256;
			} else {
				// host time: no query of the queue; 5 ms ahead
				mach_timebase_info_data_t tb; mach_timebase_info(&tb);
				at.mFlags = kAudioTimeStampHostTimeValid;
				at.mHostTime = mach_absolute_time() + (uint64_t)(5e6 * tb.denom / tb.numer);
			}
			AudioQueueEnqueueBufferWithParameters(q, b, 0, NULL, 0, 0, 0, NULL, &at, NULL);
			double d = now_ms() - t0;
			if (d > resync_ms_max) resync_ms_max = d;
			dry = 0;
		} else {
			AudioQueueEnqueueBuffer(q, b, 0, NULL);
		}
		sent++;
	}
}

static int wait_dry(int timeout_ms)
{
	double t0 = now_ms();
	while (sent != atomic_load(&completed)) {
		if (now_ms() - t0 > timeout_ms) return 0;
		usleep(1000);
	}
	return 1;
}

int main(int argc, char **argv)
{
	if (argc > 1 && !strcmp(argv[1], "check")) { printf("%d\n", device_running()); return 0; }
	int rate_mode = argc > 1 && !strcmp(argv[1], "rate");
	resync = !(rate_mode && argc > 3) ? 0 : !strcmp(argv[3], "resync") ? 1 : !strcmp(argv[3], "hostresync") ? 2 : 0;
	int rounds = argc > 1 ? atoi(argv[1]) : 5, dry = argc > 2 ? atoi(argv[2]) : 300;
	AudioStreamBasicDescription f = {0};
	f.mSampleRate = 44100; f.mFormatID = kAudioFormatLinearPCM;
	f.mFormatFlags = kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked;
	f.mBytesPerPacket = 4; f.mFramesPerPacket = 1; f.mBytesPerFrame = 4; f.mChannelsPerFrame = 2; f.mBitsPerChannel = 16;
	AudioQueueRef q;
	if (AudioQueueNewOutput(&f, cb, NULL, NULL, NULL, 0, &q)) { fprintf(stderr, "AudioQueueNewOutput failed\n"); return 1; }
	AudioQueueSetParameter(q, kAudioQueueParam_Volume, 0.0);
	for (int i = 0; i < NBUF; i++) AudioQueueAllocateBuffer(q, BUFSZ, &bufs[i]);
	fill(q);
	printf("default output device running somewhere before the first start: %d\n", device_running());
	double t = now_ms();
	AudioQueueStart(q, NULL);
	printf("first start %.1f ms\n", now_ms() - t);
	if (rate_mode) {
		// rate <dry-ms>: keep 16 buffers queued as the engine does (topping up every 10 ms) for 2 s, let the queue
		// run dry for <dry-ms>, top it up for 2 s again; real time is 172.3 buffers/s. Also count the top-ups that
		// found the queue dry (the engine's "ran dry").
		int dry_ms = argc > 2 ? atoi(argv[2]) : 300;
		for (int phase = 0; phase < 3; phase++) {
			if (phase == 1) { wait_dry(2000); usleep(dry_ms * 1000); printf("dry for %d ms\n", dry_ms); continue; }
			int c0 = atomic_load(&completed), dries = 0; double t0 = now_ms();
			while (now_ms() - t0 < 2000) {
				if (sent == atomic_load(&completed)) dries++;
				fill(q);
				usleep(10000);
			}
			int n = atomic_load(&completed) - c0;
			printf("%s: %d buffers completed in 2 s = %.1f/s (real time 172.3/s); %d of the top-ups found it dry\n",
			       phase == 0 ? "before the dry spell" : "after the dry spell", n, n / 2.0, dries);
		}
		if (resync) printf("resync: longest AudioQueueGetCurrentTime + timed enqueue %.2f ms\n", resync_ms_max);
		AudioQueueStop(q, true);
		AudioQueueDispose(q, true);
		return 0;
	}
	for (int r = 0; r < rounds; r++) {
		// A: run dry, then only enqueue
		if (!wait_dry(2000)) { printf("A%d: never ran dry\n", r); }
		usleep(dry * 1000);
		int before = atomic_load(&completed);
		t = now_ms();
		fill(q);
		double tq = now_ms() - t;
		double t1 = now_ms();
		while (atomic_load(&completed) == before && now_ms() - t1 < 2000) usleep(200);
		double first = now_ms() - t1;
		wait_dry(2000);
		printf("A%d (keep running): dry %d ms; 16 buffers queued in %.2f ms; first completion after %.1f ms; %d of 16 completed%s\n",
		       r, dry, tq, first, atomic_load(&completed) - before, atomic_load(&completed) - before == 16 ? "" : "  <-- STALLED");
		// B: run dry, then the old stop + enqueue + start
		usleep(dry * 1000);
		t = now_ms();
		AudioQueueStop(q, true);
		double ts = now_ms() - t;
		int other = device_running();
		atomic_store(&completed, sent);
		t = now_ms();
		fill(q);
		tq = now_ms() - t;
		t = now_ms();
		AudioQueueStart(q, NULL);
		double tst = now_ms() - t;
		printf("B%d (stop+start): stop %.1f ms, queue %.2f ms, start %.1f ms (device still running after the stop: %d)\n", r, ts, tq, tst, other);
	}
	AudioQueueStop(q, true);
	AudioQueueDispose(q, true);
	return 0;
}
