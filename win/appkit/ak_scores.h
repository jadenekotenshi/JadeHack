/*
 * ak_scores.h -- reads the finished games out of xlogfile, best first, for the
 * scores window.  Included by appkit_scores.m and nextstep/nx_panels.m, after
 * <stdio.h>, <stdlib.h> and <string.h>.
 */
#ifndef AK_SCORES_H
#define AK_SCORES_H

#define MAXGAMES 3000

char *ak_read_file(const char *path);		/* winappkit.c */

struct game {
    long points;
    int level, turns;
    char name[32], role[8], race[8], gender[8], align[8];
    char date[16], death[96];
};

static struct game games[MAXGAMES];
static int ngames;

/* The value of key in one xlogfile line, copied to out; 0 if it is not there. */
static int xlog_field(const char *line, const char *key, char *out, int size)
{
    int klen = (int) strlen(key);
    const char *p = line;

    while (*p) {
	if ((p == line || p[-1] == '\t') && !strncmp(p, key, klen) && p[klen] == '=') {
	    int n = 0;
	    p += klen + 1;
	    while (*p && *p != '\t' && *p != '\n' && *p != '\r' && n < size - 1)
		out[n++] = *p++;
	    out[n] = 0;
	    return 1;
	}
	while (*p && *p != '\t') p++;
	if (*p == '\t') p++;
    }
    return 0;
}

static int by_points(const void *a, const void *b)
{
    long x = ((const struct game *) a)->points, y = ((const struct game *) b)->points;
    return (x < y) - (x > y);
}

static void load_games(void)
{
    char *text = ak_read_file("xlogfile"), *line, *next;
    char v[128];

    ngames = 0;
    if (!text) return;
    for (line = text; line && *line && ngames < MAXGAMES; line = next) {
	struct game *g = &games[ngames];
	next = strchr(line, '\n');
	if (next) *next++ = 0;
	if (!xlog_field(line, "points", v, sizeof v)) continue;
	memset(g, 0, sizeof *g);
	g->points = atol(v);
	if (xlog_field(line, "maxlvl", v, sizeof v)) g->level = atoi(v);
	if (xlog_field(line, "turns", v, sizeof v)) g->turns = atoi(v);
	xlog_field(line, "name", g->name, sizeof g->name);
	xlog_field(line, "role", g->role, sizeof g->role);
	xlog_field(line, "race", g->race, sizeof g->race);
	xlog_field(line, "gender", g->gender, sizeof g->gender);
	xlog_field(line, "align", g->align, sizeof g->align);
	xlog_field(line, "death", g->death, sizeof g->death);
	if (xlog_field(line, "deathdate", v, sizeof v) && strlen(v) == 8)
	    sprintf(g->date, "%.4s-%.2s-%.2s", v, v + 4, v + 6);
	ngames++;
    }
    free(text);
    qsort(games, ngames, sizeof games[0], by_points);
}

#endif
