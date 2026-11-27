/*
 * File for the fun ends
 * Death or a total win
 *
 * @(#)rip.c	3.13 (Berkeley) 6/16/81
 */

#include <curses.h>
#include <time.h>
#include <signal.h>
#include <ctype.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/resource.h>
#include <fcntl.h>
#include <pwd.h>
#include "mach_dep.h"
#include "rogue.h"

static char *rip[] = {
"                       __________",
"                      /          \\",
"                     /    REST    \\",
"                    /      IN      \\",
"                   /     PEACE      \\",
"                  /                  \\",
"                  |                  |",
"                  |                  |",
"                  |   killed by a    |",
"                  |                  |",
"                  |       1980       |",
"                 *|     *  *  *      | *",
"         ________)/\\\\_//(\\/(/\\)/\\//\\/|_)_______",
    0
};

char	*killname();

/*
 * death:
 *	Do something really fun when he dies
 */
death(monst)
register char monst;
{
    register char **dp = rip, *killer;
    register struct tm *lt;
    time_t date;
    char buf[80];
    struct tm *localtime();

    file_name[0] = '\0';
    time(&date);
    lt = localtime(&date);
    clear();
    move(8, 0);
    while (*dp)
	printw("%s\n", *dp++);
    mvaddstr(14, 28-((strlen(whoami)+1)/2), whoami);
    purse -= purse/10;
    sprintf(buf, "%d Au", purse);
    mvaddstr(15, 28-((strlen(buf)+1)/2), buf);
    killer = killname(monst);
    mvaddstr(17, 28-((strlen(killer)+1)/2), killer);
    mvaddstr(16, 33, vowelstr(killer));
    sprintf(prbuf, "%4d", 1900 + lt->tm_year);
    mvaddstr(18, 26, prbuf);
    move(LINES-1, 0);
    draw(stdscr);
    score(purse, 0, monst);
    endwin();
    exit(0);
}

/*
 * score -- figure score and post it.
 */

/* VARARGS2 */
score(amount, flags, monst)
char monst;
{
    static struct sc_ent {
	int sc_score;
	char sc_name[80];
	int sc_flags;
	int sc_level;
	int sc_uid;
	char sc_monster;
    } top_ten[10];
    register struct sc_ent *scp;
    register int i;
    register struct sc_ent *sc2;
    register FILE *outf;
    register char *killer;
    register int prflags = 0, locked = FALSE;
    register char *why = NULL;
    static char *reason[] = {
	"killed",
	"quit",
	"A total winner",
    };
    int	endit();

    if (flags != -1)
	endwin();
    /*
     * Open file and read list
     */

    if (fd < 0)
	return;
    outf = fdopen(fd, "w");

    memset((char *) top_ten, 0, sizeof top_ten);
    for (scp = top_ten; scp < &top_ten[10]; scp++)
    {
	scp->sc_score = 0;
	for (i = 0; i < 80; i++)
	    scp->sc_name[i] = rnd(255);
	scp->sc_flags = RN;
	scp->sc_level = RN;
	scp->sc_monster = RN;
	scp->sc_uid = RN;
    }

    file_name[0] = '\0';
    signal(SIGINT, SIG_DFL);
#ifdef SIGWINCH
    signal(SIGWINCH, SIG_IGN);
#endif
#ifdef SIGTSTP
    signal(SIGTSTP, SIG_DFL);
#endif
    if (flags != -1 && waswizard)
    {
	printf("[Press return to continue]");
	fflush(stdout);
	fgets(prbuf, MAXSTR, stdin);
	prbuf[strcspn(prbuf, "\n")] = '\0';
    }
    if (wizard)
	if (strcmp(prbuf, "names") == 0)
	    prflags = 1;
	else if (strcmp(prbuf, "edit") == 0)
	    prflags = 2;
    if (!waswizard || prflags == 2)
	if (!(locked = hold_sc()) && !waswizard)
	    why = "was kept locked";
    i = encread((char *) top_ten, sizeof top_ten, fd);
    if (i < 0 && locked)
    {
	locked = FALSE;
	if (!waswizard)
	    why = "could not be read";
    }
    for (scp = sc2 = top_ten; scp < &top_ten[10]; scp++)
	if ((char *) (scp + 1) - (char *) top_ten <= i && scp->sc_score != 0
	    && scp->sc_flags >= 0 && scp->sc_flags <= 2)
		*sc2++ = *scp;
    while (sc2 < &top_ten[10])
	sc2++->sc_score = 0;
    /*
     * Insert her in list if need be
     */
    if (!waswizard && locked)
    {
	for (scp = top_ten; scp < &top_ten[10]; scp++)
	    if (amount > scp->sc_score)
		break;
	if (scp < &top_ten[10])
	{
	    for (sc2 = &top_ten[9]; sc2 > scp; sc2--)
		*sc2 = *(sc2-1);
	    scp->sc_score = amount;
	    strcpy(scp->sc_name, whoami);
	    scp->sc_flags = flags;
	    if (flags == 2)
		scp->sc_level = max_level;
	    else
		scp->sc_level = level;
	    scp->sc_monster = monst;
	    scp->sc_uid = getuid();
	}
    }
    if (prflags != 2)
	put_scores((char *) top_ten, sizeof top_ten, outf,
	    !waswizard && locked);
    if (flags != -1 && !waswizard)
    {
	printf("[Press return to continue]");
	fflush(stdout);
	fgets(prbuf, MAXSTR, stdin);
    }
    /*
     * Print the list
     */
    if (why != NULL)
	printf("\nThe score file %s, and this score is not in it.\n", why);
    printf("\nTop Ten Adventurers:\nRank\tScore\tName\n");
    for (scp = top_ten; scp < &top_ten[10]; scp++) {
	if (scp->sc_score
	    && scp->sc_flags >= 0 && scp->sc_flags <= 2) {
	    scp->sc_name[79] = '\0';
	    for (i = 0; scp->sc_name[i] != '\0'; i++)
		if (scp->sc_name[i] < ' ' || scp->sc_name[i] > '~')
		    scp->sc_name[i] = '?';
	    printf("%d\t%d\t%s: %s on level %d", (int) (scp - top_ten) + 1,
		scp->sc_score, scp->sc_name, reason[scp->sc_flags],
		scp->sc_level);
	    if (scp->sc_flags == 0) {
		printf(" by a");
		killer = killname(scp->sc_monster);
		if (*killer == 'a' || *killer == 'e' || *killer == 'i' ||
		    *killer == 'o' || *killer == 'u')
			putchar('n');
		printf(" %s", killer);
	    }
	    if (prflags == 1)
	    {
		struct passwd *pp, *getpwuid();

		if ((pp = getpwuid(scp->sc_uid)) == NULL)
		    printf(" (%d)", scp->sc_uid);
		else
		    printf(" (%s)", pp->pw_name);
		putchar('\n');
	    }
	    else if (prflags == 2)
	    {
		fflush(stdout);
		if (fgets(prbuf, MAXSTR, stdin) == NULL)
		    prbuf[0] = '\0';
		else if (prbuf[strcspn(prbuf, "\n")] == '\0')
		    while ((i = getchar()) != '\n' && i != EOF)
			continue;
		if (prbuf[0] == 'd')
		{
		    for (sc2 = scp; sc2 < &top_ten[9]; sc2++)
			*sc2 = *(sc2 + 1);
		    top_ten[9].sc_score = 0;
		    for (i = 0; i < 80; i++)
			top_ten[9].sc_name[i] = rnd(255);
		    top_ten[9].sc_flags = RN;
		    top_ten[9].sc_level = RN;
		    top_ten[9].sc_monster = RN;
		    scp--;
		}
	    }
	    else
		printf(".\n");
	}
    }
    if (prflags == 2)
	put_scores((char *) top_ten, sizeof top_ten, outf, locked);
}

/*
 * put_scores:
 *	Update the list file: write the table back over the score file,
 *	if it has changed, and close the file, which lets go of the lock.
 */
put_scores(table, size, outf, changed)
char *table;
unsigned int size;
FILE *outf;
int changed;
{
    struct rlimit lim;
    sigset_t set, oset;

    if (changed
	&& !(getrlimit(RLIMIT_FSIZE, &lim) == 0 && lim.rlim_cur < size))
    {
	sigfillset(&set);
	sigprocmask(SIG_BLOCK, &set, &oset);
	fseek(outf, 0L, 0);
	encwrite(table, size, outf);
	fflush(outf);
	sigprocmask(SIG_SETMASK, &oset, (sigset_t *) NULL);
    }
    fclose(outf);
}

/*
 * hold_sc:
 *	Lock the score file.  The lock goes when the file is closed.
 *	Return FALSE if someone else keeps it locked, TRUE if it is
 *	locked or cannot be locked at all.
 */
hold_sc()
{
    register int cnt;
    static struct flock fl;

    fl.l_type = F_WRLCK;
    for (cnt = 0; fcntl(fd, F_SETLK, &fl) < 0; cnt++)
    {
	if (errno != EAGAIN && errno != EACCES)
	    return TRUE;
	if (cnt == 5)
	    return FALSE;
	sleep(1);
    }
    return TRUE;
}

static int endsig;

static void
endwait(sig)
int sig;
{
    endsig = sig;
}

total_winner()
{
    register struct linked_list *item;
    register struct object *obj;
    register int worth;
    register char c;
    register int oldpurse;
    char ch;
    struct sigaction sa, ohup, oterm;

    file_name[0] = '\0';
    clear();
    standout();
    addstr("                                                               \n");
    addstr("  @   @               @   @           @          @@@  @     @  \n");
    addstr("  @   @               @@ @@           @           @   @     @  \n");
    addstr("  @   @  @@@  @   @   @ @ @  @@@   @@@@  @@@      @  @@@    @  \n");
    addstr("   @@@@ @   @ @   @   @   @     @ @   @ @   @     @   @     @  \n");
    addstr("      @ @   @ @   @   @   @  @@@@ @   @ @@@@@     @   @     @  \n");
    addstr("  @   @ @   @ @  @@   @   @ @   @ @   @ @         @   @  @     \n");
    addstr("   @@@   @@@   @@ @   @   @  @@@@  @@@@  @@@     @@@   @@   @  \n");
    addstr("                                                               \n");
    addstr("     Congratulations, you have made it to the light of day!    \n");
    standend();
    addstr("\nYou have joined the elite ranks of those who have escaped the\n");
    addstr("Dungeons of Doom alive.  You journey home and sell all your loot at\n");
    addstr("a great profit and are admitted to the fighters guild.\n");
    mvaddstr(LINES - 1, 0, "--Press space to continue--");
    refresh();
    sa.sa_handler = endwait;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGHUP, &sa, &ohup);
    sigaction(SIGTERM, &sa, &oterm);
    while (read(0, &ch, 1) == 1 && ch != ' ')
	continue;
    sigaction(SIGHUP, &ohup, NULL);
    sigaction(SIGTERM, &oterm, NULL);
    if (endsig != 0)
    {
	close(0);
	open("/dev/null", O_RDONLY);
    }
    clear();
    mvaddstr(0, 0, "   Worth  Item");
    oldpurse = purse;
    for (c = 'a', item = pack; item != NULL; c++, item = next(item))
    {
	obj = (struct object *) ldata(item);
	switch (obj->o_type)
	{
	    when FOOD:
		worth = 2 * obj->o_count;
	    when WEAPON:
		switch (obj->o_which)
		{
		    when MACE: worth = 8;
		    when SWORD: worth = 15;
		    when BOW: worth = 75;
		    when ARROW: worth = 1;
		    when DAGGER: worth = 2;
		    when ROCK: worth = 1;
		    when TWOSWORD: worth = 30;
		    when SLING: worth = 1;
		    when DART: worth = 1;
		    when CROSSBOW: worth = 15;
		    when BOLT: worth = 1;
		    when SPEAR: worth = 2;
		    otherwise: worth = 0;
		}
		worth *= (1 + (10 * obj->o_hplus + 10 * obj->o_dplus));
		worth *= obj->o_count;
		obj->o_flags |= ISKNOW;
	    when ARMOR:
		switch (obj->o_which)
		{
		    when LEATHER: worth = 5;
		    when RING_MAIL: worth = 30;
		    when STUDDED_LEATHER: worth = 15;
		    when SCALE_MAIL: worth = 3;
		    when CHAIN_MAIL: worth = 75;
		    when SPLINT_MAIL: worth = 80;
		    when BANDED_MAIL: worth = 90;
		    when PLATE_MAIL: worth = 400;
		    otherwise: worth = 0;
		}
		worth *= (1 + (10 * (a_class[obj->o_which] - obj->o_ac)));
		obj->o_flags |= ISKNOW;
	    when SCROLL:
		s_know[obj->o_which] = TRUE;
		worth = s_magic[obj->o_which].mi_worth;
		worth *= obj->o_count;
	    when POTION:
		p_know[obj->o_which] = TRUE;
		worth = p_magic[obj->o_which].mi_worth;
		worth *= obj->o_count;
	    when RING:
		obj->o_flags |= ISKNOW;
		r_know[obj->o_which] = TRUE;
		worth = r_magic[obj->o_which].mi_worth;
		if (obj->o_which == R_ADDSTR || obj->o_which == R_ADDDAM ||
		    obj->o_which == R_PROTECT || obj->o_which == R_ADDHIT)
			if (obj->o_ac > 0)
			    worth += obj->o_ac * 20;
			else
			    worth = 50;
	    when STICK:
		obj->o_flags |= ISKNOW;
		ws_know[obj->o_which] = TRUE;
		worth = ws_magic[obj->o_which].mi_worth;
		worth += 20 * obj->o_charges;
	    when AMULET:
		worth = 1000;
	}
	mvprintw(c - 'a' + 1, 0, "%c) %5d  %s", c, worth, inv_name(obj, FALSE));
	purse += worth;
    }
    mvprintw(c - 'a' + 1, 0,"   %5d  Gold Peices          ", oldpurse);
    refresh();
    score(purse, 2, 0);
    exit(0);
}

char *
killname(monst)
register char monst;
{
    if (isupper((unsigned char) monst))
	return monsters[monst-'A'].m_name;
    else
	switch (monst)
	{
	    case 'a':
		return "arrow";
	    case 'd':
		return "dart";
	    case 'b':
		return "bolt";
	    default:
		return "monster";
	}
}
