/* ak_sound.h -- sound files for NeXTSTEP and OPENSTEP; see ak_sound.c */
#ifndef AK_SOUND_H
#define AK_SOUND_H

/* the samples a decoder produces go through this, some frames at a time;
   it returns 0 when no more are wanted */
struct ak_sndout;
int aks_emit(struct ak_sndout *o, const short *pcm, long frames, int channels, long rate);

/* the decoders: a whole file in memory; how many frames came out of it */
long aks_mp3(const unsigned char *p, long n, struct ak_sndout *o);
long aks_vorbis(const unsigned char *p, long n, struct ak_sndout *o);
long aks_flac(const unsigned char *p, long n, struct ak_sndout *o);

/* writes the sound file IN as the .snd file OUT; 1 if it worked */
int aks_convert(const char *in, const char *out, int volume);

/* plays a file in the background; volume is 0 to 100 */
void aks_play(const char *path, int volume);
#endif
