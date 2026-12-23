/* ak_vorbis.c -- Ogg Vorbis files, with stb_vorbis */
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#define STB_VORBIS_NO_FAST_SCALED_FLOAT
#ifdef __NeXT__
#include <stdlib.h>
#ifndef alloca
#define alloca __builtin_alloca
#endif
#endif
#include "stb_vorbis.c"
#include "ak_sound.h"

long aks_vorbis(const unsigned char *p, long n, struct ak_sndout *o)
{
    static short pcm[4096];
    stb_vorbis *v;
    stb_vorbis_info info;
    long total = 0;
    int err = 0, ch, frames;

    v = stb_vorbis_open_memory(p, (int)n, &err, (stb_vorbis_alloc *)0);
    if (!v) return 0;
    info = stb_vorbis_get_info(v);
    ch = info.channels > 1 ? 2 : 1;
    while ((frames = stb_vorbis_get_samples_short_interleaved(v, ch, pcm, 4096)) > 0) {
	total += frames;
	if (!aks_emit(o, pcm, (long)frames, ch, (long)info.sample_rate)) break;
    }
    stb_vorbis_close(v);
    return total;
}
