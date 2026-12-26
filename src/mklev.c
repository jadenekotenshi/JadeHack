/*	SCCS Id: @(#)mklev.c	3.4	2001/11/29	*/
/* Copyright (c) Stichting Mathematisch Centrum, Amsterdam, 1985. */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"
#include "dlb.h"
/* #define DEBUG */	/* uncomment to enable code debugging */

#ifdef DEBUG
# ifdef WIZARD
#define debugpline	if (wizard) pline
# else
#define debugpline	pline
# endif
#endif

/* for UNIX, Rand #def'd to (long)lrand48() or (long)random() */
/* croom->lx etc are schar (width <= int), so % arith ensures that */
/* conversion of result to int is reasonable */


STATIC_DCL void FDECL(mkfount,(int,struct mkroom *));

/* themed rooms (NetHack 5.0 themeroom_fills), see mkthemedroom() below */
#define THEMED_ROOM_CHANCE 16	/* 1 in N eligible rooms (tunable) */
#define THEME_COUNT 13

STATIC_DCL boolean FDECL(themed_free, (int,int));
STATIC_DCL boolean FDECL(theme_eligible, (int,struct mkroom *));
STATIC_DCL boolean FDECL(mkthemedroom, (struct mkroom *));
STATIC_DCL boolean FDECL(mk_bonus_item, (struct mkroom *));

#ifdef SINKS
STATIC_DCL void FDECL(mksink,(struct mkroom *));
#endif
STATIC_DCL void FDECL(mktree,(struct mkroom*));
STATIC_DCL void FDECL(mkbrazier,(struct mkroom*));
STATIC_DCL void FDECL(mkaltar,(struct mkroom *));
STATIC_DCL void FDECL(mkgrave,(struct mkroom *));
STATIC_DCL void NDECL(makevtele);
STATIC_DCL void NDECL(clear_level_structures);
STATIC_DCL void NDECL(makelevel);
STATIC_DCL void NDECL(ensure_stair_routes);
STATIC_DCL void NDECL(mineralize);
STATIC_DCL struct mkroom *FDECL(find_branch_room, (coord *));
STATIC_DCL struct mkroom *FDECL(pos_to_room, (XCHAR_P, XCHAR_P));
STATIC_DCL boolean FDECL(place_niche,(struct mkroom *,int*,int*,int*));
STATIC_DCL void FDECL(makeniche,(int));
STATIC_DCL void NDECL(make_niches);

STATIC_PTR int FDECL( CFDECLSPEC do_comp,(const genericptr,const genericptr));

STATIC_DCL void FDECL(dosdoor,(XCHAR_P,XCHAR_P,struct mkroom *,int));
STATIC_DCL void FDECL(join,(int,int,BOOLEAN_P));
STATIC_DCL void FDECL(do_room_or_subroom, (struct mkroom *,int,int,int,int,
				       BOOLEAN_P,SCHAR_P,BOOLEAN_P,BOOLEAN_P));
STATIC_DCL void NDECL(makerooms);
STATIC_DCL void FDECL(finddpos,(coord *,XCHAR_P,XCHAR_P,XCHAR_P,XCHAR_P));
STATIC_DCL void FDECL(mkinvpos, (XCHAR_P,XCHAR_P,int));
STATIC_DCL void FDECL(mk_knox_portal, (XCHAR_P,XCHAR_P));

#define create_vault()	create_room(-1, -1, 2, 2, -1, -1, VAULT, TRUE)
#define init_vault()	vault_x = -1
#define do_vault()	(vault_x != -1)
static xchar		vault_x, vault_y;
static boolean made_branch;	/* used only during level creation */

/* Args must be (const genericptr) so that qsort will always be happy. */

STATIC_PTR int CFDECLSPEC
do_comp(vx,vy)
const genericptr vx;
const genericptr vy;
{
#ifdef LINT
/* lint complains about possible pointer alignment problems, but we know
   that vx and vy are always properly aligned. Hence, the following
   bogus definition:
*/
	return (vx == vy) ? 0 : -1;
#else
	register const struct mkroom *x, *y;

	x = (const struct mkroom *)vx;
	y = (const struct mkroom *)vy;
	if(x->lx < y->lx) return(-1);
	return(x->lx > y->lx);
#endif /* LINT */
}

STATIC_OVL void
finddpos(cc, xl,yl,xh,yh)
coord *cc;
xchar xl,yl,xh,yh;
{
	register xchar x, y;

	x = (xl == xh) ? xl : (xl + rn2(xh-xl+1));
	y = (yl == yh) ? yl : (yl + rn2(yh-yl+1));
	if(okdoor(x, y))
		goto gotit;

	for(x = xl; x <= xh; x++) for(y = yl; y <= yh; y++)
		if(okdoor(x, y))
			goto gotit;

	for(x = xl; x <= xh; x++) for(y = yl; y <= yh; y++)
		if(IS_DOOR(levl[x][y].typ) || levl[x][y].typ == SDOOR)
			goto gotit;
	/* cannot find something reasonable -- strange */
	x = xl;
	y = yh;
gotit:
	cc->x = x;
	cc->y = y;
	return;
}

void
sort_rooms()
{
#if defined(SYSV) || defined(DGUX)
	qsort((genericptr_t) rooms, (unsigned)nroom, sizeof(struct mkroom), do_comp);
#else
	qsort((genericptr_t) rooms, nroom, sizeof(struct mkroom), do_comp);
#endif
}

STATIC_OVL void
do_room_or_subroom(croom, lowx, lowy, hix, hiy, lit, rtype, special, is_room)
    register struct mkroom *croom;
    int lowx, lowy;
    register int hix, hiy;
    boolean lit;
    schar rtype;
    boolean special;
    boolean is_room;
{
	register int x, y;
	struct rm *lev;

	/* locations might bump level edges in wall-less rooms */
	/* add/subtract 1 to allow for edge locations */
	if(!lowx) lowx++;
	if(!lowy) lowy++;
	if(hix >= COLNO-1) hix = COLNO-2;
	if(hiy >= ROWNO-1) hiy = ROWNO-2;

	if(lit) {
		for(x = lowx-1; x <= hix+1; x++) {
			lev = &levl[x][max(lowy-1,0)];
			for(y = lowy-1; y <= hiy+1; y++)
				lev++->lit = 1;
		}
		croom->rlit = 1;
	} else
		croom->rlit = 0;

	croom->lx = lowx;
	croom->hx = hix;
	croom->ly = lowy;
	croom->hy = hiy;
	croom->rtype = rtype;
	croom->doorct = 0;
	/* if we're not making a vault, doorindex will still be 0
	 * if we are, we'll have problems adding niches to the previous room
	 * unless fdoor is at least doorindex
	 */
	croom->fdoor = doorindex;
	croom->irregular = FALSE;

	croom->nsubrooms = 0;
	croom->sbrooms[0] = (struct mkroom *) 0;
	if (!special) {
	    for(x = lowx-1; x <= hix+1; x++)
		for(y = lowy-1; y <= hiy+1; y += (hiy-lowy+2)) {
		    levl[x][y].typ = HWALL;
		    levl[x][y].horizontal = 1;	/* For open/secret doors. */
		}
	    for(x = lowx-1; x <= hix+1; x += (hix-lowx+2))
		for(y = lowy; y <= hiy; y++) {
		    levl[x][y].typ = VWALL;
		    levl[x][y].horizontal = 0;	/* For open/secret doors. */
		}
	    for(x = lowx; x <= hix; x++) {
		lev = &levl[x][lowy];
		for(y = lowy; y <= hiy; y++)
		    lev++->typ = ROOM;
	    }
	    if (is_room) {
		levl[lowx-1][lowy-1].typ = TLCORNER;
		levl[hix+1][lowy-1].typ = TRCORNER;
		levl[lowx-1][hiy+1].typ = BLCORNER;
		levl[hix+1][hiy+1].typ = BRCORNER;
		wallification(lowx-1, lowy-1, hix+1, hiy+1);
	    } else {	/* a subroom */
		wallification(lowx, lowy, hix, hiy); /* this is bugs */
	    }
	}
}


void
add_room(lowx, lowy, hix, hiy, lit, rtype, special)
register int lowx, lowy, hix, hiy;
boolean lit;
schar rtype;
boolean special;
{
	register struct mkroom *croom;

	croom = &rooms[nroom];
	do_room_or_subroom(croom, lowx, lowy, hix, hiy, lit,
					    rtype, special, (boolean) TRUE);
	croom++;
	croom->hx = -1;
	nroom++;
}

void
add_subroom(proom, lowx, lowy, hix, hiy, lit, rtype, special)
struct mkroom *proom;
register int lowx, lowy, hix, hiy;
boolean lit;
schar rtype;
boolean special;
{
	register struct mkroom *croom;

	croom = &subrooms[nsubroom];
	do_room_or_subroom(croom, lowx, lowy, hix, hiy, lit,
					    rtype, special, (boolean) FALSE);
	proom->sbrooms[proom->nsubrooms++] = croom;
	croom++;
	croom->hx = -1;
	nsubroom++;
}


boolean
not_enough_rooms()
{
    int x,y;
    long c = 0;

    if (nroom < 2) return TRUE;

    for (x = 1; x < COLNO; x++)
	for (y = 0; y < ROWNO; y++)
	    if (levl[x][y].roomno) c++;

    return (c*5 < (COLNO*ROWNO));
}

struct _rndvault {
    char *fname;
    long freq;
    struct _rndvault *next;
};
struct _rndvault_gen {
    int n_vaults;
    long total_freq;
    struct _rndvault *vaults;
};

struct _rndvault_gen *rndvault_gen = NULL;

void
rndvault_gen_load()
{
    if (!rndvault_gen) {
	dlb *fd;
	char line[BUFSZ];
	char fnamebuf[64];
	long frq;
	fd = dlb_fopen("vaults.dat", "r");
        if (!fd) return;

	rndvault_gen = (struct _rndvault_gen *) alloc(sizeof(struct _rndvault_gen));
	if (!rndvault_gen) goto bailout;

	rndvault_gen->n_vaults = 0;
	rndvault_gen->total_freq = 0;
	rndvault_gen->vaults = NULL;

	while (dlb_fgets(line, sizeof line, fd)) {
	    struct _rndvault *vlt = (struct _rndvault *) alloc(sizeof(struct _rndvault));
	    fnamebuf[0] = '\0';
	    if (sscanf(line, "%ld %63s", &frq, fnamebuf) == 2) {
		if (frq < 1) frq = 1;
		vlt->freq = frq;
		vlt->fname = strdup(fnamebuf);
		vlt->next = rndvault_gen->vaults;
		rndvault_gen->vaults = vlt;
		rndvault_gen->n_vaults++;
		rndvault_gen->total_freq += frq;
	    }
	}

    bailout:
        (void)dlb_fclose(fd);
    }
}

char *
rndvault_getname()
{
    if (!rndvault_gen) rndvault_gen_load();
    if (rndvault_gen) {
	long frq = rn2(rndvault_gen->total_freq);
	struct _rndvault *tmp = rndvault_gen->vaults;
	while (tmp && ((frq -= tmp->freq) > 0)) tmp = tmp->next;
	if (tmp && tmp->fname)
	    return tmp->fname;
	return "vlt-0000";
    }
}


STATIC_OVL void
makerooms()
{
	boolean tried_vault = FALSE;

	/* make rooms until satisfied */
	while (nroom < MAXNROFROOMS && not_enough_rooms()) {
		if(nroom >= (MAXNROFROOMS/6) && rn2(2) && !tried_vault) {
			tried_vault = TRUE;
			if (create_vault()) {
				vault_x = rooms[nroom].lx;
				vault_y = rooms[nroom].ly;
				rooms[nroom].hx = -1;
			}
		} else {
		    char protofile[64];
		    Sprintf(protofile, "%s", rndvault_getname());
		    Strcat(protofile, LEV_EXT);
		    in_mk_rndvault = TRUE;
		    (void) load_special(protofile);
		    in_mk_rndvault = FALSE;
		}
	}
	return;
}

STATIC_OVL void
join(a,b,nxcor)
register int a, b;
boolean nxcor;
{
	coord cc,tt, org, dest;
	register xchar tx, ty, xx, yy;
	register struct mkroom *croom, *troom;
	register int dx, dy;

	croom = &rooms[a];
	troom = &rooms[b];

	/* find positions cc and tt for doors in croom and troom
	   and direction for a corridor between them */

	if(troom->hx < 0 || croom->hx < 0 || doorindex >= DOORMAX) return;
	if(troom->lx > croom->hx) {
		dx = 1;
		dy = 0;
		xx = croom->hx+1;
		tx = troom->lx-1;
		finddpos(&cc, xx, croom->ly, xx, croom->hy);
		finddpos(&tt, tx, troom->ly, tx, troom->hy);
	} else if(troom->hy < croom->ly) {
		dy = -1;
		dx = 0;
		yy = croom->ly-1;
		finddpos(&cc, croom->lx, yy, croom->hx, yy);
		ty = troom->hy+1;
		finddpos(&tt, troom->lx, ty, troom->hx, ty);
	} else if(troom->hx < croom->lx) {
		dx = -1;
		dy = 0;
		xx = croom->lx-1;
		tx = troom->hx+1;
		finddpos(&cc, xx, croom->ly, xx, croom->hy);
		finddpos(&tt, tx, troom->ly, tx, troom->hy);
	} else {
		dy = 1;
		dx = 0;
		yy = croom->hy+1;
		ty = troom->ly-1;
		finddpos(&cc, croom->lx, yy, croom->hx, yy);
		finddpos(&tt, troom->lx, ty, troom->hx, ty);
	}
	xx = cc.x;
	yy = cc.y;
	tx = tt.x - dx;
	ty = tt.y - dy;
	if(nxcor && levl[xx+dx][yy+dy].typ)
		return;
	if (okdoor(xx,yy) || !nxcor)
	    dodoor(xx,yy,croom);

	org.x  = xx+dx; org.y  = yy+dy;
	dest.x = tx; dest.y = ty;

	if (!dig_corridor(&org, &dest, nxcor,
			level.flags.arboreal ? ROOM : CORR, STONE))
	    return;

	/* we succeeded in digging the corridor */
	if (okdoor(tt.x, tt.y) || !nxcor)
	    dodoor(tt.x, tt.y, troom);

	if(smeq[a] < smeq[b])
		smeq[b] = smeq[a];
	else
		smeq[a] = smeq[b];
}

void
makecorridors(style)
int style;
{
	int a, b, i;
	boolean any = TRUE;

	if (style == -1) style = rn2(4);

	switch (style) {

	default: /* vanilla style */
	for(a = 0; a < nroom-1; a++) {
		join(a, a+1, FALSE);
		if(!rn2(50)) break; /* allow some randomness */
	}
	for(a = 0; a < nroom-2; a++)
	    if(smeq[a] != smeq[a+2])
		join(a, a+2, FALSE);
	for(a = 0; any && a < nroom; a++) {
	    any = FALSE;
	    for(b = 0; b < nroom; b++)
		if(smeq[a] != smeq[b]) {
		    join(a, b, FALSE);
		    any = TRUE;
		}
	}
	if(nroom > 2)
	    for(i = rn2(nroom) + 4; i; i--) {
		a = rn2(nroom);
		b = rn2(nroom-2);
		if(b >= a) b += 2;
		join(a, b, TRUE);
	    }
	break;
	case 1: /* at least one corridor leaves from each room and goes to random room */
	    if (nroom > 1) {
		int cnt = 0;
		for (a = 0; a < nroom; a++) {
		    do {
			b = rn2(nroom-1);
		    } while (((a == b) || (rooms[b].doorct)) && cnt++ < 100);
		    if (cnt >= 100) {
			for (b = 0; b < nroom-1; b++)
			    if (!rooms[b].doorct && (a != b)) break;
		    }
		    if (a == b) b++;
		    join(a, b, FALSE);
		}
	    }
	    break;
	case 2: /* circular path: room1 -> room2 -> room3 -> ... -> room1  */
	    if (nroom > 1) {
		for (a = 0; a < nroom; a++) {
		    b = (a + 1) % nroom;
		    join(a, b, FALSE);
		}
	    }
	    break;
	case 3: /* all roads lead to rome. or to the first room. */
	    if (nroom > 1) {
		b = 0;
		for (a = 1; a < nroom; a++) {
		    join(a, b, FALSE);
		}
	    }
	    break;
	}
}

void
add_door(x,y,aroom)
register int x, y;
register struct mkroom *aroom;
{
	register struct mkroom *broom;
	register int tmp;

	aroom->doorct++;
	broom = aroom+1;
	if(broom->hx < 0)
		tmp = doorindex;
	else
		for(tmp = doorindex; tmp > broom->fdoor; tmp--)
			doors[tmp] = doors[tmp-1];
	doorindex++;
	doors[tmp].x = x;
	doors[tmp].y = y;
	for( ; broom->hx >= 0; broom++) broom->fdoor++;
}

STATIC_OVL void
dosdoor(x,y,aroom,type)
register xchar x, y;
register struct mkroom *aroom;
register int type;
{
	boolean shdoor = ((*in_rooms(x, y, SHOPBASE))? TRUE : FALSE);

	if(!IS_WALL(levl[x][y].typ)) /* avoid SDOORs on already made doors */
		type = DOOR;
	levl[x][y].typ = type;
	if(type == DOOR) {
	    if(!rn2(3)) {      /* is it a locked door, closed, or a doorway? */
		if(!rn2(5))
		    levl[x][y].doormask = D_ISOPEN;
		else if(!rn2(6))
		    levl[x][y].doormask = D_LOCKED;
		else
		    levl[x][y].doormask = D_CLOSED;

		if (levl[x][y].doormask != D_ISOPEN && !shdoor &&
		    level_difficulty() >= 5 && !rn2(25))
		    levl[x][y].doormask |= D_TRAPPED;
	    } else
#ifdef STUPID
		if (shdoor)
			levl[x][y].doormask = D_ISOPEN;
		else
			levl[x][y].doormask = D_NODOOR;
#else
		levl[x][y].doormask = (shdoor ? D_ISOPEN : D_NODOOR);
#endif
	    if(levl[x][y].doormask & D_TRAPPED) {
		struct monst *mtmp;

		if (level_difficulty() >= 9 && !rn2(5) &&
		   !((mvitals[PM_SMALL_MIMIC].mvflags & G_GONE) &&
		     (mvitals[PM_LARGE_MIMIC].mvflags & G_GONE) &&
		     (mvitals[PM_GIANT_MIMIC].mvflags & G_GONE))) {
		    /* make a mimic instead */
		    levl[x][y].doormask = D_NODOOR;
		    mtmp = makemon(mkclass(S_MIMIC,0), x, y, NO_MM_FLAGS);
		    if (mtmp)
			set_mimic_sym(mtmp);
		}
	    }
	    /* newsym(x,y); */
	} else { /* SDOOR */
		if(shdoor || !rn2(5))	levl[x][y].doormask = D_LOCKED;
		else			levl[x][y].doormask = D_CLOSED;

		if(!shdoor && level_difficulty() >= 4 && !rn2(20))
		    levl[x][y].doormask |= D_TRAPPED;
	}

	add_door(x,y,aroom);
}

STATIC_OVL boolean
place_niche(aroom,dy,xx,yy)
register struct mkroom *aroom;
int *dy, *xx, *yy;
{
	coord dd;

	if(rn2(2)) {
	    *dy = 1;
	    finddpos(&dd, aroom->lx, aroom->hy+1, aroom->hx, aroom->hy+1);
	} else {
	    *dy = -1;
	    finddpos(&dd, aroom->lx, aroom->ly-1, aroom->hx, aroom->ly-1);
	}
	*xx = dd.x;
	*yy = dd.y;
	return((boolean)((isok(*xx,*yy+*dy) && levl[*xx][*yy+*dy].typ == STONE)
	    && (isok(*xx,*yy-*dy) && !IS_POOL(levl[*xx][*yy-*dy].typ)
				  && !IS_FURNITURE(levl[*xx][*yy-*dy].typ))));
}

/* there should be one of these per trap, in the same order as trap.h */
static NEARDATA const char *trap_engravings[TRAPNUM] = {
			(char *)0, (char *)0, (char *)0, (char *)0, (char *)0,
			(char *)0, (char *)0, (char *)0, (char *)0, (char *)0,
			(char *)0, (char *)0, (char *)0, (char *)0,
			/* 14..16: trap door, teleport, level-teleport */
			"Vlad was here", "ad aerarium", "ad aerarium",
			(char *)0, (char *)0, (char *)0, (char *)0, (char *)0,
			(char *)0, (char *)0,
};

STATIC_OVL void
makeniche(trap_type)
int trap_type;
{
	register struct mkroom *aroom;
	register struct rm *rm;
	register int vct = 8;
	int dy, xx, yy;
	register struct trap *ttmp;

	if(doorindex < DOORMAX)
	  while(vct--) {
	    aroom = &rooms[rn2(nroom)];
	    if(aroom->rtype != OROOM) continue;	/* not an ordinary room */
	    if(aroom->doorct == 1 && rn2(5)) continue;
	    if(!place_niche(aroom,&dy,&xx,&yy)) continue;

	    rm = &levl[xx][yy+dy];
	    if(trap_type || !rn2(4)) {

		rm->typ = SCORR;
		if(trap_type) {
		    if((trap_type == HOLE || trap_type == TRAPDOOR)
			&& !Can_fall_thru(&u.uz))
			trap_type = ROCKTRAP;
		    ttmp = maketrap(xx, yy+dy, trap_type);
		    if (ttmp) {
			if (trap_type != ROCKTRAP) ttmp->once = 1;
			if (trap_engravings[trap_type]) {
				if (level.flags.vault_is_aquarium) {
					make_engr_at(xx, yy-dy,"ad aquarium",0L, DUST);
				} else {
			    make_engr_at(xx, yy-dy, trap_engravings[trap_type], 0L, DUST);
				}
			    wipe_engr_at(xx, yy-dy, 5); /* age it a little */
			}
		    }
		}
		dosdoor(xx, yy, aroom, SDOOR);
	    } else {
		rm->typ = CORR;
		if(rn2(7)) {
		    dosdoor(xx, yy, aroom, rn2(5) ? SDOOR : DOOR);
		    /* now and then someone has left something in the closet */
		    if (!rn2(14)) (void) mkobj_at(0, xx, yy+dy, TRUE);
		    else if (!rn2(9)) {
			/* a skeleton: someone who hid here and was never
			   found.  Deep down it is the monster, asleep
			   (with whatever it kept); higher up it is old
			   bones: the skull and a long-dead corpse */
			if (level_difficulty() >= 10) {
			    struct monst *sk = makemon(&mons[PM_SKELETON],
						       xx, yy+dy, NO_MM_FLAGS);

			    if (sk) {
				sk->msleeping = 1;
				if (!rn2(2)) (void) mkobj_at(0, xx, yy+dy, TRUE);
			    }
			} else {
			    struct obj *bones =
				mkcorpstat(CORPSE, (struct monst *)0,
					   mkclass(S_HUMAN, 0), xx, yy+dy, TRUE);

			    if (bones) bones->age -= 500L;	/* long dead */
			    (void) mkcorpstat(SKULL, (struct monst *)0,
					      mkclass(S_HUMAN, 0), xx, yy+dy, TRUE);
			}
		    }
		} else {
		    if (!rn2(2) && IS_WALL(levl[xx][yy].typ)) {
			levl[xx][yy].typ = IRONBARS;
			if (rn2(3))
			    (void) mkcorpstat(rn2(2) ? CORPSE : SKULL,
					      (struct monst *)0,
					      mkclass(S_HUMAN, 0),
					      xx, yy+dy, TRUE);
		    }
		    if (!level.flags.noteleport)
			(void) mksobj_at(SCR_TELEPORTATION,
					 xx, yy+dy, TRUE, FALSE);
		    if (!rn2(3)) (void) mkobj_at(0, xx, yy+dy, TRUE);
		}
	    }
	    return;
	}
}

/* replaces horiz/vert walls with iron bars,
   iff there's no door next to the place, and there's space
   on the other side of the wall */
void
make_ironbarwalls(chance)
     int chance;
{
    xchar x,y;

    if (chance < 1) return;

    for (x = 1; x < COLNO-1; x++) {
	for(y = 1; y < ROWNO-1; y++) {
	    schar typ = levl[x][y].typ;
	    if (typ == HWALL) {
		if ((IS_WALL(levl[x-1][y].typ) || levl[x-1][y].typ == IRONBARS) &&
		    (IS_WALL(levl[x+1][y].typ) || levl[x+1][y].typ == IRONBARS) &&
		    SPACE_POS(levl[x][y-1].typ) && SPACE_POS(levl[x][y+1].typ) &&
		    rn2(100) < chance)
		    levl[x][y].typ = IRONBARS;
	    } else if (typ == VWALL) {
		if ((IS_WALL(levl[x][y-1].typ) || levl[x][y-1].typ == IRONBARS) &&
		    (IS_WALL(levl[x][y+1].typ) || levl[x][y+1].typ == IRONBARS) &&
		    SPACE_POS(levl[x-1][y].typ) && SPACE_POS(levl[x+1][y].typ) &&
		    rn2(100) < chance)
		    levl[x][y].typ = IRONBARS;
	    }
	}
    }
}


STATIC_OVL void
make_niches()
{
	register int ct = rnd((nroom>>1) + 1), dep = depth(&u.uz);

	boolean	ltptr = (!level.flags.noteleport && dep > 15),
		vamp = (dep > 5 && dep < 25);

	while(ct--) {
		if (ltptr && !rn2(6)) {
			ltptr = FALSE;
			makeniche(LEVEL_TELEP);
		} else if (vamp && !rn2(6)) {
			vamp = FALSE;
			makeniche(TRAPDOOR);
		} else	makeniche(NO_TRAP);
	}
}

STATIC_OVL void
makevtele()
{
	makeniche(TELEP_TRAP);
}

/* clear out various globals that keep information on the current level.
 * some of this is only necessary for some types of levels (maze, normal,
 * special) but it's easier to put it all in one place than make sure
 * each type initializes what it needs to separately.
 */
STATIC_OVL void
clear_level_structures()
{
	static struct rm zerorm = { cmap_to_glyph(S_stone),
						0, 0, 0, 0, 0, 0, 0, 0 };
	register int x,y;
	register struct rm *lev;

	for(x=0; x<COLNO; x++) {
	    lev = &levl[x][0];
	    for(y=0; y<ROWNO; y++) {
		*lev++ = zerorm;
#ifdef MICROPORT_BUG
		level.objects[x][y] = (struct obj *)0;
		level.monsters[x][y] = (struct monst *)0;
#endif
	    }
	}
#ifndef MICROPORT_BUG
	(void) memset((genericptr_t)level.objects, 0, sizeof(level.objects));
	(void) memset((genericptr_t)level.monsters, 0, sizeof(level.monsters));
#endif
	level.objlist = (struct obj *)0;
	level.buriedobjlist = (struct obj *)0;
	level.monlist = (struct monst *)0;
	level.damagelist = (struct damage *)0;
	level.mon_gen = (struct mon_gen_override *)0;
	level.sounds = NULL;

	level.flags.nfountains = 0;
	level.flags.nsinks = 0;
	level.flags.has_shop = 0;
	level.flags.has_vault = 0;
	level.flags.has_zoo = 0;
	level.flags.has_court = 0;
	level.flags.has_morgue = level.flags.graveyard = 0;
	level.flags.has_beehive = 0;
	level.flags.has_barracks = 0;
	level.flags.has_temple = 0;
	level.flags.has_swamp = 0;
	level.flags.noteleport = 0;
	level.flags.hardfloor = 0;
	level.flags.nommap = 0;
	level.flags.hero_memory = 1;
	level.flags.shortsighted = 0;
	level.flags.arboreal = 0;
	level.flags.is_maze_lev = 0;
	level.flags.is_cavernous_lev = 0;
	level.flags.stormy = 0;

	nroom = 0;
	rooms[0].hx = -1;
	nsubroom = 0;
	subrooms[0].hx = -1;
	doorindex = 0;
	init_rect();
	init_vault();
	xdnstair = ydnstair = xupstair = yupstair = 0;
	sstairs.sx = sstairs.sy = 0;
	xdnladder = ydnladder = xupladder = yupladder = 0;
	made_branch = FALSE;
	clear_regions();
}

/*
 * Bonus items (NetHack 5.0): one ordinary room on each level is chosen to
 * hold a bonus item, if there is one.
 *  a) on the level with the Gnomish Mines branch: a fairly filling
 *     comestible, always;
 *  b) on levels above the Oracle in the main dungeon: a "supply chest"
 *     holding an early-game survivability item, SUPPLY_CHEST_CHANCE in 4
 *     (5.0 uses 2/3 of the time; here a little more often).
 * Returns TRUE if a supply chest was made, so that the room does not also
 * get an ordinary box.
 */
#define SUPPLY_CHEST_CHANCE 3	/* 3 in 4 levels above the Oracle */

STATIC_OVL boolean
mk_bonus_item(croom)
struct mkroom *croom;
{
	coord pos;
	branch *br = Is_branchlev(&u.uz);

	if (!somexyspace(croom, &pos, 0)) return FALSE;

	if (br && u.uz.dnum != mines_dnum &&
		(br->end1.dnum == mines_dnum || br->end2.dnum == mines_dnum)) {
	    (void) mksobj_at((rn2(5) < 3) ? FOOD_RATION :
			     rn2(2) ? CRAM_RATION : LEMBAS_WAFER,
			     pos.x, pos.y, TRUE, FALSE);
	} else if (u.uz.dnum == oracle_level.dnum &&
		   u.uz.dlevel < oracle_level.dlevel &&
		   rn2(4) < SUPPLY_CHEST_CHANCE) {
	    static const int supply_items[] = {
		POT_EXTRA_HEALING, POT_SPEED, POT_GAIN_ENERGY,
		SCR_ENCHANT_WEAPON, SCR_ENCHANT_ARMOR, SCR_CONFUSE_MONSTER,
		SCR_SCARE_MONSTER, SCR_IDENTIFY, WAN_DIGGING, SPE_HEALING
	    };
	    static const int extra_classes[] = {
		FOOD_CLASS, WEAPON_CLASS, ARMOR_CLASS, GEM_CLASS,
		SCROLL_CLASS, POTION_CLASS, RING_CLASS,
		SPBOOK_CLASS, SPBOOK_CLASS, SPBOOK_CLASS
	    };
	    struct obj *otmp, *chest;
	    int otyp, tryct = 0;
	    boolean cursed;

	    /* twice as likely a chest as a large box (the other way round
	       from ordinary boxes), and usually locked */
	    chest = mksobj_at(rn2(3) ? CHEST : LARGE_BOX, pos.x, pos.y,
			      FALSE, FALSE);
	    chest->olocked = !!rn2(6);

	    do {
		/* half of the time a potion of healing, half of those two */
		otyp = rn2(2) ? POT_HEALING :
			supply_items[rn2(SIZE(supply_items))];
		otmp = mksobj(otyp, TRUE, FALSE);
		if (otyp == POT_HEALING && rn2(2)) {
		    otmp->quan = 2;
		    otmp->owt = weight(otmp);
		}
		cursed = otmp->cursed;
		(void) add_to_container(chest, otmp);
		if (++tryct == 50) break;
		/* at least one noncursed item, and a small chance of more;
		   a cursed one is kept but another is rolled for */
	    } while (cursed || !rn2(5));

	    /* maybe a random item as well, favouring low-level spellbooks;
	       no tools, since a chest does not fit in a chest */
	    if (rn2(3)) {
		int oclass = extra_classes[rn2(SIZE(extra_classes))];

		otmp = mkobj(oclass, FALSE);
		if (oclass == SPBOOK_CLASS) {
		    int pass, maxpass = (depth(&u.uz) > 2) ? 2 : 3;

		    for (pass = 1; pass <= maxpass; ++pass) {
			struct obj *o2 = mkobj(oclass, FALSE);

			if (objects[otmp->otyp].oc_level <=
				objects[o2->otyp].oc_level) {
			    dealloc_obj(o2);
			} else {
			    dealloc_obj(otmp);
			    otmp = o2;
			}
		    }
		}
		(void) add_to_container(chest, otmp);
	    }
	    chest->owt = weight(chest);
	    return TRUE;
	}
	return FALSE;
}


/*
 * On the first few levels the way to the stairs down must not hide behind a
 * secret door or corridor (or be missing altogether, which the corridor
 * code allows now and then): a new hero with no food should not starve
 * while searching for it.  After the level is laid out, look for a route
 * from the up stairs to each way down; if the plain squares do not make
 * one, reveal the secret squares on the shortest route that uses them, and
 * if even those do not, dig corridors until there is a route.
 */
#define EARLY_ROUTE_DEPTH 4

STATIC_OVL boolean
stair_route(sx, sy, tx, ty, mode, reveal)
int sx, sy, tx, ty;
int mode;	/* 0: plain squares; 1: and secret doors and corridors;
		   2: and trees and hedges (which can be cut down) */
boolean reveal;
{
	static char seen[COLNO][ROWNO];
	static int qx[COLNO*ROWNO], qy[COLNO*ROWNO], par[COLNO*ROWNO];
	int h = 0, t = 0, x, y, dx, dy, nx, ny, i, end = -1;

	(void) memset((genericptr_t) seen, 0, sizeof seen);
	seen[sx][sy] = 1;
	qx[t] = sx; qy[t] = sy; par[t++] = -1;
	while (h < t && end < 0) {
	    i = h++;
	    x = qx[i]; y = qy[i];
	    if (x == tx && y == ty) { end = i; break; }
	    for (dx = -1; dx <= 1; dx++) for (dy = -1; dy <= 1; dy++) {
		if (!dx && !dy) continue;
		nx = x + dx; ny = y + dy;
		if (!isok(nx, ny) || seen[nx][ny]) continue;
		if (!ACCESSIBLE(levl[nx][ny].typ) &&
		    !(mode >= 1 && (levl[nx][ny].typ == SDOOR ||
				    levl[nx][ny].typ == SCORR)) &&
		    !(mode >= 2 && (levl[nx][ny].typ == TREE ||
				    levl[nx][ny].typ == HEDGE)))
		    continue;
		/* no diagonal steps into or out of a real door */
		if (dx && dy &&
		    (levl[nx][ny].typ == SDOOR || levl[x][y].typ == SDOOR ||
		     (IS_DOOR(levl[nx][ny].typ) &&
		      (levl[nx][ny].doormask & ~(D_NODOOR|D_BROKEN))) ||
		     (IS_DOOR(levl[x][y].typ) &&
		      (levl[x][y].doormask & ~(D_NODOOR|D_BROKEN)))))
		    continue;
		seen[nx][ny] = 1;
		qx[t] = nx; qy[t] = ny; par[t++] = i;
	    }
	}
	if (end < 0) return FALSE;
	if (reveal) {
	    for (i = end; i >= 0; i = par[i]) {
		x = qx[i]; y = qy[i];
		if (levl[x][y].typ == TREE || levl[x][y].typ == HEDGE) {
		    levl[x][y].typ = ROOM;
		} else if (levl[x][y].typ == SCORR) {
		    levl[x][y].typ = CORR;
		} else if (levl[x][y].typ == SDOOR) {
		    levl[x][y].typ = DOOR;
		    if (!(levl[x][y].doormask & (D_CLOSED|D_LOCKED)))
			levl[x][y].doormask = D_CLOSED;
		}
	    }
	}
	return TRUE;
}

STATIC_OVL void
ensure_stair_route_to(tx, ty, troom)
int tx, ty;
struct mkroom *troom;
{
	int a, b, k, tries;

	if (!tx || !xupstair || !upstairs_room || !troom) return;
	if (stair_route(xupstair, yupstair, tx, ty, 0, FALSE)) return;
	if (stair_route(xupstair, yupstair, tx, ty, 1, TRUE)) return;
	/* a tree or hedge across a narrow room: cut it down */
	if (stair_route(xupstair, yupstair, tx, ty, 2, TRUE)) return;

	/* cut off: dig a corridor between the two rooms, or through another */
	a = (int) (upstairs_room - rooms);
	b = (int) (troom - rooms);
	for (tries = 0; tries < 3; tries++) {
	    join(a, b, FALSE);
	    if (stair_route(xupstair, yupstair, tx, ty, 2, TRUE)) return;
	    join(b, a, FALSE);
	    if (stair_route(xupstair, yupstair, tx, ty, 2, TRUE)) return;
	}
	for (k = 0; k < nroom; k++) {
	    if (k == a || k == b || rooms[k].rtype == VAULT) continue;
	    join(a, k, FALSE);
	    join(k, b, FALSE);
	    if (stair_route(xupstair, yupstair, tx, ty, 2, TRUE)) return;
	}

	/* still cut off: put the stairs down where the up stairs can reach */
	if (troom == dnstairs_room && tx == xdnstair && ty == ydnstair) {
	    int start = rn2(nroom);
	    coord pos;

	    for (k = 0; k < nroom; k++) {
		struct mkroom *croom = &rooms[(start + k) % nroom];

		if (croom->rtype != OROOM || croom == troom) continue;
		if (!somexy(croom, &pos) || levl[pos.x][pos.y].typ != ROOM ||
		    (pos.x == xupstair && pos.y == yupstair))
		    continue;
		if (!stair_route(xupstair, yupstair, pos.x, pos.y,
				 2, TRUE))
		    continue;
		levl[tx][ty].typ = ROOM;
		levl[tx][ty].ladder = 0;
		mkstairs(pos.x, pos.y, 0, croom);
		return;
	    }
	}
}

STATIC_OVL void
ensure_stair_routes()
{
	if (depth(&u.uz) > EARLY_ROUTE_DEPTH) return;
	ensure_stair_route_to(xdnstair, ydnstair, dnstairs_room);
	if (sstairs.sx && !sstairs.up)
	    ensure_stair_route_to(sstairs.sx, sstairs.sy, sstairs_room);
}

STATIC_OVL void
makelevel()
{
	register struct mkroom *croom, *troom;
	register int tryct;
	register int x, y, i;
	struct monst *tmonst;	/* always put a web with a spider */
	branch *branchp;
	int room_threshold, boxtype;
	boolean skip_box;
	struct mkroom *bonus_room;
	coord pos;

	if(wiz1_level.dlevel == 0) init_dungeons();
	oinit();	/* assign level dependent obj probabilities */
	clear_level_structures();

	{
	    register s_level *slev = Is_special(&u.uz);

	    /* check for special levels */
#ifdef REINCARNATION
	    if (slev && !Is_rogue_level(&u.uz))
#else
	    if (slev)
#endif
	    {
		    makemaz(slev->proto);
		    return;
	    } else if (dungeons[u.uz.dnum].proto[0]) {
		    makemaz("");
		    return;
	    } else if (In_mines(&u.uz)) {
		    makemaz("minefill");
		    return;
	    } else if (In_realm(&u.uz)) {
		    makemaz("merofill");
		    return;
	    } else if (In_quest(&u.uz)) {
		    char	fillname[9];
		    s_level	*loc_lev;

		    Sprintf(fillname, "%s-loca", urole.filecode);
		    loc_lev = find_level(fillname);

		    Sprintf(fillname, "%s-fil", urole.filecode);
		    Strcat(fillname,
			   (u.uz.dlevel < loc_lev->dlevel.dlevel) ? "a" : "b");
		    makemaz(fillname);
		    return;
	    } else if (In_hell(&u.uz)) {
		/* (the filler levels between Medusa and the Castle used to be
		   mazes four times in five; they are ordinary rooms-and-
		   corridors levels now) */
			 /* The vibrating square code is hardcoded into mkmaze --
			  * rather than fiddle around trying to port it to a 'generalist'
			  * sort of level, just go ahead and let the VS level be a maze */
			 if (!Invocation_lev(&u.uz)) {
				makemaz("hellfill");
			 } else {
				 makemaz("");
			 }
		    return;
	    }
	}

	/* otherwise, fall through - it's a "regular" level. */

#ifdef REINCARNATION
	if (Is_rogue_level(&u.uz)) {
		makeroguerooms();
		makerogueghost();
	} else
#endif
		makerooms();
	sort_rooms();

	/* construct stairs (up and down in different rooms if possible) */
	croom = &rooms[rn2(nroom)];
	if (!Is_botlevel(&u.uz)) {
	    if (!somexyspace(croom, &pos, 0)) {
		if (!somexy(croom, &pos)) {
		    pos.x = somex(croom);
		    pos.y = somey(croom);
		}
	    }
	    mkstairs(pos.x,pos.y, 0, croom);	/* down */
	}
	if (nroom > 1) {
	    troom = croom;
	    croom = &rooms[rn2(nroom-1)];
	    if (croom == troom) croom++;
	}

	if (u.uz.dlevel != 1) {
	    if (!somexyspace(croom, &pos, 0)) {
		if (!somexy(croom, &pos)) {
		    pos.x = somex(croom);
		    pos.y = somey(croom);
		}
	    }
	    mkstairs(pos.x, pos.y, 1, croom);	/* up */
	}

	branchp = Is_branchlev(&u.uz);	/* possible dungeon branch */
	room_threshold = branchp ? 4 : 3; /* minimum number of rooms needed
					     to allow a random special room */
#ifdef REINCARNATION
	if (Is_rogue_level(&u.uz)) goto skip0;
#endif
	makecorridors(rn2(10) ? 0 : -1);
	make_niches();

	if (!rn2(5)) make_ironbarwalls(rn2(20) ? rn2(20) : rn2(50));

	/* make a secret treasure vault, not connected to the rest */
	if(do_vault()) {
		xchar w,h;
#ifdef DEBUG
		debugpline("trying to make a vault...");
#endif
		w = 1;
		h = 1;
		if (check_room(&vault_x, &w, &vault_y, &h, TRUE)) {
		    fill_vault:
			add_room(vault_x, vault_y, vault_x+w,
				 vault_y+h, TRUE, VAULT, FALSE);
			level.flags.has_vault = 1;
			++room_threshold;
			fill_room(&rooms[nroom - 1], FALSE);
			mk_knox_portal(vault_x+w, vault_y+h);
			if(!level.flags.noteleport && !rn2(3)) makevtele();
		} else if(not_enough_rooms() && create_vault()) {
			vault_x = rooms[nroom].lx;
			vault_y = rooms[nroom].ly;
			if (check_room(&vault_x, &w, &vault_y, &h, TRUE))
				goto fill_vault;
			else
				rooms[nroom].hx = -1;
		}
	}

    {
		register int u_depth = depth(&u.uz);
		int tmpi = 1;
		while (tmpi < 4 && !rn2(6)) tmpi++;
		/* the following code creates approximately the same number of special rooms
			with the same probabilities as vanilla code.  */
		do {
			switch (rn2(26)) {
				default:
#ifdef WIZARD
					if(wizard && nh_getenv("SHOPTYPE")) mkroom(SHOPBASE); else
#endif
					if (u_depth > 1 && u_depth < depth(&medusa_level) &&
						nroom >= room_threshold && rn2(u_depth) < 5) { mkroom(SHOPBASE); break; }
				case 0:
					if (u_depth > 4 && !rn2(6)) { mkroom(COURT); break; }
				case 1:
					if (u_depth > 5 && !rn2(11) &&
					!(mvitals[PM_LEPRECHAUN].mvflags & G_GONE)) { mkroom(LEPREHALL); break; }
				case 2:
					if (u_depth > 6 && !rn2(12)) { mkroom(ZOO); break; }
				case 3:
					if (u_depth > 8 && !rn2(11)) { mkroom(TEMPLE); break; }
				case 4:
					if (u_depth > 9 && !rn2(15) &&
					!(mvitals[PM_KILLER_BEE].mvflags & G_GONE)) { mkroom(BEEHIVE); break; }
				case 5:
					if (u_depth > 11 && !rn2(25)) { mkroom(MORGUE); break; }
				case 6:
					if (u_depth > 12 && !rn2(27)) { mkroom(ANTHOLE); break; }
				case 7:
					if (u_depth > 14 && !rn2(18) &&
					!(mvitals[PM_SOLDIER].mvflags & G_GONE)) { mkroom(BARRACKS); break; }
				case 8:
					if (u_depth > 15 && !rn2(39)) { mkroom(SWAMP); break; }
				case 9:
					if (u_depth > 16 && !rn2(94) &&
					!(mvitals[PM_COCKATRICE].mvflags & G_GONE)) { mkroom(COCKNEST); break; }
				case 10:
					if (u_depth > 4 && !rn2(24)) { mkroom(TRAPROOM); break; }
				case 11:
					if (u_depth > 4 && !rn2(24)) { mkroom(POOLROOM); break; }
			}
		} while (--tmpi >= 0);
	}

#ifdef REINCARNATION
skip0:
#endif
	/* Place multi-dungeon branch. */
	place_branch(branchp, 0, 0);

	/* the first levels never hide the way down */
	ensure_stair_routes();

	/* choose the one ordinary room that may receive a bonus item */
	{
	    int nord = 0, pick;

	    bonus_room = (struct mkroom *) 0;
	    for (croom = rooms; croom->hx > 0; croom++)
		if (croom->rtype == OROOM) nord++;
	    if (nord) {
		pick = rn2(nord);
		for (croom = rooms; croom->hx > 0; croom++)
		    if (croom->rtype == OROOM && pick-- == 0) {
			bonus_room = croom;
			break;
		    }
	    }
	}

	/* for each room: put things inside */
	for(croom = rooms; croom->hx > 0; croom++) {
	    if (croom->rtype != OROOM && croom->rtype != RNDVAULT) continue;
	    if (croom->rtype == RNDVAULT && !croom->needfill) continue;
		/* rarely, an ordinary room gets a themed fill (NetHack 5.0) */
		if (croom->rtype == OROOM && croom != bonus_room &&
		    !rn2(THEMED_ROOM_CHANCE) &&
		    !has_upstairs(croom) && !has_dnstairs(croom) &&
		    (croom->hx - croom->lx + 1) * (croom->hy - croom->ly + 1) >= 9 &&
		    mkthemedroom(croom))
		    continue;
		/* put a sleeping monster inside */
		/* Note: monster may be on the stairs. This cannot be
		   avoided: maybe the player fell through a trap door
		   while a monster was on the stairs. Conclusion:
		   we have to check for monsters on the stairs anyway. */

		if(u.uhave.amulet || !rn2(3)) {
		    if (somexyspace(croom, &pos, 0)) {
			tmonst = makemon((struct permonst *) 0, pos.x,pos.y,NO_MM_FLAGS);
			if (tmonst && tmonst->data == &mons[PM_GIANT_SPIDER] &&
			    !occupied(pos.x, pos.y))
			    (void) maketrap(pos.x, pos.y, WEB);
		    }
		}
		/* put traps and mimics inside */
		i = 8 - (level_difficulty()/6);
		if (i <= 1) i = 2;
		while (!rn2(i))
		    mktrap(0,0,croom,(coord*)0);
		if (!rn2(3)) {
		    if (somexyspace(croom, &pos, 0))
			(void) mkgold(0L, pos.x, pos.y);
		}
#ifdef REINCARNATION
		if(Is_rogue_level(&u.uz)) goto skip_nonrogue;
#endif
		if(!rn2(10)) mkfount(0,croom);
#ifdef SINKS
		if(!rn2(60)) mksink(croom);
#endif
		if (christmas() && !rn2(20)) mktree(croom);

		if(!rn2(60)) mkaltar(croom);
		i = 80 - (depth(&u.uz) * 2);
		if (i < 2) i = 2;
		if(!rn2(i)) mkgrave(croom);

		if (!croom->rlit && !rn2(15)) mkbrazier(croom);

		/* put statues inside */
		if(!rn2(20)) {
		    if (somexyspace(croom, &pos, 0))
			(void) mkcorpstat(STATUE, (struct monst *)0,
					  (struct permonst *)0,
					  pos.x, pos.y, TRUE);
		}
		/* put box/chest/safe inside;
		 *  40% chance for at least 1 box, regardless of number
		 *  of rooms; about 5 - 7.5% for 2 boxes, least likely
		 *  when few rooms; chance for 3 or more is neglible.
		 *
		 *  Safes only show up below level 15 since they're not unlockable.
		 */
		skip_box = (croom == bonus_room && mk_bonus_item(croom));
		if(!skip_box && !rn2(nroom * 5 / 2)) {
			i = rn2(5);
			if (!i && depth(&u.uz) > 15) {
				boxtype = IRON_SAFE;
			} else if (i > 2) {
				boxtype = CHEST;
			} else {
				boxtype = LARGE_BOX;
			}
			if (somexyspace(croom, &pos, 0))
			    (void) mksobj_at(boxtype, pos.x,pos.y, TRUE, FALSE);
		}

		/* a cauldron now and then, as heavy and out of place as a box
		 * (about half as often as a box turns up) */
		if (!rn2(nroom * 5) && somexyspace(croom, &pos, 0))
		    (void) mksobj_at(CAULDRON, pos.x, pos.y, TRUE, FALSE);

		/* maybe make some graffiti */
		if(!rn2(27 + 3 * abs(depth(&u.uz)))) {
		    char buf[BUFSZ];
		    const char *mesg = random_engraving(buf);
		    if (mesg) {
			if (somexyspace(croom, &pos, 1))
			    make_engr_at(pos.x, pos.y, mesg, 0L, MARK);
		    }
		}

#ifdef REINCARNATION
	skip_nonrogue:
#endif
		/* Boost object generation here slightly so that later when we
		 * start encouraging players to use resources, there _are_ some */
		if(rn2(3)) {
		    if (somexyspace(croom, &pos, 0))
			(void) mkobj_at(0, pos.x,pos.y, TRUE);
		    tryct = 0;
		    while(!rn2(4)) {
			if(++tryct > 100) {
			    impossible("tryct overflow4");
			    break;
			}
			if (somexyspace(croom, &pos, 0))
			    (void) mkobj_at(0, pos.x,pos.y, TRUE);
		    }
		}
	}
}

/*
 *	Place deposits of minerals (gold and misc gems) in the stone
 *	surrounding the rooms on the map.
 *	Also place kelp in water.
 */
STATIC_OVL void
mineralize()
{
	s_level *sp;
	struct obj *otmp;
	int goldprob, gemprob, x, y, cnt;


	/* Place kelp, except on the plane of water */
	if (In_endgame(&u.uz)) return;
	for (x = 2; x < (COLNO - 2); x++)
	    for (y = 1; y < (ROWNO - 1); y++)
		if ((levl[x][y].typ == POOL && !rn2(10)) ||
			(levl[x][y].typ == MOAT && !rn2(30)))
		    (void) mksobj_at(KELP_FROND, x, y, TRUE, FALSE);

	/* determine if it is even allowed;
	   almost all special levels are excluded */
	if (In_hell(&u.uz) || In_V_tower(&u.uz) ||
#ifdef REINCARNATION
		Is_rogue_level(&u.uz) ||
#endif
		level.flags.arboreal ||
		((sp = Is_special(&u.uz)) != 0 && !Is_oracle_level(&u.uz)
					&& (!In_mines(&u.uz) || sp->flags.town)
	    )) return;

	/* basic level-related probabilities */
	goldprob = 20 + depth(&u.uz) / 3;
	gemprob = goldprob / 4;

	/* mines have ***MORE*** goodies - otherwise why mine? */
	if (In_mines(&u.uz)) {
	    goldprob *= 2;
	    gemprob *= 3;
	} else if (In_quest(&u.uz)) {
	    goldprob /= 4;
	    gemprob /= 6;
	}

	/*
	 * Seed rock areas with gold and/or gems.
	 * We use fairly low level object handling to avoid unnecessary
	 * overhead from placing things in the floor chain prior to burial.
	 */
	for (x = 2; x < (COLNO - 2); x++)
	  for (y = 1; y < (ROWNO - 1); y++)
	    if (levl[x][y+1].typ != STONE) {	 /* <x,y> spot not eligible */
		y += 2;		/* next two spots aren't eligible either */
	    } else if (levl[x][y].typ != STONE) { /* this spot not eligible */
		y += 1;		/* next spot isn't eligible either */
	    } else if (!(levl[x][y].wall_info & W_NONDIGGABLE) &&
		  levl[x][y-1].typ   == STONE &&
		  levl[x+1][y-1].typ == STONE && levl[x-1][y-1].typ == STONE &&
		  levl[x+1][y].typ   == STONE && levl[x-1][y].typ   == STONE &&
		  levl[x+1][y+1].typ == STONE && levl[x-1][y+1].typ == STONE) {
		if (rn2(1000) < goldprob) {
		    if ((otmp = mksobj(GOLD_PIECE, FALSE, FALSE)) != 0) {
			otmp->ox = x,  otmp->oy = y;
			otmp->quan = 1L + rnd(goldprob * 3);
			otmp->owt = weight(otmp);
			if (!rn2(3)) add_to_buried(otmp);
			else place_object(otmp, x, y);
		    }
		}
		if (rn2(1000) < gemprob) {
		    for (cnt = rnd(2 + dunlev(&u.uz) / 3); cnt > 0; cnt--)
			if ((otmp = mkobj(GEM_CLASS, FALSE)) != 0) {
			    if (otmp->otyp == ROCK) {
				dealloc_obj(otmp);	/* discard it */
			    } else {
				otmp->ox = x,  otmp->oy = y;
				if (!rn2(3)) add_to_buried(otmp);
				else place_object(otmp, x, y);
			    }
		    }
		}
	    }
}


void
wallwalk_right(x,y,fgtyp,fglit,bgtyp,chance)
     xchar x,y;
     schar fgtyp,fglit,bgtyp;
     int chance;
{
    int sx,sy, nx,ny, dir, cnt;
    schar tmptyp;
    struct rm *lev;
    sx = x;
    sy = y;
    dir = 1;

    if (!isok(x,y)) return;
    if (levl[x][y].typ != bgtyp) return;

    do {
	if (!t_at(x,y) && !bydoor(x,y) && levl[x][y].typ == bgtyp && (chance >= rn2(100))) {
	    SET_TYPLIT(x,y, fgtyp, fglit);
	}
	cnt = 0;
	do {
	    nx = x;
	    ny = y;
	    switch (dir % 4) {
	    case 0: y--; break;
	    case 1: x++; break;
	    case 2: y++; break;
	    case 3: x--; break;
	    }
	    if (isok(x,y)) {
		tmptyp = levl[x][y].typ;
		if (tmptyp != bgtyp && tmptyp != fgtyp) {
		    dir++; x = nx; y = ny; cnt++;
		} else {
		    dir = (dir + 3) % 4;
		}
	    } else {
		dir++; x = nx; y = ny; cnt++;
	    }
	} while ((nx == x && ny == y) && (cnt < 5));
    } while ((x != sx) || (y != sy));
}


void
mkpoolroom()
{
    struct mkroom *sroom;
    schar typ;

    if (!(sroom = pick_room(TRUE))) return;

    if (sroom->hx - sroom->lx < 3 || sroom->hy - sroom->ly < 3) return;

    sroom->rtype = POOLROOM;
    {
	int r = rn2(10);
	/* mostly lava; the rest is water (a third of it shallow, see
	   mkshallows()) or acid */
	typ = (r < 6) ? LAVAPOOL : (r < 8) ? POOL : ACID_POOL;
    }

    wallwalk_right(sroom->lx, sroom->ly, typ, sroom->rlit, ROOM, 96);
}


/*
 * Make some of the water on a new level shallow (wadeable, see rm.h).
 * In the main dungeon every pond, pool or stream has a one in three chance of
 * being shallow all through.  On the quest levels with a river (Barbarian,
 * Bard, Tourist) the river is shallow in a third of its squares instead, so
 * it has fords.  The Castle's moat and Medusa's lake are left alone, and so
 * are bodies of water with something that swims in them.
 */
STATIC_OVL void
mkshallows()
{
	static xchar qx[COLNO*ROWNO], qy[COLNO*ROWNO];
	static char seen[COLNO][ROWNO];
	boolean main_dungeon, river;
	int x, y, i, nx, ny, head, tail;
	struct monst *mtmp;

	main_dungeon = (u.uz.dnum == medusa_level.dnum &&
			!Is_medusa_level(&u.uz) && !Is_stronghold(&u.uz));
	river = (In_quest(&u.uz) && (Role_if(PM_BARBARIAN) ||
			Role_if(PM_BARD) || Role_if(PM_TOURIST)));
	if (!main_dungeon && !river) return;

	for (x = 0; x < COLNO; x++)
	    for (y = 0; y < ROWNO; y++) seen[x][y] = 0;

	for (x = 1; x < COLNO; x++)
	    for (y = 0; y < ROWNO; y++) {
		boolean swimmers = FALSE;

		if (seen[x][y] ||
		    (levl[x][y].typ != POOL && levl[x][y].typ != MOAT))
		    continue;
		/* collect the connected body of water */
		head = tail = 0;
		qx[tail] = x; qy[tail++] = y; seen[x][y] = 1;
		while (head < tail) {
		    int cx = qx[head], cy = qy[head++];
		    for (nx = cx - 1; nx <= cx + 1; nx++)
			for (ny = cy - 1; ny <= cy + 1; ny++) {
			    if (!isok(nx, ny) || seen[nx][ny]) continue;
			    if (levl[nx][ny].typ != POOL &&
				levl[nx][ny].typ != MOAT) continue;
			    seen[nx][ny] = 1;
			    qx[tail] = nx; qy[tail++] = ny;
			}
		}
		for (i = 0; i < tail; i++)
		    if ((mtmp = m_at(qx[i], qy[i])) != 0 &&
			    is_swimmer(mtmp->data))
			swimmers = TRUE;
		if (river) {
		    for (i = 0; i < tail; i++) {
			if ((mtmp = m_at(qx[i], qy[i])) != 0 &&
				is_swimmer(mtmp->data)) continue;
			if (!rn2(3)) levl[qx[i]][qy[i]].typ = SHALLOW_WATER;
		    }
		} else if (!swimmers && !rn2(3)) {
		    for (i = 0; i < tail; i++)
			levl[qx[i]][qy[i]].typ = SHALLOW_WATER;
		}
	    }
}

void
mklev()
{
	struct mkroom *croom;

	init_mapseen(&u.uz);
	if(getbones()) return;
	in_mklev = TRUE;
	makelevel();
	/* Gehennom's plain levels may hold an altar to one of the other
	   gods: the only place down there where prayer can be heard */
	if (Inhell && !Is_special(&u.uz) && !rn2(5)) {
	    int tries;

	    for (tries = 0; tries < 200; tries++) {
		int ax = rn1(COLNO - 4, 2), ay = rn1(ROWNO - 4, 2);

		if (levl[ax][ay].typ != ROOM || t_at(ax, ay) ||
			sobj_at(BOULDER, ax, ay) || m_at(ax, ay)) continue;
		levl[ax][ay].typ = ALTAR;
		levl[ax][ay].altarmask = Align2amask(rn2((int)A_LAWFUL + 2) - 1);
		break;
	    }
	}
	mkshallows();
	bound_digging();
	mineralize();
	in_mklev = FALSE;
	/* has_morgue gets cleared once morgue is entered; graveyard stays
	   set (graveyard might already be set even when has_morgue is clear,
	   so don't update it unconditionally) */
	if (level.flags.has_morgue)
	    level.flags.graveyard = 1;
	if (!level.flags.is_maze_lev) {
	    for (croom = &rooms[0]; croom != &rooms[nroom]; croom++)
#ifdef SPECIALIZATION
		topologize(croom, FALSE);
#else
		topologize(croom);
#endif
	}
	set_wall_state();
}

void
#ifdef SPECIALIZATION
topologize(croom, do_ordinary)
register struct mkroom *croom;
boolean do_ordinary;
#else
topologize(croom)
register struct mkroom *croom;
#endif
{
	register int x, y, roomno = (croom - rooms) + ROOMOFFSET;
	register int lowx = croom->lx, lowy = croom->ly;
	register int hix = croom->hx, hiy = croom->hy;
#ifdef SPECIALIZATION
	register schar rtype = croom->rtype;
#endif
	register int subindex, nsubrooms = croom->nsubrooms;

	/* skip the room if already done; i.e. a shop handled out of order */
	/* also skip if this is non-rectangular (it _must_ be done already) */
	if ((int) levl[lowx][lowy].roomno == roomno || croom->irregular)
	    return;
#ifdef SPECIALIZATION
# ifdef REINCARNATION
	if (Is_rogue_level(&u.uz))
	    do_ordinary = TRUE;		/* vision routine helper */
# endif
	if ((rtype != OROOM) || do_ordinary)
#endif
	{
	    /* do innards first */
	    for(x = lowx; x <= hix; x++)
		for(y = lowy; y <= hiy; y++)
#ifdef SPECIALIZATION
		    if (rtype == OROOM)
			levl[x][y].roomno = NO_ROOM;
		    else
#endif
			levl[x][y].roomno = roomno;
	    /* top and bottom edges */
	    for(x = lowx-1; x <= hix+1; x++)
		for(y = lowy-1; y <= hiy+1; y += (hiy-lowy+2)) {
		    levl[x][y].edge = 1;
		    if (levl[x][y].roomno)
			levl[x][y].roomno = SHARED;
		    else
			levl[x][y].roomno = roomno;
		}
	    /* sides */
	    for(x = lowx-1; x <= hix+1; x += (hix-lowx+2))
		for(y = lowy; y <= hiy; y++) {
		    levl[x][y].edge = 1;
		    if (levl[x][y].roomno)
			levl[x][y].roomno = SHARED;
		    else
			levl[x][y].roomno = roomno;
		}
	}
	/* subrooms */
	for (subindex = 0; subindex < nsubrooms; subindex++)
#ifdef SPECIALIZATION
		topologize(croom->sbrooms[subindex], (rtype != OROOM));
#else
		topologize(croom->sbrooms[subindex]);
#endif
}

/* Find an unused room for a branch location. */
STATIC_OVL struct mkroom *
find_branch_room(mp)
    coord *mp;
{
    struct mkroom *croom = 0;

    if (nroom == 0) {
	mazexy(mp);		/* already verifies location */
    } else {
	int tryct = 0;
	/* not perfect - there may be only one stairway */
	if(nroom > 2) {

	    do
		croom = &rooms[rn2(nroom)];
	    while((croom == dnstairs_room || croom == upstairs_room ||
		  croom->rtype != OROOM) && (++tryct < 100));
	} else
	    croom = &rooms[rn2(nroom)];

	if (!somexyspace(croom, mp, 2)) {
	    if (!somexyspace(croom, mp, 0)) {
		if (!somexy(croom, mp)) {
		    /* that room has no free square (or was a poor pick): try
		       the others before giving up */
		    int k, start = rn2(nroom);

		    croom = (struct mkroom *) 0;
		    for (k = 0; k < nroom; k++) {
			struct mkroom *r = &rooms[(start + k) % nroom];

			if (r->rtype == OROOM && somexy(r, mp)) {
			    croom = r;
			    break;
			}
		    }
		    if (!croom) impossible("can't place branch!");
		}
	    }
	}
    }
    return croom;
}

/* Find the room for (x,y).  Return null if not in a room. */
STATIC_OVL struct mkroom *
pos_to_room(x, y)
    xchar x, y;
{
    int i;
    struct mkroom *curr;

    for (curr = rooms, i = 0; i < nroom; curr++, i++)
	if (inside_room(curr, x, y)) return curr;;
    return (struct mkroom *) 0;
}


/* If given a branch, randomly place a special stair or portal. */
void
place_branch(br, x, y)
branch *br;	/* branch to place */
xchar x, y;	/* location */
{
	coord	      m;
	d_level	      *dest;
	boolean	      make_stairs;
	struct mkroom *br_room;

	/*
	 * Return immediately if there is no branch to make or we have
	 * already made one.  This routine can be called twice when
	 * a special level is loaded that specifies an SSTAIR location
	 * as a favored spot for a branch.
	 */
	if (!br || made_branch) return;

	if (!x) {	/* find random coordinates for branch */
	    br_room = find_branch_room(&m);
	    x = m.x;
	    y = m.y;
	} else {
	    br_room = pos_to_room(x, y);
	}

	if (on_level(&br->end1, &u.uz)) {
	    /* we're on end1 */
	    make_stairs = br->type != BR_NO_END1;
	    dest = &br->end2;
	} else {
	    /* we're on end2 */
	    make_stairs = br->type != BR_NO_END2;
	    dest = &br->end1;
	}

	if (br->type == BR_PORTAL) {
	    mkportal(x, y, dest->dnum, dest->dlevel);
	} else if (make_stairs) {
	    sstairs.sx = x;
	    sstairs.sy = y;
	    sstairs.up = (char) on_level(&br->end1, &u.uz) ?
					    br->end1_up : !br->end1_up;
	    assign_level(&sstairs.tolev, dest);
	    sstairs_room = br_room;

	    levl[x][y].ladder = sstairs.up ? LA_UP : LA_DOWN;
	    levl[x][y].typ = STAIRS;
	}
	/*
	 * Set made_branch to TRUE even if we didn't make a stairwell (i.e.
	 * make_stairs is false) since there is currently only one branch
	 * per level, if we failed once, we're going to fail again on the
	 * next call.
	 */
	made_branch = TRUE;
}

/* see whether it is allowable to create a door at [x,y] */
int
okdoor(x,y)
register xchar x, y;
{
	register boolean near_door = bydoor(x, y);

	return((levl[x][y].typ == HWALL || levl[x][y].typ == VWALL) &&
			doorindex < DOORMAX && !near_door);
}

void
dodoor(x,y,aroom)
register int x, y;
register struct mkroom *aroom;
{
	if(doorindex >= DOORMAX) {
		impossible("DOORMAX exceeded?");
		return;
	}

	dosdoor(x,y,aroom,rn2(8) ? DOOR : SDOOR);
}

boolean
occupied(x, y)
register xchar x, y;
{
	return((boolean)(t_at(x, y)
		|| IS_FURNITURE(levl[x][y].typ)
		|| is_lava(x,y)
		|| is_pool(x,y)
		|| invocation_pos(x,y)
		));
}

/* make a trap somewhere (in croom if mazeflag = 0 && !tm) */
/* if tm != null, make trap at that location */
void
mktrap(num, mazeflag, croom, tm)
register int num, mazeflag;
register struct mkroom *croom;
coord *tm;
{
	register int kind;
	coord m;

	/* no traps in pools */
	if (tm && is_pool(tm->x,tm->y)) return;

	if (num > 0 && num < TRAPNUM) {
	    kind = num;
#ifdef REINCARNATION
	} else if (Is_rogue_level(&u.uz)) {
	    switch (rn2(7)) {
		default: kind = BEAR_TRAP; break; /* 0 */
		case 1: kind = ARROW_TRAP; break;
		case 2: kind = DART_TRAP; break;
		case 3: kind = TRAPDOOR; break;
		case 4: kind = PIT; break;
		case 5: kind = SLP_GAS_TRAP; break;
		case 6: kind = RUST_TRAP; break;
	    }
#endif
	} else if (Inhell && !rn2(5)) {
	    /* bias the frequency of fire traps in Gehennom */
	    kind = FIRE_TRAP;
	} else if (Inhell && !rn2(8)) {
	    /* ...and of their cold counterparts, found nowhere else */
	    kind = ICE_TRAP;
	} else {
	    unsigned lvl = level_difficulty();

	    do {
		kind = rnd(TRAPNUM-1);
		/* reject "too hard" traps */
		switch (kind) {
		    case MAGIC_PORTAL:
			kind = NO_TRAP; break;
		    case ROLLING_BOULDER_TRAP:
		    case SLP_GAS_TRAP:
			if (lvl < 2) kind = NO_TRAP; break;
		    case LEVEL_TELEP:
			if (lvl < 5 || level.flags.noteleport)
			    kind = NO_TRAP; break;
		    case SPIKED_PIT:
			if (lvl < 5) kind = NO_TRAP; break;
		    case LANDMINE:
			 case SPEAR_TRAP:
			if (lvl < 6) kind = NO_TRAP; break;
			 case ANTI_MAGIC:
		    case WEB:
			if (lvl < 7) kind = NO_TRAP; break;
		    case STATUE_TRAP:
		    case POLY_TRAP:
			if (lvl < 8) kind = NO_TRAP; break;
			 case COLLAPSE_TRAP:
		    case MAGIC_BEAM_TRAP:
			if (lvl < 16) kind = NO_TRAP; break;	/* these hurt, put 'em deep */
		    case FIRE_TRAP:
		    case ICE_TRAP:
		    case ACID_TRAP:
			if (!Inhell) kind = NO_TRAP; break;
		    case TELEP_TRAP:
			if (level.flags.noteleport) kind = NO_TRAP; break;
		    case HOLE:
			/* make these much less often than other traps */
			if (rn2(7)) kind = NO_TRAP; break;
		}
	    } while (kind == NO_TRAP);
	}

	if ((kind == TRAPDOOR || kind == HOLE) && !Can_fall_thru(&u.uz))
		kind = ROCKTRAP;

	if (tm)
	    m = *tm;
	else {
	    boolean avoid_boulder = (kind == PIT || kind == SPIKED_PIT ||
				     kind == TRAPDOOR || kind == HOLE);

	    if (mazeflag)
		mazexy(&m);
	    else if (!somexyspace(croom, &m, (avoid_boulder ? 4 : 0)))
		return;
	}

	(void) maketrap(m.x, m.y, kind);
	if (kind == WEB) (void) makemon(&mons[PM_GIANT_SPIDER],
						m.x, m.y, NO_MM_FLAGS);
}

void
mkstairs(x, y, up, croom)
xchar x, y;
char  up;
struct mkroom *croom;
{
	if (!x) {
	    impossible("mkstairs:  bogus stair attempt at <%d,%d>", x, y);
	    return;
	}

	/*
	 * We can't make a regular stair off an end of the dungeon.  This
	 * attempt can happen when a special level is placed at an end and
	 * has an up or down stair specified in its description file.
	 */
	if ((dunlev(&u.uz) == 1 && up) ||
			(dunlev(&u.uz) == dunlevs_in_dungeon(&u.uz) && !up))
	    return;

	if(up) {
		xupstair = x;
		yupstair = y;
		upstairs_room = croom;
	} else {
		xdnstair = x;
		ydnstair = y;
		dnstairs_room = croom;
	}

	levl[x][y].typ = STAIRS;
	levl[x][y].ladder = up ? LA_UP : LA_DOWN;
}

STATIC_OVL
void
mkfount(mazeflag,croom)
register int mazeflag;
register struct mkroom *croom;
{
	coord m;
	register int tryct = 0;

	if(mazeflag)
	    mazexy(&m);
	else if (!somexyspace(croom, &m, 8))
	    return;

	/* Put a fountain at m.x, m.y */
	levl[m.x][m.y].typ = FOUNTAIN;
	/* Is it a "blessed" fountain? (affects drinking from fountain) */
	if(!rn2(7)) levl[m.x][m.y].blessedftn = 1;

	level.flags.nfountains++;
}

#ifdef SINKS
STATIC_OVL void
mksink(croom)
register struct mkroom *croom;
{
	coord m;
	register int tryct = 0;

	if (!somexyspace(croom, &m, 8))
	    return;

	/* Put a sink at m.x, m.y */
	levl[m.x][m.y].typ = SINK;

	level.flags.nsinks++;
}
#endif /* SINKS */

STATIC_OVL void
mktree(croom)
struct mkroom* croom;
{
	coord loc;
	int count = 0;

	if (!somexyspace(croom,&loc, 8)) return;

	/* ho, ho, ho */
	levl[loc.x][loc.y].typ = TREE;
	if (level.objects[loc.x][loc.y]) {  /* "under" the tree */
		bury_objs(loc.x,loc.y);
	}
}

STATIC_OVL void
mkbrazier(croom)
struct mkroom* croom;
{
	coord loc;
	int count = 0;

	if (!somexyspace(croom,&loc,8)) return;

	(void) mksobj_at(FUR_BRAZIER, loc.x, loc.y, TRUE, FALSE);
}


STATIC_OVL void
mkaltar(croom)
register struct mkroom *croom;
{
	coord m;
	register int tryct = 0;
	aligntyp al;

	if (croom->rtype != OROOM) return;

	if (!somexyspace(croom, &m, 8))
		return;

	/* Put an altar at m.x, m.y */
	levl[m.x][m.y].typ = ALTAR;

	/* -1 - A_CHAOTIC, 0 - A_NEUTRAL, 1 - A_LAWFUL */
	al = rn2((int)A_LAWFUL+2) - 1;
	levl[m.x][m.y].altarmask = Align2amask( al );
}

/*
 * Themed rooms, after NetHack 5.0's themerms.lua "themeroom_fills".
 * About one eligible ordinary room in THEMED_ROOM_CHANCE gets one of these
 * contents; most also skip the normal random room contents.
 * (5.0 builds these from Lua; this is a C rendition of the self-contained ones.)
 */

/* is this room square plain floor with nothing on it? */
STATIC_OVL boolean
themed_free(x, y)
int x, y;
{
	return (levl[x][y].typ == ROOM && !occupied(x, y) &&
		!m_at(x, y) && !OBJ_AT(x, y));
}

STATIC_OVL boolean
theme_eligible(t, croom)
int t;
struct mkroom *croom;
{
	switch (t) {
	    case 1:  return (boolean) (level_difficulty() >= 4);	/* boulders */
	    case 7:  return (boolean) !croom->rlit;		/* lamp */
	    case 11: return (boolean) !level.flags.noteleport;	/* tele hub */
	    case 12: return (boolean) (croom->rlit &&	/* garden */
			/* its nymphs are too much above the Oracle */
			depth(&u.uz) >= depth(&oracle_level));
	    default: return TRUE;
	}
}

/* Returns TRUE if the room has been completely handled and should not get
 * the usual random contents; FALSE if it got a themed fill *and* should
 * also get normal contents (or if no theme could be applied). */
STATIC_OVL boolean
mkthemedroom(croom)
struct mkroom *croom;
{
	int x, y, t, n, tries = 0, lx = croom->lx, hx = croom->hx,
	    ly = croom->ly, hy = croom->hy;
	int area = (hx - lx + 1) * (hy - ly + 1);
	boolean both = !rn2(5);	/* 2 in 10 keep normal contents (as in 5.0) */
	coord pos;
	struct obj *otmp;
	struct monst *mtmp;
	static const short trapkinds[] = {
	    ARROW_TRAP, DART_TRAP, ROCKTRAP, BEAR_TRAP, LANDMINE,
	    SLP_GAS_TRAP, RUST_TRAP, ANTI_MAGIC
	};
	static const short roles[] = {
	    PM_ARCHEOLOGIST, PM_BARBARIAN, PM_BARD, PM_CAVEMAN, PM_HEALER, PM_KNIGHT,
	    PM_MONK, PM_NINJA, PM_PIRATE, PM_PRIEST, PM_ROGUE, PM_RANGER, PM_SAMURAI,
#ifdef TOURIST
	    PM_TOURIST,
#endif
	    PM_VALKYRIE, PM_WITCH, PM_WIZARD
	};

	do {
	    t = rn2(THEME_COUNT);
	} while (!theme_eligible(t, croom) && ++tries < 50);
	if (tries >= 50) return FALSE;

	switch (t) {
	    case 0:	/* Ice room */
		for (x = lx; x <= hx; x++)
		    for (y = ly; y <= hy; y++)
			if (themed_free(x, y)) levl[x][y].typ = ICE;
		break;
	    case 1:	/* Boulder room */
		for (x = lx; x <= hx; x++)
		    for (y = ly; y <= hy; y++)
			if (rn2(100) < 30 && themed_free(x, y)) {
			    if (rn2(2)) {
				(void) mksobj_at(BOULDER, x, y, TRUE, FALSE);
			    } else {
				pos.x = x; pos.y = y;
				mktrap(ROLLING_BOULDER_TRAP, 0, croom, &pos);
			    }
			}
		break;
	    case 2:	/* Spider nest */
		for (x = lx; x <= hx; x++)
		    for (y = ly; y <= hy; y++)
			if (rn2(100) < 30 && themed_free(x, y)) {
			    (void) maketrap(x, y, WEB);
			    if (level_difficulty() > 8 && rn2(5)) {
				mtmp = makemon(mkclass(S_SPIDER, 0), x, y,
					       NO_MM_FLAGS);
				if (mtmp) mtmp->msleeping = 1;
			    }
			}
		break;
	    case 3:	/* Trap room: one kind of trap, many of them */
		n = trapkinds[rn2(SIZE(trapkinds))];
		for (x = lx; x <= hx; x++)
		    for (y = ly; y <= hy; y++)
			if (rn2(100) < 30 && themed_free(x, y)) {
			    pos.x = x; pos.y = y;
			    mktrap(n, 0, croom, &pos);
			}
		break;
	    case 4:	/* Buried treasure */
		if (somexyspace(croom, &pos, 0)) {
		    otmp = mksobj_at(CHEST, pos.x, pos.y, TRUE, FALSE);
		    if (otmp) {
			for (n = d(3, 4); n > 0; n--) {
			    struct obj *item = mkobj(RANDOM_CLASS, FALSE);
			    if (item) (void) add_to_container(otmp, item);
			}
			otmp->owt = weight(otmp);
			bury_objs(pos.x, pos.y);
		    }
		}
		break;
	    case 5:	/* Massacre: corpses of fallen adventurers */
		n = roles[rn2(SIZE(roles))];
		for (y = d(5, 5); y > 0; y--) {
		    if (!rn2(10)) n = roles[rn2(SIZE(roles))];
		    if (somexyspace(croom, &pos, 1))
			(void) mkcorpstat(CORPSE, (struct monst *) 0,
					  &mons[n], pos.x, pos.y, TRUE);
		}
		break;
	    case 6:	/* Statuary */
		for (n = d(5, 5); n > 0; n--)
		    if (somexyspace(croom, &pos, 1))
			(void) mkcorpstat(STATUE, (struct monst *) 0,
					  (struct permonst *) 0,
					  pos.x, pos.y, TRUE);
		for (n = d(1, 3); n > 0; n--)
		    if (somexyspace(croom, &pos, 1))
			mktrap(STATUE_TRAP, 0, croom, &pos);
		break;
	    case 7:	/* Light source in a dark room */
		if (somexyspace(croom, &pos, 1)) {
		    otmp = mksobj_at(OIL_LAMP, pos.x, pos.y, TRUE, FALSE);
		    if (otmp) {
			otmp->age = 1000L;	/* plenty of oil */
			otmp->spe = 1;
			begin_burn(otmp, FALSE);
		    }
		}
		break;
	    case 8: {	/* Temple of the gods: one altar of each alignment */
		int al;
		for (al = A_CHAOTIC; al <= A_LAWFUL; al++) {
		    if (!somexyspace(croom, &pos, 9)) break;
		    levl[pos.x][pos.y].typ = ALTAR;
		    levl[pos.x][pos.y].altarmask = Align2amask(al);
		}
		break;
	    }
	    case 9:	/* Ghost of an Adventurer, with some of their gear */
		if (somexyspace(croom, &pos, 1)) {
		    mtmp = makemon(&mons[PM_GHOST], pos.x, pos.y, NO_MM_FLAGS);
		    if (mtmp) {
			mtmp->msleeping = 1;
			mtmp->mstrategy |= STRAT_WAITFORU;
		    }
#define THEME_ITEM(pct, make) \
		    if (rn2(100) < (pct)) { otmp = (make); \
			if (otmp) otmp->blessed = 0; }
		    THEME_ITEM(65, mksobj_at(DAGGER, pos.x, pos.y, TRUE, FALSE));
		    THEME_ITEM(55, mkobj_at(WEAPON_CLASS, pos.x, pos.y, TRUE));
		    if (rn2(100) < 45) {
			otmp = mksobj_at(BOW, pos.x, pos.y, TRUE, FALSE);
			if (otmp) otmp->blessed = 0;
			otmp = mksobj_at(ARROW, pos.x, pos.y, TRUE, FALSE);
			if (otmp) otmp->blessed = 0;
		    }
		    THEME_ITEM(65, mkobj_at(ARMOR_CLASS, pos.x, pos.y, TRUE));
		    THEME_ITEM(20, mkobj_at(RING_CLASS, pos.x, pos.y, TRUE));
		    THEME_ITEM(20, mkobj_at(SCROLL_CLASS, pos.x, pos.y, TRUE));
#undef THEME_ITEM
		}
		break;
	    case 10:	/* Storeroom: chests, some of them mimics */
		for (x = lx; x <= hx; x++)
		    for (y = ly; y <= hy; y++)
			if (rn2(100) < 30 && themed_free(x, y)) {
			    if (!rn2(4)) {
				(void) mksobj_at(CHEST, x, y, TRUE, FALSE);
			    } else {
				mtmp = makemon(mkclass(S_MIMIC, 0), x, y,
					       NO_MM_FLAGS);
				if (mtmp) {
				    mtmp->m_ap_type = M_AP_OBJECT;
				    mtmp->mappearance = CHEST;
				}
			    }
			}
		break;
	    case 11:	/* Teleportation hub */
		for (n = 2 + rn2(3); n > 0; n--)
		    if (somexyspace(croom, &pos, 1)) {
			struct trap *ttmp = maketrap(pos.x, pos.y, TELEP_TRAP);

			if (ttmp) ttmp->tseen = 1;
		    }
		break;
	    case 12:	/* Garden: sleeping wood nymphs and the odd fountain */
		for (n = area / 6; n > 0; n--) {
		    if (somexyspace(croom, &pos, 1)) {
			mtmp = makemon(&mons[PM_WOOD_NYMPH], pos.x, pos.y,
				       NO_MM_FLAGS);
			if (mtmp) mtmp->msleeping = 1;
		    }
		    if (rn2(100) < 30) mkfount(0, croom);
		}
		break;
	}
	return (boolean) !both;
}

static void
mkgrave(croom)
struct mkroom *croom;
{
	coord m;
	register int tryct = 0;
	register struct obj *otmp;
	boolean dobell = !rn2(10);
	boolean dodeluge = !dobell && !rn2(12);


	if(croom->rtype != OROOM) return;

	if (!somexyspace(croom, &m, 8))
		return;

	/* Put a grave at m.x, m.y */
	make_grave(m.x, m.y, dobell ? "Saved by the bell!" :
		   dodeluge ? "Apres moi, le deluge" : (char *) 0);

	/* Possibly fill it with objects */
	if (!rn2(3)) (void) mkgold(0L, m.x, m.y);
	for (tryct = rn2(5); tryct; tryct--) {
	    otmp = mkobj(RANDOM_CLASS, TRUE);
	    if (!otmp) return;
	    curse(otmp);
	    otmp->ox = m.x;
	    otmp->oy = m.y;
	    add_to_buried(otmp);
	}

	/* Leave a bell, in case we accidentally buried someone alive */
	if (dobell) (void) mksobj_at(BELL, m.x, m.y, TRUE, FALSE);

	/* "After me, the flood": a scroll of flood lies on the grave */
	if (dodeluge) (void) mksobj_at(SCR_FLOOD, m.x, m.y, TRUE, FALSE);
	return;
}


/* maze levels have slightly different constraints from normal levels */
#define x_maze_min 2
#define y_maze_min 2
/*
 * Major level transmutation: add a set of stairs (to the Sanctum) after
 * an earthquake that leaves behind a a new topology, centered at inv_pos.
 * Assumes there are no rooms within the invocation area and that inv_pos
 * is not too close to the edge of the map.  Also assume the hero can see,
 * which is guaranteed for normal play due to the fact that sight is needed
 * to read the Book of the Dead.
 */
void
mkinvokearea()
{
    int dist;
    xchar xmin = inv_pos.x, xmax = inv_pos.x;
    xchar ymin = inv_pos.y, ymax = inv_pos.y;
    register xchar i;

    pline_The("floor shakes violently under you!");
    pline_The("walls around you begin to bend and crumble!");
    display_nhwindow(WIN_MESSAGE, TRUE);

    mkinvpos(xmin, ymin, 0);		/* middle, before placing stairs */

    for(dist = 1; dist < 7; dist++) {
	xmin--; xmax++;

	/* top and bottom */
	if(dist != 3) { /* the area is wider that it is high */
	    ymin--; ymax++;
	    for(i = xmin+1; i < xmax; i++) {
		mkinvpos(i, ymin, dist);
		mkinvpos(i, ymax, dist);
	    }
	}

	/* left and right */
	for(i = ymin; i <= ymax; i++) {
	    mkinvpos(xmin, i, dist);
	    mkinvpos(xmax, i, dist);
	}

	flush_screen(1);	/* make sure the new glyphs shows up */
	delay_output();
    }

    You("are standing at the top of a stairwell leading down!");
    mkstairs(u.ux, u.uy, 0, (struct mkroom *)0); /* down */
    newsym(u.ux, u.uy);
    vision_full_recalc = 1;	/* everything changed */

#ifdef LIVELOG
    livelog_write_string("performed the invocation");
#endif

#ifdef RECORD_ACHIEVE
    achieve.perform_invocation = 1;
#endif
}

/* Change level topology.  Boulders in the vicinity are eliminated.
 * Temporarily overrides vision in the name of a nice effect.
 */
STATIC_OVL void
mkinvpos(x,y,dist)
xchar x,y;
int dist;
{
    struct trap *ttmp;
    struct obj *otmp;
    boolean make_rocks;
    register struct rm *lev = &levl[x][y];

    /* clip at existing map borders if necessary */
    if (!within_bounded_area(x, y, x_maze_min + 1, y_maze_min + 1,
				   x_maze_max - 1, y_maze_max - 1)) {
	/* only outermost 2 columns and/or rows may be truncated due to edge */
	if (dist < (7 - 2))
	    panic("mkinvpos: <%d,%d> (%d) off map edge!", x, y, dist);
	return;
    }

    /* clear traps */
    if ((ttmp = t_at(x,y)) != 0) deltrap(ttmp);

    /* clear boulders; leave some rocks for non-{moat|trap} locations */
    make_rocks = (dist != 1 && dist != 4 && dist != 5) ? TRUE : FALSE;
    while ((otmp = sobj_at(BOULDER, x, y)) != 0) {
	if (make_rocks) {
	    fracture_rock(otmp);
	    make_rocks = FALSE;		/* don't bother with more rocks */
	} else {
	    obj_extract_self(otmp);
	    obfree(otmp, (struct obj *)0);
	}
    }
    unblock_point(x,y);	/* make sure vision knows this location is open */

    /* fake out saved state */
    lev->seenv = 0;
    lev->doormask = 0;
    if(dist < 6) lev->lit = TRUE;
    lev->waslit = TRUE;
    lev->horizontal = FALSE;
    viz_array[y][x] = (dist < 6 ) ?
	(IN_SIGHT|COULD_SEE) : /* short-circuit vision recalc */
	COULD_SEE;

    switch(dist) {
    case 1: /* fire traps */
	if (is_pool(x,y)) break;
	lev->typ = ROOM;
	ttmp = maketrap(x, y, FIRE_TRAP);
	if (ttmp) ttmp->tseen = TRUE;
	break;
    case 0: /* lit room locations */
    case 2:
    case 3:
    case 6: /* unlit room locations */
	lev->typ = ROOM;
	break;
    case 4: /* pools (aka a wide moat) */
    case 5:
	lev->typ = MOAT;
	/* No kelp! */
	break;
    default:
	impossible("mkinvpos called with dist %d", dist);
	break;
    }

    /* display new value of position; could have a monster/object on it */
    newsym(x,y);
}

/*
 * The portal to Ludios is special.  The entrance can only occur within a
 * vault in the main dungeon at a depth greater than 10.  The Ludios branch
 * structure reflects this by having a bogus "source" dungeon:  the value
 * of n_dgns (thus, Is_branchlev() will never find it).
 *
 * Ludios will remain isolated until the branch is corrected by this function.
 */
STATIC_OVL void
mk_knox_portal(x, y)
xchar x, y;
{
	extern int n_dgns;		/* from dungeon.c */
	d_level *source;
	branch *br;
	schar u_depth;

	br = dungeon_branch("Fort Ludios");
	if (on_level(&knox_level, &br->end1)) {
	    source = &br->end2;
	} else {
	    /* disallow Knox branch on a level with one branch already */
	    if(Is_branchlev(&u.uz))
		return;
	    source = &br->end1;
	}

	/* Already set or 2/3 chance of deferring until a later level. */
	if (source->dnum < n_dgns || (rn2(3)
#ifdef WIZARD
				      && !wizard
#endif
				      )) return;

	if (! (u.uz.dnum == oracle_level.dnum	    /* in main dungeon */
		&& !at_dgn_entrance("The Quest")    /* but not Quest's entry */
		&& (u_depth = depth(&u.uz)) > 10    /* beneath 10 */
		&& u_depth < depth(&medusa_level))) /* and above Medusa */
	    return;

	/* Adjust source to be current level and re-insert branch. */
	*source = u.uz;
	insert_branch(br, TRUE);

#ifdef DEBUG
	pline("Made knox portal.");
#endif
	place_branch(br, x, y);
}

/*
 * If no vault has held the portal to Ludios by the time Medusa's level is
 * made (the grue's cavern is one of that level's variants), the portal goes
 * on Medusa's level instead, so that Fort Ludios can always be found.
 */
void
knox_portal_fallback()
{
	extern int n_dgns;		/* from dungeon.c */
	d_level *source;
	branch *br;

	if (!Is_medusa_level(&u.uz)) return;
	br = dungeon_branch("Fort Ludios");
	if (!br || on_level(&knox_level, &br->end1)) return;
	source = &br->end1;
	if (source->dnum < n_dgns) return;	/* already placed above */
	if (Is_branchlev(&u.uz)) return;	/* one branch on a level at most */

	*source = u.uz;
	insert_branch(br, TRUE);
}

/*mklev.c*/
