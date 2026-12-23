/* ak_mp3.c -- MP3 files, with minimp3 */
#include <string.h>
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_NO_SIMD
#include "minimp3.h"
#include "ak_sound.h"

long aks_mp3(const unsigned char *p, long n, struct ak_sndout *o)
{
    static mp3dec_t dec;
    static short pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
    mp3dec_frame_info_t info;
    long skip, total = 0;
    int frames;

    /* the tags: ID3v2 at the start (pictures can hold what looks like sound)
       and ID3v1 at the end */
    while (n > 10 && !memcmp(p, "ID3", 3)) {
	skip = 10 + (((long)(p[6] & 127) << 21) | ((long)(p[7] & 127) << 14)
		     | ((long)(p[8] & 127) << 7) | (long)(p[9] & 127));
	if (p[5] & 16) skip += 10;		/* a footer */
	if (skip >= n) return 0;
	p += skip;
	n -= skip;
    }
    if (n > 128 && !memcmp(p + n - 128, "TAG", 3)) n -= 128;

    mp3dec_init(&dec);
    while (n > 0) {
	frames = mp3dec_decode_frame(&dec, p, (int)n, pcm, &info);
	if (info.frame_bytes <= 0) break;
	if (frames > 0) {
	    total += frames;
	    if (!aks_emit(o, pcm, (long)frames, info.channels, (long)info.hz)) break;
	}
	p += info.frame_bytes;
	n -= info.frame_bytes;
    }
    return total;
}
