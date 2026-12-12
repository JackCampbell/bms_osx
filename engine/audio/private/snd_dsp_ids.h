#ifndef SND_DSP_IDS_H
#define SND_DSP_IDS_H

// The Win32 mixer and DMA code need these IDs. Declaring them in the
// audio precompiled header moves them ahead of the delay lines in VC12.
extern "C"
{
extern int idsp_room;
extern int idsp_water;
extern int idsp_player;
extern int idsp_facingaway;
extern int idsp_speaker;
extern int idsp_spatial;
}

#endif // SND_DSP_IDS_H
