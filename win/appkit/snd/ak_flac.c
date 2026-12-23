/* ak_flac.c -- FLAC files (and FLAC in Ogg), with dr_flac */
#define DR_FLAC_IMPLEMENTATION
#define DR_FLAC_NO_STDIO
#define DR_FLAC_NO_SIMD
#include "dr_flac.h"
#include "ak_sound.h"

long aks_flac(const unsigned char *p, long n, struct ak_sndout *o)
{
    static short pcm[1024 * 8];			/* FLAC has up to 8 channels */
    drflac *f;
    long frames, total = 0;

    f = drflac_open_memory(p, (size_t)n, (const drflac_allocation_callbacks *)0);
    if (!f) return 0;
    while ((frames = (long)drflac_read_pcm_frames_s16(f, (drflac_uint64)1024, pcm)) > 0) {
	total += frames;
	if (!aks_emit(o, pcm, frames, (int)f->channels, (long)f->sampleRate)) break;
    }
    drflac_close(f);
    return total;
}
