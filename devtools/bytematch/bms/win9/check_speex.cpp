// Compare the Win32 voice codec ABI using generated 8 kHz signed PCM.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "audio/public/ivoicecodec.h"

static CreateInterfaceFn factory(const char *path)
{
    HMODULE module = LoadLibraryA(path);
    return module ? (CreateInterfaceFn)GetProcAddress(module, "CreateInterface") : NULL;
}

static bool guarded(const char *data, int used, int size)
{
    for (int i = used; i < size; ++i)
        if ((unsigned char)data[i] != 0xa5) return false;
    return true;
}

static bool compare(IVoiceCodec *a, IVoiceCodec *b, int quality, int bytes)
{
    if (!a->Init(quality) || !b->Init(quality)) return false;
    unsigned noise = 42;
    int frames = 0;
    bool heard = false;
    for (int pass = 0; pass < 2; ++pass)
    {
        if (pass && (!a->ResetState() || !b->ResetState())) return false;
        int pending = 0;
        // Split frames, exact boundaries, multiple frames and a final short frame.
        const int sizes[] = { 1, 159, 160, 327, 29, 480, 91, 0 };
        for (int i = 0; i < 8; ++i)
        {
            short samples[480];
            int count = sizes[i];
            for (int j = 0; j < count; ++j)
            {
                noise = noise * 1664525u + 1013904223u;
                int value = ((j % 40) - 20) * 720 + int(noise >> 21) - 1024;
                samples[j] = short(i < 2 ? 0 : value);
            }
            pending += count;
            bool final = i == 7;
            int n = (pending + (final ? 159 : 0)) / 160;
            pending = final ? 0 : pending % 160;
            char x[4 * 38 + 16], y[sizeof x];
            memset(x, 0xa5, sizeof x);
            memset(y, 0xa5, sizeof y);
            int capacity = n * bytes;
            int u = a->Compress((const char *)samples, count, x, capacity, final);
            int v = b->Compress((const char *)samples, count, y, capacity, final);
            if (u != capacity || v != u || memcmp(x, y, u) ||
                !guarded(x, u, sizeof x) || !guarded(y, v, sizeof y)) return false;
            if (!n) continue;

            char left[4 * 320 + 16], right[sizeof left];
            memset(left, 0xa5, sizeof left);
            memset(right, 0xa5, sizeof right);
            // A buffer one byte short of a frame must stay untouched.
            if (a->Decompress(x, u, left, 319) || b->Decompress(y, v, right, 319) ||
                !guarded(left, 0, sizeof left) || !guarded(right, 0, sizeof right)) return false;
            int m = a->Decompress(x, u, left, n * 320);
            int k = b->Decompress(y, v, right, n * 320);
            if (m != n * 160 || k != m || memcmp(left, right, 2 * m) ||
                !guarded(left, 2 * m, sizeof left) || !guarded(right, 2 * k, sizeof right)) return false;
            for (int j = 0; j < 2 * m; ++j)
                if (left[j]) heard = true;
            frames += n;
        }
    }
    printf("quality %d: %d frames, %d encoded bytes, %d decoded samples\n",
           quality, frames, frames * bytes, frames * 160);
    return frames == 16 && heard;
}

int main()
{
    CreateInterfaceFn original = factory("original.dll"), candidate = factory("candidate.dll");
    if (!original || !candidate) return 1;
    const int sizes[] = { 6, 15, 20, 28, 38 };
    for (int i = 0; i < 5; ++i)
    {
        int x = -1, y = -1;
        IVoiceCodec *a = (IVoiceCodec *)original("vaudio_speex", &x);
        IVoiceCodec *b = (IVoiceCodec *)candidate("vaudio_speex", &y);
        if (!a || !b || x != IFACE_OK || y != IFACE_OK) return 2;
        bool ok = compare(a, b, i + 1, sizes[i]);
        a->Release();
        b->Release();
        if (!ok) { printf("mismatch at quality %d\n", i + 1); return 3; }
    }
    return 0;
}
