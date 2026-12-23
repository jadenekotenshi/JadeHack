/*
 * ak_sound.c -- the SOUND= files on NeXTSTEP and OPENSTEP.
 *
 * Those systems play .snd files and nothing else.  WAV, MP3, Ogg Vorbis and
 * FLAC files are decoded here to a .snd file, which the system's sndplay then
 * plays.  All of it happens in a child process, so the game does not wait for
 * it; a file is decoded once in a game, into a private directory in /tmp that
 * is removed at the end.
 *
 * aks_convert() has nothing of the system in it, so it can be tried anywhere.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include "ak_sound.h"

#define MAX_IN  (64L * 1024 * 1024)	/* bytes read, and bytes written */
#define MAX_OUT (64L * 1024 * 1024)
#define HDR 28				/* an SNDSoundStruct with 4 bytes of info */

/* ---- writing the .snd file ---- */

struct ak_sndout {
    FILE *fp;
    long bytes;			/* of samples, so far */
    int channels;		/* 1 or 2; 0 before the first samples */
    long inrate, outrate;
    long phase;			/* where the next one falls, in 1/outrate of a step */
    int volume, started, failed;
    long prev[2];
    int nbuf;
    unsigned char buf[8192];
};

static void flush_out(struct ak_sndout *o)
{
    if (o->nbuf && fwrite(o->buf, 1, o->nbuf, o->fp) != o->nbuf) o->failed = 1;
    o->nbuf = 0;
}

static void put_sample(struct ak_sndout *o, long v)
{
    v = v * o->volume / 100;
    if (o->nbuf >= sizeof o->buf) flush_out(o);
    o->buf[o->nbuf++] = (unsigned char)((v >> 8) & 255);
    o->buf[o->nbuf++] = (unsigned char)(v & 255);
    o->bytes += 2;
}

int aks_emit(struct ak_sndout *o, const short *pcm, long frames, int channels, long rate)
{
    long cur[2], k;
    int c;

    if (channels < 1 || rate < 1000 || rate > 400000) return 0;
    if (!o->channels) {
	/* the rates every NeXT machine plays are 22050 and 44100 */
	o->channels = channels > 1 ? 2 : 1;
	o->inrate = rate;
	o->outrate = rate > 33000 ? 44100 : 22050;
    }
    for (; frames > 0; frames--, pcm += channels) {
	if (o->channels == 2) {
	    cur[0] = pcm[0];
	    cur[1] = channels > 1 ? pcm[1] : pcm[0];
	} else
	    cur[0] = channels > 1 ? ((long)pcm[0] + pcm[1]) / 2 : pcm[0];
	if (o->inrate == o->outrate) {
	    for (c = 0; c < o->channels; c++) put_sample(o, cur[c]);
	} else {
	    /* a straight line from the frame before to this one */
	    if (o->started) {
		for (; o->phase < o->outrate; o->phase += o->inrate) {
		    k = (o->phase << 14) / o->outrate;
		    for (c = 0; c < o->channels; c++)
			put_sample(o, o->prev[c] + (((cur[c] - o->prev[c]) * k) >> 14));
		}
		o->phase -= o->outrate;
	    }
	    o->started = 1;
	    for (c = 0; c < o->channels; c++) o->prev[c] = cur[c];
	}
    }
    return !o->failed && o->bytes < MAX_OUT;
}

static void put_be(unsigned char *p, unsigned long v)
{
    p[0] = (unsigned char)((v >> 24) & 255);
    p[1] = (unsigned char)((v >> 16) & 255);
    p[2] = (unsigned char)((v >> 8) & 255);
    p[3] = (unsigned char)(v & 255);
}

/* ---- WAV files ---- */

static unsigned long get_le(const unsigned char *p, int n)
{
    unsigned long v = 0;

    while (n-- > 0) v = (v << 8) | p[n];
    return v;
}

/* a 32-bit floating point number as a sample, whatever the machine's own are */
static short float_sample(unsigned long v)
{
    int e = (int)((v >> 23) & 255) - 127;	/* 1.0 has exponent 0 */
    long m;

    if (e >= 0) m = 32767;
    else if (e < -15) m = 0;
    else m = (long)(((v & 0x7fffffL) | 0x800000L) >> (8 - e));
    if (m > 32767) m = 32767;
    return (short)((v & 0x80000000L) ? -m : m);
}

static long wav(const unsigned char *p, long n, struct ak_sndout *o)
{
    static short pcm[2048];
    const unsigned char *fmt = 0, *data = 0, *q;
    long len = 0, at = 12, size, rate, frames, total = 0, i, step;
    int tag, ch, bits, c, use, bytes;

    while (at + 8 <= n) {
	size = (long)(get_le(p + at + 4, 4) & 0x7fffffffL);
	q = p + at + 8;
	if (size > n - at - 8) size = n - at - 8;	/* cut short, or not filled in */
	if (!memcmp(p + at, "fmt ", 4) && size >= 16) {
	    fmt = q;
	    if (get_le(fmt, 2) == 0xfffe && size < 26) return 0;
	} else if (!memcmp(p + at, "data", 4)) {
	    data = q;
	    len = size;
	    if (fmt) break;
	}
	at += 8 + size + (size & 1);
    }
    if (!fmt || !data) return 0;
    tag = (int)get_le(fmt, 2);
    if (tag == 0xfffe) tag = (int)get_le(fmt + 24, 2);
    ch = (int)get_le(fmt + 2, 2);
    rate = (long)(get_le(fmt + 4, 4) & 0x7fffffffL);
    bits = (int)get_le(fmt + 14, 2);
    if (ch < 1 || ch > 32) return 0;
    if (!(tag == 1 && (bits == 8 || bits == 16 || bits == 24 || bits == 32))
	&& !(tag == 3 && bits == 32))
	return 0;
    bytes = bits / 8;
    step = (long)bytes * ch;
    use = ch > 1 ? 2 : 1;
    frames = len / step;
    while (frames > 0) {
	for (i = 0; i < 1024 && frames > 0; i++, frames--, data += step)
	    for (c = 0; c < use; c++) {
		q = data + c * bytes;
		if (tag == 3) pcm[i * use + c] = float_sample(get_le(q, 4));
		else if (bits == 8) pcm[i * use + c] = (short)(((int)*q - 128) * 256);
		else pcm[i * use + c] = (short)get_le(q + bytes - 2, 2);
	    }
	total += i;
	if (!aks_emit(o, pcm, i, use, rate)) break;
    }
    return total;
}

/* ---- which kind of file ---- */

#define K_OTHER 0
#define K_WAV 1
#define K_MP3 2
#define K_VORBIS 3
#define K_FLAC 4

static int kind_of(const char *path)
{
    unsigned char b[40];
    int n;
    FILE *fp = fopen(path, "r");

    if (!fp) return K_OTHER;
    memset(b, 0, sizeof b);
    n = fread(b, 1, sizeof b, fp);
    fclose(fp);
    if (n < 12) return K_OTHER;
    if (!memcmp(b, "RIFF", 4) && !memcmp(b + 8, "WAVE", 4)) return K_WAV;
    if (!memcmp(b, "fLaC", 4)) return K_FLAC;
    if (!memcmp(b, "OggS", 4)) return !memcmp(b + 29, "FLAC", 4) ? K_FLAC : K_VORBIS;
    if (!memcmp(b, "ID3", 3)) return K_MP3;
    if (b[0] == 0xff && (b[1] & 0xe0) == 0xe0 && (b[1] & 0x06)) return K_MP3;
    return K_OTHER;
}

int aks_convert(const char *in, const char *out, int volume)
{
    static struct ak_sndout o;
    static unsigned char hdr[HDR];
    unsigned char *mem;
    long n, got = 0;
    FILE *fp;
    int kind = kind_of(in);

    if (kind == K_OTHER) return 0;
    fp = fopen(in, "r");
    if (!fp) return 0;
    fseek(fp, 0L, 2);
    n = ftell(fp);
    fseek(fp, 0L, 0);
    if (n <= 0 || n > MAX_IN || !(mem = (unsigned char *)malloc((size_t)n))) {
	fclose(fp);
	return 0;
    }
    n = (long)fread(mem, 1, (size_t)n, fp);
    fclose(fp);

    memset(&o, 0, sizeof o);
    o.volume = volume < 0 ? 0 : volume > 100 ? 100 : volume;
    o.fp = fopen(out, "w");
    if (o.fp) {
	if (fwrite(hdr, 1, HDR, o.fp) != HDR) o.failed = 1;
	switch (kind) {
	case K_WAV: got = wav(mem, n, &o); break;
	case K_MP3: got = aks_mp3(mem, n, &o); break;
	case K_VORBIS: got = aks_vorbis(mem, n, &o); break;
	case K_FLAC: got = aks_flac(mem, n, &o); break;
	}
	flush_out(&o);
	memcpy(hdr, ".snd", 4);
	put_be(hdr + 4, (unsigned long)HDR);
	put_be(hdr + 8, (unsigned long)o.bytes);
	put_be(hdr + 12, 3L);			/* 16-bit samples */
	put_be(hdr + 16, (unsigned long)o.outrate);
	put_be(hdr + 20, (unsigned long)o.channels);
	if (fseek(o.fp, 0L, 0) || fwrite(hdr, 1, HDR, o.fp) != HDR) o.failed = 1;
	if (fclose(o.fp)) o.failed = 1;
    }
    free(mem);
    return o.fp && got > 0 && o.bytes > 0 && !o.failed;
}

/* ---- playing ---- */

static int game_pid;

static void wait_for(int pid)
{
#ifdef __NeXT__
    while (wait4(pid, (void *)0, 0, (void *)0) < 0 && errno == EINTR)
#else
    while (waitpid(pid, (int *)0, 0) < 0 && errno == EINTR)
#endif
	;
}

/* in a child: be the user who plays, not the one the game belongs to */
static void step_down(void)
{
    int fd;

    setgid(getgid());
    setuid(getuid());
    fd = open("/dev/null", O_RDWR, 0);
    if (fd >= 0) {
	dup2(fd, 0);
	dup2(fd, 1);
	dup2(fd, 2);
    }
}

static void sndplay(const char *path)
{
    execl("/usr/bin/sndplay", "sndplay", path, (char *)0);
    execlp("sndplay", "sndplay", path, (char *)0);
    _exit(1);
}

/* the directory for decoded files: ours, and closed to everybody else */
static int private_dir(char *dir, int make)
{
    struct stat st;

    sprintf(dir, "/tmp/jadehack-snd.%d", game_pid);
    if (make) (void)mkdir(dir, 0700);
    return !lstat(dir, &st) && (st.st_mode & S_IFMT) == S_IFDIR
	&& st.st_uid == getuid() && !(st.st_mode & 077);
}

static void clean_up(void)
{
    char dir[64];
    int pid = getpid() == game_pid ? fork() : -1;

    if (pid < 0) return;
    if (pid == 0) {
	step_down();
	if (private_dir(dir, 0)) execl("/bin/rm", "rm", "-rf", dir, (char *)0);
	_exit(0);
    }
    wait_for(pid);
}

static void play_child(const char *path, int volume)
{
    char dir[64], name[128], tmp[140], bad[140];
    struct stat st;
    unsigned long h = 2166136261UL, g = 5381;
    const char *p;
    int fd;

    step_down();
    if (kind_of(path) == K_OTHER) sndplay(path);	/* a .snd file */
    if (stat(path, &st) || !private_dir(dir, 1)) return;
    for (p = path; *p; p++) {
	h = ((h ^ (unsigned char)*p) * 16777619UL) & 0xffffffffUL;
	g = (g * 33 + (unsigned char)*p) & 0xffffffffUL;
    }
    sprintf(name, "%s/%08lx%08lx-%lx-%lx-%d.snd", dir, h, g,
	    (unsigned long)st.st_size, (unsigned long)st.st_mtime, volume);
    sprintf(tmp, "%s.new", name);
    sprintf(bad, "%s.bad", name);
    if (access(name, R_OK)) {
	if (!access(bad, F_OK)) return;
	/* one at a time: if it is being decoded now, it will be heard soon */
	fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0600);
	if (fd < 0) return;
	close(fd);
	if (!aks_convert(path, tmp, volume)) {
	    (void)rename(tmp, bad);
	    return;
	}
	if (rename(tmp, name)) return;
    }
    sndplay(name);
}

void aks_play(const char *path, int volume)
{
    int pid;

    if (volume <= 0) return;
    if (volume > 100) volume = 100;
    if (!game_pid) {
	game_pid = getpid();
	atexit(clean_up);
    }
    /* the child's child does it, so that nobody has to wait for that one */
    pid = fork();
    if (pid < 0) return;
    if (pid == 0) {
	if (fork() == 0) play_child(path, volume);
	_exit(0);
    }
    wait_for(pid);
}
