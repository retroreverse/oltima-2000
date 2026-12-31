/***************************************************************************
 *                                                                         *
 *   OLTMAIN.C                                                             *
 *                                                                         *
 *   Oltima 2000, the main object: start-up and shut-down, the input       *
 *   routine, the status screen, the map, characters, monsters, combat,    *
 *   inventory, the high scores and the registration check.  The game      *
 *   tables and the module block come from the shared header; the file's   *
 *   own variables follow the includes.                                    *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#define OLTMAIN_OWNER /* tables and module block here */
#include "oltima.h"
#include "diaolt.h"

#ifdef GCWINNT
/* the bearing routine */
STATIC SHORT vector_to_angle(float fx, float fy, SHORT x, SHORT y, SHORT flag);
#else
/*
The six races.
*/
static struct race race[6] = { /* character race names and ability bonuses */
    {"Elf", {0, 0, 0, 0, 0, 15}},    {"Dwarf", {0, 0, 0, 15, 0, 0}},
    {"Human", {0, 0, 15, 0, 0, 0}},  {"Halfling", {0, 0, 0, 0, 15, 0}},
    {"Hobbit", {0, 15, 0, 0, 0, 0}}, {"Half-Orc", {15, 0, 0, 0, 0, 0}}};
#endif

#ifdef GCWINNT
/* the distance and weapon-factor routines of 2:C620-C779, called by the
   attack routine before they are defined */
STATIC double user_distance(SHORT a, SHORT b);
STATIC double weapon_reach(SHORT unum);
STATIC double point_distance(SHORT x1, SHORT y1, SHORT x2, SHORT y2);
#else
/* the bearing routine of 2:9C3A, old-style so that its float arguments are
   passed as doubles */
STATIC int vector_to_angle();
#endif

#ifdef GCWINNT
/*
The variables without an initial value; BCC32 places them in the order of
their declaration.
*/
static INT module_num;             /* module number (register_module) */
#else
/* the distance and weapon-factor routines of 2:D070 on, called by the
   attack routine before they are defined */
STATIC double user_distance(int a, int b);
STATIC double weapon_reach(int unum);
STATIC double point_distance(int x1, int y1, int x2, int y2);

/*
The variables of the data segment, from the end of the tables to the start of
the literals.  None has an initial value, so the compiler places them in the
order in which they are first declared.  Those that other objects reach are
the ones the shared header declares extern for them.
*/
static int module_num;             /* module number (register_module) */
static FILE* msg_file;             /* message file DIAOLT.MCV */
static BTVFILE* activation_file;   /* activation file, never opened (sic) */
BTVFILE* hole_btv;                 /* holes file DIAOLTHL.DAT */
BTVFILE* jail_btv;                 /* jail file DIAOLTJL.DAT */
BTVFILE* map_btv;                  /* map file DIAOLTMP.DAT */
BTVFILE* monster_btv;              /* monster file DIAOLTMN.DAT */
#endif
BTVFILE* hiscore_btv;              /* high score file DIAOLTHI.DAT */
#ifndef GCWINNT
static BTVFILE* player_btv;        /* player file DIAOLTPL.DAT */
#endif
struct monster monster_rec;        /* monster record buffer, 200 bytes */
struct monster* cur_monster;       /* the monster being worked on */
#ifdef GCWINNT
static struct player player_rec;   /* player record buffer, 456 bytes */
SHORT option_words[15];            /* fifteen words from the options */
#else
static struct player player_rec;   /* player record buffer, 452 bytes */
int option_words[15];              /* fifteen words from the options */
#endif
struct holeent world_ports[20];    /* the ports of the world in play */
struct hole hole_rec;              /* port record buffer, 500 bytes */
#ifdef GCWINNT
struct hiscore hiscore_rec;        /* high score buffer, 408 bytes */
struct jail jail_rec;              /* jail record buffer, 370 bytes */
#else
struct hiscore hiscore_rec;        /* high score buffer, 400 bytes */
struct jail jail_rec;              /* jail record buffer, 350 bytes */
#endif
static char oltmain_v3902[20];     /* 20 bytes no code addresses */
#ifdef GCWINNT
SHORT log_user;                    /* sysop the log lines go to */
SHORT log_on;                      /* 1 while OLTIMA.LOG is written */
static SHORT next_monster_num;     /* next free monster number */
static SHORT key_pos;              /* where the key check stopped */
SHORT porthole_clock;              /* calls counted, 15 blinks them */
static SHORT reenter_world;        /* world being refilled, 0 to 20 */
SHORT world_cursor;                /* world the monster loop is on */
static long lease_end_day;         /* leased-code expiry day, never set */
#else
int log_user;                      /* sysop the log lines go to */
int log_on;                        /* 1 while OLTIMA.LOG is written */
static int next_monster_num;       /* next free monster number */
static int key_pos;                /* where the key check stopped */
int porthole_clock;                /* calls counted, 15 blinks them */
static int reenter_world;          /* world being refilled, 0 to 20 */
int world_cursor;                  /* world the monster loop is on */
static long lease_end_day;         /* no code uses it                 */
#endif
static long max_baud;              /* option WHTBAD, highest baud rate */
#ifdef GCWINNT
static char activation_code[15];   /* copy of option ACTCOD */
#else
static char activation_code[15];   /* copy of option ACTCOD, never read */
#endif
static char screen_buf[9][21];     /* the 9 x 21 screen buffer */
char text_buf[100];                /* general text buffer */
char world_wait[20];               /* cooldown of each world */
static char key_char;              /* the key just typed */
char foot_symbol;                  /* option YORCHA (chropt 5) */
char castle_symbol;                /* option CASTLE (chropt 7) */
char timewarp_symbol;              /* option TIMEWARP (chropt 8) */
char horse_symbol;                 /* option YORHOR (chropt 6) */
#ifdef GCWINNT
struct monslot monster_slot[2000]; /* monster slots (world, index) */
static CHAR* entered_code;         /* option ACTCOD, the code typed in */
static FILE* msg_file;             /* message file DIAOLT.MCV */
BTVFILE* hole_btv;                 /* holes file DIAOLTHL.DAT */
BTVFILE* jail_btv;                 /* jail file DIAOLTJL.DAT */
BTVFILE* map_btv;                  /* map file DIAOLTMP.DAT */
BTVFILE* monster_btv;              /* monster file DIAOLTMN.DAT */
BTVFILE* player_btv;               /* player file DIAOLTPL.DAT */
#else
char monster_slot[2000][2];        /* monster slots (world, index) */
static char* reg_code;             /* option ACTCOD, from stgopt() */
#endif

#ifdef GCWINNT
/* the monster routine that init hands to rtkick; defined in 2:A4A3 */
#else
#define OLTIMA_VERSION "2.00"
#define REGISTERED 256 /* check_code(): the code is right    */
#define TRIAL_DAYS 15

struct trial {      /* a product's record in BBSGEN.DAT, 57 */
  char owner[30];   /* always "D"                           */
  char product[25]; /* the product number as text, key 1    */
  int first_day;    /* day of the first start (cofdat)      */
};

STATIC int check_code(char* code, char* regno, int product);
STATIC int trial_days_left(int product);

/* the monster routine that init hands to rtkick; defined in 2:AC1D */
#endif
STATIC void monster_kick_routine(void);

#ifdef GCWINNT
/*
The start-up routine of the module, run once when the system loads it
(exported as init__diaolt).  It reads the module's description from the
.MDF file into the module block and registers the module, opens the
message file and the six Btrieve files of the game (monsters, players,
jail, high scores, ports, maps), makes the message file the current one,
loads the maps, the per-user record layout and the game variables, seeds
the random number generator from the clock and starts the monster routine
through rtkick.  The activation-code file DIAOLTAC.DAT is never opened
(sic): its pointer is only read later, by the registration check.  The
record sizes are those of the files' records.
*/
/* The start-up routine of the module, run once when the system loads it
 * (exported as init__diaolt). */
void EXPORT init__diaolt(void) /* start-up routine of the module       */
#else
/*
The start-up routine of the module, run once when the system loads it
(exported as init__oltini).  It reads the module's description from the .MDF
file into the module block and registers the module, opens the message file
and the six Btrieve files of the game (monsters, players, jail, high scores,
ports, maps), makes the message file the current one, loads the maps, the
per-user record layout and the game variables, seeds the random number
generator from the clock and starts the monster routine through rtkick.
Before it loads the maps it asks the registration check (reggam) and posts
the result with shocst: registered, the days left of the trial, or expired.
No activation file is opened, but its pointer is closed at shut-down (sic).
The record sizes are those of the files' records.
*/
/* The start-up routine of the module, run once when the system loads it
 * (exported as init__oltini). */
void EXPORT init__oltini(void) /* start-up routine of the module       */
#endif
{
  stzcpy(oltima_module.descrp, gmdnam("DIAOLT.MDF"), MNMSIZ);
  module_num = register_module(&oltima_module);
  msg_file = opnmsg("DIAOLT.MCV");
  monster_btv = opnbtv("DIAOLTMN.DAT", 200); /* monsters, 200 bytes   */
#ifdef GCWINNT
  player_btv = opnbtv("DIAOLTPL.DAT", sizeof(struct player));  /* players, 452 bytes    */
  jail_btv = opnbtv("DIAOLTJL.DAT", sizeof(struct jail));    /* jail, 350 bytes       */
  hiscore_btv = opnbtv("DIAOLTHI.DAT", sizeof(struct hiscore)); /* high scores, 400 bytes*/
#else
  player_btv = opnbtv("DIAOLTPL.DAT", 452);  /* players, 452 bytes    */
  jail_btv = opnbtv("DIAOLTJL.DAT", 350);    /* jail, 350 bytes       */
  hiscore_btv = opnbtv("DIAOLTHI.DAT", 400); /* high scores, 400 bytes*/
#endif
  hole_btv = opnbtv("DIAOLTHL.DAT", 500);    /* ports, 500 bytes      */
  map_btv = opnbtv("DIAOLTMP.DAT", 1946);    /* maps, 1946 bytes      */
  setmbk(msg_file);
#ifdef GCWINNT
  entered_code = stgopt(ACTCOD);
  if (reggam() == 0) {
    shocst(spr("Oltima 2000 v%s active.", "2.00"),
#else
  reg_code = stgopt(ACTCOD);
  if (!reggam()) {
    shocst(spr("Oltima 2000 v%s active.", OLTIMA_VERSION),
#endif
           "This product is expired, call Dialsoft at (973) 335 - 3523!");
#ifdef GCWINNT
  } else if (reggam() == 256) {
    shocst(spr("Oltima 2000 v%s active.", "2.00"), "Thank you for registering!");
#else
  } else if (reggam() == REGISTERED) {
    shocst(spr("Oltima 2000 v%s active.", OLTIMA_VERSION),
           "Thank you for registering!");
#endif
  } else {
#ifdef GCWINNT
    shocst(spr("Oltima 2000 v%s active.", "2.00"), "Product expires in %d days!",
           reggam());
#else
    shocst(spr("Oltima 2000 v%s active.", OLTIMA_VERSION),
           "Product expires in %d days!", reggam());
#endif
  }
  oltloamap();
  oltmemory();
  oltinivar();
  oltloamon();
  srand((unsigned)time(NULL));
  porthole_clock = 0;
  reenter_world = 0;
  rtkick(5, monster_kick_routine);
}

#ifdef GCWINNT
/*
The DialSoft activation check.  The code of a product is seven characters,
each a sum of digits of the registration number (and of characters already
made) moved into the printable range; the two products of this source file
are 12 and 13 (Oltima 2000).  Returns 256 when the entered code is that of
the system (capitals or small letters), else what is left of the trial.
*/
/*
Run check activation.
*/
SHORT check_activation(          /* 256, or days left of the trial       */
                       CHAR* entered, /*   the code of the options file  */
                       CHAR* regnum,  /*   the registration number       */
                       SHORT product) /*   DialSoft product number       */
#else
/*
DialSoft's registration check, shared by its products: works out the seven
characters that belong to a BBS registration number for one product number
and compares them with the code the sysop entered.  Product 12 is this game;
the branch for product 13 is in the DLL but nothing here asks for it.  A
wrong code gives the days left of the trial.  A product number other than
these two leaves the text unset (sic).
*/
/* DialSoft's registration check, shared by its products. */
STATIC int check_code(        /* REGISTERED, or trial days left       */
                      char* code, /*   the code the sysop entered     */
                      char* regno, /*   the BBS registration number   */
                      int product) /*   DialSoft product number       */
#endif
{
#ifdef GCWINNT
  CHAR code[8];
#else
  char want[8];
  int result;
#endif

  switch (product) {
    case 12:
#ifdef GCWINNT
      code[0] = regnum[1] + regnum[2] - '"';
      code[1] = regnum[2] + regnum[1] - '!';
      code[2] = regnum[5] + regnum[3] - 31;
      code[3] = regnum[6] + regnum[4] - 31;
      code[4] = regnum[1] + regnum[1] - 30;
      code[5] = code[3] + regnum[2] - '!';
      code[6] = code[4] + regnum[2] - 30;
      code[7] = '\0';
#else
      want[0] = regno[1] + regno[2] - 34;
      want[1] = regno[2] + regno[1] - 33;
      want[2] = regno[5] + regno[3] - 31;
      want[3] = regno[6] + regno[4] - 31;
      want[4] = regno[1] + regno[1] - 30;
      want[5] = regno[2] + want[3] - 33;
      want[6] = regno[2] + want[4] - 30;
      want[7] = '\0';
#endif
      break;
    case 13:
#ifdef GCWINNT
      code[0] = regnum[1] + regnum[1] - ' ';
      code[1] = regnum[2] + regnum[1] - '!';
      code[2] = regnum[3] + regnum[1] - '!';
      code[3] = regnum[1] + regnum[5] - 31;
      code[4] = regnum[1] + regnum[1] - 31;
      code[5] = code[4] + regnum[2] - '!';
      code[6] = code[4] + regnum[3] - '!';
      code[7] = '\0';
#else
      want[0] = regno[1] + regno[1] - 32;
      want[1] = regno[2] + regno[1] - 33;
      want[2] = regno[3] + regno[1] - 33;
      want[3] = regno[1] + regno[5] - 31;
      want[4] = regno[1] + regno[1] - 31;
      want[5] = regno[2] + want[5] - 33; /* (sic) read before it is set */
      want[6] = regno[3] + want[4] - 33;
      want[7] = '\0';
#endif
      break;
  }
#ifdef GCWINNT
  if (sameas(code, entered)) {
    return (256);
#else
  if (sameas(want, code)) {
    result = REGISTERED;
  } else {
    result = trial_days_left(product);
#endif
  }
#ifdef GCWINNT
  return (trial_days_left(product));
#else
  return (result);
#endif
}

#ifdef GCWINNT
/*
The trial period.  The first start of an unregistered product writes a record
with the day's date to the system's generic database; the trial lasts fifteen
days from then.
*/
/*
Run trial days left.
*/
SHORT trial_days_left(              /* days left of the trial, 0 = over  */
                      SHORT product) /*   DialSoft product number        */
#else
/*
The trial period.  The first start leaves a record for the product in the
BBS's general-purpose file (BBSGEN.DAT) with today's date; later starts count
the days since then.
*/
/* The trial period. */
STATIC int trial_days_left(            /* 15 on the first day, 0 when over */
                           int product) /*   DialSoft product number        */
#endif
{
#ifdef GCWINNT
  struct trial trial; /* the product's record in it */
  CHAR key[10]; /* the product number as text */
  SHORT days; /* trial days remaining */
#else
  char key[10];         /* the product number as text           */
  BTVFILE* general_btv; /* the BBS's general-purpose file       */
  struct trial trial;   /* the product's record in it           */
  int days; /* trial days remaining */
#endif

#ifdef GCWINNT
  dfaSetBlk(dfaOpen("wgsgen2.dat", 8192, NULL));
  /* (sic) Retain the vendor\'s incomplete %h format. */
  sprintf(key, "%h", product); /* (sic) "%h" */
  if (!dfaAcqEQ(&trial, key, 1)) {
#else
  general_btv = opnbtv("bbsgen.dat", 8192);
  setbtv(general_btv);
  sprintf(key, "%d", product);
  if (!acqbtv(&trial, key, 1)) {
#endif
    strcpy(trial.product, key);
    strcpy(trial.owner, "D");
    trial.first_day = cofdat(today());
#ifdef GCWINNT
    dfaInsertV(&trial, sizeof(struct trial));
    return (15);
#else
    invbtv(&trial, sizeof(struct trial));
    days = TRIAL_DAYS;
#endif
  } else {
    days = cofdat(today()) - trial.first_day;
#ifdef GCWINNT
    if (days > 15) {
      return (0);
#else
    if (days > TRIAL_DAYS) {
      days = 0;
    } else {
      days = TRIAL_DAYS - days;
#endif
    }
#ifdef GCWINNT
    return (15 - days);
#endif
  }
#ifndef GCWINNT
  return (days);
#endif
}

#ifdef GCWINNT
/*
The user-logon supplemental routine of the module block (lonrou): the
module has nothing to do when a user logs on and answers 0.
*/
SHORT olt_logon(void) /* logon supplemental routine: no-op    */
#else
/*
The user-logon supplemental routine of the module block (lonrou): the
module has nothing to do when a user logs on and answers 0.
*/
int olt_logon(void) /* logon supplemental routine: no-op    */
#endif
{
  return (0);
}

#ifdef GCWINNT
STATIC SHORT try_cast_typed_spell(SHORT unum);
#else
STATIC int try_cast_typed_spell(int unum);
#endif

#ifdef GCWINNT
/*
The module's input routine (the module block's "sttrou"): the state machine
that runs each time the kernel has a line of input, or a cycle, for a
player who is in the game.  It looks at the user's sub-state
(usrptr->substt) and does what that state wants.  Every state is named
after the message that puts the prompt on the screen, so DIAOLT.MSG shows
what the player is being asked.

State 0 is a player coming in from the main menu.  The registration and
activation check (reggam) is asked first.  If it says no, the player is
told why (SYSREG for a user who holds the master flag, NOTREG for anybody
else), the output is sent and the routine returns 0, which makes the
kernel take the player out of the module.  A player who connects faster
than the baud ceiling (the option WHTBAD, kept in max_baud) and does
not hold the MASTER key is refused with CNTPLY.  Everybody else runs on
into the logon state (YORDED) below, which clears the screen flags and
shows the welcome screen.

The other states are, in the order of the code: the "press RETURN to begin"
screen (PUSBEG), the number prompt of the shops (WHTNUM), the two menus
(MMENU: play, make a character, high scores, information, extras; CHARM:
create, delete, back to the menu), the character creation (ENTNAM, ENTCLA,
ENTRAC, ENTVAL: name, class, race, ability points), EXIT (leave the game),
the end of a purchase (LSTDON, BOUGHT), the return from a peek at the map
(PEER) and GAME, the game itself.  In GAME a second switch on the number of
the last message shown (vda.last_msg) runs the dialogues that need a typed
answer: giving an item, food or gold to another player, the bank (deposit
and withdraw), buying and selling, talking, casting and looking up a spell.

Any state that is not listed is answered with BEEP.  The routine ends by
sending the output and clearing the output buffer and returns 1, which
keeps the player in the module.
*/
/* The module's input routine (the module block's "sttrou"). */
SHORT olt_input(void) /* input state machine of the module    */
#else
/*
The module's input routine (the module block's "sttrou"): the state machine
that runs each time the kernel has a line of input, or a cycle, for a
player who is in the game.  It looks at the user's sub-state
(usrptr->substt) and does what that state wants.  Every state is named
after the message that puts the prompt on the screen, so DIAOLT.MSG shows
what the player is being asked.

State 0 is a player coming in from the main menu.  The registration check
(reggam) is asked first.  If the trial is over and no right code is set, the
player is told why (SYSREG for a user who holds the master flag, NOTREG for
anybody else), the output is sent and the routine returns 0, which makes the
kernel take the player out of the module.  A player who connects faster than
the baud ceiling (the option WHTBAD, kept in max_baud) and does not hold the
MASTER key is refused with CNTPLY.  Everybody else runs on into the logon
state (YORDED) below, which clears the screen flags and shows the welcome
screen.

The other states are, in the order of the code: the "press RETURN to begin"
screen (PUSBEG), the number prompt of the shops (WHTNUM), the two menus
(MMENU: play, make a character, high scores, information, extras; CHARM:
create, delete, back to the menu), the character creation (ENTNAM, ENTCLA,
ENTRAC, ENTVAL: name, class, race, ability points), EXIT (leave the game),
the end of a purchase (LSTDON, BOUGHT), the return from a peek at the map
(PEER) and GAME, the game itself.  In GAME a second switch on the number of
the last message shown (vda.last_msg) runs the dialogues that need a typed
answer: giving an item, food or gold to another player, the bank (deposit
and withdraw), buying and selling, talking, casting and looking up a spell.

Any state that is not listed is answered with BEEP.  The routine ends by
sending the output and clearing the output buffer and returns 1, which
keeps the player in the module.

In the inner switch of GAME a branch that breaks out goes on to clear the
status line and show the game prompt; a branch that leaves its own question
on the screen sends the output and returns itself.
*/
/* The module's input routine (the module block's "sttrou"). */
int olt_input(void) /* input state machine of the module    */
#endif
{
#ifdef GCWINNT
  LONG amount; /* the gold or food the player typed    */
  SHORT i;     /* a number the player typed, a result  */
  
#else
  int i;       /* a number the player typed, a result  */
  long amount; /* the gold or food the player typed    */

  /* answer from this module's messages */
#endif
  setmbk(msg_file);
  switch (usrptr->substt) {
    case 0:
#ifdef GCWINNT
      /* expired and not registered: nobody plays */
#else
      /* the registration check: 0 once the trial is over */
#endif
      if (!reggam()) {
        if (usrptr->flags & MASTER) {
          prfmsg(SYSREG);
#ifdef GCWINNT
          outprf(usrnum);
#endif
        } else {
          prfmsg(NOTREG);
#ifdef GCWINNT
          outprf(usrnum);
#endif
        }
#ifndef GCWINNT
        outprf(usrnum);
#endif
        return (0);
      }
      /* a line faster than the ceiling needs the MASTER key */
      if (usrptr->baud > max_baud && !haskey("MASTER")) {
        prfmsg(CNTPLY, l2as(max_baud));
        return (0);
      }
#ifndef GCWINNT
      /* (falls into the logon state) */
#endif
    case YORDED:
#ifdef GCWINNT
      /* (falls into it) clear the screen flags and show the welcome */
      VDA->screen_up = 1; 
#else
      /* logon: clear the screen-state flags and show the welcome */
      VDA->screen_up = 1; /* a game screen is up */
#endif
      VDA->has_typed = 0;
      oltwelcom();
      break;
    case PUSBEG:
#ifdef GCWINNT
      /* draw the game screen for the first time and go into the game */
#else
      /* "press RETURN to begin": draw the game screen for the first
         time and go into the game */
#endif
      oltprninf(VDA->char_pick);
      oltfirstt();
      oltdismap();
      usrptr->substt = GAME;
      oltclrlin(usrnum, 18, 18);
      oltupdoth(VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_row,
                VDA->plr.map_col, VDA->plr.map_world);
      oltprnmsg(usrnum, "Music is OFF");
      prfmsg(GAME);
      VDA->screen_up = 1;
      VDA->light_mins = 0;
      btuinj(usrnum, CYCLE);
      break;
    case WHTNUM:
#ifdef GCWINNT
      /* number prompt of a shop: RETURN repeats it, X leaves the shop */
#else
      /* number prompt of a shop: RETURN alone repeats it, X leaves the
         shop, anything else is a number */
#endif
      if (margc == 0) {
        prfmsg(BEEP);
        prfmsg(WHTNUM);
      } else if (sameas(margv[0], "X")) {
        VDA->screen_up = 1;
        btuinj(usrnum, CYCLE);
        key_input_on();
        oltpurmsg();
#ifndef GCWINNT
      } else {
        /* (sic) the number is read and then thrown away */
        i = atol(margv[0]);
#endif
      }
      break;
    case MMENU:
#ifdef GCWINNT
      /* main menu: RETURN picks the line the arrow is on */
#else
      /* main menu: RETURN picks the line the arrow (vda.choice) is on */
#endif
      if (margc == 0) {
        if (VDA->choice == 0) {
          oltplay();
        }
        if (VDA->choice == 1) {
          oltmakcha();
        }
        if (VDA->choice == 2) {
          olthighsc();
        }
        if (VDA->choice == 3) {
          oltinform();
        }
        if (VDA->choice == 4) {
          oltextusr();
        }
      }
      break;
    case CHARM:
#ifdef GCWINNT
      /* character menu: create, delete or back */
#else
      /* character menu: create, delete or back to the main menu */
#endif
      if (margc == 0) {
        if (VDA->choice == 0) {
          oltcrecha();
        }
        if (VDA->choice == 1) {
          oltdelcha();
        }
        if (VDA->choice == 2) {
          oltgomenu();
        }
      }
      break;
    case ENTNAM:
#ifdef GCWINNT
      /* character creation, step 1: the name */
#else
      /* character creation, step 1: the name of the new character */
#endif
      if (margc == 0) {
        prfmsg(ENTNAM);
      } else if (sameas("X", margv[0])) {
        oltgochar();
      } else {
#ifndef GCWINNT
        /* the record starts with the user-id (30 bytes) and the
           character name (15 bytes, player.name) */
#endif
        rstrin();
        setmem(VDA->plr.userid, 30, 0);
        strcpy(VDA->plr.userid, usaptr->userid);
        setmem(VDA->plr.name, 15, 0);
        strcpy(VDA->plr.name, margv[0]);
        if (oltqeqchn(VDA->plr.name)) {
#ifndef GCWINNT
          /* the name is taken: ask again */
#endif
          prfmsg(ENTNAM);
        } else {
#ifndef GCWINNT
          /* go on to the class: help text, then the class list
             starting with the first entry */
#endif
          VDA->choice = 0;
          prfmsg(HLPERA);
          prfmsg(CLAHLP);
          prfmsg(usrptr->substt = ENTCLA, pclass[VDA->choice].name);
          key_input_on();
          VDA->screen_up = 1;
          btuinj(usrnum, CYCLE);
          break;
        }
      }
      break;
    case ENTCLA:
#ifdef GCWINNT
      /* step 2: the class */
#else
      /* step 2: the class; RETURN takes the one the arrow (vda.choice) is
         on and goes on to the races */
#endif
      if (margc == 0) {
#ifdef GCWINNT
        VDA->plr.class_num = VDA->choice; 
#else
        VDA->plr.class_num = VDA->choice; /* class        */
#endif
        VDA->choice = 0;
        prfmsg(HLPERA);
        prfmsg(RACHLP);
        prfmsg(usrptr->substt = ENTRAC, race[VDA->choice].name);
        btuinj(usrnum, CYCLE);
        break;
      }
      break;
    case ENTRAC:
#ifdef GCWINNT
      /* step 3: the race, then 30 points to hand out */
#else
      /* step 3: the race; RETURN takes the one the arrow is on and
         goes on to the abilities, with 30 points to hand out */
#endif
      if (margc == 0) {
#ifdef GCWINNT
        VDA->plr.race_num = VDA->choice; 
#else
        VDA->plr.race_num = VDA->choice; /* race         */
#endif
        VDA->choice = 0;
        prfmsg(HLPERA);
        prfmsg(VALHLP);
        VDA->choice = 0;
        oltminmax();
#ifdef GCWINNT
        VDA->points_left = 30; 
        prfmsg(YOUHAV, VDA->points_left);
#else
        VDA->points_left = 30; /* ability points left to give     */
        prfmsg(YOUHAV, 30);
#endif
        oltprnval();
      }
      break;
    case ENTVAL:
#ifdef GCWINNT
      /* step 4: the abilities */
#else
      /* step 4: the abilities; RETURN ends the creation */
#endif
      if (margc == 0) {
        oltfinishc();
      }
      break;
    case EXIT:
#ifdef GCWINNT
      /* leave the game: typed lines again */
      line_input_on();
#else
      /* leave the game: echo back on, tell the kernel and go */
      text_input_on();
#endif
      prfmsg(CLEAR);
      outprf(usrnum);
      clrprf();
      return (0);
    case LSTDON:
    case BOUGHT:
#ifdef GCWINNT
      /* the end of a purchase; shop 6 is the pub */
#else
      /* the end of a purchase.  Shop 6 (vda.item_kind) is the pub, which
         hands the player back to the game screen */
#endif
      if (VDA->item_kind == 6) {
        oltreenter();
        VDA->last_msg = 0;
        prfmsg(GAME);
        btumil(usrnum, 100);
        VDA->screen_up = 1;
        key_input_on();
        btuinj(usrnum, CYCLE);
        btumil(usrnum, 150);
        VDA->panel_up = 0;
      } else {
        oltpurmsg();
        btuinj(usrnum, CYCLE);
      }
      break;
    case PEER:
#ifdef GCWINNT
      /* back from a look at another place: redraw the game screen */
#else
      /* back from looking at the map of another place: show the
         title screens again and redraw the game screen */
#endif
      VDA->last_msg = 0;
      prfmsg(OLTIMA);
      outprf(usrnum);
      clrprf();
      prfmsg(OLTIMA2);
      outprf(usrnum);
      clrprf();
      oltsetdet();
      oltfirstt();
      oltinfgam(1);
      oltprninf(VDA->char_pick);
      oltdismap();
      usrptr->substt = GAME;
      oltclrlin(usrnum, 18, 18);
      oltprnbuf(usrnum);
      prfmsg(GAME);
      break;
    case GAME:
#ifndef GCWINNT
      /* in the game: the number of the last message shown (vda.last_msg)
         says which answer is expected */
#endif
      VDA->first_sight = 0;
      switch (VDA->last_msg) {
        case HOWMITM:
#ifdef GCWINNT
          /* how many of an item to give the opponent */
#else
          /* "How many do you want to give?" (an item, to the player in
             vda.opponent; the item is slot vda.choice of the inventory
             and item counts are kept from number 4000 on) */
#endif
          if (margc == 0) {
            prfmsg(VDA->last_msg = GIVITM);
            VDA->screen_up = 1;
            btuinj(usrnum, CYCLE);
            btumil(usrnum, 100);
            key_input_on();
            outprf(usrnum);
            clrprf();
            return (1);
          }
          i = atol(margv[0]);
          if (i < 1 ||
              VDA->plr.ammo_qty[VDA->plr.inventory[VDA->choice] - 4000] < i) {
            prfmsg(BEEP);
            prfmsg(HOWMITM);
            outprf(usrnum);
            clrprf();
            return (1);
          }
          if (oltinvrom(VDA->opponent) == 0) {
#ifndef GCWINNT
            /* the other player cannot carry any more */
#endif
            prfmsg(VDA->last_msg = ONOROM);
            btuinj(usrnum, CYCLE);
            btumil(usrnum, 100);
            key_input_on();
            outprf(usrnum);
            clrprf();
            return (1);
          }
#ifndef GCWINNT
          /* move the items from this player to the other one */
#endif
          VDA->plr.ammo_qty[VDA->plr.inventory[VDA->choice] - 4000] -= i;
#ifdef GCWINNT
          *(VDAOF(VDA->opponent)->plr.ammo_qty +
              VDA->plr.inventory[VDA->choice] - 4000) += i;
#else
          VDAOF(VDA->opponent)
              ->plr.ammo_qty[VDA->plr.inventory[VDA->choice] - 4000] += i;
#endif
          oltprngiv(usrnum, VDA->opponent, VDA->plr.inventory[VDA->choice]);
          oltinvadd(VDA->opponent, VDA->plr.inventory[VDA->choice]);
          if (VDA->plr.ammo_qty[VDA->plr.inventory[VDA->choice] - 4000] == 0) {
#ifndef GCWINNT
            /* none left: empty the slot on the screen */
#endif
            oltinvdel(usrnum, VDA->choice);
            oltprninv(usrnum, VDA->choice, "---------------");
          }
          VDA->panel_up = 0;
          oltinvent(usrnum, usrnum);
          prfmsg(VDA->last_msg = ITMGIVN);
          btuinj(usrnum, CYCLE);
          btumil(usrnum, 100);
          key_input_on();
          outprf(usrnum);
          VDA->screen_up = 1;
          clrprf();
          return (1);
        case ITMGIVN:
        case ONOROM:
#ifndef GCWINNT
          /* "Item given" / "no room": RETURN goes back to asking
             which item to give */
#endif
          prfmsg(VDA->last_msg = GIVITM);
          outprf(usrnum);
          clrprf();
          return (1);
        case MAKDEP:
#ifdef GCWINNT
          /* bank: deposit */
#else
          /* bank: "Deposit how much" (gold player.gold, bank
             player.bank_gold) */
#endif
          if (margc == 0) {
            prfmsg(VDA->last_msg = WHTTRN, l2as(VDA->plr.bank_gold));
            key_input_on();
            btumil(usrnum, 100);
            btuinj(usrnum, CYCLE);
            VDA->screen_up = 1;
            outprf(usrnum);
            clrprf();
            return (1);
          }
          amount = atol(margv[0]);
          if (amount < 1 || VDA->plr.gold < amount) {
            prfmsg(BEEP);
            prfmsg(MAKDEP, l2as(VDA->plr.gold));
            outprf(usrnum);
            clrprf();
            return (1);
          }
          VDA->plr.bank_gold += amount;
          VDA->plr.gold -= amount;
          prfmsg(UPDGOL, l2as(VDA->plr.gold));
          prfmsg(VDA->last_msg = WHTTRN, l2as(VDA->plr.bank_gold));
          key_input_on();
          btumil(usrnum, 100);
          btuinj(usrnum, CYCLE);
          VDA->screen_up = 1;
          outprf(usrnum);
          clrprf();
          return (1);
        case MAKWIT:
#ifdef GCWINNT
          /* bank: withdraw */
#else
          /* bank: "Withdraw how much" */
#endif
          if (margc == 0) {
            prfmsg(VDA->last_msg = WHTTRN, l2as(VDA->plr.bank_gold));
            key_input_on();
            btumil(usrnum, 100);
            btuinj(usrnum, CYCLE);
            VDA->screen_up = 1;
            outprf(usrnum);
            clrprf();
            return (1);
          }
          amount = atol(margv[0]);
          if (amount < 1 || VDA->plr.bank_gold < amount) {
            prfmsg(BEEP);
            prfmsg(MAKWIT, l2as(VDA->plr.bank_gold));
            outprf(usrnum);
            clrprf();
            return (1);
          }
          VDA->plr.bank_gold -= amount;
          VDA->plr.gold += amount;
          prfmsg(UPDGOL, l2as(VDA->plr.gold));
          prfmsg(VDA->last_msg = WHTTRN, l2as(VDA->plr.bank_gold));
          key_input_on();
          btumil(usrnum, 100);
          btuinj(usrnum, CYCLE);
          VDA->screen_up = 1;
          outprf(usrnum);
          clrprf();
          return (1);
        case RETDRP:
#ifndef GCWINNT
          /* "Item dropped, press RETURN" */
#endif
          oltclrlin(usrnum, 17, 17);
          prfmsg(VDA->last_msg = DROP);
          outprf(usrnum);
          clrprf();
          return (1);
        case SELRET:
#ifndef GCWINNT
          /* "Product sold, press RETURN": redraw the inventory if it
             is on the screen (vda.panel_up) and go back to the game */
#endif
          if (VDA->panel_up == 1) {
            oltinvent(usrnum, usrnum);
          }
          prfmsg(GAME);
          VDA->last_msg = 0;
          break;
        case HOWMUCH:
#ifdef GCWINNT
          /* food to give */
#else
          /* "Give how much food?" to the player in vda.opponent */
#endif
          amount = atol(margv[0]);
          if (amount > 0) {
            if (VDA->plr.food < amount) {
              oltprnmsg(usrnum, "You dont have that much food!");
            } else {
              oltprnmsg(usrnum, "Food Given");
              VDA->plr.food -= amount;
              prfmsg(UPDFOD, l2as(VDA->plr.food));
              outprf(usrnum);
              clrprf();
              VDAOF(VDA->opponent)->plr.food += amount;
              prfmsg(UPDFOD, l2as(VDAOF(VDA->opponent)->plr.food));
              outprf(VDA->opponent);
              clrprf();
#ifndef GCWINNT
              /* tell the receiver who gave it */
#endif
              setmem(text_buf, 100, 0);
              sprintf(text_buf, "%s just gave you %s food!", VDA->plr.name,
                      l2as(amount));
              oltprnmsg(VDA->opponent, text_buf);
            }
          } else {
            oltprnmsg(usrnum, "No food given");
          }
          prfmsg(GAME);
          VDA->last_msg = 0;
          VDA->screen_up = 1;
          key_input_on();
          btumil(usrnum, 100);
          btuinj(usrnum, CYCLE);
          break;
        case HOWMUCHG:
#ifdef GCWINNT
          /* gold to give */
#else
          /* "Give how much gold?" to the player in vda.opponent */
#endif
          amount = atol(margv[0]);
          if (amount > 0) {
            if (VDA->plr.gold < amount) {
              oltprnmsg(usrnum, "You dont have that much gold!");
            } else {
              oltprnmsg(usrnum, "Gold Given");
              VDA->plr.gold -= amount;
              prfmsg(UPDGOL, l2as(VDA->plr.gold));
              outprf(usrnum);
              clrprf();
              VDAOF(VDA->opponent)->plr.gold += amount;
              prfmsg(UPDGOL, l2as(VDAOF(VDA->opponent)->plr.gold));
              outprf(VDA->opponent);
              clrprf();
#ifndef GCWINNT
              /* tell the receiver who gave it */
#endif
              setmem(text_buf, 100, 0);
              sprintf(text_buf, "%s just gave you %s gold!", VDA->plr.name,
                      l2as(amount));
              oltprnmsg(VDA->opponent, text_buf);
            }
          } else {
            oltprnmsg(usrnum, "No gold given");
          }
          prfmsg(GAME);
          VDA->last_msg = 0;
          VDA->screen_up = 1;
          key_input_on();
          btumil(usrnum, 100);
          btuinj(usrnum, CYCLE);
          break;
        case ARREST:
#ifdef GCWINNT
          /* the player was put in jail */
#else
          /* "You have just been arrested": move the player to the
             jail and say so */
#endif
          oltupdoth(VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_row,
                    VDA->plr.map_col, VDA->plr.map_world);
          oltdismap();
          VDA->last_msg = 0;
          oltprnmsg(usrnum, "You are now in jail!");
          prfmsg(GAME);
          outprf(usrnum);
          clrprf();
          return (1);
        case LSTDON:
          if (VDA->stay_open == 0) {
            oltpurmsg();
#ifdef GCWINNT
            outprf(usrnum);
            clrprf();
            return (1);
#endif
          } else {
            prfmsg(GAME);
            VDA->last_msg = 0;
            break;
          }
#ifndef GCWINNT
          outprf(usrnum);
          clrprf();
          return (1);
#endif
        case HOWMNY:
#ifdef GCWINNT
          /* how many to buy, 1 to 20 */
#else
          /* "How many would you like (1-20)?" */
#endif
          i = atol(margv[0]);
          if (i <= 0 || i > 20) {
            prfmsg(BEEP);
            prfmsg(HOWMNY);
#ifdef GCWINNT
            outprf(usrnum);
            clrprf();
            return (1);
#endif
          } else {
#ifdef GCWINNT
            VDA->quantity = i; 
#else
            VDA->quantity = i; /* the amount         */
#endif
            oltprnbwt();
          }
          outprf(usrnum);
          clrprf();
          return (1);
        case BOUGHT:
#ifndef GCWINNT
          /* shop 6 (the pub): hand the player back to the game
             screen; the other shops just show the purchase list */
#endif
          if (VDA->item_kind == 6) {
            oltreenter();
            VDA->last_msg = 0;
            prfmsg(GAME);
            VDA->screen_up = 1;
            key_input_on();
            btuinj(usrnum, CYCLE);
            btumil(usrnum, 150);
            VDA->panel_up = 0;
          } else {
            oltpurmsg();
            btuinj(usrnum, CYCLE);
#ifdef GCWINNT
          }
          outprf(usrnum);
          clrprf();
          return (1);
        case PURGOD:
          /* the line of the shop list */
          if (margc == 0) {
            prfmsg(BEEP);
            oltpurmsg();
#endif
            outprf(usrnum);
            clrprf();
            return (1);
#ifndef GCWINNT
          }
          goto send_output;
        case PURGOD:
          /* purchase prompt: RETURN alone beeps and repeats, X leaves
             the shop, anything else is the item number to buy in
             the shop in vda.shop */
          if (margc == 0) {
            prfmsg(BEEP);
            oltpurmsg();
#endif
          } else if (sameas(margv[0], "X")) {
            oltreenter();
            VDA->last_msg = 0;
            prfmsg(GAME);
            btumil(usrnum, 100);
            VDA->screen_up = 1;
            key_input_on();
            btuinj(usrnum, CYCLE);
            btumil(usrnum, 150);
            VDA->panel_up = 0;
            break;
          } else {
            i = atol(margv[0]);
            oltpuritm(VDA->shop, i);
          }
          outprf(usrnum);
          clrprf();
          return (1);
        case PUSRET:
#ifdef GCWINNT
          /* close the panel */
#else
          /* "Press RETURN": back to the game screen */
#endif
          VDA->panel_up = 0;
          oltclrlin(usrnum, 18, 24);
          oltprnbuf(usrnum);
          prfmsg(usrptr->substt = GAME);
          VDA->last_msg = 0;
          break;
        case TALKIN:
#ifdef GCWINNT
          /* say something */
#else
          /* "Type your message": send it, then back to the game */
#endif
          if (margc != 0) {
            oltsentlk(usrnum);
          }
          btumil(usrnum, 100);
          key_input_on();
          prfmsg(GAME);
          btuinj(usrnum, CYCLE);
          VDA->screen_up = 1;
          VDA->last_msg = 0;
          break;
        case CASSPL:
#ifdef GCWINNT
          /* cast a spell; 2 asks for a target, 3 for a direction */
#else
          /* "Cast what spell?": try the typed word as a spell.  The
             result is 0 or 1 when the spell is done (or failed), 2
             when it needs a person to aim at and 3 when it needs a
             direction */
#endif
          i = 0;
          VDA->last_msg = 0;
          if (margc != 0) {
            i = try_cast_typed_spell(usrnum);
          }
          if (i == 1 || i == 0) {
            btumil(usrnum, 100);
            key_input_on();
            btuinj(usrnum, CYCLE);
            VDA->screen_up = 1;
            if (usrptr->substt != GAME) {
              return (1);
            }
            prfmsg(GAME);
          } else if (i == 2) {
            VDA->screen_up = 1;
            btuinj(usrnum, CYCLE);
            prfmsg(VDA->last_msg = ATWHO);
            prfmsg(GAME);
            outprf(usrnum);
            clrprf();
            key_input_on();
            return (1);
          } else if (i == 3) {
            VDA->screen_up = 1;
            btuinj(usrnum, CYCLE);
            prfmsg(VDA->last_msg = ATDIR);
            prfmsg(GAME);
            outprf(usrnum);
            clrprf();
            key_input_on();
            return (1);
          }
          break;
        case MAKSPL:
#ifdef GCWINNT
          /* make a spell */
#else
          /* "Make what spell?": make the typed spell from regents */
#endif
          if (margc != 0) {
            make_spell_from_word();
          }
          btumil(usrnum, 100);
          key_input_on();
          prfmsg(GAME);
          btuinj(usrnum, CYCLE);
          VDA->screen_up = 1;
          VDA->last_msg = 0;
          break;
        case QIKSPL:
#ifdef GCWINNT
          /* look a spell up */
#else
          /* "Info for what spell or item?" */
#endif
          if (margc != 0) {
            oltdsplin();
          }
          btumil(usrnum, 100);
          key_input_on();
          prfmsg(GAME);
          btuinj(usrnum, CYCLE);
          VDA->screen_up = 1;
          VDA->last_msg = 0;
          break;
        default:
          prfmsg(BEEP);
          outprf(usrnum);
          clrprf();
          return (1);
      }
#ifdef GCWINNT
      
#else
      /* clear the status line and show the game prompt */
#endif
      prfmsg(ERASTA);
      prfmsg(GAME);
#ifdef GCWINNT
      outprf(usrnum);
      clrprf();
      return (1);
#else
      break;
#endif
    default:
      prfmsg(BEEP);
      break;
  }
#ifndef GCWINNT
send_output:
#endif
  outprf(usrnum);
  clrprf();
  return (1);
}

STATIC void reset_input_mode(void);

#ifdef GCWINNT
/*
The key routine of the game: it runs once for every key the player types
(the cycle routine, oltcycle, calls it after oltchkkey has put the key in
key_char; samcar tells whether the key is a given character).  What a
key means depends on the state the player is in (usrptr->substt, named after
the message that put the screen up), so the routine is one switch on the
state with 14 cases:

     HIGH, HIGH2     the high-score screens (SPACE goes on, Q quits)
     PIKCHA          the list of the user's characters (a digit picks one)
     PUSCON          the help pages (the up and down arrows turn them)
     MMENU           the main menu (letters, or the arrows and RETURN)
     CHARM           the character menu (create, delete, back)
     DELETE, YOUSUR  delete a character: which one, then "Are you sure?"
     ENTCLA, ENTRAC, ENTVAL
                     character creation: class, race, ability points
     GETSTUF         taking and dropping what a kill left behind
     RETURN          the end of such a pick-up (any key)
     GAME            the game itself: the one-letter commands and the
                     eight directions

An unknown key rings the bell (message BEEP).  Most branches draw their
screen and fall out of the switch to the common ending, which sends the
output and returns 1.  A few commands change the player's state themselves
and return 0 after sending their own output (the cycle routine then does
not queue another cycle).

The shapes below are the original's, as the rebuild shows: each branch ends
in its own "prfmsg(BEEP); break;" or "prfmsg(GAME);" and the compiler merges
the identical tails; the ending of YOUSUR and of the four commands that
return 0 is likewise written out each time.
*/
/* The key routine of the game. */
SHORT EXPORT oltstatus(void) /* handle one key typed in the game     */
#else
/*
The key routine of the game: it runs once for every key the player types
(the cycle routine, oltcycle, calls it after oltchkkey has put the key in
key_char; samcar tells whether the key is a given character).  What a
key means depends on the state the player is in (usrptr->substt, named after
the message that put the screen up), so the routine is one switch on the
state with 14 cases:

     HIGH, HIGH2     the high-score screens (SPACE goes on, Q quits)
     PIKCHA          the list of the user's characters (a digit picks one)
     PUSCON          the help pages (the up and down arrows turn them)
     MMENU           the main menu (letters, or the arrows and RETURN)
     CHARM           the character menu (create, delete, back)
     DELETE, YOUSUR  delete a character: which one, then "Are you sure?"
     ENTCLA, ENTRAC, ENTVAL
                     character creation: class, race, ability points
     GETSTUF         taking and dropping what a kill left behind
     RETURN          the end of such a pick-up (any key)
     GAME            the game itself: the one-letter commands and the
                     eight directions

An unknown key rings the bell (message BEEP).  Most branches draw their
screen and fall out of the switch to the common ending, which sends the
output and returns 1.  A few commands change the player's state themselves
and return 0 after sending their own output (the cycle routine then does
not queue another cycle).

The shapes below are the original's, as the rebuild shows: each branch ends
in its own "prfmsg(BEEP); break;" or "prfmsg(GAME);" and the compiler merges
the identical tails; the ending of YOUSUR and of the four commands that
return 0 is likewise written out each time.
*/
/* The key routine of the game. */
int EXPORT oltstatus(void) /* handle one key typed in the game     */
#endif
{
#ifdef GCWINNT
  SHORT i;        /* a number: the character picked, or   */
                /* the column before a step             */
  SHORT j;        /* a count: the characters on file, or  */
#else
  int j;        /* a count: the characters on file, or  */
#endif
                /* the row before a diagonal step       */
#ifdef GCWINNT
  SHORT can_move; /* what oltchkdir said about a step     */
#else
  int i;        /* a number: the character picked, or   */
                /* the column before a step             */
  int can_move; /* what oltchkdir said about a step     */
#endif

  /* answer from this module's messages */
  setmbk(msg_file);
  switch (usrptr->substt) {
    case HIGH:
      /* high scores, first screen: SPACE goes on to the second and
         third screens (HIGH2, HIGH3) and prints the table of the class
         on the marker (vda.choice) */
      if (samcar(' ')) {
        prfmsg(usrptr->substt = HIGH2);
        outprf(usrnum);
        clrprf();
        prfmsg(HIGH3);
        outprf(usrnum);
        clrprf();
        oltprnhih(VDA->choice);
        break;
      }
      prfmsg(BEEP);
      break;
    case HIGH2:
      /* high scores, second screen: SPACE turns the marker (vda.choice, by
         abs(x-1), so 0 and 1 swap) and prints that table; Q goes back
         to the main menu */
      if (samcar(' ')) {
        VDA->choice = abs(VDA->choice - 1);
        oltprnhih(VDA->choice);
        break;
      } else if (samcar('Q')) {
        prfmsg(CLEAR);
        oltgomenu();
        break;
      }
      prfmsg(BEEP);
      break;
    case PIKCHA:
      /* the list of the user's characters: a digit from 1 to the number
         of characters picks one (kept in vda.char_pick) and the game
         starts with it */
      j = oltmancha(usaptr);
      i = key_char - '0';
      if (i < 1 || i > j) {
        prfmsg(BEEP);
        break;
      }
      VDA->char_pick = i;
      oltbegin();
      break;
    case PUSCON:
      /* the help pages ("Push RETURN or Q to quit"): Q leaves, the up
         and down arrows turn the page (vda.choice, 1 to 30); page 28 shows
         two of the module's option characters (foot_symbol and
         horse_symbol) */
      if (samcar('Q')) {
        prfmsg(CLEAR);
        oltgomenu();
        break;
      }
      if (oltuparr()) {
        if (VDA->choice == 1) {
          prfmsg(BEEP);
          break;
        }
        VDA->choice--;
        oltclrhlp();
        if (VDA->choice == 28) {
          prfmsg(HELP + VDA->choice, foot_symbol, horse_symbol);
        } else {
          prfmsg(HELP + VDA->choice);
        }
#ifdef GCWINNT
      } else if (oltdnarr()) {
#else
        break;
      }
      if (oltdnarr()) {
#endif
        if (VDA->choice == 30) {
          prfmsg(BEEP);
          break;
        }
        VDA->choice++;
        oltclrhlp();
        if (VDA->choice == 28) {
          prfmsg(HELP + VDA->choice, foot_symbol, horse_symbol);
        } else {
          prfmsg(HELP + VDA->choice);
        }
#ifdef GCWINNT
      } else {
        prfmsg(BEEP);
#else
        break;
#endif
      }
#ifndef GCWINNT
      prfmsg(BEEP);
#endif
      break;
    case MMENU:
      /* main menu: a letter picks a line, the arrows move the marker
         (vda.choice, 0 to 4; EMENU blanks the old marker, MMENU draws the
         new one on screen row line+16) */
      if (samcar('P')) {
        oltplay();
        break;
      }
      if (samcar('!') && haskey("SYSKEY")) {
        log_on = abs(log_on - 1);
        log_user = usrnum;
      }
      if (samcar('C')) {
        oltmakcha();
        break;
      }
      if (samcar('I')) {
        oltinform();
        break;
      }
      if (samcar('H')) {
        olthighsc();
        break;
      }
      if (samcar('X')) {
        prfmsg(usrptr->substt = EXIT);
        break;
      }
      if (oltuparr()) {
        prfmsg(EMENU, VDA->choice + 16);
        VDA->choice--;
        if (VDA->choice < 0) {
          VDA->choice = 4;
        }
        prfmsg(MMENU, VDA->choice + 16);
      } else if (oltdnarr()) {
        prfmsg(EMENU, VDA->choice + 16);
        VDA->choice++;
        if (VDA->choice > 4) {
          VDA->choice = 0;
        }
        prfmsg(MMENU, VDA->choice + 16);
      } else {
        prfmsg(BEEP);
      }
      break;
    case CHARM:
      /* character menu: C creates (the creation routine takes over, so
         the routine returns 0), D deletes, X is back to the main menu;
         the arrows move the marker (vda.choice, 0 to 2; ECHAR blanks the
         old marker, CHARM draws the new one on row line+17) */
      if (samcar('C')) {
        oltcrecha();
        return (0);
      }
      if (samcar('D')) {
        oltdelcha();
        break;
      }
      if (samcar('X')) {
        oltgomenu();
        break;
      }
      if (oltuparr()) {
        prfmsg(ECHAR, VDA->choice + 17);
        VDA->choice--;
        if (VDA->choice < 0) {
          VDA->choice = 2;
        }
        prfmsg(CHARM, VDA->choice + 17);
      } else if (oltdnarr()) {
        prfmsg(ECHAR, VDA->choice + 17);
        VDA->choice++;
        if (VDA->choice > 2) {
          VDA->choice = 0;
        }
        prfmsg(CHARM, VDA->choice + 17);
      } else {
        prfmsg(BEEP);
      }
      break;
    case DELETE:
      /* delete a character: the digit 1 to 5 names it (kept in
         vda.choice), then ask "Are you sure?" */
      if (key_char < '1' || key_char > '5') {
        prfmsg(BEEP);
        break;
      }
      VDA->choice = key_char - '0';
      prfmsg(usrptr->substt = YOUSUR);
      break;
    case YOUSUR:
      /* "Are you sure? (Y/N)": Y removes the character picked (vda.choice)
         and shows the list again, N just shows the list; both clear the
         screen rows 10 to 24 and go back to
         the character list. The ending is written out twice; the
         compiler merges it. */
      if (samcar('Y')) {
        oltremcha(VDA->choice);
        oltprncha();
        oltclrlin(usrnum, 10, 24);
        oltgochar();
        break;
      }
      if (samcar('N')) {
        oltclrlin(usrnum, 10, 24);
        oltgochar();
        break;
      }
      prfmsg(BEEP);
      break;
    case ENTCLA:
      /* character creation, the class: X gives up and goes back to the
         character list (and returns 0), the arrows step through the six
         classes (vda.choice) and the name of the class is shown each time;
         any other key shows it again */
      if (samcar('X')) {
        oltgochar();
        return (0);
      }
      if (oltuparr()) {
        VDA->choice--;
        if (VDA->choice < 0) {
          VDA->choice = 5;
        }
      } else if (oltdnarr()) {
        VDA->choice++;
        if (VDA->choice == 6) {
          VDA->choice = 0;
        }
      }
      prfmsg(ENTCLA, pclass[VDA->choice].name);
      break;
    case ENTRAC:
      /* character creation, the race: the same, over the six races */
      if (samcar('X')) {
        oltgochar();
        return (0);
      }
      if (oltuparr()) {
        VDA->choice--;
        if (VDA->choice < 0) {
          VDA->choice = 5;
        }
      } else if (oltdnarr()) {
        VDA->choice++;
        if (VDA->choice == 6) {
          VDA->choice = 0;
        }
      }
      prfmsg(ENTRAC, race[VDA->choice].name);
      break;
    case ENTVAL:
      /* character creation, the abilities: up and down choose one of the
         six (vda.choice), right gives it a point and left takes one back;
         vda.points_left is the number of points still to give (30 at the
         start), so right is refused at 0 and left at 30 */
      if (samcar('X')) {
        oltgochar();
        return (0);
      }
      if (oltuparr()) {
        VDA->choice--;
        if (VDA->choice < 0) {
          VDA->choice = 5;
        }
      } else if (oltdnarr()) {
        VDA->choice++;
        if (VDA->choice > 5) {
          VDA->choice = 0;
        }
      } else if (oltriarr()) {
        if (VDA->points_left == 0) {
          prfmsg(BEEP);
        } else {
          oltaddval();
        }
      } else if (oltlfarr()) {
        if (VDA->points_left == 30) {
          prfmsg(BEEP);
        } else {
          oltsubval();
        }
      }
      oltprnval();
      break;
    case GETSTUF:
      /* what a kill left behind: X is done, = switches between the spoils
         list and the player's own pack (vda.spoils_shown is 1 while the
         spoils are shown, turned by abs(x-1)), a letter A to T picks an
         item */
      if (samcar('X')) {
        VDA->panel_up = 0;
        oltclrlin(usrnum, 17, 24);
        oltprnbuf(usrnum);
        prfmsg(usrptr->substt = GAME);
        break;
      } else if (samcar('=')) {
        oltclrlin(usrnum, 17, 17);
        VDA->spoils_shown = abs(VDA->spoils_shown - 1);
        VDA->panel_up = 0;
        if (VDA->spoils_shown == 0) {
          oltinvent(usrnum, usrnum);
          prfmsg(GETSTUF2);
        } else {
          oltinvent(usrnum, -9999);
          prfmsg(GETSTUF);
        }
        break;
      } else if (key_char >= 'A' && key_char <= 'T') {
        oltdoswit();
        break;
      }
      prfmsg(BEEP);
      break;
    case RETURN:
      /* any key after a pick-up message: clear its row and show the
         spoils or the pack screen again */
      oltclrlin(usrnum, 17, 17);
      if (VDA->spoils_shown == 1) {
        prfmsg(GETSTUF);
      } else {
        prfmsg(GETSTUF2);
      }
      usrptr->substt = GETSTUF;
      break;
    case GAME:
      /* the game itself */
      VDA->first_sight = 0;
      if (VDA->last_msg != 0) {
        /* a question is on screen (vda.last_msg holds the number of the
           message last shown): oltsubstt takes the answer */
        oltsubstt();
        break;
      }
      if (samcar('T')) {
        /* talk to another player */
        olttalkin();
        prfmsg(GAME);
        outprf(usrnum);
        clrprf();
        return (0);
      }
      if (samcar('X')) {
        /* leave the game: ask "Are you sure?" */
        prfmsg(VDA->last_msg = EXITYN);
        break;
      }
      if (VDA->plr.dead == 1) {
        /* the player is dead: no other command is allowed */
        oltprnmsg(usrnum, "You are dead, you can't do anything!");
        break;
      }
      if (samcar('$')) {
        /* the bank */
        oltbankin();
        break;
      }
      if (samcar('V')) {
        /* give something to another player: to which user? */
        prfmsg(VDA->last_msg = WHTUSR);
        break;
      }
      if (samcar('!')) {
        oltmusic();
        break;
      }
      if (samcar('=')) {
        oltswidet();
        prfmsg(GAME);
        break;
      }
      if (samcar('U')) {
        /* use something from the pack */
        VDA->panel_up = 0;
        oltinvent(usrnum, usrnum);
        prfmsg(VDA->last_msg = USEWHT);
        break;
      }
      if (samcar('N')) {
        /* information, 1 to 9 */
        prfmsg(VDA->last_msg = WHTINF);
        break;
      }
      if (samcar('J')) {
        oltjumpof();
        prfmsg(GAME);
        break;
      }
      if (samcar('F')) {
        /* fire the cannons: only from a boat (player.on_boat) */
        if (VDA->plr.on_boat == 0) {
          oltprnmsg(usrnum, "You are not on a boat!");
          break;
        }
        prfmsg(VDA->last_msg = FIRCAN);
        break;
      }
      if (samcar('Q')) {
        /* a quick spell */
        oltqikspl();
        prfmsg(GAME);
        outprf(usrnum);
        clrprf();
        return (0);
      }
      if (samcar('H')) {
        olthlpmen();
        prfmsg(GAME);
        break;
      }
      if (samcar('P')) {
        /* buy */
        oltpurgod();
        break;
      }
      if (samcar('K')) {
        /* sell */
        oltselgod();
        break;
      }
      if (samcar('D')) {
        /* destroy something from the pack */
        VDA->panel_up = 0;
        oltinvent(usrnum, usrnum);
        prfmsg(VDA->last_msg = DROP);
        break;
      }
      if (samcar('Z')) {
        /* spell list: what level of spells? */
        prfmsg(VDA->last_msg = WHTLEV);
        break;
      }
      if (samcar('R')) {
        /* ready a weapon from the pack */
        VDA->panel_up = 0;
        oltinvent(usrnum, usrnum);
        prfmsg(VDA->last_msg = RDYWHT);
        break;
      }
      if (samcar('B')) {
        oltboahrs();
        prfmsg(GAME);
        break;
      }
      if (samcar('I')) {
        /* show the pack */
        oltinvent(usrnum, usrnum);
        prfmsg(GAME);
        break;
      }
      if (samcar('M')) {
        /* make a spell: not while asleep (player.sleep_count) */
        if (VDA->plr.sleep_count != 0) {
          oltprnmsg(usrnum, "You are asleep!");
          break;
        }
        prompt_make_spell();
        prfmsg(GAME);
        outprf(usrnum);
        clrprf();
        return (0);
      }
      if (samcar('C')) {
        /* cast a spell: not while asleep (player.sleep_count) */
        if (VDA->plr.sleep_count != 0) {
          oltprnmsg(usrnum, "You are asleep!");
          break;
        }
        reset_input_mode();
        prfmsg(GAME);
        outprf(usrnum);
        clrprf();
        return (0);
      }
      if (samcar('G')) {
        oltgallup();
        prfmsg(GAME);
        break;
      }
      if (samcar('L')) {
        /* look at another character: which one? */
        prfmsg(VDA->last_msg = LOOKIN);
        prfmsg(GAME);
        break;
      }
      if (samcar('W')) {
        oltswitch();
        break;
      }
      if (samcar('E')) {
        oltenter();
        break;
      }
      if (samcar('O')) {
        oltopens();
        break;
      }
      if (samcar('S')) {
        oltsteal();
        break;
      }
      if (samcar('A')) {
        oltattack();
        break;
      }
      /* The eight steps.  Each echoes the direction, asks oltchkdir
         whether the square is free (direction 0 north, 1 east, 2 south, 3
         west, 4 north-east, 5 south-east, 6 south-west, 7 north-west),
         moves the player (row player.map_row, 0 to 47; column
         player.map_col, 0 to 157; both wrap around), tries a second
         square for a player on a horse (player.galloping = 1) and draws
         the map again.  A refused step is explained by oltnomove.  When
         the reason shown was an arrest the bell rings instead of the game
         prompt. */
      if (oltuparr()) {
        prf("NORTH");
        outprf(usrnum);
        clrprf();
        i = VDA->plr.map_row;
        /* is the square free? */
        can_move = oltchkdir(usrnum, 0);
        if (can_move == 1) {
          VDA->plr.map_row--;
          /* a horse (player.galloping) tries a second square */
          if (VDA->plr.galloping == 1 && oltchkdir(usrnum, 0) == 1) {
            VDA->plr.map_row--;
          }
          if (VDA->plr.map_row < 0) {
            VDA->plr.map_row += 48;
          }
          /* tell the other players and redraw the map */
          oltupdoth(i, VDA->plr.map_col, VDA->plr.map_row, VDA->plr.map_col,
                    VDA->plr.map_world);
          oltdismap();
        } else {
          oltnomove(can_move);
        }
        /* the bell instead of the prompt after an arrest */
        if (VDA->last_msg == ARREST) {
          prfmsg(BEEP);
        } else {
          prfmsg(GAME);
        }
#ifdef GCWINNT
      } else if (oltdnarr()) {
#else
        break;
      }
      if (oltdnarr()) {
#endif
        prf("SOUTH");
        outprf(usrnum);
        clrprf();
        i = VDA->plr.map_row;
        /* is the square free? */
        can_move = oltchkdir(usrnum, 2);
        if (can_move == 1) {
          VDA->plr.map_row++;
          /* a horse (player.galloping) tries a second square */
          if (VDA->plr.galloping == 1 && oltchkdir(usrnum, 2) == 1) {
            VDA->plr.map_row++;
          }
          if (VDA->plr.map_row > 47) {
            VDA->plr.map_row -= 48;
          }
          /* tell the other players and redraw the map */
          oltupdoth(i, VDA->plr.map_col, VDA->plr.map_row, VDA->plr.map_col,
                    VDA->plr.map_world);
          oltdismap();
        } else {
          oltnomove(can_move);
        }
        /* the bell instead of the prompt after an arrest */
        if (VDA->last_msg == ARREST) {
          prfmsg(BEEP);
        } else {
          prfmsg(GAME);
        }
#ifdef GCWINNT
      } else if (oltlfarr()) {
#else
        break;
      }
      if (oltlfarr()) {
#endif
        prf("WEST");
        outprf(usrnum);
        clrprf();
        /* is the square free? */
        can_move = oltchkdir(usrnum, 3);
        if (can_move == 1) {
          i = VDA->plr.map_col;
          VDA->plr.map_col--;
          /* a horse (player.galloping) tries a second square */
          if (VDA->plr.galloping == 1 && oltchkdir(usrnum, 3) == 1) {
            VDA->plr.map_col--;
          }
          if (VDA->plr.map_col < 0) {
            VDA->plr.map_col += 158;
          }
          /* tell the other players and redraw the map */
          oltupdoth(VDA->plr.map_row, i, VDA->plr.map_row, VDA->plr.map_col,
                    VDA->plr.map_world);
          oltdismap();
        } else {
          oltnomove(can_move);
        }
        /* the bell instead of the prompt after an arrest */
        if (VDA->last_msg == ARREST) {
          prfmsg(BEEP);
        } else {
          prfmsg(GAME);
        }
#ifdef GCWINNT
      } else if (oltriarr()) {
#else
        break;
      }
      if (oltriarr()) {
#endif
        prf("EAST");
        outprf(usrnum);
        clrprf();
        /* is the square free? */
        can_move = oltchkdir(usrnum, 1);
        if (can_move == 1) {
          i = VDA->plr.map_col;
          VDA->plr.map_col++;
          /* a horse (player.galloping) tries a second square */
          if (VDA->plr.galloping == 1 && oltchkdir(usrnum, 1) == 1) {
            VDA->plr.map_col++;
          }
          if (VDA->plr.map_col > 157) {
            VDA->plr.map_col -= 158;
          }
          /* tell the other players and redraw the map */
          oltupdoth(VDA->plr.map_row, i, VDA->plr.map_row, VDA->plr.map_col,
                    VDA->plr.map_world);
          oltdismap();
        } else {
          oltnomove(can_move);
        }
        /* the bell instead of the prompt after an arrest */
        if (VDA->last_msg == ARREST) {
          prfmsg(BEEP);
        } else {
          prfmsg(GAME);
        }
#ifdef GCWINNT
      } else if (samcar('9')) {
#else
        break;
      }
      if (samcar('9')) {
#endif
        prf("NORTHEAST");
        outprf(usrnum);
        clrprf();
        /* is the square free? */
        can_move = oltchkdir(usrnum, 4);
        if (can_move == 1) {
          j = VDA->plr.map_row;
          i = VDA->plr.map_col;
          VDA->plr.map_col++;
          VDA->plr.map_row--;
          /* a horse (player.galloping) tries a second square */
          if (VDA->plr.galloping == 1 && oltchkdir(usrnum, 4) == 1) {
            VDA->plr.map_col++;
            VDA->plr.map_row--;
          }
          if (VDA->plr.map_col > 157) {
            VDA->plr.map_col -= 158;
          }
          if (VDA->plr.map_row < 0) {
            VDA->plr.map_row += 48;
          }
          /* tell the other players and redraw the map */
          oltupdoth(j, i, VDA->plr.map_row, VDA->plr.map_col,
                    VDA->plr.map_world);
          oltdismap();
        } else {
          oltnomove(can_move);
        }
        /* the bell instead of the prompt after an arrest */
        if (VDA->last_msg == ARREST) {
          prfmsg(BEEP);
        } else {
          prfmsg(GAME);
        }
#ifdef GCWINNT
      } else if (samcar('3')) {
#else
        break;
      }
      if (samcar('3')) {
#endif
        prf("SOUTHEAST");
        outprf(usrnum);
        clrprf();
        /* is the square free? */
        can_move = oltchkdir(usrnum, 5);
        if (can_move == 1) {
          j = VDA->plr.map_row;
          i = VDA->plr.map_col;
          VDA->plr.map_col++;
          VDA->plr.map_row++;
          /* a horse (player.galloping) tries a second square */
          if (VDA->plr.galloping == 1 && oltchkdir(usrnum, 5) == 1) {
            VDA->plr.map_col++;
            VDA->plr.map_row++;
          }
          if (VDA->plr.map_col > 157) {
            VDA->plr.map_col -= 158;
          }
          if (VDA->plr.map_row > 47) {
            VDA->plr.map_row -= 48;
          }
          /* tell the other players and redraw the map */
          oltupdoth(j, i, VDA->plr.map_row, VDA->plr.map_col,
                    VDA->plr.map_world);
          oltdismap();
        } else {
          oltnomove(can_move);
        }
        /* the bell instead of the prompt after an arrest */
        if (VDA->last_msg == ARREST) {
          prfmsg(BEEP);
        } else {
          prfmsg(GAME);
        }
#ifdef GCWINNT
      } else if (samcar('1')) {
#else
        break;
      }
      if (samcar('1')) {
#endif
        prf("SOUTHWEST");
        outprf(usrnum);
        clrprf();
        /* is the square free? */
        can_move = oltchkdir(usrnum, 6);
        if (can_move == 1) {
          j = VDA->plr.map_row;
          i = VDA->plr.map_col;
          VDA->plr.map_col--;
          VDA->plr.map_row++;
          /* a horse (player.galloping) tries a second square */
          if (VDA->plr.galloping == 1 && oltchkdir(usrnum, 6) == 1) {
            VDA->plr.map_col--;
            VDA->plr.map_row++;
          }
          if (VDA->plr.map_col < 0) {
            VDA->plr.map_col += 158;
          }
          if (VDA->plr.map_row > 47) {
            VDA->plr.map_row -= 48;
          }
          /* tell the other players and redraw the map */
          oltupdoth(j, i, VDA->plr.map_row, VDA->plr.map_col,
                    VDA->plr.map_world);
          oltdismap();
        } else {
          oltnomove(can_move);
        }
        /* the bell instead of the prompt after an arrest */
        if (VDA->last_msg == ARREST) {
          prfmsg(BEEP);
        } else {
          prfmsg(GAME);
        }
#ifdef GCWINNT
      } else if (samcar('7')) {
#else
        break;
      }
      if (samcar('7')) {
#endif
        prf("NORTHWEST");
        outprf(usrnum);
        clrprf();
        /* is the square free? */
        can_move = oltchkdir(usrnum, 7);
        if (can_move == 1) {
          j = VDA->plr.map_row;
          i = VDA->plr.map_col;
          VDA->plr.map_col--;
          VDA->plr.map_row--;
          /* a horse (player.galloping) tries a second square */
          if (VDA->plr.galloping == 1 && oltchkdir(usrnum, 7) == 1) {
            VDA->plr.map_col--;
            VDA->plr.map_row--;
          }
          if (VDA->plr.map_col < 0) {
            VDA->plr.map_col += 158;
          }
          if (VDA->plr.map_row < 0) {
            VDA->plr.map_row += 48;
          }
          /* tell the other players and redraw the map */
          oltupdoth(j, i, VDA->plr.map_row, VDA->plr.map_col,
                    VDA->plr.map_world);
          oltdismap();
        } else {
          oltnomove(can_move);
        }
        /* the bell instead of the prompt after an arrest */
        if (VDA->last_msg == ARREST) {
          prfmsg(BEEP);
        } else {
          prfmsg(GAME);
        }
      }
      break;
  }
  outprf(usrnum);
  clrprf();
  return (1);
}

#ifdef GCWINNT
/*
The status-input routine of the module block (stsrou).  The system calls it
for a user who is in the module when his status changes.  A cycle status
(240) goes straight to the cycle routine; status 251 first clears the
channel's input (btucli) and then also goes to the cycle routine; every
other status gets the system's default handling.
*/
#else
/*
The status-input routine of the module block (stsrou).  The system calls it
for a user who is in the module when his status changes.  A cycle status
(240) goes straight to the cycle routine; status 251 first clears the
channel's input (btucli) and then also goes to the cycle routine; every
other status gets the system's default handling.
*/
#endif
/* The status-input routine of the module block (stsrou). */
void olt_status_input(void) /* status-input routine of the module   */
{
  if (status == CYCLE) {
    oltcycle();
  } else if (status == 251) {
    btucli(usrnum);
    oltcycle();
  } else {
    dfsthn();
  }
}

#ifdef GCWINNT
/*
The hang-up (lost carrier) routine of the module block.  It makes the
module's message file current, forgets the user who was on the status
screen if it was this user, and, when the caller was in the game, saves his
character and removes his marker from the other players' screens.
*/
#else
/*
The hang-up (lost carrier) routine of the module block.  It makes the
module's message file current, forgets the user who was on the status
screen if it was this user, and, when the caller was in the game, saves his
character and removes his marker from the other players' screens.
*/
#endif
/* The hang-up (lost carrier) routine of the module block. */
void olt_hangup(void) /* a caller has dropped carrier         */
{
  setmbk(msg_file);
#ifdef GCWINNT
  if (log_user == usrnum) {
#else
  if (usrnum == log_user) {
#endif
    log_on = 0;
  }
  if (oltingame(usrnum)) {
    oltsavcha();
    /* take his place (row player.map_row, column player.map_col) off
       the other screens */
    oltupdoth(VDA->plr.map_row, VDA->plr.map_col, 0, 0, -1);
  }
}

#ifdef GCWINNT
/*
The delete-account routine of the module block.  It is given a user-id and
removes every record of the player file that belongs to it: each record
found by the user-id key is read and deleted until none is left.
*/
#else
/*
The delete-account routine of the module block.  It is given a user-id and
removes every record of the player file that belongs to it: each record
found by the user-id key is read and deleted until none is left.
*/
#endif
/* The delete-account routine of the module block. */
void olt_delete_account(char* userid) /* delete a user's characters           */
{
  setbtv(player_btv);
  while (qrybtv(userid, 0, 55)) {
#ifdef GCWINNT
    gabbtv(NULL, absbtv(), 0);
#else
    gcrbtv(NULL, 0);
#endif
    delbtv();
  }
}

#ifdef GCWINNT
/*
The shut-down routine of the module block (the finish routine).  It closes
the message file and the data files.
*/
#else
/*
The shut-down routine of the module block (the finish routine).  It closes
the message file and the Btrieve files.  The activation file is closed here
although it was never opened (sic): its pointer is still empty.
*/
#endif
/* The shut-down routine of the module block (the finish routine). */
void olt_shutdown(void) /* close the files at shut-down         */
{
  clsmsg(msg_file);
  clsbtv(monster_btv);     /* monsters */
  clsbtv(player_btv);      /* players */
  clsbtv(map_btv);         /* maps */
  clsbtv(hole_btv);        /* ports */
  clsbtv(jail_btv);        /* jail */
#ifndef GCWINNT
  clsbtv(activation_file); /* never opened (sic) */
#endif
  clsbtv(hiscore_btv);     /* high scores */
}

#ifdef GCWINNT
/*
The midnight clean-up routine of the module block.  It does nothing.
*/
#else
/*
The midnight clean-up routine of the module block.  It does nothing.
*/
#endif
void olt_midnight_cleanup(void) /* nothing to do at midnight            */
{}

#ifdef GCWINNT
/*
Loads the maps of the three groups of worlds (0 to 6, 7 to 13 and 14 to
20) into the map caches.
*/
#else
/*
Loads the maps of the three groups of worlds (0 to 6, 7 to 13 and 14 to
20) into the map caches.
*/
#endif
/* Loads the maps of the three groups of worlds (0 to 6, 7 to 13 and 14 to
 * 20) into the map caches. */
void EXPORT oltloamap(void) /* load all the maps                    */
{
  load_maps_world_0_6();
  load_maps_world_7_13();
  load_maps_world_14_20();
}

#ifdef GCWINNT
/*
Asks the system for the volatile record kept for each user (struct vda).
*/
#else
/*
Asks the system for the volatile record kept for each user (struct vda).
*/
#endif
/* Ask the system for the volatile record kept for each user (struct vda). */
void EXPORT oltmemory(void) /* claim the per-user record            */
{
  dclvda(sizeof(struct vda));
}

#ifdef GCWINNT
/*
Reads the configuration options into the module's variables.  The 20 bytes
at world_wait and the word world_cursor are cleared; then come the yes/no
option (WHTSEE), the numbers (JALCOS, BOTCOS, the eleven spell options
SPLLGT to SPLMCN and SELPCT, kept in the fifteen words of option_words),
the four special characters, the activation code (ACTCOD, copied into its
15-byte buffer) and the highest baud rate that may play (WHTBAD, 2400 to
57600).
*/
#else
/*
Reads the configuration options into the module's variables.  The 20 bytes
at world_wait and the word world_cursor are cleared; then come the yes/no
option (WHTSEE), the numbers (JALCOS, BOTCOS, the eleven spell options
SPLLGT to SPLMCN and SELPCT, kept in the fifteen words of option_words),
the four special characters, the activation code (ACTCOD, copied into its
15-byte buffer) and the highest baud rate that may play (WHTBAD, 2400 to
57600).
*/
#endif
/* Read the configuration options into the module's variables. */
void EXPORT oltinivar(void) /* read the options                     */
{
#ifdef GCWINNT
  SHORT i; /* counter for the clearing loop        */
#else
  int i; /* counter for the clearing loop        */
#endif

  /* clear the 20 bytes (the compiler turns the loop into rep stosw) */
  for (i = 0; i < 20; i++) {
    world_wait[i] = 0;
  }
  world_cursor = 0;
  option_words[0] = ynopt(WHTSEE);
  option_words[1] = numopt(JALCOS, 0, 32767);
  option_words[2] = numopt(BOTCOS, 0, 32767);
  option_words[3] = numopt(SPLLGT, 10, 998);
  option_words[4] = numopt(SPLSLP, 10, 998);
  option_words[5] = numopt(SPLGLT, 10, 998);
  option_words[6] = numopt(SPLMSL, 10, 998);
  option_words[7] = numopt(SPLUNS, 10, 998);
  option_words[8] = numopt(SPLXRY, 10, 998);
  option_words[9] = numopt(SPLINV, 10, 998);
  option_words[10] = numopt(SPLPAR, 10, 998);
  option_words[11] = numopt(SPLCNF, 10, 998);
  option_words[12] = numopt(SPLMIN, 10, 998);
  option_words[13] = numopt(SPLMCN, 10, 998);
  option_words[14] = numopt(SELPCT, 1, 99);
  foot_symbol = chropt(YORCHA);
  horse_symbol = chropt(YORHOR);
  castle_symbol = chropt(CASTLE);
  timewarp_symbol = chropt(TIMEWARP);
#ifdef GCWINNT
  /* the activation code the sysop entered, compared by reggam */
#else
  /* the activation code the sysop entered, never read again */
#endif
  setmem(activation_code, 15, 0);
  strcpy(activation_code, stgopt(ACTCOD));
  max_baud = lngopt(WHTBAD, 2400L, 57600L);
  log_on = 0;
}

#ifdef GCWINNT
/*
Starts a new game for a player who has a character: the vda.invis_shown byte
and the vda.music_on word of his record are cleared, his typed-ahead text
(vda.onHoldText) is wiped, he is given 100 minutes of free time (btumil), the
details around him are set up, the two introduction screens are sent and the
game is entered in state PUSBEG.  Nothing happens when he has no character.
*/
#else
/*
Starts a new game for a player who has a character: the vda.invis_shown byte
and the vda.music_on word of his record are cleared, his typed-ahead text
(vda.typed_ahead) is wiped, he is given 100 minutes of free time (btumil), the
details around him are set up, the two introduction screens are sent and the
game is entered in state PUSBEG.  Nothing happens when he has no character.
*/
#endif
/* Start a new game for a player who has a character. */
void EXPORT oltbegin(void) /* start the game for this player       */
{
  if (oltqeqpla(usaptr)) {
    VDA->invis_shown = 0;
    VDA->music_on = 0;
#ifdef GCWINNT
    setmem(VDA->onHoldText, 150, 0);
#else
    setmem(VDA->typed_ahead, 150, 0);
#endif
    btumil(usrnum, 100);
    oltsetdet();
    prfmsg(OLTIMA);
    outprf(usrnum);
    clrprf();
    prfmsg(OLTIMA2);
    outprf(usrnum);
    clrprf();
    oltinfgam(1);
    prfmsg(usrptr->substt = PUSBEG);
  }
}

#ifdef GCWINNT
/*
The cycle routine: collects the user's typed text.  When the output buffer of
the channel is full to the brim (all but one byte), the key check is run and,
if it passes, the status routine runs and the typed characters from the
position the key check left (key_pos) on are appended one by one to the
150-byte typed-ahead text (vda.onHoldText, flag vda.has_typed set).
Otherwise the channel's input is read, and a line that still fits (the text
stays under 30 characters) is appended.  When the user is in the game and the
screen is up (vda.screen_up equal to 1) a cycle status is injected so that the
routine runs again; a status result of 0 sends the pending output.
*/
#else
/*
The cycle routine: collects the user's typed text.  When the output buffer of
the channel is full to the brim (all but one byte), the key check is run and,
if it passes, the status routine runs and the typed characters from the
position the key check left (key_pos) on are appended one by one to the
150-byte typed-ahead text (vda.typed_ahead, flag vda.has_typed set).
Otherwise the channel's input is read, and a line that still fits (the text
stays under 30 characters) is appended.  When the user is in the game and the
screen is up (vda.screen_up equal to 1) a cycle status is injected so that the
routine runs again; a status result of 0 sends the pending output.
*/
#endif
/* The cycle routine: collects the user's typed text. */
void EXPORT oltcycle(void) /* collect typed text for the game      */
{
#ifdef GCWINNT
  SHORT status_result; /* what oltstatus returned              */
  SHORT pos;           /* position in the input text           */
#else
  int status_result; /* what oltstatus returned              */
  int pos;           /* position in the input text           */
#endif
  char one[2];       /* one character as text                */

  status_result = 1;
  if (btuibw(usrnum) > 0 || VDA->has_typed == 1) {
    if (btuoba(usrnum) == outbsz - 1) {
      if (oltchkkey() == 1) {
        status_result = oltstatus();
        for (pos = key_pos; strlen(input) > pos; pos++) {
          setmem(one, 2, 0);
          sprintf(one, "%c", input[pos]);
#ifdef GCWINNT
          strcat(VDA->onHoldText, one);
#else
          strcat(VDA->typed_ahead, one);
#endif
          VDA->has_typed = 1;
        }
      }
    } else {
      btuinp(usrnum, input);
      btucli(usrnum);
#ifdef GCWINNT
      if (strlen(input) != 0 && strlen(input) + strlen(VDA->onHoldText) < 30) {
        strcat(VDA->onHoldText, input);
#else
      if (strlen(input) != 0 && strlen(input) + strlen(VDA->typed_ahead) < 30) {
        strcat(VDA->typed_ahead, input);
#endif
        VDA->has_typed = 1;
      }
    }
  }
  if (status_result == 1 && VDA->screen_up == 1) {
    btuinj(usrnum, CYCLE);
  }
  if (status_result == 0) {
    outprf(usrnum);
    clrprf();
  }
}

#ifdef GCWINNT
/*
Tells whether a character name is on file: the player file is searched by
the name key (key 1).  Gives 1 when it is, else 0.
*/
SHORT EXPORT oltqeqchn(char* name) /* does this character name exist?      */
#else
/*
Tells whether a character name is on file: the player file is searched by
the name key (key 1).  Gives 1 when it is, else 0.
*/
int EXPORT oltqeqchn(char* name) /* does this character name exist?      */
#endif
{
  setbtv(player_btv);
  if (qrybtv(name, 1, 55)) {
    return (1);
  } else {
    return (0);
  }
}

#ifdef GCWINNT
/*
Tells whether a user has a character: the player file is searched by the
user-id key (key 0).  Gives 1 when found, else 0.
*/
SHORT EXPORT oltqeqpla(struct usracc* usa) /* does this user have a character? */
#else
/*
Tells whether a user has a character: the player file is searched by the
user-id key (key 0).  Gives 1 when found, else 0.
*/
int EXPORT oltqeqpla(struct usracc* usa) /* does this user have a character? */
#endif
{
  setbtv(player_btv);
  if (qrybtv(usa, 0, 55)) {
    return (1);
  } else {
    return (0);
  }
}

#ifdef GCWINNT
/*
The user has asked to leave the game: the state becomes EXIT.
*/
#else
/*
The user has asked to leave the game: the state becomes EXIT.
*/
#endif
/* The user has asked to leave the game: the state becomes EXIT. */
void EXPORT oltextusr(void) /* leave the game                       */
{
  prfmsg(usrptr->substt = EXIT);
}

#ifdef GCWINNT
/*
Looks at the text the user has typed and decides whether it is a key for the
game.  Any text kept from the cycle routine (vda.onHoldText, flag
vda.has_typed) is put in front of the new input.  The input is upper-cased.  A
lone "[" is not taken (result 0).  Otherwise the result is 1, the key is the
first character, kept in key_char, and margc is 1; an escape sequence "[A" to
"[D" (the cursor keys) is turned into its letter plus 32 (the lower-case a to
d) and the position key_pos is 2 (the typed text is read from the third
character on), else 1.  With no input margc is 0.
*/
/* Looks at the text the user has typed and decides whether it is a key for
 * the game. */
SHORT oltchkkey(void)
#else
/*
Looks at the text the user has typed and decides whether it is a key for the
game.  Any text kept from the cycle routine (vda.typed_ahead, flag
vda.has_typed) is put in front of the new input.  The input is upper-cased.  A
lone "[" is not taken (result 0).  Otherwise the result is 1, the key is the
first character, kept in key_char, and margc is 1; an escape sequence "[A" to
"[D" (the cursor keys) is turned into its letter plus 32 (the lower-case a to
d) and the position key_pos is 2 (the typed text is read from the third
character on), else 1.  With no input margc is 0.
*/
/* Looks at the text the user has typed and decides whether it is a key for
 * the game. */
int EXPORT oltchkkey(void) /* was a game key typed?                */
#endif
{
#ifdef GCWINNT
  SHORT found;  /* 1 when a key was found */
#else
  int found; /* 1 when a key was found               */
#endif

  found = 0;
  key_pos = 0;
  input[0] = 0;
  btuinp(usrnum, input);
  if (VDA->has_typed == 1) {
#ifdef GCWINNT
    sprintf(input, "%s%s", VDA->onHoldText, input);
    setmem(VDA->onHoldText, 150, 0);
#else
    sprintf(input, "%s%s", VDA->typed_ahead, input);
    setmem(VDA->typed_ahead, 150, 0);
#endif
    VDA->has_typed = 0;
  }
  strupr(input);
#ifdef GCWINNT
  if (input[0] == 27) strcpy(input, input + 1);
#else
  /* an arrow key: drop the ESC in front */
  if (input[0] == 27) {
    strcpy(input, &input[1]);
  }
#endif
  if (strlen(input) != 0) {
    if (sameas("[", input) && strlen(input) == 1) {
      return (found);
    }
    key_pos = 1;
    btucli(usrnum);
    if (sameto("[A", input) || sameto("[B", input) || sameto("[C", input) ||
        sameto("[D", input)) {
      input[0] = input[1] + 32;
      key_pos = 2;
    }
    found = 1;
    key_char = input[0];
#ifdef GCWINNT
    if (key_char == 13) {
#else
    /* RETURN goes to the line input routine of the module */
    if (key_char == '\r') {
#endif
      strcpy(input, "");
      parsin();
      hdlinp();
#ifdef GCWINNT
      return 0;
#else
      return (0);
#endif
    }
    margc = 1;
  } else {
    margc = 0;
  }
  return (found);
}

#ifdef GCWINNT
/*
Tells whether the key just typed is the up arrow: "8" or "a".
*/
SHORT EXPORT oltuparr(void) /* is it the up arrow?                  */
#else
/*
Tells whether the key just typed is the up arrow: "8" or "a".
*/
int EXPORT oltuparr(void) /* is it the up arrow?                  */
#endif
{
  if (key_char == 'a' || key_char == '8') {
    return (1);
  } else {
    return (0);
  }
}

#ifdef GCWINNT
/*
Tells whether the key just typed is the down arrow: "2" or "b".
*/
SHORT EXPORT oltdnarr(void) /* is it the down arrow?                */
#else
/*
Tells whether the key just typed is the down arrow: "2" or "b".
*/
int EXPORT oltdnarr(void) /* is it the down arrow?                */
#endif
{
  if (key_char == '2' || key_char == 'b') {
    return (1);
  } else {
    return (0);
  }
}

#ifdef GCWINNT
/*
Tells whether the key just typed is the left arrow: "4" or "d".
*/
SHORT EXPORT oltlfarr(void) /* is it the left arrow?                */
#else
/*
Tells whether the key just typed is the left arrow: "4" or "d".
*/
int EXPORT oltlfarr(void) /* is it the left arrow?                */
#endif
{
  if (key_char == '4' || key_char == 'd') {
    return (1);
  } else {
    return (0);
  }
}

#ifdef GCWINNT
/*
Tells whether the key just typed is the right arrow: "6" or "c".
*/
SHORT EXPORT oltriarr(void) /* is it the right arrow?               */
#else
/*
Tells whether the key just typed is the right arrow: "6" or "c".
*/
int EXPORT oltriarr(void) /* is it the right arrow?               */
#endif
{
  if (key_char == '6' || key_char == 'c') {
    return (1);
  } else {
    return (0);
  }
}

#ifdef GCWINNT
/*
Sets the six abilities of the character being made (player.strength,
player.wisdom, player.intelligence, player.dexterity, player.constitution and
player.charisma) to the lowest values the class allows (the class table's
first group of six, pclass.stat_min), then shows three messages: OLTPOI and
OLTMIN, each with the six lowest values, and OLTMAX with the six highest
values (the second group, pclass.stat_max).
*/
#else
/*
Sets the six abilities of the character being made (player.strength,
player.wisdom, player.intelligence, player.dexterity, player.constitution and
player.charisma) to the lowest values the class allows (the class table's
first group of six, pclass.stat_min), then shows three messages: OLTPOI and
OLTMIN, each with the six lowest values, and OLTMAX with the six highest
values (the second group, pclass.stat_max).
*/
#endif
/* Initialize character abilities to their minimum values. */
void EXPORT oltminmax(void) /* set the abilities to their minimum   */
{
  VDA->plr.strength = pclass[VDA->plr.class_num].stat_min[0];
  VDA->plr.wisdom = pclass[VDA->plr.class_num].stat_min[1];
  VDA->plr.intelligence = pclass[VDA->plr.class_num].stat_min[2];
  VDA->plr.dexterity = pclass[VDA->plr.class_num].stat_min[3];
  VDA->plr.constitution = pclass[VDA->plr.class_num].stat_min[4];
  VDA->plr.charisma = pclass[VDA->plr.class_num].stat_min[5];
  prfmsg(OLTPOI, pclass[VDA->plr.class_num].stat_min[0],
         pclass[VDA->plr.class_num].stat_min[1],
         pclass[VDA->plr.class_num].stat_min[2],
         pclass[VDA->plr.class_num].stat_min[3],
         pclass[VDA->plr.class_num].stat_min[4],
         pclass[VDA->plr.class_num].stat_min[5]);
  prfmsg(OLTMIN, pclass[VDA->plr.class_num].stat_min[0],
         pclass[VDA->plr.class_num].stat_min[1],
         pclass[VDA->plr.class_num].stat_min[2],
         pclass[VDA->plr.class_num].stat_min[3],
         pclass[VDA->plr.class_num].stat_min[4],
         pclass[VDA->plr.class_num].stat_min[5]);
  prfmsg(OLTMAX, pclass[VDA->plr.class_num].stat_max[0],
         pclass[VDA->plr.class_num].stat_max[1],
         pclass[VDA->plr.class_num].stat_max[2],
         pclass[VDA->plr.class_num].stat_max[3],
         pclass[VDA->plr.class_num].stat_max[4],
         pclass[VDA->plr.class_num].stat_max[5]);
  outprf(usrnum);
  clrprf();
}

#ifdef GCWINNT
/*
Shows the ability the character-creation screen is working on.  The ability is
chosen by the menu word (vda.choice): 0 is player.strength, 1 is
player.wisdom, 2 is player.intelligence, 3 is player.dexterity, 4 is
player.constitution and 5 is player.charisma.  The state becomes ENTVAL and
the message gets the menu word plus 17 and the ability's value.
*/
#else
/*
Shows the ability the character-creation screen is working on.  The ability is
chosen by the menu word (vda.choice): 0 is player.strength, 1 is
player.wisdom, 2 is player.intelligence, 3 is player.dexterity, 4 is
player.constitution and 5 is player.charisma.  The state becomes ENTVAL and
the message gets the menu word plus 17 and the ability's value.
*/
#endif
/* Show the ability the character-creation screen is working on. */
void EXPORT oltprnval(void) /* show one ability for editing         */
{
#ifdef GCWINNT
  SHORT value; /* the ability's current value          */
#else
  int value; /* the ability's current value          */
#endif

  switch (VDA->choice) {
    case 0:
      value = VDA->plr.strength;
      break;
    case 1:
      value = VDA->plr.wisdom;
      break;
    case 2:
      value = VDA->plr.intelligence;
      break;
    case 3:
      value = VDA->plr.dexterity;
      break;
    case 4:
      value = VDA->plr.constitution;
      break;
    case 5:
      value = VDA->plr.charisma;
      break;
  }
  prfmsg(usrptr->substt = ENTVAL, VDA->choice + 17, value);
}

#ifdef GCWINNT
/*
Tells whether a character is the key just typed (key_char).
*/
SHORT EXPORT samcar(char ch) /* same as the last key?                */
#else
/*
Tells whether a character is the key just typed (key_char).
*/
int EXPORT samcar(char ch) /* same as the last key?                */
#endif
{
  if (ch == key_char) {
    return (1);
  } else {
    return (0);
  }
}

#ifdef GCWINNT
/*
Raises the ability that the character-creation screen is working on by one
point.  The ability is chosen by the menu word in the volatile record
(vda.choice): 0 is the first ability (player.strength), 1 the second
(player.wisdom), 2 the third (player.intelligence), 3 the fourth
(player.dexterity), 4 the fifth (player.constitution) and 5 the sixth
(player.charisma).  The new value may not pass the class's highest allowed
value (the class table's second group of six, in the same order); if it would,
the beep message is sent and nothing changes.  Otherwise the number of points
still to spend (vda.points_left) goes down by one and the new count is shown.
*/
#else
/*
Raises the ability that the character-creation screen is working on by one
point.  The ability is chosen by the menu word in the volatile record
(vda.choice): 0 is the first ability (player.strength), 1 the second
(player.wisdom), 2 the third (player.intelligence), 3 the fourth
(player.dexterity), 4 the fifth (player.constitution) and 5 the sixth
(player.charisma).  The new value may not pass the class's highest allowed
value (the class table's second group of six, in the same order); if it would,
the beep message is sent and nothing changes.  Otherwise the number of points
still to spend (vda.points_left) goes down by one and the new count is shown.
*/
#endif
/* Raises the ability that the character-creation screen is working on by
 * one point. */
void EXPORT oltaddval(void) /* add one point to an ability          */
{
  switch (VDA->choice) {
    case 0:
      /* raise the: first ability (player.strength) */
      if (VDA->plr.strength + 1 > pclass[VDA->plr.class_num].stat_max[0]) {
        prfmsg(BEEP);
        return;
      }
      VDA->plr.strength++;
      break;
    case 1:
      /* raise the: second ability (player.wisdom) */
      if (VDA->plr.wisdom + 1 > pclass[VDA->plr.class_num].stat_max[1]) {
        prfmsg(BEEP);
        return;
      }
      VDA->plr.wisdom++;
      break;
    case 2:
      /* raise the: third ability (player.intelligence) */
      if (VDA->plr.intelligence + 1 > pclass[VDA->plr.class_num].stat_max[2]) {
        prfmsg(BEEP);
        return;
      }
      VDA->plr.intelligence++;
      break;
    case 3:
      /* raise the: fourth ability (player.dexterity) */
      if (VDA->plr.dexterity + 1 > pclass[VDA->plr.class_num].stat_max[3]) {
        prfmsg(BEEP);
        return;
      }
      VDA->plr.dexterity++;
      break;
    case 4:
      /* raise the: fifth ability (player.constitution) */
      if (VDA->plr.constitution + 1 > pclass[VDA->plr.class_num].stat_max[4]) {
        prfmsg(BEEP);
        return;
      }
      VDA->plr.constitution++;
      break;
    case 5:
      /* raise the: sixth ability (player.charisma) */
      if (VDA->plr.charisma + 1 > pclass[VDA->plr.class_num].stat_max[5]) {
        prfmsg(BEEP);
        return;
      }
      VDA->plr.charisma++;
      break;
  }
  /* one point fewer to spend; show the count */
  VDA->points_left--;
  prfmsg(YOUHAV, VDA->points_left);
}

#ifdef GCWINNT
/*
Lowers the ability that the character-creation screen is working on by one
point: the twin of oltaddval.  The new value may not fall below the class's
lowest value (the class table's first group of six, pclass.stat_min, in the
same order as the highest values); if it would, the beep message is sent and
nothing changes.  Otherwise the number of points to spend (vda.points_left)
goes up by one and the new count is shown.
*/
#else
/*
Lowers the ability that the character-creation screen is working on by one
point: the twin of oltaddval.  The new value may not fall below the class's
lowest value (the class table's first group of six, pclass.stat_min, in the
same order as the highest values); if it would, the beep message is sent and
nothing changes.  Otherwise the number of points to spend (vda.points_left)
goes up by one and the new count is shown.
*/
#endif
/* Lowers the ability that the character-creation screen is working on by
 * one point: the twin of oltaddval. */
void EXPORT oltsubval(void) /* take one point from an ability       */
{
  switch (VDA->choice) {
    case 0:
      /* lower the: first ability (player.strength) */
      if (VDA->plr.strength - 1 < pclass[VDA->plr.class_num].stat_min[0]) {
        prfmsg(BEEP);
        return;
      }
      VDA->plr.strength--;
      break;
    case 1:
      /* lower the: second ability (player.wisdom) */
      if (VDA->plr.wisdom - 1 < pclass[VDA->plr.class_num].stat_min[1]) {
        prfmsg(BEEP);
        return;
      }
      VDA->plr.wisdom--;
      break;
    case 2:
      /* lower the: third ability (player.intelligence) */
      if (VDA->plr.intelligence - 1 < pclass[VDA->plr.class_num].stat_min[2]) {
        prfmsg(BEEP);
        return;
      }
      VDA->plr.intelligence--;
      break;
    case 3:
      /* lower the: fourth ability (player.dexterity) */
      if (VDA->plr.dexterity - 1 < pclass[VDA->plr.class_num].stat_min[3]) {
        prfmsg(BEEP);
        return;
      }
      VDA->plr.dexterity--;
      break;
    case 4:
      /* lower the: fifth ability (player.constitution) */
      if (VDA->plr.constitution - 1 < pclass[VDA->plr.class_num].stat_min[4]) {
        prfmsg(BEEP);
        return;
      }
      VDA->plr.constitution--;
      break;
    case 5:
      /* lower the: sixth ability (player.charisma) */
      if (VDA->plr.charisma - 1 < pclass[VDA->plr.class_num].stat_min[5]) {
        prfmsg(BEEP);
        return;
      }
      VDA->plr.charisma--;
      break;
  }
  /* one point more to spend; show the count */
  VDA->points_left++;
  prfmsg(YOUHAV, VDA->points_left);
}

#ifdef GCWINNT
/*
Finishes the creation of a character.  While points are still left to spend
(vda.points_left) the user is told so and shown the count, and the value
screen is printed again (oltprnval).  Otherwise the character is set up with
its starting values: map position row 16, column 37, world 0 (player.map_row,
player.map_col, player.map_world); the inventory (player.inventory), the eight
counters (player.ingredients) and the twenty values at player.ammo_qty
cleared; experience 0, hit points 200 (also kept in the long at
player.max_hit_points), level 1, no weapon, armour or shield, 300 gold
(player.gold) and 250 food (player.food); the two values from the class
table's last group become player.magic_max (also copied to player.magic_power)
and player.spell_level_adj.  The race's six ability bonuses and then the
class's six are added to the abilities (player.strength, player.wisdom,
player.intelligence, player.dexterity, player.constitution, player.charisma).
The character is saved, its summary printed and the game menu entered.
*/
#else
/*
Finishes the creation of a character.  While points are still left to spend
(vda.points_left) the user is told so and shown the count, and the value
screen is printed again (oltprnval).  Otherwise the character is set up with
its starting values: map position row 16, column 37, world 0 (player.map_row,
player.map_col, player.map_world); the inventory (player.inventory), the eight
counters (player.ingredients) and the twenty values at player.ammo_qty
cleared; experience 0, hit points 200 (also kept in the long at
player.max_hit_points), level 1, no weapon, armour or shield, 300 gold
(player.gold) and 250 food (player.food); the two values from the class
table's last group become player.magic_max (also copied to player.magic_power)
and player.spell_level_adj.  The race's six ability bonuses and then the
class's six are added to the abilities (player.strength, player.wisdom,
player.intelligence, player.dexterity, player.constitution, player.charisma).
The character is saved, its summary printed and the game menu entered.
*/
#endif
/* Finishes the creation of a character. */
void EXPORT oltfinishc(void) /* finish creating a character          */
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  /* points are still left to spend: say so and show the values again */
  if (VDA->points_left != 0) {
    prfmsg(HLPERA);
    prfmsg(STILLH);
    prfmsg(YOUHAV, VDA->points_left);
    oltprnval();
  } else {
    /* the starting position, row 16, column 37, world 0 */
    VDA->plr.map_row = 16;
    VDA->plr.map_col = 37;
    VDA->plr.map_world = 0;
    for (i = 0; i < 20; i++) {
      VDA->plr.inventory[i] = 0;
    }
    for (i = 0; i < 8; i++) {
      VDA->plr.ingredients[i] = 0;
    }
    for (i = 0; i < 20; i++) {
      VDA->plr.ammo_qty[i] = 0;
    }
    /* experience 0, hit points 200, level 1, nothing carried or worn,
       300 gold, 250 food */
    VDA->plr.experience = 0L;
    VDA->plr.hit_points = 200L;
    VDA->plr.max_hit_points = 200L;
    VDA->plr.level = 1;
    VDA->plr.weapon_num = 0;
    VDA->plr.armor_num = 0;
    VDA->plr.shield_num = 0;
    VDA->plr.gold = 300L;
    VDA->plr.unk_0x7F = 0;
    VDA->plr.food = 250L;
    VDA->plr.step_count = 0;
    VDA->plr.dead = 0;
    /* the class's two last values, kept in player.magic_max,
       player.magic_power and player.spell_level_adj */
    VDA->plr.magic_max = pclass[VDA->plr.class_num].magic_max;
    VDA->plr.magic_power = VDA->plr.magic_max;
    VDA->plr.spell_level_adj = pclass[VDA->plr.class_num].spell_level_adj;
    /* the race's six bonuses, then the class's, are added to the
       abilities */
    VDA->plr.strength += race[VDA->plr.race_num].stat_bonus[0];
    VDA->plr.wisdom += race[VDA->plr.race_num].stat_bonus[1];
    VDA->plr.intelligence += race[VDA->plr.race_num].stat_bonus[2];
    VDA->plr.dexterity += race[VDA->plr.race_num].stat_bonus[3];
    VDA->plr.constitution += race[VDA->plr.race_num].stat_bonus[4];
    VDA->plr.charisma += race[VDA->plr.race_num].stat_bonus[5];
    VDA->plr.strength += pclass[VDA->plr.class_num].stat_bonus[0];
    VDA->plr.wisdom += pclass[VDA->plr.class_num].stat_bonus[1];
    VDA->plr.intelligence += pclass[VDA->plr.class_num].stat_bonus[2];
    VDA->plr.dexterity += pclass[VDA->plr.class_num].stat_bonus[3];
    VDA->plr.constitution += pclass[VDA->plr.class_num].stat_bonus[4];
    VDA->plr.charisma += pclass[VDA->plr.class_num].stat_bonus[5];
    /* save the new character, list the account, enter the game */
    oltsavcha();
    oltprncha();
    oltgochar();
  }
}

#ifdef GCWINNT
/*
The welcome screen: the user's transfer-file state and the page-break
setting are cleared (btuxnf, btupbc), the entry message is sent, and the
user goes to the character menu.
*/
#else
/*
The welcome screen: the user's channel is put in single-key input
(key_input_on), the entry message is sent, and the user goes to the character
menu.
*/
#endif
/* Display the welcome screen for the current player. */
void EXPORT oltwelcom(void) /* welcome the player                   */
{
  key_input_on();
  prfmsg(ENTER);
  outprf(usrnum);
  oltgomenu();
}

#ifdef GCWINNT
/*
Starts a brand-new character: the create message is sent, the volatile
record (the part of the vda the size of a player record, 452 bytes) is
cleared, and the character summary is printed and the character screen
entered.
*/
#else
/*
Starts a brand-new character: the create message is sent, the volatile
record (the part of the vda the size of a player record, 452 bytes) is
cleared, and the character summary is printed and the character screen
entered.
*/
#endif
/* Start a brand-new character. */
void EXPORT oltmakcha(void) /* make a new character                 */
{
  prfmsg(CREATE);
  outprf(usrnum);
  setmem(vdaptr, sizeof(struct player), 0);
  oltprncha();
  oltgochar();
}

#ifdef GCWINNT
/*
Shows the high-score screen: the user's state becomes 32, the two
high-score messages are printed and the menu word (vda.choice) is set to 1.
*/
#else
/*
Shows the high-score screen: the user's state becomes 32, the two
high-score messages are printed and the menu word (vda.choice) is set to 1.
*/
#endif
/* Show the high-score screen. */
void EXPORT olthighsc(void) /* start the high-score display         */
{
  prfmsg(usrptr->substt = 32);
  prfmsg(HIGHTWO);
  VDA->choice = 1;
}

#ifdef GCWINNT
/*
Lists the characters of the user's account: one line each (message 63,
PLAYER) with the slot number plus 4, the name, the class and race names,
the level, the hit points and the six abilities; the lines of the
empty slots up to six get message 64 (REMCHA) filled with dashes.
The account's first character is read by key (oltqeqpla), the following ones
with qnpbtv while they still belong to the user.
*/
/* Lists the characters of the user's account. */
void oltprncha(void)
#else
/*
Lists the characters of the user's account: one line each (message 63,
PLAYER) with the slot number plus 4, the name, the class and race names,
the level, the hit points and the six abilities; the lines of the
empty slots up to six get message 64 (REMCHA) filled with dashes.
The account's first character is read by key (oltqeqpla), the following ones
with qnpbtv while they still belong to the user.
*/
/* Lists the characters of the user's account. */
void EXPORT oltprncha(void) /* list the account's characters        */
#endif
{
#ifdef GCWINNT
  SHORT i;
  SHORT j;
#else
  int i;
  int j; /* first the end flag, then the slot    */
#endif

#ifdef GCWINNT
 

  
  /* BC5 register-priority hints; this block is never evaluated. */
  /* (sic) Keep the compiler\'s local/register allocation. */
  if (0) {
    (void)i;
    (void)j;
    (void)j;
  }
#else
  /* no characters listed yet, search not finished */
#endif
  i = 0;
  j = 0;
  if (oltqeqpla(usaptr)) {
#ifdef GCWINNT
    
#else
    /* the first character of the account */
#endif
    setbtv(player_btv);
#ifdef GCWINNT
    gabbtv(&player_rec, absbtv(), 0);
#else
    gcrbtv(&player_rec, 0);
#endif
    prfmsg(PLAYER, i + 4, player_rec.name, pclass[player_rec.class_num].name,
           race[player_rec.race_num].name, player_rec.level,
           l2as(player_rec.hit_points), player_rec.strength,
           player_rec.intelligence, player_rec.constitution, player_rec.wisdom,
           player_rec.dexterity, player_rec.charisma);
    i++;
#ifdef GCWINNT
    
    if (!j) do {
#else
    /* then the next records, for as long as they are the user's */
    while (!j) {
#endif
      if (qnpbtv(56)) {
#ifdef GCWINNT
        gabbtv(&player_rec, absbtv(), 0);
#else
        gcrbtv(&player_rec, 0);
#endif
        if (sameas(player_rec.userid, usaptr->userid)) {
          prfmsg(PLAYER, i + 4, player_rec.name,
                 pclass[player_rec.class_num].name,
                 race[player_rec.race_num].name, player_rec.level,
                 l2as(player_rec.hit_points), player_rec.strength,
                 player_rec.intelligence, player_rec.constitution,
                 player_rec.wisdom, player_rec.dexterity, player_rec.charisma);
          i++;
        } else {
#ifdef GCWINNT
          
#else
          /* another user's record: the search ends */
#endif
          j = 1;
        }
      } else {
#ifdef GCWINNT
        
#else
        /* no more records */
#endif
        j = 1;
      }
#ifdef GCWINNT
    } while (!j);
#else
    }
#endif
  }
#ifdef GCWINNT
  
#else
  /* the lines of the empty slots */
#endif
  for (j = i + 1; j < 6; j++) {
    prfmsg(REMCHA, j + 3, "---------------", "----------", "----------",
           "-----", "-----", "---", "---", "---", "---", "---", "---");
  }
  outprf(usrnum);
}

#ifdef GCWINNT
/*
Goes to the main menu: the main-menu message is sent, the menu word
(vda.choice) is cleared and the screen-state word (vda.screen_up) set to 1,
the user's state becomes the main menu (58) with its message (the menu word
plus 16), echo is switched off and the input-injection code 240 is queued
(btuinj).
*/
#else
/*
Goes to the main menu: the main-menu message is sent, the menu word
(vda.choice) is cleared and the screen-state word (vda.screen_up) set to 1,
the user's state becomes the main menu (58) with its message (the menu word
plus 16), echo is switched off and the input-injection code 240 is queued
(btuinj).
*/
#endif
/* Return the player to the main menu. */
void EXPORT oltgomenu(void) /* go to the main menu                  */
{
  prfmsg(MAIN);
  VDA->choice = 0;
  VDA->screen_up = 1;
  prfmsg(usrptr->substt = MMENU, VDA->choice + 16);
  key_input_on();
  btuinj(usrnum, 240);
}

#ifdef GCWINNT
/*
Counts the characters of an account: the player file is searched for the
account's first record (key 0) and the following records are counted while
they belong to the same account.  Returns the count, 0 if there is none.
*/
/* Counts the characters of an account. */
SHORT oltmancha(
                     struct usracc* usa)
#else
/*
Counts the characters of an account: the player file is searched for the
account's first record (key 0) and the following records are counted while
they belong to the same account.  Returns the count, 0 if there is none.
*/
/* Counts the characters of an account. */
int EXPORT oltmancha(/* number of characters of an account   */
                     struct usracc* usa) /*   the account */
#endif
{
#ifdef GCWINNT
  SHORT n;
  SHORT done;
#else
  int n;
  int done;
#endif

  done = 0;
  setbtv(player_btv);
  if (!qrybtv(usa->userid, 0, 55)) {
    return (0);
  }
#ifdef GCWINNT
  gabbtv(&player_rec, absbtv(), 0);
#else
  gcrbtv(&player_rec, 0);
#endif
  n = 1;
#ifdef GCWINNT
  if (!done) do {
#else
  while (!done) {
#endif
    if (qnpbtv(56)) {
#ifdef GCWINNT
      gabbtv(&player_rec, absbtv(), 0);
#else
      gcrbtv(&player_rec, 0);
#endif
      if (sameas(player_rec.userid, usa->userid)) {
        n++;
      } else {
        done = 1;
      }
    } else {
      done = 1;
    }
#ifdef GCWINNT
  } while (!done);
#else
  }
#endif
  return (n);
}

#ifdef GCWINNT
/*
Saves the character of the user (the volatile record starts with the player
record).  The player file is searched by the character name (key 1); if the
character exists it is updated, otherwise inserted.  Then the high-score
table is brought up to date (oltupdhih).
*/
#else
/*
Saves the character of the user (the volatile record starts with the player
record).  The player file is searched by the character name (key 1); if the
character exists it is updated, otherwise inserted.  Then the high-score
table is brought up to date (oltupdhih).
*/
#endif
/* Saves the character of the user (the volatile record starts with the
 * player record). */
void EXPORT oltsavcha(void) /* save the character                   */
{
  setbtv(player_btv);
  if (qrybtv(VDA->plr.name, 1, 55)) {
#ifdef GCWINNT
    gabbtv(NULL, absbtv(), 0);
#else
    gcrbtv(NULL, 0);
#endif
    updbtv(vdaptr);
  } else {
    insbtv(vdaptr);
  }
  oltupdhih();
}

#ifdef GCWINNT
/*
Enters the character screen of a new player: lines 10 to 23 of the screen are
cleared, the menu word (vda.choice) is cleared, the character-menu message is
sent, the user's state becomes the character menu (70) with its message (the
menu word plus 17), the screen-state word (vda.screen_up) is set to 1 and the
input-injection code 240 is queued.
*/
#else
/*
Enters the character screen of a new player: lines 10 to 23 of the screen are
cleared, the menu word (vda.choice) is cleared, the character-menu message is
sent, the user's state becomes the character menu (70) with its message (the
menu word plus 17), the screen-state word (vda.screen_up) is set to 1 and the
input-injection code 240 is queued.
*/
#endif
/* Enters the character screen of a new player. */
void EXPORT oltgochar(void) /* go to the character menu             */
{
  oltclrlin(usrnum, 10, 23);
  VDA->choice = 0;
  prfmsg(CHARMEN);
  prfmsg(usrptr->substt = CHARM, VDA->choice + 17);
  VDA->screen_up = 1;
  btuinj(usrnum, 240);
}

#ifdef GCWINNT
/*
The player has chosen to create a character.  The routine asks how many
characters the user's account already holds (oltmancha); with 5 the answer is
that no more can be made (message 45, with the menu number in vda.choice plus
17 as the follow-up, message 70).  Otherwise the three messages that introduce
the creation are printed, the user's state becomes the name prompt, echo is
switched on (btuech), the screen-state word (vda.screen_up) is cleared and the
time allowed is set to 14 minutes (btumil).
*/
#else
/*
The player has chosen to create a character.  The routine asks how many
characters the user's account already holds (oltmancha); with 5 the answer is
that no more can be made (message 45, with the menu number in vda.choice plus
17 as the follow-up, message 70).  Otherwise the three messages that
introduce the creation are printed, the user's state becomes the name prompt,
line input is switched on (text_input_on), the screen-state word
(vda.screen_up) is cleared and the time allowed is set to 14 minutes
(btumil).
*/
#endif
/* The player has chosen to create a character. */
void EXPORT oltcrecha(void) /* start creating a character           */
{
  /* the account is full: five characters already */
  if (oltmancha(usaptr) == 5) {
    prfmsg(ALRHAV);
    prfmsg(CHARM, VDA->choice + 17);
  } else {
    prfmsg(SIGNUP1);
    prfmsg(HLPERA);
    prfmsg(HLPNAM);
    prfmsg(usrptr->substt = ENTNAM);
#ifdef GCWINNT
    line_input_on();
#else
    text_input_on();
#endif
    VDA->screen_up = 0;
    btumil(usrnum, 14);
  }
}

#ifdef GCWINNT
/*
The player has chosen to delete a character: the user's state becomes the
delete prompt and its message is printed.
*/
#else
/*
The player has chosen to delete a character: the user's state becomes the
delete prompt and its message is printed.
*/
#endif
/* The player has chosen to delete a character: the user's state becomes the
 * delete prompt and its message is printed. */
void EXPORT oltdelcha(void) /* ask which character to delete        */
{
  prfmsg(usrptr->substt = DELETE);
}

#ifdef GCWINNT
/*
Clears the lines from first to last of the character's screen: each is
sent as message 74 (CLRLIN) with the line number, except line 18 of a user
who is in the game state, which is sent as message 75 (CLRLIN2).  The text
is then sent to the user and the output buffer cleared.
*/
/* Clears the lines from first to last of the character's screen. */
void oltclrlin(           
                      SHORT unum,  
                      SHORT first, 
                      SHORT last)
#else
/*
Clears the lines from first to last of the character's screen: each is
sent as message 74 (CLRLIN) with the line number, except line 18 of a user
who is in the game state, which is sent as message 75 (CLRLIN2).  The text
is then sent to the user and the output buffer cleared.
*/
/* Clears the lines from first to last of the character's screen. */
void EXPORT oltclrlin(           /* clear a range of screen lines        */
                      int unum,  /*   the user number                    */
                      int first, /*   the first line                     */
                      int last)  /*   the last line                      */
#endif
{
#ifdef GCWINNT
  SHORT line; /* one line of text being read or formatted */
  for (line = first; line < last + 1; line++) {
    if (line == 18 && (*usroff(unum)).substt == GAME) {
#else
  int i;

  for (i = first; i < last + 1; i++) {
    if (i == 18 && user[unum].substt == GAME) {
#endif
      prfmsg(CLRLIN2);
    } else {
#ifdef GCWINNT
      prfmsg(CLRLIN, line);
#else
      prfmsg(CLRLIN, i);
#endif
    }
  }
  outprf(unum);
  clrprf();
}

#ifdef GCWINNT
/*
Deletes the character the user chose from the player file.  The player
records of the user's account are read in order (qrybtv on the user id,
then qnpbtv for the next); the record that is the which-th one (counting
from 1) is deleted.  The search ends at the first record that no longer
belongs to the account.
*/
/* Deletes the character the user chose from the player file. */
void oltremcha(           
                      SHORT which)
#else
/*
Deletes the character the user chose from the player file.  The player
records of the user's account are read in order (qrybtv on the user id,
then qnpbtv for the next); the record that is the which-th one (counting
from 1) is deleted.  The search ends at the first record that no longer
belongs to the account.
*/
/* Deletes the character the user chose from the player file. */
void EXPORT oltremcha(           /* delete one of the user's characters  */
                      int which) /*   the number of the character, 1 up  */
#endif
{
#ifdef GCWINNT
  SHORT n;
  SHORT done;
#else
  int done;
  int n;
#endif

  done = 0;
#ifdef GCWINNT
  
#else
  /* look at the user's first character record */
#endif
  setbtv(player_btv);
  n = 1;
  if (qrybtv(usaptr, 0, 55)) {
#ifdef GCWINNT
    gabbtv(&player_rec, absbtv(), 0);
#else
    gcrbtv(&player_rec, 0);
#endif
    if (n == which) {
      delbtv();
      return;
    }
    n++;
#ifdef GCWINNT
    
    if (!done) do {
#else
    /* go on with the next records while they are the user's */
    while (!done) {
#endif
      if (qnpbtv(56)) {
#ifdef GCWINNT
        gabbtv(&player_rec, absbtv(), 0);
#else
        gcrbtv(&player_rec, 0);
#endif
        if (sameas(usaptr->userid, player_rec.userid)) {
          if (n == which) {
            delbtv();
            return;
          }
          n++;
        } else {
#ifdef GCWINNT
          
#else
          /* another user's record: the search ends */
#endif
          done = 1;
        }
      } else {
        done = 1;
      }
#ifdef GCWINNT
    } while (!done);
#else
    }
#endif
  }
}

#ifdef GCWINNT
/*
Shows the character's information screen.  The character of the user is loaded
first (oltloacha), then one message per value is printed: the name, the six
abilities (player.strength strength, player.wisdom wisdom, player.intelligence
intelligence, player.dexterity dexterity, player.constitution constitution,
player.charisma charisma), the experience (player.experience), the hit points
(player.hit_points) and the level (player.level); the text is sent to the user
and the buffer cleared; then come the gold (player.gold), the food
(player.food) and the names of the class (player.class_num), race
(player.race_num), weapon (player.weapon_num), armour (player.armor_num) and
shield (player.shield_num), which are sent in their turn.  Last the map row,
column and world of the character (player.map_row, player.map_col,
player.map_world) are saved in the volatile record (vda.saved_row,
vda.saved_col, vda.saved_world).
*/
#else
/*
Shows the character's information screen.  The character of the user is loaded
first (oltloacha), then one message per value is printed: the name, the six
abilities (player.strength strength, player.wisdom wisdom, player.intelligence
intelligence, player.dexterity dexterity, player.constitution constitution,
player.charisma charisma), the experience (player.experience), the hit points
(player.hit_points) and the level (player.level); the text is sent to the user
and the buffer cleared; then come the gold (player.gold), the food
(player.food) and the names of the class (player.class_num), race
(player.race_num), weapon (player.weapon_num), armour (player.armor_num) and
shield (player.shield_num), which are sent in their turn.  Last the map row,
column and world of the character (player.map_row, player.map_col,
player.map_world) are saved in the volatile record (vda.saved_row,
vda.saved_col, vda.saved_world).
*/
#endif
/* Show the character's information screen. */
void EXPORT oltprninf(          /* show the character's information     */
#ifdef GCWINNT
                      SHORT unum) /*   the user number                    */
#else
                      int unum) /*   the user number                    */
#endif
{
  oltloacha(unum);
  prfmsg(CHANAM, VDA->plr.name);
  prfmsg(CHASTR, VDA->plr.strength);
  prfmsg(CHAWIS, VDA->plr.wisdom);
  prfmsg(CHAEXP, l2as(VDA->plr.experience));
  prfmsg(CHAINT, VDA->plr.intelligence);
  prfmsg(CHADEX, VDA->plr.dexterity);
  prfmsg(CHAHIT, l2as(VDA->plr.hit_points));
  prfmsg(CHACON, VDA->plr.constitution);
  prfmsg(CHACHA, VDA->plr.charisma);
  prfmsg(CHALVL, VDA->plr.level);
  outprf(usrnum);
  clrprf();
  prfmsg(CHAGOL, l2as(VDA->plr.gold));
  prfmsg(CHAFOD, l2as(VDA->plr.food));
  prfmsg(CHACLA, pclass[VDA->plr.class_num].name);
  prfmsg(CHARAC, race[VDA->plr.race_num].name);
  prfmsg(CHAWEA, weapon[VDA->plr.weapon_num].name);
  prfmsg(CHAARM, armor[VDA->plr.armor_num].name);
  prfmsg(CHASLD, material[VDA->plr.shield_num].name);
  outprf(usrnum);
  clrprf();
  VDA->saved_row = VDA->plr.map_row;
  VDA->saved_col = VDA->plr.map_col;
  VDA->saved_world = VDA->plr.map_world;
}

#ifdef GCWINNT
/*
Loads the character of the user into the volatile record.  The user's
character records are read in order (qrybtv on the user id, then qnpbtv
for each following one) straight into the volatile record (vdaptr), until
the which-th one (counting from 1) has been read.
*/
#else
/*
Loads the character of the user into the volatile record.  The user's
character records are read in order (qrybtv on the user id, then qnpbtv
for each following one) straight into the volatile record (vdaptr), until
the which-th one (counting from 1) has been read.
*/
#endif
/* Loads the character of the user into the volatile record. */
void EXPORT oltloacha(           /* load one of the user's characters    */
#ifdef GCWINNT
                      SHORT which) /*   the number of the character, 1 up  */
#else
                      int which) /*   the number of the character, 1 up  */
#endif
{
#ifdef GCWINNT
  SHORT n;
#else
  int n;
#endif

  setbtv(player_btv);
  if (qrybtv(usaptr, 0, 55)) {
#ifdef GCWINNT
    gabbtv(vdaptr, absbtv(), 0);
#else
    gcrbtv(vdaptr, 0);
#endif
    n = 1;
    if (n == which) {
      return;
    }
    while (n != which) {
      n++;
      qnpbtv(56);
#ifdef GCWINNT
      gabbtv(vdaptr, absbtv(), 0);
#else
      gcrbtv(vdaptr, 0);
#endif
      if (n > which) {
        break;
      }
    }
  }
}

#ifdef GCWINNT
/*
Shows one page of the game information (the help screens of the information
menu).  Message CLRHLP is printed first; then the page picks the text: pages
1, 2 and 5 print message INFO plus the page number; page 3 prints it with the
eight values from player.ingredients of the character; page 4 prints how far
the character is from the far corner of the map (150 minus the column
player.map_col, 160 minus the row player.map_row, 20 minus the world
player.map_world); page 6 prints it with the long at player.bank_gold.  The
text is then sent to the user.
*/
#else
/*
Shows one page of the game information (the help screens of the information
menu).  Message CLRHLP is printed first; then the page picks the text: pages
1, 2 and 5 print message INFO plus the page number; page 3 prints it with the
eight values from player.ingredients of the character; page 4 prints how far
the character is from the far corner of the map (150 minus the column
player.map_col, 160 minus the row player.map_row, 20 minus the world
player.map_world); page 6 prints it with the long at player.bank_gold.  The
text is then sent to the user.
*/
#endif
/* Show one page of the game information (the help screens of the
 * information menu). */
void EXPORT oltinfgam(          /* show a page of the game information  */
#ifdef GCWINNT
                      SHORT page) /*   the page number, 1 to 6            */
#else
                      int page) /*   the page number, 1 to 6            */
#endif
{
  prfmsg(CLRHLP);
  switch (page) {
    case 1:
      prfmsg(INFO + page);
      break;
    case 2:
      prfmsg(INFO + page);
      break;
    case 3:
      prfmsg(INFO + page, VDA->plr.ingredients[0], VDA->plr.ingredients[1],
             VDA->plr.ingredients[2], VDA->plr.ingredients[3],
             VDA->plr.ingredients[4], VDA->plr.ingredients[5],
             VDA->plr.ingredients[6], VDA->plr.ingredients[7]);
      break;
    case 4:
      prfmsg(INFO + page, 150 - VDA->plr.map_col, 160 - VDA->plr.map_row,
             20 - VDA->plr.map_world);
      break;
    case 5:
      prfmsg(INFO + page);
      break;
    case 6:
      prfmsg(INFO + page, l2as(VDA->plr.bank_gold));
      break;
  }
  outprf(usrnum);
  clrprf();
}

#ifdef GCWINNT
/*
Prints the map to the user.  First the world number of the character
(player.map_world) is remembered.  Unless the user is in the state 225, the 40
monsters of the character's world are looked at: one that is alive
(monster.map_world is not -1), is fighting this user (monster.target is the
user number, but not the -9999 of nobody) is made to take its turn (oltmoncha
chooses the direction, oltmonupd moves it; the monster's number as a negative
user number stands for the monster).  Then "Printing Map" is written to the
log and the map is printed (oltprnmap).
*/
#else
/*
Prints the map to the user.  First the world number of the character
(player.map_world) is remembered.  Unless the user is in the state 225, the 40
monsters of the character's world are looked at: one that is alive
(monster.map_world is not -1), is fighting this user (monster.target is the
user number, but not the -9999 of nobody) is made to take its turn (oltmoncha
chooses the direction, oltmonupd moves it; the monster's number as a negative
user number stands for the monster).  Then "Printing Map" is written to the
log and the map is printed (oltprnmap).
*/
#endif
/* Prints the map to the user. */
void EXPORT oltdismap(void) /* print the map to the user            */
{
#ifdef GCWINNT
  SHORT i;
  SHORT world; /* world number for the current operation */
  SHORT dir; /* direction of movement or view */
#else
  int i;
  int world; /* world number for the current operation */
  int dir; /* direction of movement or view */
#endif

#ifdef GCWINNT
  (void)world;
#endif
  world = VDA->plr.map_world;
#ifdef GCWINNT
  if (VDA->last_msg != ARREST) {
#else
  if (VDA->last_msg != 225) {
#endif
    for (i = 0; i < 40; i++) {
      cur_monster = monster_record_by_world(VDA->plr.map_world, i);
      if (cur_monster->map_world != -1 && cur_monster->target == usrnum &&
          cur_monster->target != -9999) {
        dir = oltmoncha();
        oltmonupd(cur_monster->number, -(cur_monster->number + 1), dir);
      }
    }
  }
#ifndef GCWINNT
  log_line_to_file("Printing Map\n\n");
#endif
  oltprnmap(world);
}

#ifdef GCWINNT
/*
Draws the map the player sees.  The window is 19 columns by 9 rows around the
player (the player's row player.map_row and column player.map_col on the map
of the world given).  Each cell is fetched from the map (2:A98C), the two
special characters are replaced by the option characters, and the cell goes
into the 9 x 21 screen buffer.  The same buffer is kept in the player's own
record (vda.screen).  In the dark without a light the buffer is blanked.  The
other players in the game, then the monsters of the world, that stand inside
the window are put on the map as letters and entered in or removed from the
detail list; a monster is given the letter A + its position in the list.  The
window is then sent line by line (message PRNMAP) with the ANSI colour chosen
by the character shown, followed by the end of the line colour and the output
to the user.
*/
/* Draws the map the player sees. */
void oltprnmap(           
                      SHORT world)
#else
/*
Draws the map the player sees.  The window is 19 columns by 9 rows around the
player (the player's row player.map_row and column player.map_col on the map
of the world given).  Each cell is fetched from the map (2:B160), the two
special characters are replaced by the option characters, and the cell goes
into the 9 x 21 screen buffer.  The same buffer is kept in the player's own
record (vda.screen).  In the dark without a light the buffer is blanked.  The
other players in the game, then the monsters of the world, that stand inside
the window are put on the map as letters and entered in or removed from the
detail list; a monster is given the letter A + its position in the list.  The
window is then sent line by line (message PRNMAP) with the ANSI colour chosen
by the character shown, followed by the end of the line colour and the output
to the user.
*/
/* Draws the map the player sees. */
void EXPORT oltprnmap(           /* show the map around the player       */
                      int world) /*   the world to show                  */
#endif
{
#ifdef GCWINNT
  SHORT i;            
  SHORT j;            
  SHORT row0;          /* the player's row */
  SHORT col0;          /* the player's column */
  SHORT r;             /* window row of a cell */
  SHORT c;            
  unsigned char ch;  /* the character at a cell */
  SHORT color;         /* the colour last sent */
#else
  int i;            /* row, monster number          */
  int j;            /* column                       */
  int row0;         /* the player's row      */
  int col0;         /* the player's column   */
  int r;            /* window row of a cell         */
  int c;            /* window column of a cell      */
  unsigned char ch; /* the character at a cell      */
  int color;        /* the colour last sent         */
#endif

  row0 = VDA->plr.map_row;
  col0 = VDA->plr.map_col;
#ifdef GCWINNT
  
#else
  /* fetch the cells of the window, wrapping round the map edges */
#endif
  for (i = 0; i < 9; i++) {
    setmem(screen_buf[i], 21, 0);
    setmem(VDA->screen[i], 21, 0);
    for (j = 0; j < 19; j++) {
      r = row0 + i - 4;
      c = col0 + j - 9;
      if (r < 0) {
        r += 48;
      }
      if (r > 47) {
        r -= 48;
      }
      if (c < 0) {
        c += 158;
      }
      if (c > 157) {
        c -= 158;
      }
      ch = map_char_wrapped(r, c, world);
      if (ch == 155) {
        ch = castle_symbol;
      }
      if (ch == 228) {
        ch = timewarp_symbol;
      }
      screen_buf[i][j] = ch;
    }
    screen_buf[i][19] = 0;
  }
  oltfixmap();
#ifdef GCWINNT
  
#else
  /* in the dark with no light the map is shown blank */
#endif
  if (oltindark(usrnum) && !olthaslit(usrnum)) {
    for (i = 0; i < 9; i++) {
      setmem(screen_buf[i], 20, 176);
    }
  }
  if (VDA->plr.owl_eyes == 1) {
    VDA->plr.light_time++;
  }
#ifdef GCWINNT
  
#else
  /* the other players in the game */
#endif
  for (othusn = 0; othusn < nterms; othusn++) {
    if (oltingame(othusn) && othusn != usrnum) {
      if (oltinarea(usrnum, VDAOF(othusn)->plr.map_row,
                    VDAOF(othusn)->plr.map_col, VDAOF(othusn)->plr.map_world) &&
          (VDAOF(othusn)->plr.invis_time == 0 || VDA->see_hidden == 1)) {
        if (!oltindet(usrnum, othusn)) {
          oltadddet(usrnum, VDAOF(othusn)->plr.name, othusn);
        }
        r = VDAOF(othusn)->plr.map_row - row0;
        c = VDAOF(othusn)->plr.map_col - col0;
        if (r < -4) {
          r += 48;
        }
        if (r > 4) {
          r -= 48;
        }
        if (c < -9) {
          c += 158;
        }
        if (c > 9) {
          c -= 158;
        }
        r += 4;
        c += 9;
        screen_buf[r][c] = oltdetpos(usrnum, othusn) + 'A';
      } else {
        if (oltindet(usrnum, othusn)) {
          oltdeldet(usrnum, othusn);
        }
      }
    }
  }
#ifdef GCWINNT
  
#else
  /* the monsters of the world */
#endif
  for (i = 0; i < 40; i++) {
    cur_monster = monster_record_by_world(VDA->plr.map_world, i);
    if (cur_monster->map_world == VDA->plr.map_world) {
      if (oltinarea(usrnum, cur_monster->map_row, cur_monster->map_col,
                    cur_monster->map_world) &&
          (cur_monster->invis_time == 0 || VDA->see_hidden == 1)) {
#ifdef GCWINNT
        
#else
        /* kind 49 (0x31), while the player is fighting
           (player.crime) and it fights nobody yet (monster.target
           = -9999): it takes on this player */
#endif
        if (cur_monster->kind == 49 && VDA->plr.crime != 0 &&
            cur_monster->target == -9999) {
          cur_monster->target = usrnum;
        }
#ifdef GCWINNT
        
#else
        /* monsters are in the detail list as -(number+1) */
#endif
        if (!oltindet(usrnum, -(cur_monster->number + 1))) {
          oltadddet(usrnum, monster_name[cur_monster->kind],
                    -(cur_monster->number + 1));
        }
        r = cur_monster->map_row - row0;
        c = cur_monster->map_col - col0;
        if (r < -4) {
          r += 48;
        }
        if (r > 4) {
          r -= 48;
        }
        if (c < -9) {
          c += 158;
        }
        if (c > 9) {
          c -= 158;
        }
        r += 4;
        c += 9;
        screen_buf[r][c] = oltdetpos(usrnum, -(cur_monster->number + 1)) + 'A';
      } else {
        if (oltindet(usrnum, -(cur_monster->number + 1))) {
          oltdeldet(usrnum, -(cur_monster->number + 1));
        }
      }
    }
  }
  if (VDA->plr.owl_eyes == 1) {
    VDA->plr.light_time--;
  }
  prfmsg(WHITE);
#ifdef GCWINNT
  
  if ((VDA->plr.on_horse == 0 && VDA->plr.on_boat == 0)) { screen_buf[4][9] = foot_symbol; } else { screen_buf[4][9] = horse_symbol; }
  
#else
  /* the player is shown as the yorcha or the yorhor character */
  screen_buf[4][9] = (VDA->plr.on_horse == 0 && VDA->plr.on_boat == 0)
                         ? foot_symbol
                         : horse_symbol;
  /* send the window, changing the colour with the character */
#endif
  color = 7;
  for (i = 7; i < 16; i++) {
    prfmsg(PRNMAP, i);
    for (j = 0; j < 19; j++) {
      ch = screen_buf[i - 7][j];
      if (i - 7 == 4 && j == 9) {
        if (color != 6) {
          prf("\x1b[36m");
        }
        color = 6;
      } else if (ch >= 'A' && ch <= 'Z') {
        if (color != 1) {
          prf("\x1b[31m");
        }
        color = 1;
      } else if (ch == ':' || ch == '.' || ch == 30) {
        if (color != 2) {
          prf("\x1b[32m");
        }
        color = 2;
      } else if (ch == 156 || ch == 18 || ch == 14 || ch == 21 || ch == 233 ||
                 ch == '=' || ch == '|' || ch == '!' || ch == 254 ||
                 ch == '+' || ch == '\'' || ch == '$' ||
                 ch == timewarp_symbol || ch == castle_symbol || ch == 21 ||
                 ch == 127 || ch == 232 || ch == 234 || ch == 156 ||
                 ch == '@' || ch == '*') {
        if (color != 3) {
          prf("\x1b[33m");
        }
        color = 3;
      } else if (ch == 247) {
        if (color != 4) {
          prf("\x1b[34m");
        }
        color = 4;
      } else if (ch == 239) {
        if (color != 5) {
          prf("\x1b[35m");
        }
        color = 5;
      } else {
        if (color != 7) {
          prf("\x1b[37m");
        }
        color = 7;
      }
      prf("%c", screen_buf[i - 7][j]);
    }
  }
#ifdef GCWINNT
  
#else
  /* the first time the map is shown with player.invis_time set, message
     INVIS (199) is sent and vda.invis_shown records that it was */
#endif
  if (VDA->plr.invis_time != 0 && VDA->invis_shown == 0) {
    prfmsg(INVIS);
    VDA->invis_shown = 1;
  }
  prf("\x1b[37m");
  outprf(usrnum);
  clrprf();
}

#ifdef GCWINNT
/*
Can a player or a monster step one square in a direction?  The caller names
the mover (unum: a user number of 0 or more is a player, a negative number
is a monster stored as -(slot+1)) and a direction 0 to 7 (0 up, 1 right,
2 down, 3 left, 4 up-right, 5 down-right, 6 down-left, 7 up-left).  The
square is worked out from the mover's place (rows 0 to 47, columns 0 to 157,
wrapped round the map) and the answer is a reason number: 1 the step is
allowed, 2 a monster may also take it when it is close enough to its target,
0 a monster refuses, and 10 to 26 are the reasons that oltnomove() turns into
a text (the edge of the map, a wall, another mover, no food, water and so on).
Stepping on some squares has a side effect for a player: the force field
takes the hiking boots, the castle toll of 200000 gold is charged, a jail
key or a boat gate key is used up, the frigate is boarded or left, and each
step counts down the burning and poison and eats the food.
*/
/* Can a player or a monster step one square in a direction? */
SHORT oltchkdir(          
                     SHORT unum, 
                     SHORT dir)
#else
/*
Can a player or a monster step one square in a direction?  The caller names
the mover (unum: a user number of 0 or more is a player, a negative number
is a monster stored as -(slot+1)) and a direction 0 to 7 (0 up, 1 right,
2 down, 3 left, 4 up-right, 5 down-right, 6 down-left, 7 up-left).  The
square is worked out from the mover's place (rows 0 to 47, columns 0 to 157,
wrapped round the map) and the answer is a reason number: 1 the step is
allowed, 2 a monster may also take it when it is close enough to its target,
0 a monster refuses, and 10 to 26 are the reasons that oltnomove() turns into
a text (the edge of the map, a wall, another mover, no food, water and so on).
Stepping on some squares has a side effect for a player: the force field
takes the hiking boots, the castle toll of 200000 gold is charged, a jail
key or a boat gate key is used up, the frigate is boarded or left, and each
step counts down the burning and poison and eats the food.
*/
/* Can a player or a monster step one square in a direction? */
int EXPORT oltchkdir(          /* may the mover step in a direction?   */
                     int unum, /*   user number, or -(slot+1)          */
                     int dir)  /*   direction, 0 to 7                  */
#endif
{
#ifdef GCWINNT
  SHORT row;          /* row of the new square */
  SHORT oldcol;       /* column the mover stands in */
  SHORT world;        /* the world number */
  SHORT col;          /* column of the new square */
  SHORT rowlo;        /* the first row of the map */
  SHORT rowhi;        /* the last row of the map */
  SHORT collo;        /* the first column of the map */
  SHORT colhi;        /* the last column of the map */
  char ch;          /* the map character on the new square */
  SHORT ismon;        /* 1 when the mover is a monster */
  double dist_new;  /* distance of the new square from home */
  double dist_old;  /* distance of the old square from home */
  double dx;        /* row distance, wrapped */
  double dy;        /* column distance, wrapped */
#else
  int oldrow;      /* row the mover stands in              */
  int oldcol;      /* column the mover stands in           */
  int world;       /* the world number                     */
  int row;         /* row of the new square                */
  int col;         /* column of the new square             */
  int rowlo;       /* the first row of the map             */
  int rowhi;       /* the last row of the map              */
  int collo;       /* the first column of the map          */
  int colhi;       /* the last column of the map           */
  char ch;         /* the map character on the new square  */
  int ismon;       /* 1 when the mover is a monster        */
  double dist_new; /* distance of the new square from home */
  double dist_old; /* distance of the old square from home */
  double dx;       /* row distance, wrapped                */
  double dy;       /* column distance, wrapped             */
#endif

  ismon = 0;
#ifdef GCWINNT
  
#else
  /* where the mover stands: a player's place or a monster's */
#endif
  if (unum >= 0) {
#ifdef GCWINNT
    row = VDAOF(unum)->plr.map_row;
#else
    oldrow = VDAOF(unum)->plr.map_row;
#endif
    oldcol = VDAOF(unum)->plr.map_col;
    world = VDAOF(unum)->plr.map_world;
  } else {
    cur_monster = monster_record_by_slot(-(unum + 1));
#ifdef GCWINNT
    row = cur_monster->map_row;
#else
    oldrow = cur_monster->map_row;
#endif
    oldcol = cur_monster->map_col;
    world = cur_monster->map_world;
    ismon = 1;
  }
#ifdef GCWINNT
  
#else
  /* move one square in the direction */
  row = oldrow;
#endif
  col = oldcol;
  if (dir == 0) {
    row--;
  }
  if (dir == 1) {
    col++;
  }
  if (dir == 2) {
    row++;
  }
  if (dir == 3) {
    col--;
  }
  if (dir == 4) {
    row--;
    col++;
  }
  if (dir == 5) {
    row++;
    col++;
  }
  if (dir == 6) {
    row++;
    col--;
  }
  if (dir == 7) {
    row--;
    col--;
  }
#ifdef GCWINNT
  
#else
  /* wrap round the 48 by 158 map */
#endif
  if (row < 0) {
    row += 48;
  }
  if (row > 47) {
    row -= 48;
  }
  if (col < 0) {
    col += 158;
  }
  if (col > 157) {
    col -= 158;
  }
  rowlo = 0;
  rowhi = 47;
  collo = 0;
  colhi = 157;
  if (row < rowlo || row > rowhi || col < collo || col > colhi) {
    return (10);
  }
  ch = map_char_wrapped(row, col, world);
#ifdef GCWINNT
  
#else
  /* corner and junction pieces of the border: the end of the world */
#endif
  if (ch == 0xC0 || ch == 0xDA || ch == 0xBF || ch == 0xD9 || ch == 0xC3 ||
      ch == 193) {
    return (10);
  }
#ifdef GCWINNT
  
#else
  /* wall characters stop a player; a monster only when its monster.domain
     is set */
#endif
  if ((ch > 0xB8 && ch < 0xBD) || (ch > 0xC7 && ch < 0xCF)) {
    if (unum >= 0) {
      return (11);
    }
    cur_monster = monster_record_by_slot(-(unum + 1));
    if (cur_monster->domain != 0) {
      return (11);
    }
  }
#ifdef GCWINNT
  
#else
  /* the straight wall pieces */
#endif
  if (ch == 0xC4 || ch == 0xB3) {
    return (16);
  }
#ifdef GCWINNT
  
#else
  /* somebody already stands there */
#endif
  if (oltchekon(unum, row, col, world)) {
    return (12);
  }
#ifdef GCWINNT
  
#else
  /* the half-block pieces */
#endif
  if (ch == 0xDE || ch == 0xDD || ch == 0xDC || ch == 0xDF) {
    return (20);
  }
  if (ismon == 0) {
#ifdef GCWINNT
    
#else
    /* a player; player.paralyze_time and player.sleep_count are flags
       that refuse every step (their meaning is not shown by this code)
       */
#endif
    if (VDAOF(unum)->plr.paralyze_time != 0) {
      return (24);
    }
    if (VDAOF(unum)->plr.sleep_count != 0) {
      return (23);
    }
#ifdef GCWINNT
    
#else
    /* the force field takes every pair of hiking boots (item 3) */
#endif
    if (ch == 0xAE && olthavitm(unum, 3)) {
      while (olthavitm(unum, 3)) {
        oltremitm(unum, 3);
      }
      oltprnmsg(unum,
                "The force field has stripped you of "
                "your hiking boots!");
    }
#ifdef GCWINNT
    
#else
    /* the castle toll, taken from the gold (player.gold) */
#endif
    if (ch == 215) {
      if (VDAOF(unum)->plr.gold < 200000L) {
        return (25);
      }
      VDAOF(unum)->plr.gold -= 200000L;
      prfmsg(UPDGOL, l2as(VDAOF(unum)->plr.gold));
      outprf(unum);
      clrprf();
      oltprnmsg(unum,
                "You have just been charged 200000g "
                "for the Castle Toll");
    }
#ifdef GCWINNT
    
#else
    /* the jail door needs the jail key (item 1) */
#endif
    if (ch == 197) {
      if (olthavitm(unum, 1)) {
        oltsetjail(row, col, world, 1);
        oltsetpic(row, col, world, ' ');
        oltremitm(unum, 1);
        oltprnmsg(unum, "You just used your Jail Key!");
      } else {
        return (21);
      }
    }
#ifdef GCWINNT
    
#else
    /* the gate needs all six keys, items 11 to 17 */
#endif
    if (ch == 173) {
      if (!olthavitm(unum, 11) || !olthavitm(unum, 12) ||
          !olthavitm(unum, 13) || !olthavitm(unum, 14) ||
          !olthavitm(unum, 15) || !olthavitm(unum, 16) ||
          !olthavitm(unum, 17)) {
        return (26);
      }
    }
#ifdef GCWINNT
    
#else
    /* the boat gate needs the boat gate key (item 2) */
#endif
    if (ch == 30) {
      if (olthavitm(unum, 2)) {
        oltremitm(unum, 2);
        oltprnmsg(unum, "You just used your Boat gate key!");
      } else {
        return (22);
      }
    }
#ifdef GCWINNT
    
#else
    /* player.dead set means dead (it is set below when the hit points
       run out); player.food is the food, no food no step */
#endif
    if (VDAOF(unum)->plr.dead == 1) {
      return (17);
    }
    if (VDAOF(unum)->plr.food == 0) {
      return (13);
    }
    if (ch == 0xF7 && VDAOF(unum)->plr.on_boat == 0) {
      return (14);
    }
    if (ch == 0xEF && !olthavitm(unum, 3)) {
      return (15);
    }
#ifdef GCWINNT
    
#else
    /* player.on_boat is 1 while the player is on the frigate;
       player.on_horse is 1 for a player who may not board it */
#endif
    if (ch == 0xE9 && VDAOF(unum)->plr.on_horse == 1) {
      return (18);
    }
    if (ch == 0xE9 && VDAOF(unum)->plr.on_boat == 1) {
      return (19);
    }
#ifdef GCWINNT
    
#else
    /* a player on the frigate who steps onto land leaves it */
#endif
    if (ch != 0xF7 && ch != 0xE8 && VDAOF(unum)->plr.on_boat == 1) {
      oltsetpic(VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world, 233);
      VDAOF(unum)->plr.on_boat = 0;
      strcpy(text_buf, "\x1B[36mYou have just gotten off of your frigate.");
      oltprnmsg(unum, text_buf);
    }
#ifdef GCWINNT
    
#else
    /* stepping from land onto the water boards the frigate */
#endif
    if (ch == 233) {
      oltsetpic(row, col, VDA->plr.map_world, 247);
      VDAOF(unum)->plr.on_boat = 1;
      strcpy(text_buf, "\x1B[36mYou have just boarded a frigate.");
      oltprnmsg(unum, text_buf);
    }
#ifdef GCWINNT
    
#else
    /* burning: one hit point lost per step, player.burn_count counts
       down */
#endif
    if (VDAOF(unum)->plr.burn_count > 0) {
#ifdef GCWINNT
      VDAOF(unum)->plr.burn_count -= 1L;
#else
      VDAOF(unum)->plr.burn_count--;
#endif
      VDAOF(unum)->plr.hit_points -= 1;
      prfmsg(UPDHIT, l2as(VDAOF(unum)->plr.hit_points));
      outprf(unum);
      clrprf();
      if (VDAOF(unum)->plr.hit_points == 0) {
        VDAOF(unum)->plr.dead = 1;
        strcpy(text_buf,
               "\x1B[36mYou have just died from all "
               "of your burns!");
        oltprnmsg(unum, text_buf);
      }
      if (VDAOF(unum)->plr.burn_count == 0) {
        strcpy(text_buf, "\x1B[36mThe flames on you have just gone out!");
        oltprnmsg(unum, text_buf);
      }
    }
#ifdef GCWINNT
    
#else
    /* poison: the same with the player.poison_count counter */
#endif
    if (VDAOF(unum)->plr.poison_count > 0) {
#ifdef GCWINNT
      VDAOF(unum)->plr.poison_count -= 1L;
#else
      VDAOF(unum)->plr.poison_count--;
#endif
      VDAOF(unum)->plr.hit_points -= 1;
      prfmsg(UPDHIT, l2as(VDAOF(unum)->plr.hit_points));
      outprf(unum);
      clrprf();
      if (VDAOF(unum)->plr.hit_points == 0) {
        VDAOF(unum)->plr.dead = 1;
        strcpy(text_buf, "\x1B[36mYou have just died from poisoning!");
        oltprnmsg(unum, text_buf);
      }
      if (VDAOF(unum)->plr.poison_count == 0) {
        strcpy(text_buf, "\x1B[36mThe poison has just worn off!");
        oltprnmsg(unum, text_buf);
      }
    }
#ifdef GCWINNT
    
    VDAOF(unum)->plr.step_count += 1L;
#else
    /* player.step_count counts steps; every fifth uses one unit of food
       (player.food), and a player below the hit-point limit
       (player.max_hit_points) who is neither burning nor poisoned heals
       by (constitution player.constitution + 10)/10 */
    VDAOF(unum)->plr.step_count++;
#endif
    if (VDAOF(unum)->plr.step_count == 5) {
      VDAOF(unum)->plr.step_count = 0;
      VDAOF(unum)->plr.food -= 1;
      prfmsg(UPDFOD, l2as(VDAOF(unum)->plr.food));
      if (VDAOF(unum)->plr.max_hit_points > VDAOF(unum)->plr.hit_points &&
          VDAOF(unum)->plr.poison_count == 0 &&
          VDAOF(unum)->plr.burn_count == 0) {
        VDAOF(unum)->plr.hit_points +=
            (VDAOF(unum)->plr.constitution + 10) / 10;
        prfmsg(UPDHIT, l2as(VDAOF(unum)->plr.hit_points));
      }
      outprf(unum);
      clrprf();
      if (VDAOF(unum)->plr.burn_count >= 1) {
        strcpy(text_buf, "\x1B[37mRemember, you are still on fire!");
        oltprnmsg(unum, text_buf);
      }
    }
  } else {
#ifdef GCWINNT
    
    if (ch == 0xC5 && cur_monster->kind != 0x31) return (0);
    if (cur_monster->paralyze_time != 0) return (0);
    if (cur_monster->sleep_count != 0) return (0);
    if (!oltchkdom(cur_monster->domain, ch)) return (0);
    
#else
    /* a monster */
    if ((ch == 0xC5 && cur_monster->kind != 0x31) ||
        cur_monster->paralyze_time != 0 || cur_monster->sleep_count != 0 ||
        !oltchkdom(cur_monster->domain, ch)) {
      return (0);
    }
    /* distance of the new square from the monster's home square */
#endif
    dx = row - cur_monster->home_row;
    dy = col - cur_monster->home_col;
    if (dx < -4.0) {
      dx += 48;
    }
    if (dx > 4) {
      dx -= 48;
    }
    if (dy < -9.0) {
      dy += 158;
    }
    if (dy > 9) {
      dy -= 158;
    }
    dist_new = sqrt(dx * dx + dy * dy);
#ifdef GCWINNT
    
#else
    /* and of the square it stands on now */
#endif
    dx = cur_monster->map_row - cur_monster->home_row;
    dy = cur_monster->map_col - cur_monster->home_col;
    if (dx < -4.0) {
      dx += 48;
    }
    if (dx > 4) {
      dx -= 48;
    }
    if (dy < -9.0) {
      dy += 158;
    }
    if (dy > 9) {
      dy -= 158;
    }
    dist_old = sqrt(dx * dx + dy * dy);
    if (cur_monster->target == -9999) {
#ifdef GCWINNT
      
#else
      /* no target: it may wander while it stays within its range
         of home, or when the step brings it nearer */
#endif
      if (cur_monster->range < dist_new && dist_new > dist_old) {
        return (2);
      }
    } else if (cur_monster->target >= 0) {
#ifdef GCWINNT
      
#else
      /* chasing a player: a step that leaves it less than 2 squares
         from the player is allowed */
#endif
      dist_new = sqrt(
          (VDAOF(cur_monster->target)->plr.map_row - cur_monster->map_row) *
              (VDAOF(cur_monster->target)->plr.map_row - cur_monster->map_row) +
          (VDAOF(cur_monster->target)->plr.map_col - cur_monster->map_col) *
              (VDAOF(cur_monster->target)->plr.map_col - cur_monster->map_col));
      if (dist_new < 2.0) {
        return (2);
      }
    }
  }
  return (1);
}

#ifdef GCWINNT
/*
Tells the player why a step on the map was refused.  The caller passes
a reason number from 10 to 26; the matching text is copied into the
100-byte work line text_buf and then sent to the player with
oltprnmsg().  A number outside that range sends the work line as it
stands (zeroed first, so an empty line).  Reason 10 first copies the
"end of the world" text but, having no break, falls straight into the
code of reason 11, which copies the "walls" text over it (sic: the
"end of the world" text is never shown).
*/
#else
/*
Tells the player why a step on the map was refused.  The caller passes
a reason number from 10 to 26; the matching text is copied into the
100-byte work line text_buf and then sent to the player with
oltprnmsg().  A number outside that range sends the work line as it
stands (zeroed first, so an empty line).  Reason 10 first copies the
"end of the world" text but, having no break, falls straight into the
code of reason 11, which copies the "walls" text over it (sic: the
"end of the world" text is never shown).
*/
#endif
/* Report the player why a step on the map was refused. */
void EXPORT oltnomove(            /* tell the player why a move failed    */
#ifdef GCWINNT
                      SHORT reason) /*   reason number, 10 to 26            */
#else
                      int reason) /*   reason number, 10 to 26            */
#endif
{
  /* start with an empty work line */
  setmem(text_buf, 100, 0);
  /* choose the text of the reason (the ESC [ 31 m makes it red) */
  switch (reason) {
    case 10:
      strcpy(text_buf, "\x1B[31mYou have reached the end of the world!");
      /* (sic) no break: the walls text below overwrites this one */
    case 11:
      strcpy(text_buf, "\x1B[31mYou can not walk through walls!");
      break;
    case 12:
      strcpy(text_buf, "\x1B[31mYou can not walk on someone else!");
      break;
    case 13:
      strcpy(text_buf, "\x1B[31mYou have no food left and can not move!");
      break;
    /* terrain and objects in the way */
    case 14:
      strcpy(text_buf, "\x1B[31mYou can not walk on water!");
      break;
    case 15:
      strcpy(text_buf,
             "\x1B[31mYou can not walk through the mountains without "
             "Hiking Boots!");
      break;
    case 16:
      strcpy(text_buf, "\x1B[31mYou can not walk through a closed door!");
      break;
    /* the player's own state */
    case 17:
      strcpy(text_buf, "\x1B[31mYou are DEAD! You can not move!");
      break;
    case 18:
      strcpy(text_buf,
             "\x1B[31mYou can not board a boat while you are on a "
             "Horse!");
      break;
    case 19:
      strcpy(text_buf, "\x1B[31mYou are already on a boat!");
      break;
    case 20:
      strcpy(text_buf, "\x1B[31mYou can not walk on the sign!");
      break;
    /* doors, boats and signs */
    case 21:
      strcpy(text_buf, "\x1B[31mYou can not walk through a locked jail door!");
      break;
    case 22:
      strcpy(text_buf, "\x1B[31mYou can not get to a boat without a boat key!");
      break;
    /* sleep, paralysis and what the walker lacks */
    case 23:
      strcpy(text_buf, "\x1B[31mYou are asleep, you can not move!");
      break;
    case 24:
      strcpy(text_buf, "\x1B[31mYou are paralyzed, you can not move!");
      break;
    case 25:
      strcpy(text_buf, "\x1B[31mYou do not have the money to pay the toll!");
      break;
    case 26:
      strcpy(text_buf, "\x1B[31mYou do not have all 7 rings!");
      break;
  }
  /* send the line to the player */
  oltprnmsg(usrnum, text_buf);
}

#ifdef GCWINNT
/*
Clears the detail list of the current player.  The 24 detail lines are
each emptied and filled with fourteen dashes (the "free" look), their
numbers are set to 1000 (free), the five 100-byte message lines are
cleared and four counters of the record are reset to zero.
*/
#else
/*
Clears the detail list of the current player.  The 24 detail lines are
each emptied and filled with fourteen dashes (the "free" look), their
numbers are set to 1000 (free), the five 100-byte message lines are
cleared and four counters of the record are reset to zero.
*/
#endif
/* Clears the detail list of the current player. */
void EXPORT oltsetdet(void) /* empty the detail list of the player  */
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  for (i = 0; i < 24; i++) {
    setmem(VDA->detail_text[i], 15, 0);
    strcpy(VDA->detail_text[i], "--------------");
    VDA->detail_num[i] = 1000;
  }
  for (i = 0; i < 5; i++) {
    setmem(VDA->msg_line[i], 100, 0);
  }
  VDA->panel_up = 0;
  VDA->last_msg = 0;
  VDA->detail_page = 0;
  VDA->see_hidden = 0;
}

#ifdef GCWINNT
/*
Fills the current player's detail list for the first time: every other player
who is in the game, whose place the current player can see (oltinarea() with
the other player's row player.map_row, column player.map_col and world
player.map_world) and whose flag player.invis_time is zero is added to the
current player's list with his name and user number.
*/
#else
/*
Fills the current player's detail list for the first time: every other player
who is in the game, whose place the current player can see (oltinarea() with
the other player's row player.map_row, column player.map_col and world
player.map_world) and whose flag player.invis_time is zero is added to the
current player's list with his name and user number.
*/
#endif
/* Fill the current player's detail list for the first time. */
void EXPORT oltfirstt(void) /* add the current player to the lists  */
{
  for (othusn = 0; othusn < nterms; othusn++) {
    if (oltingame(othusn) && othusn != usrnum &&
        oltinarea(usrnum, VDAOF(othusn)->plr.map_row,
                  VDAOF(othusn)->plr.map_col, VDAOF(othusn)->plr.map_world) &&
        VDAOF(othusn)->plr.invis_time == 0) {
      oltadddet(usrnum, VDAOF(othusn)->plr.name, othusn);
    }
  }
}

#ifdef GCWINNT
/*
Tells whether a place on the map can be seen by a player or monster.  The
viewer is user number unum (a negative number is a monster, slot -(unum+1),
whose row monster.map_row, column monster.map_col and world monster.map_world
come from its record; the monster record pointer cur_monster is put back
afterwards).  A player standing in the dark without a light sees nothing.  The
place (row, col) must be in the same world and inside the window of 9 rows and
19 columns around the viewer.  When the window crosses a map edge the place is
tested a second time, moved round by the map size (48 rows, 158 columns).
Inside the window the place is seen when the option option_words[0] is on,
when the viewer is a monster, or when the viewer's own screen buffer
(vda.screen, 21 columns wide, the viewer at row 4 and column 9) holds an
asterisk at that place.  Returns 1 when seen, 0 when not.
*/
/* Report whether a place on the map can be seen by a player or monster. */
SHORT oltinarea(           
                     SHORT unum,  
                     SHORT row,   
                     SHORT col,   
                     SHORT world)
#else
/*
Tells whether a place on the map can be seen by a player or monster.  The
viewer is user number unum (a negative number is a monster, slot -(unum+1),
whose row monster.map_row, column monster.map_col and world monster.map_world
come from its record; the monster record pointer cur_monster is put back
afterwards).  A player standing in the dark without a light sees nothing.  The
place (row, col) must be in the same world and inside the window of 9 rows and
19 columns around the viewer.  When the window crosses a map edge the place is
tested a second time, moved round by the map size (48 rows, 158 columns).
Inside the window the place is seen when the option option_words[0] is on,
when the viewer is a monster, or when the viewer's own screen buffer
(vda.screen, 21 columns wide, the viewer at row 4 and column 9) holds an
asterisk at that place.  Returns 1 when seen, 0 when not.
*/
/* Report whether a place on the map can be seen by a player or monster. */
int EXPORT oltinarea(           /* is a place inside a viewer's window  */
                     int unum,  /*   the viewer; negative: a monster    */
                     int row,   /*   map row of the place               */
                     int col,   /*   map column of the place            */
                     int world) /*   world of the place                 */
#endif
{
#ifdef GCWINNT
  SHORT vrow;     /* the viewer's map row */
  SHORT vcol;     /* the viewer's map column */
  SHORT top;      /* first row of the window */
  SHORT bottom;   /* last row of the window */
  SHORT left;     /* first column of the window */
  SHORT right;    /* last column of the window */
  SHORT saved;   
  SHORT wrapped;  /* 1 when the window crosses an edge */
  SHORT dr;       /* row distance */
  SHORT dc; /* column distance */
  (void) unum;
  (void) unum;
      
#else
  int vrow;    /* the viewer's map row            */
  int vcol;    /* the viewer's map column         */
  int vworld;  /* the viewer's world              */
  int top;     /* first row of the window         */
  int bottom;  /* last row of the window          */
  int left;    /* first column of the window      */
  int right;   /* last column of the window       */
  int dr;      /* row distance                    */
  int dc;      /* column distance                 */
  int saved;   /* the monster that was in hand    */
  int wrapped; /* 1 when the window crosses an edge */
#endif

  wrapped = 0;
  saved = cur_monster->number;
  if (unum >= 0) {
    vrow = VDAOF(unum)->plr.map_row;
    vcol = VDAOF(unum)->plr.map_col;
#ifdef GCWINNT
    dr = VDAOF(unum)->plr.map_world;
#else
    vworld = VDAOF(unum)->plr.map_world;
#endif
    if (oltindark(unum) && !olthaslit(unum)) {
      return (0);
    }
  } else {
    cur_monster = monster_record_by_slot(-(unum + 1));
    vrow = cur_monster->map_row;
    vcol = cur_monster->map_col;
#ifdef GCWINNT
    dr = cur_monster->map_world;
#else
    vworld = cur_monster->map_world;
#endif
    cur_monster = monster_record_by_slot(saved);
  }
#ifdef GCWINNT
  if (world != dr) {
#else
  if (world != vworld) {
#endif
    return (0);
  }
  top = vrow - 4;
  bottom = vrow + 4;
  left = vcol - 9;
  right = vcol + 9;
  if (row >= top && row <= bottom && col >= left && col <= right) {
    if (option_words[0] != 0) {
      return (1);
    }
    if (unum >= 0) {
#ifdef GCWINNT
      
#else
      /* the place's row and column relative to the viewer, wrapped
         round the map edges, then moved to the screen buffer's
         origin (the viewer sits at row 4, column 9) */
#endif
      dr = row - vrow;
      dc = col - vcol;
      if (dr < -4) {
        dr += 48;
      }
      if (dr > 4) {
        dr -= 48;
      }
      if (dc < -9) {
        dc += 158;
      }
      if (dc > 9) {
        dc -= 158;
      }
      dr += 4;
      dc += 9;
#ifdef GCWINNT
      
#else
      /* an asterisk on the viewer's own screen is a seen place */
#endif
      if (VDAOF(unum)->screen[dr][dc] == '*') {
        return (1);
      }
    } else {
      return (1);
    }
  }
  if (top < 0) {
    wrapped = 1;
    row -= 48;
  } else if (bottom > 47) {
    wrapped = 1;
    row += 48;
  }
  if (left < 0) {
    wrapped = 1;
    col -= 158;
  } else if (right > 157) {
    wrapped = 1;
    col += 158;
  }
  if (wrapped == 0) {
    return (0);
  }
  if (row >= top && row <= bottom && col >= left && col <= right) {
    if (option_words[0] != 0) {
      return (1);
    }
    if (unum >= 0) {
#ifdef GCWINNT
      
#else
      /* the place's row and column relative to the viewer, wrapped
         round the map edges, then moved to the screen buffer's
         origin (the viewer sits at row 4, column 9) */
#endif
      dr = row - vrow;
      dc = col - vcol;
      if (dr < -4) {
        dr += 48;
      }
      if (dr > 4) {
        dr -= 48;
      }
      if (dc < -9) {
        dc += 158;
      }
      if (dc > 9) {
        dc -= 158;
      }
      dr += 4;
      dc += 9;
#ifdef GCWINNT
      
#else
      /* an asterisk on the viewer's own screen is a seen place */
#endif
      if (VDAOF(unum)->screen[dr][dc] == '*') {
        return (1);
      }
    } else {
      return (1);
    }
  }
  return (0);
}

#ifdef GCWINNT
/*
Puts a name into the first free line of a player's detail list.  The 24 lines
(18 bytes each at vda.detail_text, their numbers at vda.detail_num, 1000
meaning free) are searched for the first free one.  The line is cleared and
filled with the one-character mark and the name ("%c %-14.14s"): the mark is
the option character horse_symbol when the player is on a horse
(player.on_horse) or on a boat (player.on_boat), the character 254 for a
detail number below zero; otherwise the line holds just the name.  The line's
number is set to detail, the line is shown with oltprndet() and the search
ends.
*/
#else
/*
Puts a name into the first free line of a player's detail list.  The 24 lines
(18 bytes each at vda.detail_text, their numbers at vda.detail_num, 1000
meaning free) are searched for the first free one.  The line is cleared and
filled with the one-character mark and the name ("%c %-14.14s"): the mark is
the option character horse_symbol when the player is on a horse
(player.on_horse) or on a boat (player.on_boat), the character 254 for a
detail number below zero; otherwise the line holds just the name.  The line's
number is set to detail, the line is shown with oltprndet() and the search
ends.
*/
#endif
/* Puts a name into the first free line of a player's detail list. */
void EXPORT oltadddet(            /* add a name to a player's detail list */
#ifdef GCWINNT
                      SHORT unum,   /*   the player whose list it is        */
#else
                      int unum,   /*   the player whose list it is        */
#endif
                      char* name, /*   the name to list                   */
#ifdef GCWINNT
                      SHORT detail) /*   its number (1000 is free)          */
#else
                      int detail) /*   its number (1000 is free)          */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  for (i = 0; i < 24; i++) {
    if (VDAOF(unum)->detail_num[i] == 1000) {
      setmem(VDAOF(unum)->detail_text[i], 18, 0);
      if (detail >= 0) {
        if (VDAOF(unum)->plr.on_horse == 1 || VDAOF(unum)->plr.on_boat == 1) {
          sprintf(VDAOF(unum)->detail_text[i], "%c %-14.14s", horse_symbol,
                  name);
        } else {
          strcpy(VDAOF(unum)->detail_text[i], name);
        }
      } else {
        sprintf(VDAOF(unum)->detail_text[i], "%c %-14.14s", 254, name);
      }
      VDAOF(unum)->detail_num[i] = detail;
      oltprndet(unum, i);
      break;
    }
  }
}

#ifdef GCWINNT
/*
Shows one line of a player's detail list on his screen with message DETAIL
(number 183).  The 24 lines sit in two pages of twelve: the first page while
the record's vda.detail_page is zero, the second page otherwise.  Line n is
drawn in column 2 + n % 3 (2, 3 or 4) and its width is 6, 25, 45 or 64
characters in turn for each group of three.  The text is the line itself (18
bytes, detail_text[n]).  The output is then sent and the buffer cleared.
*/
#else
/*
Shows one line of a player's detail list on his screen with message DETAIL
(number 183).  The 24 lines sit in two pages of twelve: the first page while
the record's vda.detail_page is zero, the second page otherwise.  Line n is
drawn in column 2 + n % 3 (2, 3 or 4) and its width is 6, 25, 45 or 64
characters in turn for each group of three.  The text is the line itself (18
bytes, detail_text[n]).  The output is then sent and the buffer cleared.
*/
#endif
/* Show one line of a player's detail list on his screen with message DETAIL
 * (number 183). */
void EXPORT oltprndet(            /* show one detail line to a player     */
#ifdef GCWINNT
                      SHORT unum,   /*   the player                         */
                      SHORT detail) /*   which line, 0 to 23                */
#else
                      int unum,   /*   the player                         */
                      int detail) /*   which line, 0 to 23                */
#endif
{
  /* the first page (lines 0 to 11) while vda.detail_page is zero */
  if (VDAOF(unum)->detail_page == 0) {
    switch (detail) {
      /* lines 0 to 2, 6 characters wide */
      case 0:
        prfmsg(DETAIL, 2, 6, VDAOF(unum)->detail_text[0]);
        break;
      case 1:
        prfmsg(DETAIL, 3, 6, VDAOF(unum)->detail_text[1]);
        break;
      case 2:
        prfmsg(DETAIL, 4, 6, VDAOF(unum)->detail_text[2]);
        break;
      /* lines 3 to 5, 25 characters wide */
      case 3:
        prfmsg(DETAIL, 2, 25, VDAOF(unum)->detail_text[3]);
        break;
      case 4:
        prfmsg(DETAIL, 3, 25, VDAOF(unum)->detail_text[4]);
        break;
      case 5:
        prfmsg(DETAIL, 4, 25, VDAOF(unum)->detail_text[5]);
        break;
      /* lines 6 to 8, 45 characters wide */
      case 6:
        prfmsg(DETAIL, 2, 45, VDAOF(unum)->detail_text[6]);
        break;
      case 7:
        prfmsg(DETAIL, 3, 45, VDAOF(unum)->detail_text[7]);
        break;
      case 8:
        prfmsg(DETAIL, 4, 45, VDAOF(unum)->detail_text[8]);
        break;
      /* lines 9 to 11, 64 characters wide */
      case 9:
        prfmsg(DETAIL, 2, 64, VDAOF(unum)->detail_text[9]);
        break;
      case 10:
        prfmsg(DETAIL, 3, 64, VDAOF(unum)->detail_text[10]);
        break;
      case 11:
        prfmsg(DETAIL, 4, 64, VDAOF(unum)->detail_text[11]);
        break;
    }
  } else {
    /* the second page (lines 12 to 23) */
    switch (detail) {
      /* lines 12 to 14, 6 characters wide */
      case 12:
        prfmsg(DETAIL, 2, 6, VDAOF(unum)->detail_text[12]);
        break;
      case 13:
        prfmsg(DETAIL, 3, 6, VDAOF(unum)->detail_text[13]);
        break;
      case 14:
        prfmsg(DETAIL, 4, 6, VDAOF(unum)->detail_text[14]);
        break;
      /* lines 15 to 17, 25 characters wide */
      case 15:
        prfmsg(DETAIL, 2, 25, VDAOF(unum)->detail_text[15]);
        break;
      case 16:
        prfmsg(DETAIL, 3, 25, VDAOF(unum)->detail_text[16]);
        break;
      case 17:
        prfmsg(DETAIL, 4, 25, VDAOF(unum)->detail_text[17]);
        break;
      /* lines 18 to 20, 45 characters wide */
      case 18:
        prfmsg(DETAIL, 2, 45, VDAOF(unum)->detail_text[18]);
        break;
      case 19:
        prfmsg(DETAIL, 3, 45, VDAOF(unum)->detail_text[19]);
        break;
      case 20:
        prfmsg(DETAIL, 4, 45, VDAOF(unum)->detail_text[20]);
        break;
      /* lines 21 to 23, 64 characters wide */
      case 21:
        prfmsg(DETAIL, 2, 64, VDAOF(unum)->detail_text[21]);
        break;
      case 22:
        prfmsg(DETAIL, 3, 64, VDAOF(unum)->detail_text[22]);
        break;
      case 23:
        prfmsg(DETAIL, 4, 64, VDAOF(unum)->detail_text[23]);
        break;
    }
  }
  /* send what was built and clear the output buffer */
  outprf(unum);
  clrprf();
}

#ifdef GCWINNT
/*
Finds a number in a player's detail list.  Returns the line (0 to 23)
that holds it, or 25 when it is not there.
*/
SHORT EXPORT oltdetpos(            /* line of the list holding a number    */
                     SHORT unum,   /*   the player whose list it is        */
                     SHORT detail) /*   the number to look for             */
#else
/*
Finds a number in a player's detail list.  Returns the line (0 to 23)
that holds it, or 25 when it is not there.
*/
int EXPORT oltdetpos(            /* line of the list holding a number    */
                     int unum,   /*   the player whose list it is        */
                     int detail) /*   the number to look for             */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  for (i = 0; i < 24; i++) {
    if (VDAOF(unum)->detail_num[i] == detail) {
      return (i);
    }
  }
  return (25);
}

#ifdef GCWINNT
/*
The current player has moved from (orow, ocol) to (nrow, ncol) in the
given world.  Every other player in the game is told, if his screen
shows the place.  If the new place is inside his window and the
current player is not yet in his detail list, the current player is
added to it and drawn at his new place with the letter A plus his list
position.  If he is already in the list, the old place is redrawn (as a
monster letter when a monster stands there, otherwise as the plain map
character) and the new place is drawn.  If the new place is not in the
window (or the current player's flag player.invis_time is set) but he is in the
list, he is taken out of it and the old place is redrawn.  The screen
position of a place is its distance from the other player plus 11 rows
and plus 38 columns.
*/
#else
/*
The current player has moved from (orow, ocol) to (nrow, ncol) in the
given world.  Every other player in the game is told, if his screen
shows the place.  If the new place is inside his window and the
current player is not yet in his detail list, the current player is
added to it and drawn at his new place with the letter A plus his list
position.  If he is already in the list, the old place is redrawn (as a
monster letter when a monster stands there, otherwise as the plain map
character) and the new place is drawn.  If the new place is not in the
window (or the current player's flag player.invis_time is set) but he is in the
list, he is taken out of it and the old place is redrawn.  The screen
position of a place is its distance from the other player plus 11 rows
and plus 38 columns.
*/
#endif
/* The current player has moved from (orow, ocol) to (nrow, ncol) in the
 * given world. */
void EXPORT oltupdoth(           /* show a player's move to the others   */
#ifdef GCWINNT
                      SHORT orow,  /*   old map row                        */
                      SHORT ocol,  /*   old map column                     */
                      SHORT nrow,  /*   new map row                        */
                      SHORT ncol,  /*   new map column                     */
                      SHORT world) /*   world of both places               */
#else
                      int orow,  /*   old map row                        */
                      int ocol,  /*   old map column                     */
                      int nrow,  /*   new map row                        */
                      int ncol,  /*   new map column                     */
                      int world) /*   world of both places               */
#endif
{
#ifdef GCWINNT
  SHORT i;      /* the other player             */
  SHORT x;      /* screen row of a place        */
  SHORT prow;   /* the other player's map row   */
  SHORT pcol;   /* the other player's map column */
  SHORT pworld; /* the other player's world     */
  SHORT y;      /* screen column of a place     */
  SHORT n;      /* monster number, then letter  */
#else
  int prow;   /* the other player's map row   */
  int pcol;   /* the other player's map column */
  int pworld; /* the other player's world     */
  int i;      /* the other player             */
  int x;      /* screen row of a place        */
  int y;      /* screen column of a place     */
  int n;      /* monster number, then letter  */
#endif

  for (i = 0; i < nterms; i++) {
    if (!oltingame(i)) {
      continue;
    }
#ifdef GCWINNT
    if (i == usrnum) {
#else
    if (usrnum == i) {
#endif
      continue;
    }
    prow = VDAOF(i)->plr.map_row;
    pcol = VDAOF(i)->plr.map_col;
    pworld = VDAOF(i)->plr.map_world;
    if (oltinarea(i, nrow, ncol, world) && VDA->plr.invis_time == 0) {
      if (!oltindet(i, usrnum)) {
        /* not in his list yet: add him and draw the new place */
        oltadddet(i, VDA->plr.name, usrnum);
        x = nrow - prow + 11;
        y = ncol - pcol + 38;
        oltprnchh(i, nrow, ncol, VDAOF(i)->plr.map_world, x, y,
                  oltdetpos(i, usrnum) + 65);
      } else {
        /* already listed: redraw the old place, draw the new */
        x = orow - prow + 11;
        y = ocol - pcol + 38;
        if (oltchekonm(orow, ocol, pworld)) {
          n = oltmonnum(orow, ocol, pworld);
          n = oltdetpos(i, n) + 65;
          oltprnchh(i, orow, ocol, pworld, x, y, n);
        } else {
          oltprnmpp(i, pworld, orow, ocol, x, y);
        }
        x = nrow - prow + 11;
        y = ncol - pcol + 38;
        oltprnchh(i, nrow, ncol, VDAOF(i)->plr.map_world, x, y,
                  oltdetpos(i, usrnum) + 65);
      }
    } else if (oltindet(i, usrnum)) {
      oltdeldet(i, usrnum);
      x = orow - prow + 11;
      y = ocol - pcol + 38;
      oltprnmpp(i, pworld, orow, ocol, x, y);
    }
  }
}

#ifdef GCWINNT
/*
Tells whether a number is in a player's detail list: 1 when it is,
0 when it is not.
*/
SHORT EXPORT oltindet(            /* is a number in the detail list       */
                    SHORT unum,   /*   the player whose list it is        */
                    SHORT detail) /*   the number to look for             */
#else
/*
Tells whether a number is in a player's detail list: 1 when it is,
0 when it is not.
*/
int EXPORT oltindet(            /* is a number in the detail list       */
                    int unum,   /*   the player whose list it is        */
                    int detail) /*   the number to look for             */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  for (i = 0; i < 24; i++) {
    if (VDAOF(unum)->detail_num[i] == detail) {
      return (1);
    }
  }
  return (0);
}

#ifdef GCWINNT
/*
Takes a number out of a player's detail list: the line holding it is
made free again (number 1000, the line cleared and filled with fourteen
dashes) and redrawn with oltprndet().  Does nothing if it is not there.
*/
#else
/*
Takes a number out of a player's detail list: the line holding it is
made free again (number 1000, the line cleared and filled with fourteen
dashes) and redrawn with oltprndet().  Does nothing if it is not there.
*/
#endif
/* Takes a number out of a player's detail list. */
void EXPORT oltdeldet(            /* remove a number from the detail list */
#ifdef GCWINNT
                      SHORT unum,   /*   the player whose list it is        */
                      SHORT detail) /*   the number to remove               */
#else
                      int unum,   /*   the player whose list it is        */
                      int detail) /*   the number to remove               */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  for (i = 0; i < 24; i++) {
    if (VDAOF(unum)->detail_num[i] == detail) {
      VDAOF(unum)->detail_num[i] = 1000;
      setmem(VDAOF(unum)->detail_text[i], 15, 0);
      strcpy(VDAOF(unum)->detail_text[i], "--------------");
      oltprndet(unum, i);
      break;
    }
  }
}

#ifdef GCWINNT
/*
Draws the map character at a place on one player's screen.  The
character is fetched with map_char_wrapped(); the two special
characters 155 and 228 are replaced by the options castle_symbol and
timewarp_symbol, and the result goes to oltprnchh() with the screen
position given.
*/
#else
/*
Draws the map character at a place on one player's screen.  The
character is fetched with map_char_wrapped(); the two special
characters 155 and 228 are replaced by the options castle_symbol and
timewarp_symbol, and the result goes to oltprnchh() with the screen
position given.
*/
#endif
/* Draws the map character at a place on one player's screen. */
void EXPORT oltprnmpp(           /* draw the map character at a place    */
#ifdef GCWINNT
                      SHORT unum,  /*   the player to draw it for          */
                      SHORT world, /*   world of the place                 */
                      SHORT row,   /*   map row of the place               */
                      SHORT col,   /*   map column of the place            */
                      SHORT x,     /*   screen row                         */
                      SHORT y)     /*   screen column                      */
#else
                      int unum,  /*   the player to draw it for          */
                      int world, /*   world of the place                 */
                      int row,   /*   map row of the place               */
                      int col,   /*   map column of the place            */
                      int x,     /*   screen row                         */
                      int y)     /*   screen column                      */
#endif
{
  unsigned char ch; /* the character to draw        */

  ch = map_char_wrapped(row, col, world);
  if (ch == 155) {
    ch = castle_symbol;
  }
  if (ch == 228) {
    ch = timewarp_symbol;
  }
  oltprnchh(unum, row, col, world, x, y, ch);
}

#ifdef GCWINNT
/*
One character of the map is drawn on the screen of one player.  The map column
and row of the character are first wrapped round: the column (x) is kept
inside 7..15 by adding or taking off 48, and the row (y) inside 29..47 by
adding or taking off 158.  Nothing is drawn when the place is outside the part
of the map the screen shows, or when the player himself stands on the spot
(his row player.map_row, column player.map_col and world player.map_world all
equal the given ones).  Otherwise the picture message is chosen by the kind of
character (a letter, a punctuation mark, one of the symbols of the walls,
doors, water and so on, a special one, or any other) and printed with the
screen column, the screen row and the character.
*/
#else
/*
One character of the map is drawn on the screen of one player.  The map column
and row of the character are first wrapped round: the column (x) is kept
inside 7..15 by adding or taking off 48, and the row (y) inside 29..47 by
adding or taking off 158.  Nothing is drawn when the place is outside the part
of the map the screen shows, or when the player himself stands on the spot
(his row player.map_row, column player.map_col and world player.map_world all
equal the given ones).  Otherwise the picture message is chosen by the kind of
character (a letter, a punctuation mark, one of the symbols of the walls,
doors, water and so on, a special one, or any other) and printed with the
screen column, the screen row and the character.
*/
#endif
/* One character of the map is drawn on the screen of one player. */
void EXPORT oltprnchh(           /* draw one map character for a player  */
#ifdef GCWINNT
                      SHORT unum,  /*   user number to draw it for         */
                      SHORT row,   /*   map row of the character           */
                      SHORT col,   /*   map column of the character        */
                      SHORT world, /*   world number of the character      */
                      SHORT x,     /*   screen column (wrapped round)      */
                      SHORT y,     /*   screen row (wrapped round)         */
#else
                      int unum,  /*   user number to draw it for         */
                      int row,   /*   map row of the character           */
                      int col,   /*   map column of the character        */
                      int world, /*   world number of the character      */
                      int x,     /*   screen column (wrapped round)      */
                      int y,     /*   screen row (wrapped round)         */
#endif
                      char ch)   /*   the character to draw              */
{
  /* wrap the screen column (x) and row (y) round the map */
  if (x < 7) {
    x += 48;
  }
  if (x > 15) {
    x -= 48;
  }
  if (y < 29) {
    y += 158;
  }
  if (y > 47) {
    y -= 158;
  }
  /* draw only inside the screen, and not on the player's own spot */
  if (x >= 7 && x <= 15 && y >= 29 && y <= 47 &&
      (VDAOF(unum)->plr.map_row != row || VDAOF(unum)->plr.map_col != col ||
       VDAOF(unum)->plr.map_world != world)) {
    /* the picture message follows the kind of character */
    if (ch >= 'A' && ch <= '[') {
      prfmsg(PRNCHA1, x, y, ch);
    } else if (ch == ':' || ch == '.' || ch == 30) {
      prfmsg(PRNCHA2, x, y, ch);
    } else if (ch == 233 || ch == 127 || ch == 232 || ch == castle_symbol ||
               ch == 21 || ch == '=' || ch == '|' || ch == '!' || ch == 254 ||
               ch == '+' || ch == '\'' || ch == '$' || ch == 234 || ch == 156 ||
               ch == timewarp_symbol || ch == 18 || ch == ';' || ch == '@' ||
               ch == '*') {
      prfmsg(PRNCHA3, x, y, ch);
    } else if (ch == 247) {
      prfmsg(PRNCHA4, x, y, ch);
    } else if (ch == 239) {
      prfmsg(PRNCHA5, x, y, ch);
    } else {
      prfmsg(PRNCHA7, x, y, ch);
    }
    /* send what was printed to the player */
    outprf(unum);
    clrprf();
  }
}

#ifdef GCWINNT
/*
Is the given user in the game itself?  True (1) when the user is in this
module (the module number saved at registration) and in state 123 (GAME),
otherwise 0.
*/
/* Is the given user in the game itself? */
SHORT oltingame(          
                     SHORT unum)
#else
/*
Is the given user in the game itself?  True (1) when the user is in this
module (the module number saved at registration) and in state 123 (GAME),
otherwise 0.
*/
/* Is the given user in the game itself? */
int EXPORT oltingame(          /* is the user playing the game?        */
                     int unum) /*   user number                        */
#endif
{
#ifdef GCWINNT
  if ((*usroff(unum)).state == module_num && (*usroff(unum)).substt == GAME) return 1;
  return 0;
#else
  return (user[unum].state == module_num && user[unum].substt == GAME);
#endif
}

#ifdef GCWINNT
/*
Is any other player or any monster standing on the given map place?  The row
(the second parameter) is wrapped round into 0..47 by adding or taking off 48,
and the column (the third) into 0..157 by adding or taking off 158.  Every
user number up to nterms is looked at: one who is in the game, is not the
caller and is not dead or otherwise out of play (player.dead is 0) and who
stands on that row (player.map_row), column (player.map_col) and world
(player.map_world) makes the answer 1.  If no player does, the monsters are
asked (oltchekonm).
*/
/* Is any other player or any monster standing on the given map place? */
SHORT EXPORT oltchekon(           /* is someone on this place?            */
                     SHORT unum,  /*   the asker's user number (skipped)  */
                     SHORT row,   /*   map row                            */
                     SHORT col,   /*   map column                         */
                     SHORT world) /*   world number                       */
#else
/*
Is any other player or any monster standing on the given map place?  The row
(the second parameter) is wrapped round into 0..47 by adding or taking off 48,
and the column (the third) into 0..157 by adding or taking off 158.  Every
user number up to nterms is looked at: one who is in the game, is not the
caller and is not dead or otherwise out of play (player.dead is 0) and who
stands on that row (player.map_row), column (player.map_col) and world
(player.map_world) makes the answer 1.  If no player does, the monsters are
asked (oltchekonm).
*/
/* Is any other player or any monster standing on the given map place? */
int EXPORT oltchekon(           /* is someone on this place?            */
                     int unum,  /*   the asker's user number (skipped)  */
                     int row,   /*   map row                            */
                     int col,   /*   map column                         */
                     int world) /*   world number                       */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  if (row < 0) {
    row += 48;
  }
  if (row > 47) {
    row -= 48;
  }
  if (col < 0) {
    col += 158;
  }
  if (col > 157) {
    col -= 158;
  }
  for (i = 0; i < nterms; i++) {
    if (oltingame(i) && i != unum && VDAOF(i)->plr.dead == 0 &&
        VDAOF(i)->plr.map_world == world && VDAOF(i)->plr.map_row == row &&
        VDAOF(i)->plr.map_col == col) {
      return (1);
    }
  }
  if (oltchekonm(row, col, world)) {
    return (1);
  }
  return (0);
}

#ifdef GCWINNT
/*
The help menu is shown for the current user.  The status line area (screen
rows 18 to 24) is cleared.  When the user's flag vda.panel_up is 0 the help
menu message (OHELP) and the game's own screen (GAME) are printed; otherwise
the message buffer (the five lines kept at vda.msg_line) is shown again.  Then
the flag is stepped down by one and made positive.
*/
#else
/*
The help menu is shown for the current user.  The status line area (screen
rows 18 to 24) is cleared.  When the user's flag vda.panel_up is 0 the help
menu message (OHELP) and the game's own screen (GAME) are printed; otherwise
the message buffer (the five lines kept at vda.msg_line) is shown again.  Then
the flag is stepped down by one and made positive.
*/
#endif
/* The help menu is shown for the current user. */
void EXPORT olthlpmen(void) /* show the help menu or the buffer     */
{
  if (VDA->panel_up == 0) {
    oltclrlin(usrnum, 18, 24);
    prfmsg(OHELP);
    prfmsg(GAME);
  } else {
    oltclrlin(usrnum, 18, 24);
    oltprnbuf(usrnum);
  }
  VDA->panel_up = abs(VDA->panel_up - 1);
}

#ifdef GCWINNT
/*
The five message lines of a user (five lines of 100 bytes at vda.msg_line of
the volatile record) are printed in screen rows 19 to 23.  The cursor is saved
before and restored after them.
*/
#else
/*
The five message lines of a user (five lines of 100 bytes at vda.msg_line of
the volatile record) are printed in screen rows 19 to 23.  The cursor is saved
before and restored after them.
*/
#endif
/* Redraw the five lines of buffered game messages. */
void EXPORT oltprnbuf(          /* show the five message lines          */
#ifdef GCWINNT
                      SHORT unum) /*   user number                        */
#else
                      int unum) /*   user number                        */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  prf("\x1b[s");
  for (i = 0; i < 5; i++) {
    prfmsg(PRNBUF, i + 19, VDAOF(unum)->msg_line[i]);
  }
  prf("\x1b[u");
  outprf(unum);
  clrprf();
}

#ifdef GCWINNT
/*
A line of text is added to the five message lines of a user.  The lines at
vda.msg_line are moved up by one (the first is lost), the last line
(vda.msg_line[4]) is cleared and filled with the text.  When the user's flag
vda.panel_up is 0 the lines are shown at once.
*/
/* A line of text is added to the five message lines of a user. */
void oltprnmsg(            
                      SHORT unum,   
                      char* text)
#else
/*
A line of text is added to the five message lines of a user.  The lines at
vda.msg_line are moved up by one (the first is lost), the last line
(vda.msg_line[4]) is cleared and filled with the text.  When the user's flag
vda.panel_up is 0 the lines are shown at once.
*/
/* A line of text is added to the five message lines of a user. */
void EXPORT oltprnmsg(            /* add a line to the message lines      */
                      int unum,   /*   user number                        */
                      char* text) /*   the line (up to 99 characters)     */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  for (i = 1; i < 5; i++) {
#ifdef GCWINNT
    setmem((VDAOF(unum)->msg_line - 1)[i], 100, 0);
    strcpy((VDAOF(unum)->msg_line - 1)[i], VDAOF(unum)->msg_line[i]);
#else
    setmem(VDAOF(unum)->msg_line[i - 1], 100, 0);
    strcpy(VDAOF(unum)->msg_line[i - 1], VDAOF(unum)->msg_line[i]);
#endif
  }
  setmem(VDAOF(unum)->msg_line[4], 100, 0);
  strcpy(VDAOF(unum)->msg_line[4], text);
  if (VDAOF(unum)->panel_up == 0) {
    oltprnbuf(unum);
  }
}

#ifdef GCWINNT
/*
The player has asked to talk (send a message).  The user is switched to
the talk mode: the channel is put in the state it is in while text is
typed (btuech 1), the vda.screen_up field is cleared, the time allowed is 60
minutes (btumil) and the talk message is shown.  The message number is
also kept at vda.last_msg.
*/
#else
/*
The player has asked to talk (send a message).  The user is switched to the
talk mode: the channel is put in the state it is in while text is typed
(text_input_on), the vda.screen_up field is cleared, the time allowed is 60
minutes (btumil) and the talk message is shown.  The message number is also
kept at vda.last_msg.
*/
#endif
/* The player has asked to talk (send a message). */
void EXPORT olttalkin(void) /* start talking (command)              */
{
#ifdef GCWINNT
  line_input_on();
#else
  text_input_on();
#endif
  VDA->screen_up = 0;
  btumil(usrnum, 60);
  prfmsg(VDA->last_msg = TALKIN);
}

#ifdef GCWINNT
/*
A message typed by the user is sent to everybody who stands in the same area.
The text typed is restored (rstrin), and the line "From <name>:  <text>" is
made in the general buffer from the sender's character name (player.name) and
the input.  Every other user who is in the game and in the sender's area
(oltinarea, from that user's row player.map_row, column player.map_col and
world player.map_world) gets the line (oltprnmsg), and they are counted.  The
sender is told that nobody is around, or that the message was sent, and goes
on in state GAME.
*/
#else
/*
A message typed by the user is sent to everybody who stands in the same area.
The text typed is restored (rstrin), and the line "From <name>:  <text>" is
made in the general buffer from the sender's character name (player.name) and
the input.  Every other user who is in the game and in the sender's area
(oltinarea, from that user's row player.map_row, column player.map_col and
world player.map_world) gets the line (oltprnmsg), and they are counted.  The
sender is told that nobody is around, or that the message was sent, and goes
on in state GAME.
*/
#endif
/* A message typed by the user is sent to everybody who stands in the same
 * area. */
void EXPORT oltsentlk(          /* send a message to the area           */
#ifdef GCWINNT
                      SHORT unum) /*   the sender's user number           */
#else
                      int unum) /*   the sender's user number           */
#endif
{
#ifdef GCWINNT
  SHORT i;
  SHORT n; /* how many received the message        */
#else
  int i;
  int n; /* how many received the message        */
#endif

  n = 0;
  rstrin();
  setmem(text_buf, 100, 0);
  sprintf(text_buf, "\x1b[32mFrom \x1b[31m%s: \x1b[33m%s",
          VDAOF(unum)->plr.name, input);
  for (i = 0; i < nterms; i++) {
    if (oltingame(i) && i != unum &&
        oltinarea(usrnum, VDAOF(i)->plr.map_row, VDAOF(i)->plr.map_col,
                  VDAOF(i)->plr.map_world)) {
      n++;
      oltprnmsg(i, text_buf);
    }
  }
  if (n == 0) {
    oltprnmsg(usrnum, "\x1b[36mThere is nobody around.");
  } else {
    oltprnmsg(usrnum, "\x1b[36m*** \x1b[33mMessage Sent \x1b[36m***");
  }
  prfmsg(GAME);
  outprf(unum);
}

#ifdef GCWINNT
/*
The player changes character (the "switch" command).  The present character is
saved and taken off the map, the status line area is cleared and the change
message (CHANGE) is shown, then the list of the account's characters (CHANGEC
is also kept at vda.last_msg).  For each character the account has (oltmancha)
it is loaded in turn (oltloacha, numbered from 1) and one line is printed with
its number (from 20), its name, class and race names, level, hit points and
the six abilities (player.strength, player.intelligence, player.constitution,
player.wisdom, player.dexterity, player.charisma).  At the end the game screen
is shown again.  The flag vda.panel_up is set to 1.
*/
#else
/*
The player changes character (the "switch" command).  The present character is
saved and taken off the map, the status line area is cleared and the change
message (CHANGE) is shown, then the list of the account's characters (CHANGEC
is also kept at vda.last_msg).  For each character the account has (oltmancha)
it is loaded in turn (oltloacha, numbered from 1) and one line is printed with
its number (from 20), its name, class and race names, level, hit points and
the six abilities (player.strength, player.intelligence, player.constitution,
player.wisdom, player.dexterity, player.charisma).  At the end the game screen
is shown again.  The flag vda.panel_up is set to 1.
*/
#endif
/* The player changes character (the "switch" command). */
void EXPORT oltswitch(void) /* choose another character (command)   */
{
#ifdef GCWINNT
  SHORT i;
  SHORT n; /* characters of the account            */
#else
  int n; /* characters of the account            */
  int i;
#endif

  oltsavcha();
  oltupdoth(VDA->plr.map_row, VDA->plr.map_col, 0, 0, -1);
  VDA->panel_up = 1;
  oltclrlin(usrnum, 18, 24);
  prfmsg(CHANGE);
  prfmsg(VDA->last_msg = CHANGEC);
  n = oltmancha(usaptr);
  for (i = 0; i < n; i++) {
    oltloacha(i + 1);
    prfmsg(CNAME, i + 20, VDA->plr.name, pclass[VDA->plr.class_num].name,
           race[VDA->plr.race_num].name, VDA->plr.level,
           l2as(VDA->plr.hit_points), VDA->plr.strength, VDA->plr.intelligence,
           VDA->plr.constitution, VDA->plr.wisdom, VDA->plr.dexterity,
           VDA->plr.charisma);
    outprf(usrnum);
    clrprf();
  }
  prfmsg(GAME);
}

#ifdef GCWINNT
/*
The answer routine of the game screen: oltstatus calls it for each key the
player types while a question is on the screen.  The question is told by
the number of the message last shown (vda.last_msg), so this routine is one
switch on that number with 27 cases.  The answers it handles:

     STLWCH          which way to steal (an arrow or a diagonal key)
     GIVWHT, GIVITM  giving: food, gold or an item; which item
     WHTTRN          the bank: deposit or withdraw
     SELWCH          selling: armour or shield
     SELITM, SELWEP, SELARM, SELSLD
                     selling an item, a weapon, the armour, the shield
     SELRET, ARREST  nothing to answer, the bell
     LSTITM          a shop offer: buy it (Y) or not (N)
     WHTINF          which page of the information screen
     PUSRET, WHTLEV  the return from a list, which level to show
     USEWHT, RDYWHT  using an item, readying a weapon
     DROP            dropping an item
     CHANGEC         switching to another character
     LOOKIN          looking at one of the users on the screen
     FIRCAN, ATTACK  firing the cannon, a hand attack (a direction)
     WHTUSR, ATWHO   which user to give to, which user to cast on
     ATDIR           which direction to cast in

X leaves (back to the game screen), a wrong key rings the bell (BEEP).
Most branches end by showing the game prompt (GAME) and clearing the
message number.  The jumps the compiler made to share the endings are the
original's, so the endings are written out each time.
*/
/* The answer routine of the game screen: oltstatus calls it for each key
 * the player types while a question is on the screen. */
void oltsubstt(void)
#else
/*
The answer routine of the game screen: oltstatus calls it for each key the
player types while a question is on the screen.  The question is told by
the number of the message last shown (vda.last_msg), so this routine is one
switch on that number with 27 cases.  The answers it handles:

     STLWCH          which way to steal (an arrow or a diagonal key)
     GIVWHT, GIVITM  giving: food, gold or an item; which item
     WHTTRN          the bank: deposit or withdraw
     SELWCH          selling: armour or shield
     SELITM, SELWEP, SELARM, SELSLD
                     selling an item, a weapon, the armour, the shield
     SELRET, ARREST  nothing to answer, the bell
     LSTITM          a shop offer: buy it (Y) or not (N)
     WHTINF          which page of the information screen
     PUSRET, WHTLEV  the return from a list, which level to show
     USEWHT, RDYWHT  using an item, readying a weapon
     DROP            dropping an item
     CHANGEC         switching to another character
     LOOKIN          looking at one of the users on the screen
     FIRCAN, ATTACK  firing the cannon, a hand attack (a direction)
     WHTUSR, ATWHO   which user to give to, which user to cast on
     ATDIR           which direction to cast in

X leaves (back to the game screen), a wrong key rings the bell (BEEP).
Most branches end by showing the game prompt (GAME) and clearing the
message number.  The jumps the compiler made to share the endings are the
original's, so the endings are written out each time.
*/
/* The answer routine of the game screen: oltstatus calls it for each key
 * the player types while a question is on the screen. */
void EXPORT oltsubstt(void) /* handle one answer on the game screen */
#endif
{
#ifdef GCWINNT
  SHORT dist; /* the map distance to another user */
  long price; /* what a sale or purchase is worth */
  SHORT i;
#else
  int i;      /* an inventory slot, a number, a       */
              /* direction, or the result of a spell  */
  int line;   /* a detail line                        */
  int dist;   /* the map distance to another user     */
  long price; /* what a sale or purchase is worth     */

#endif
  switch (VDA->last_msg) {
#ifdef GCWINNT
  case STLWCH:
    if (oltuparr() || oltdnarr() || oltlfarr() || oltriarr() || samcar('9') ||
    samcar('3') || samcar('1') || samcar('7')) {
      steal_from_square_ahead();
#else
    case STLWCH:
      /* "steal in which direction": an arrow key or 9, 3, 1, 7 */
      /* any arrow or diagonal key steals from the square ahead */
      if (oltuparr() || oltdnarr() || oltlfarr() || oltriarr() || samcar('9') ||
          samcar('3') || samcar('1') || samcar('7')) {
        steal_from_square_ahead();
        prfmsg(GAME);
        VDA->last_msg = 0;
        break;
      }
      VDA->plr.crime = 0;
      oltprnmsg(usrnum, "There is nothing or nobody to steal from!");
#endif
      prfmsg(GAME);
      VDA->last_msg = 0;
#ifdef GCWINNT
      return;
    }
    VDA->plr.crime = 0;
    oltprnmsg(usrnum, "There is nothing or nobody to steal from!");
    prfmsg(GAME);
    VDA->last_msg = 0;
    return;
  case GIVITM:
    if (samcar('X')) {
      oltinvent(usrnum, usrnum);
      prfmsg(GAME);
      VDA->last_msg = 0;
      return;
    }
    i = key_char - 'A';
    if (i < 0 || i > 19) {
      prfmsg(BEEP);
      return;
    }
    if (!oltinvslt(usrnum, i)) {
      prfmsg(BEEP);
      return;
    }
    if (!oltinvrom(VDA->opponent)) {
      prfmsg(VDA->last_msg = ONOROM);
      return;
    }
    if (VDA->plr.inventory[i] >= 4000) {
      VDA->choice = i;
      prfmsg(VDA->last_msg = HOWMITM);
      VDA->screen_up = 0;
      line_input_on();
      btumil(usrnum, 10);
      return;
    }
    oltprngiv(usrnum, VDA->opponent, VDA->plr.inventory[i]);
    oltinvadd(VDA->opponent, VDA->plr.inventory[i]);
    oltinvdel(usrnum, i);
    oltprninv(usrnum, i, "---------------");
    prfmsg(VDA->last_msg = ITMGIVN);
    return;
  case GIVWHT:
    if (samcar('X')) {
      VDA->last_msg = 0;
      prfmsg(GAME);
      return;
    }
    if (samcar('F')) {
      prfmsg(VDA->last_msg = HOWMUCH);
      line_input_on();
      btumil(usrnum, 5);
      VDA->screen_up = 0;
      return;
    }
    if (samcar('G')) {
      prfmsg(VDA->last_msg = HOWMUCHG);
      line_input_on();
      btumil(usrnum, 5);
      VDA->screen_up = 0;
      return;
    }
    if (samcar('I')) {
      VDA->panel_up = 0;
      oltinvent(usrnum, usrnum);
      prfmsg(VDA->last_msg = GIVITM);
      return;
    } else {
      prfmsg(BEEP);
      return;
    }
  case WHTTRN:
    if (samcar('X')) {
      VDA->last_msg = 0;
      prfmsg(GAME);
      return;
    }
    if (samcar('D')) {
      prfmsg(VDA->last_msg = MAKDEP, l2as(VDA->plr.gold));
      VDA->screen_up = 0;
      line_input_on();
      btumil(usrnum, 10);
      return;
      return;
    }
    else if (samcar('W')) {
      prfmsg(VDA->last_msg = MAKWIT, l2as(VDA->plr.bank_gold));
      VDA->screen_up = 0;
      line_input_on();
      btumil(usrnum, 10);
      return;
      return;
    } else {
      prfmsg(BEEP);
    }
    /* The invalid transaction path falls through to this second prompt. */
  case SELRET:
    prfmsg(BEEP);
    return;
  case SELWCH:
    if (samcar('A')) {
      if (VDA->plr.armor_num != 0) {
        prfmsg(VDA->last_msg = SELARM, armor[VDA->plr.armor_num].name);
        return;
#else
      break;
    case GIVITM:
      /* which item to give (a letter picks the slot) */
      if (samcar('X')) {
        oltinvent(usrnum, usrnum);
        prfmsg(GAME);
        VDA->last_msg = 0;
        break;
#endif
      }
#ifdef GCWINNT
      oltprnmsg(usrnum, "You have no armor to sell!");
      VDA->last_msg = 0;
      prfmsg(GAME);
      return;
    }
    if (samcar('S')) {
      if (VDA->plr.shield_num != 0) {
        prfmsg(VDA->last_msg = SELSLD, material[VDA->plr.shield_num].name);
        return;
#else
      /* the slot letter A to T; the slot must hold something */
      i = key_char - 'A';
      if (i < 0 || i > 19) {
        prfmsg(BEEP);
        break;
#endif
      }
#ifdef GCWINNT
      oltprnmsg(usrnum, "You have no shield to sell!");
      VDA->last_msg = 0;
      prfmsg(GAME);
      return;
    } else {
#else
      if (!oltinvslt(usrnum, i)) {
        prfmsg(BEEP);
        break;
      }
      /* the other player must have room (oltinvrom) */
      if (!oltinvrom(VDA->opponent)) {
        prfmsg(VDA->last_msg = ONOROM);
        break;
      }
      if (VDA->plr.inventory[i] >= 4000) {
        /* a stack: ask how many */
        VDA->choice = i;
        prfmsg(VDA->last_msg = HOWMITM);
        VDA->screen_up = 0;
        text_input_on();
        btumil(usrnum, 10);
        break;
      }
      /* hand it over: tell both, add to the other, take from this one */
      oltprngiv(usrnum, VDA->opponent, VDA->plr.inventory[i]);
      oltinvadd(VDA->opponent, VDA->plr.inventory[i]);
      oltinvdel(usrnum, i);
      oltprninv(usrnum, i, "---------------");
      prfmsg(VDA->last_msg = ITMGIVN);
      break;
    case GIVWHT:
      /* give what: F food, G gold, I an item */
      if (samcar('X')) {
        VDA->last_msg = 0;
        prfmsg(GAME);
        break;
      }
      /* F: food, ask how much */
      if (samcar('F')) {
        prfmsg(VDA->last_msg = HOWMUCH);
        text_input_on();
        btumil(usrnum, 5);
        VDA->screen_up = 0;
        break;
      }
      /* G: gold, ask how much */
      if (samcar('G')) {
        prfmsg(VDA->last_msg = HOWMUCHG);
        text_input_on();
        btumil(usrnum, 5);
        VDA->screen_up = 0;
        break;
      }
      /* I: an item, show the pack and ask which */
      if (samcar('I')) {
        VDA->panel_up = 0;
        oltinvent(usrnum, usrnum);
        prfmsg(VDA->last_msg = GIVITM);
      } else {
        prfmsg(BEEP);
      }
      break;
    case WHTTRN:
      /* the bank: D deposit, W withdraw */
      if (samcar('X')) {
        VDA->last_msg = 0;
        prfmsg(GAME);
        break;
      }
      /* D: show the gold and ask how much to deposit */
      if (samcar('D')) {
        prfmsg(VDA->last_msg = MAKDEP, l2as(VDA->plr.gold));
        VDA->screen_up = 0;
        text_input_on();
        btumil(usrnum, 10);
        break;
      }
      /* W: show the bank balance and ask how much to withdraw */
      else if (samcar('W')) {
        prfmsg(VDA->last_msg = MAKWIT, l2as(VDA->plr.bank_gold));
        VDA->screen_up = 0;
        text_input_on();
        btumil(usrnum, 10);
        break;
      } else {
        prfmsg(BEEP);
      }
      /* (sic) no break: every other key beeps twice */
    case SELRET:
#endif
      prfmsg(BEEP);
#ifdef GCWINNT
      return;
    }
  case SELITM:
    if (samcar('X')) {
#else
      break;
    case SELWCH:
      /* sell armour (A) or shield (S) */
      /* A: the armour (player.armor_num, an index into the armour table)
       */
      if (samcar('A')) {
        if (VDA->plr.armor_num != 0) {
          prfmsg(VDA->last_msg = SELARM, armor[VDA->plr.armor_num].name);
        } else {
          oltprnmsg(usrnum, "You have no armor to sell!");
          VDA->last_msg = 0;
          prfmsg(GAME);
        }
      }
      /* S: the shield (player.shield_num, an index into the material
         table) */
      else if (samcar('S')) {
        if (VDA->plr.shield_num != 0) {
          prfmsg(VDA->last_msg = SELSLD, material[VDA->plr.shield_num].name);
        } else {
          oltprnmsg(usrnum, "You have no shield to sell!");
          VDA->last_msg = 0;
          prfmsg(GAME);
        }
      } else {
        prfmsg(BEEP);
      }
      break;
    case SELITM:
      /* sell an item: the slot letter; it fetches the item's value
         (item.price) times the shop percentage that oltfigpct
         works out, divided by 100 */
      if (samcar('X')) {
        oltinvent(usrnum, usrnum);
        VDA->last_msg = 0;
        prfmsg(GAME);
        break;
      }
      i = key_char - 'A';
      if (i < 0 || i > 19) {
        prfmsg(BEEP);
        break;
      }
      if (VDA->plr.inventory[i] > 999 || VDA->plr.inventory[i] < 1) {
        prfmsg(BEEP);
        break;
      }
      /* the sale price: the item's value scaled by the shop's per cent */
      price = oltfigpct();
      price = price * item[VDA->plr.inventory[i]].price / 100L;
      oltinvdel(usrnum, i);
      oltprninv(usrnum, i, "---------------");
      VDA->plr.gold += price;
      prfmsg(UPDGOL, l2as(VDA->plr.gold));
      prfmsg(SELITM);
      break;
    case SELWEP:
      /* sell a weapon: the same, with the weapon's value (weapon.price) */
      if (samcar('X')) {
        oltinvent(usrnum, usrnum);
        VDA->last_msg = 0;
        prfmsg(GAME);
        break;
      }
      i = key_char - 'A';
      if (i < 0 || i > 19) {
        prfmsg(BEEP);
        break;
      }
      if (VDA->plr.inventory[i] > 2999 || VDA->plr.inventory[i] < 2000) {
        prfmsg(BEEP);
        break;
      }
      /* the sale price of the weapon */
      price = oltfigpct();
      price = price * weapon[VDA->plr.inventory[i] - 2000].price / 100L;
      /* selling the weapon in hand empties the hand (player.weapon_num) */
      if (VDA->plr.inventory[i] - 2000 == VDA->plr.weapon_num) {
        VDA->plr.weapon_num = 0;
        prfmsg(UPDWEA, weapon[VDA->plr.weapon_num].name);
        outprf(usrnum);
        clrprf();
      }
      oltinvdel(usrnum, i);
      oltprninv(usrnum, i, "---------------");
      VDA->plr.gold += price;
      prfmsg(UPDGOL, l2as(VDA->plr.gold));
      prfmsg(SELWEP);
      break;
    case SELARM:
      /* sell the armour worn: Y or N */
      if (samcar('Y')) {
        /* the price of the armour worn, then it comes off */
        price = oltfigpct();
        price = price * armor[VDA->plr.armor_num].price / 100L;
        VDA->plr.armor_num = 0;
        VDA->plr.gold += price;
        prfmsg(UPDARM, armor[VDA->plr.armor_num].name);
        prfmsg(UPDGOL, l2as(VDA->plr.gold));
        prfmsg(VDA->last_msg = SELRET);
      } else if (samcar('N')) {
        VDA->last_msg = 0;
        prfmsg(GAME);
      } else {
        prfmsg(BEEP);
      }
      break;
    case SELSLD:
      /* sell the shield worn: Y or N */
      if (samcar('Y')) {
        /* the price of the shield, then it comes off */
        price = oltfigpct();
        price = price * material[VDA->plr.shield_num].price / 100L;
        VDA->plr.shield_num = 0;
        VDA->plr.gold += price;
        prfmsg(UPDARM, material[VDA->plr.shield_num].name);
        prfmsg(UPDGOL, l2as(VDA->plr.gold));
        prfmsg(VDA->last_msg = SELRET);
      } else if (samcar('N')) {
        VDA->last_msg = 0;
        prfmsg(GAME);
      } else {
        prfmsg(BEEP);
      }
      break;
    case EXITYN:
      /* leave the game: Y or N */
      if (samcar('Y')) {
        /* Y: clear the work area (vda.typed_ahead), save the character,
           take it off the map and go back to the menu */
        setmem(&VDA->typed_ahead, 150, 0);
        oltsavcha();
        oltupdoth(VDA->plr.map_row, VDA->plr.map_col, 0, 0, -1);
        prf("\033[2J");
        oltgomenu();
        VDA->last_msg = 0;
        break;
      }
      /* N: stay in the game */
      if (samcar('N')) {
        prfmsg(GAME);
        VDA->last_msg = 0;
        break;
      }
      prfmsg(BEEP);
      outprf(usrnum);
      clrprf();
      break;
    case ARREST:
      prfmsg(BEEP);
      break;
    case PEER:
      break;
    case WHTINF:
      /* which page of the information screen: 1 to 9 */
      if (key_char >= '1' && key_char <= '9') {
        /* show that page of the information, then the game prompt */
        oltinfgam(key_char - '0');
        prfmsg(GAME);
        VDA->last_msg = 0;
      } else {
        prfmsg(BEEP);
      }
      break;
    case LSTITM:
      /* a shop offer: N turns it down, Y buys it */
      /* N: if the offer came from a shop (vda.stay_open not 0) go back to
         the shop list, else to the game */
      if (samcar('N')) {
        if (VDA->stay_open == 0) {
          oltpurmsg();
          break;
        }
        prfmsg(GAME);
        VDA->last_msg = 0;
        VDA->panel_up = 0;
        oltprnbuf(usrnum);
      }
      /* Y: buy it */
      else if (samcar('Y')) {
        oltadditm();
      } else {
        prfmsg(BEEP);
      }
      break;
    case PUSRET:
      /* back from a list: clear the status lines, redraw the buffer
         and put the user back in the game state */
      VDA->panel_up = 0;
      oltclrlin(usrnum, 18, 24);
      oltprnbuf(usrnum);
      prfmsg(usrptr->substt = GAME);
      VDA->last_msg = 0;
      break;
    case WHTLEV:
      i = key_char - '0';
      if (i < 1 || i > 8) {
        prfmsg(BEEP);
        break;
      }
      /* show that class's level table */
      oltwhtlev(i);
      break;
    case USEWHT:
      /* use an item: the slot letter */
      if (samcar('X')) {
        VDA->last_msg = 0;
        oltinvent(usrnum, usrnum);
        prfmsg(GAME);
        break;
      }
      i = key_char - 'A';
      if (i < 0 || i > 19) {
        prfmsg(BEEP);
        break;
      }
      if (!oltinvslt(usrnum, i)) {
        prfmsg(BEEP);
        break;
      }
      if (VDA->plr.inventory[i] > 999) {
        prfmsg(BEEP);
        break;
      }
      /* items are numbered below 1000; use it, then show the pack */
      i = VDA->plr.inventory[i];
      use_special_item(usrnum, i);
#endif
      oltinvent(usrnum, usrnum);
      VDA->last_msg = 0;
      prfmsg(GAME);
#ifdef GCWINNT
      return;
    }
    i = key_char - 'A';
    if (i < 0 || i > 19) {
      prfmsg(BEEP);
      return;
    }
    if (VDA->plr.inventory[i] > 999 || VDA->plr.inventory[i] < 1) {
      prfmsg(BEEP);
      return;
    }
    price = oltfigpct();
    price = price * item[VDA->plr.inventory[i]].price / 100L;
    oltinvdel(usrnum, i);
    oltprninv(usrnum, i, "---------------");
    VDA->plr.gold += price;
    prfmsg(UPDGOL, l2as(VDA->plr.gold));
    prfmsg(SELITM);
    return;
  case SELWEP:
    if (samcar('X')) {
      oltinvent(usrnum, usrnum);
      VDA->last_msg = 0;
      prfmsg(GAME);
      return;
    }
    i = key_char - 'A';
    if (i < 0 || i > 19) {
      prfmsg(BEEP);
      return;
    }
    if (VDA->plr.inventory[i] > 2999 || VDA->plr.inventory[i] < 2000) {
      prfmsg(BEEP);
      return;
    }
    price = oltfigpct();
    price = price * weapon[VDA->plr.inventory[i] - 2000].price / 100L;
    if (VDA->plr.inventory[i] - 2000 == VDA->plr.weapon_num) {
      VDA->plr.weapon_num = 0;
      prfmsg(UPDWEA, weapon[VDA->plr.weapon_num].name);
      outprf(usrnum);
      clrprf();
    }
    oltinvdel(usrnum, i);
    oltprninv(usrnum, i, "---------------");
    VDA->plr.gold += price;
    prfmsg(UPDGOL, l2as(VDA->plr.gold));
    prfmsg(SELWEP);
    return;
  case SELARM:
    if (samcar('Y')) {
      price = oltfigpct();
      price = price * armor[VDA->plr.armor_num].price / 100L;
      VDA->plr.armor_num = 0;
      VDA->plr.gold += price;
      prfmsg(UPDARM, armor[VDA->plr.armor_num].name);
      prfmsg(UPDGOL, l2as(VDA->plr.gold));
      prfmsg(VDA->last_msg = SELRET);
      return;
    } else if (samcar('N')) {
      VDA->last_msg = 0;
      prfmsg(GAME);
      return;
    } else {
      prfmsg(BEEP);
      return;
    }
  case SELSLD:
    if (samcar('Y')) {
      price = oltfigpct();
      price = price * material[VDA->plr.shield_num].price / 100L;
      VDA->plr.shield_num = 0;
      VDA->plr.gold += price;
      prfmsg(UPDARM, material[VDA->plr.shield_num].name);
      prfmsg(UPDGOL, l2as(VDA->plr.gold));
      prfmsg(VDA->last_msg = SELRET);
      return;
    } else if (samcar('N')) {
      VDA->last_msg = 0;
      prfmsg(GAME);
      return;
    } else {
      prfmsg(BEEP);
      return;
    }
  case EXITYN:
    if (samcar('Y')) {
      setmem(&VDA->onHoldText, 150, 0);
      oltsavcha();
      oltupdoth(VDA->plr.map_row, VDA->plr.map_col, 0, 0, -1);
      prf("\033[2J");
      oltgomenu();
      VDA->last_msg = 0;
      return;
    }
    if (samcar('N')) {
      prfmsg(GAME);
      VDA->last_msg = 0;
      return;
    }
    prfmsg(BEEP);
    outprf(usrnum);
    clrprf();
    return;
  case PEER:
    return;
  case ARREST:
    prfmsg(BEEP);
    return;
  case WHTINF:
    if (key_char >= '1' && key_char <= '9') {
      oltinfgam(key_char - '0');
      prfmsg(GAME);
      VDA->last_msg = 0;
      return;
    } else {
      prfmsg(BEEP);
      return;
    }
  case LSTITM:
    if (samcar('N')) {
      if (VDA->stay_open == 0) {
        oltpurmsg();
        return;
#else
      break;
    case RDYWHT:
      /* ready a weapon: the slot letter */
      if (samcar('X')) {
        VDA->last_msg = 0;
        VDA->plr.weapon_num = 0;
        prfmsg(UPDWEA, weapon[VDA->plr.weapon_num].name);
        oltinvent(usrnum, usrnum);
        prfmsg(GAME);
        break;
#endif
      }
#ifdef GCWINNT
      prfmsg(GAME);
      VDA->last_msg = 0;
      VDA->panel_up = 0;
      oltprnbuf(usrnum);
      return;
    }
    else if (samcar('Y')) {
      oltadditm();
      return;
    } else {
      prfmsg(BEEP);
      return;
    }
  case PUSRET:
    VDA->panel_up = 0;
    oltclrlin(usrnum, 18, 24);
    oltprnbuf(usrnum);
    prfmsg(usrptr->substt = GAME);
    VDA->last_msg = 0;
    return;
  case WHTLEV:
    i = key_char - '0';
    if (i < 1 || i > 8) {
      prfmsg(BEEP);
      return;
    }
    oltwhtlev(i);
    return;
  case USEWHT:
    if (samcar('X')) {
#else
      i = key_char - 'A';
      if (i < 0 || i > 19) {
        prfmsg(BEEP);
        break;
      }
      if (!oltinvslt(usrnum, i)) {
        prfmsg(BEEP);
        break;
      }
      i = VDA->plr.inventory[i];
      if (i < 2000 || i > 2999) {
        prfmsg(BEEP);
        break;
      }
      /* weapons are items 2000 to 2999: the least constitution
         (player.constitution), dexterity (player.dexterity) and strength
         (player.strength) must be met */
      i -= 2000;
      if (weapon[i].need_con > VDA->plr.constitution) {
        oltprnmsg(usrnum, "Your constitution is too low for that weapon!");
      } else if (weapon[i].need_dex > VDA->plr.dexterity) {
        oltprnmsg(usrnum, "Your dexterity is too low for that weapon!");
      } else if (weapon[i].need_str > VDA->plr.strength) {
        oltprnmsg(usrnum, "Your strength is too low for that weapon!");
      } else {
        /* all three are met: the weapon goes in hand
           (player.weapon_num) */
        VDA->plr.weapon_num = i;
        prfmsg(UPDWEA, weapon[VDA->plr.weapon_num].name);
      }
#endif
      VDA->last_msg = 0;
      oltinvent(usrnum, usrnum);
      prfmsg(GAME);
#ifdef GCWINNT
      return;
    }
    i = key_char - 'A';
    if (i < 0 || i > 19) {
      prfmsg(BEEP);
      return;
    }
    if (!oltinvslt(usrnum, i) || VDA->plr.inventory[i] > 999) {
      prfmsg(BEEP);
      return;
    }
    i = VDA->plr.inventory[i];
    use_special_item(usrnum, i);
    oltinvent(usrnum, usrnum);
    VDA->last_msg = 0;
    prfmsg(GAME);
    return;
  case RDYWHT:
    if (samcar('X')) {
      VDA->last_msg = 0;
      VDA->plr.weapon_num = 0;
      prfmsg(UPDWEA, weapon[VDA->plr.weapon_num].name);
      oltinvent(usrnum, usrnum);
      prfmsg(GAME);
      return;
    }
    i = key_char - 'A';
    if (i < 0 || i > 19) {
      prfmsg(BEEP);
      return;
    }
    if (!oltinvslt(usrnum, i)) {
      prfmsg(BEEP);
      return;
    }
    i = VDA->plr.inventory[i];
    if (i < 2000 || i > 2999) {
      prfmsg(BEEP);
      return;
    }
    i -= 2000;
    if (weapon[i].need_con > VDA->plr.constitution) {
      oltprnmsg(usrnum, "Your constitution is too low for that weapon!");
    } else if (weapon[i].need_dex > VDA->plr.dexterity) {
      oltprnmsg(usrnum, "Your dexterity is too low for that weapon!");
    } else if (weapon[i].need_str > VDA->plr.strength) {
      oltprnmsg(usrnum, "Your strength is too low for that weapon!");
    } else {
      VDA->plr.weapon_num = i;
      prfmsg(UPDWEA, weapon[VDA->plr.weapon_num].name);
    }
    VDA->last_msg = 0;
    oltinvent(usrnum, usrnum);
    prfmsg(GAME);
    return;
  case SURDEL:
    if (samcar('Y')) {
      oltinvdel(usrnum, VDA->choice);
      oltprninv(usrnum, VDA->choice, "---------------");
      prfmsg(PUSRET);
      prfmsg(VDA->last_msg = RETDRP);
      return;
    } else if (samcar('N')) {
      prfmsg(VDA->last_msg = DROP);
      return;
    } else {
      prfmsg(BEEP);
      return;
    }
  case DROP:
    i = key_char - 'A';
    if (samcar('X')) {
      VDA->last_msg = 0;
      oltinvent(usrnum, usrnum);
      prfmsg(GAME);
      return;
    }
    if (i < 0 || i > 19) {
      prfmsg(BEEP);
      return;
    }
    if (!oltinvslt(usrnum, i)) {
      prfmsg(BEEP);
      return;
    }
    VDA->choice = i;
    prfmsg(VDA->last_msg = SURDEL, VDA->choice + 'A');
    return;
  case CHANGEC:
    i = key_char - '0';
    if (i < 1 || oltmancha(usaptr) < i) {
      prfmsg(BEEP);
      return;
    }
    VDA->char_pick = i;
    VDA->panel_up = 0;
    VDA->last_msg = 0;
    oltclrlin(usrnum, 18, 24);
    oltprninf(i);
    oltprnbuf(usrnum);
    oltsetdet();
    oltfirstt();
    oltupdoth(VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_row,
    VDA->plr.map_col, VDA->plr.map_world);
    for (i = 0; i < 12; i++) {
      oltprndet(usrnum, i);
    }
    oltdismap();
    prfmsg(GAME);
    return;
  case LOOKIN:
    i = key_char - 'A';
    if (i < 0 || i > 23 || VDA->detail_num[i] == 1000) {
      oltprnmsg(usrnum, "\033[31mThere is nothing there to look at!");
    } else {
      oltlookin(i);
    }
    oltclrlin(usrnum, 18, 18);
    VDA->last_msg = 0;
    prfmsg(GAME);
    return;
  case FIRCAN:
    if (oltuparr()) {
      i = VDA->plr.weapon_num;
      VDA->plr.weapon_num = 1;
      oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
      0, 0);
      VDA->plr.weapon_num = i;
      oltatkbak(usrnum, 2);
      return;
    }
    else if (oltdnarr()) {
      i = VDA->plr.weapon_num;
      VDA->plr.weapon_num = 1;
      oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
      2, 0);
      VDA->plr.weapon_num = i;
      oltatkbak(usrnum, 0);
      return;
    }
    else if (oltriarr()) {
      i = VDA->plr.weapon_num;
      VDA->plr.weapon_num = 1;
      oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
      1, 0);
      VDA->plr.weapon_num = i;
      oltatkbak(usrnum, 3);
      return;
    }
    else if (oltlfarr()) {
      i = VDA->plr.weapon_num;
      VDA->plr.weapon_num = 1;
      oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
      3, 0);
      VDA->plr.weapon_num = i;
      oltatkbak(usrnum, 1);
      return;
    }
    else if (samcar('9')) {
      i = VDA->plr.weapon_num;
      VDA->plr.weapon_num = 1;
      oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
      4, 0);
      VDA->plr.weapon_num = i;
      oltatkbak(usrnum, 6);
      return;
    }
    else if (samcar('3')) {
      i = VDA->plr.weapon_num;
      VDA->plr.weapon_num = 1;
      oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
      5, 0);
      VDA->plr.weapon_num = i;
      oltatkbak(usrnum, 7);
      return;
    }
    else if (samcar('1')) {
      i = VDA->plr.weapon_num;
      VDA->plr.weapon_num = 1;
      oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
      6, 0);
      VDA->plr.weapon_num = i;
      oltatkbak(usrnum, 4);
      return;
    }
    else if (samcar('7')) {
      i = VDA->plr.weapon_num;
      VDA->plr.weapon_num = 1;
      oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
      7, 0);
      VDA->plr.weapon_num = i;
      oltatkbak(usrnum, 5);
      return;
    } else {
      prfmsg(BEEP);
      return;
    }
  case ATTACK:
    clrprf();
    if (oltuparr()) {
      oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
      0, 0);
      oltatkbak(usrnum, 2);
      return;
    }
    else if (oltdnarr()) {
      oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
      2, 0);
      oltatkbak(usrnum, 0);
      return;
    }
    else if (oltriarr()) {
      oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
      1, 0);
      oltatkbak(usrnum, 3);
      return;
    }
    else if (oltlfarr()) {
      oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
      3, 0);
      oltatkbak(usrnum, 1);
      return;
    }
    else if (samcar('9')) {
      oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
      4, 0);
      oltatkbak(usrnum, 6);
      return;
    }
    else if (samcar('3')) {
      oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
      5, 0);
      oltatkbak(usrnum, 7);
      return;
    }
    else if (samcar('1')) {
      oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
      6, 0);
      oltatkbak(usrnum, 4);
      return;
    }
    else if (samcar('7')) {
      oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
      7, 0);
      oltatkbak(usrnum, 5);
      return;
    } else {
      prfmsg(BEEP);
      return;
    }
  case WHTUSR:
    if (key_char >= 'A' && key_char <= 'X') {
      if (VDA->detail_num[key_char - 'A'] != 1000 &&
      VDA->detail_num[key_char - 'A'] >= 0) {
        VDA->opponent = VDA->detail_num[key_char - 'A'];
        dist = point_distance(VDA->plr.map_row, VDA->plr.map_col,
        VDAOF(VDA->opponent)->plr.map_row,
        VDAOF(VDA->opponent)->plr.map_col);
        if (dist > 2) {
          oltprnmsg(usrnum, "User is too far away!");
          prfmsg(GAME);
          VDA->last_msg = 0;
          return;
        }
        prfmsg(VDA->last_msg = GIVWHT);
        return;
#else
      break;
    case SURDEL:
      /* "are you sure" for dropping the item on the marker (vda.choice) */
      if (samcar('Y')) {
        oltinvdel(usrnum, VDA->choice);
        oltprninv(usrnum, VDA->choice, "---------------");
        prfmsg(PUSRET);
        prfmsg(VDA->last_msg = RETDRP);
      } else if (samcar('N')) {
        prfmsg(VDA->last_msg = DROP);
#endif
      } else {
#ifdef GCWINNT
        oltprnmsg(usrnum, "That is not another user!");
#else
        prfmsg(BEEP);
#endif
      }
#ifdef GCWINNT
    } else {
      oltprnmsg(usrnum, "There is nobody there!");
    }
    VDA->last_msg = 0;
    prfmsg(GAME);
    return;
  case ATWHO:
    if (key_char >= 'A' && key_char <= 'Y') {
      if (key_char == 'Y') {
        VDA->opponent = usrnum;
        i = spell[VDA->spell_num].routine(usrnum);
      } else if (VDA->detail_num[key_char - 'A'] != 1000) {
        VDA->opponent = VDA->detail_num[key_char - 'A'];
        i = spell[VDA->spell_num].routine(usrnum);
#else
      break;
    case DROP:
      /* drop an item: the slot letter */
      i = key_char - 'A';
      if (samcar('X')) {
        VDA->last_msg = 0;
        oltinvent(usrnum, usrnum);
        prfmsg(GAME);
        break;
      }
      if (i < 0 || i > 19) {
        prfmsg(BEEP);
        break;
      }
      if (!oltinvslt(usrnum, i)) {
        prfmsg(BEEP);
        break;
      }
      /* remember the slot (vda.choice) and ask "are you sure" */
      VDA->choice = i;
      prfmsg(VDA->last_msg = SURDEL, i + 'A');
      break;
    case CHANGEC:
      /* switch to another of the user's characters */
      i = key_char - '0';
      if (i < 1) {
        prfmsg(BEEP);
        break;
      }
      if (oltmancha(usaptr) < i) {
        prfmsg(BEEP);
        break;
      }
      /* the character picked is kept in vda.char_pick; redraw everything
       */
      VDA->char_pick = i;
      VDA->panel_up = 0;
      VDA->last_msg = 0;
      oltclrlin(usrnum, 18, 24);
      oltprninf(i);
      oltprnbuf(usrnum);
      oltsetdet();
      oltfirstt();
      oltupdoth(VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_row,
                VDA->plr.map_col, VDA->plr.map_world);
      /* the twelve detail lines */
      for (line = 0; line < 12; line++) {
        oltprndet(usrnum, line);
      }
      oltdismap();
      prfmsg(GAME);
      break;
    case LOOKIN:
      /* look at one of the users on the screen */
      i = key_char - 'A';
      if (i < 0 || i > 23 || VDA->detail_num[i] == 1000) {
        oltprnmsg(usrnum, "\033[31mThere is nothing there to look at!");
      } else {
        oltlookin(i);
      }
      oltclrlin(usrnum, 18, 18);
      VDA->last_msg = 0;
      prfmsg(GAME);
      break;
    case FIRCAN:
      /* fire the cannon in a direction */
      /* up arrow (the answer goes back the other way) */
      if (oltuparr()) {
        i = VDA->plr.weapon_num;
        VDA->plr.weapon_num = 1;
        oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
                0, 0);
        VDA->plr.weapon_num = i;
        oltatkbak(usrnum, 2);
      }
      /* down arrow (the answer goes back the other way) */
      else if (oltdnarr()) {
        i = VDA->plr.weapon_num;
        VDA->plr.weapon_num = 1;
        oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
                2, 0);
        VDA->plr.weapon_num = i;
        oltatkbak(usrnum, 0);
      }
      /* right arrow (the answer goes back the other way) */
      else if (oltriarr()) {
        i = VDA->plr.weapon_num;
        VDA->plr.weapon_num = 1;
        oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
                1, 0);
        VDA->plr.weapon_num = i;
        oltatkbak(usrnum, 3);
      }
      /* left arrow (the answer goes back the other way) */
      else if (oltlfarr()) {
        i = VDA->plr.weapon_num;
        VDA->plr.weapon_num = 1;
        oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
                3, 0);
        VDA->plr.weapon_num = i;
        oltatkbak(usrnum, 1);
      }
      /* 9, up and right (the answer goes back the other way) */
      else if (samcar('9')) {
        i = VDA->plr.weapon_num;
        VDA->plr.weapon_num = 1;
        oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
                4, 0);
        VDA->plr.weapon_num = i;
        oltatkbak(usrnum, 6);
      }
      /* 3, down and right (the answer goes back the other way) */
      else if (samcar('3')) {
        i = VDA->plr.weapon_num;
        VDA->plr.weapon_num = 1;
        oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
                5, 0);
        VDA->plr.weapon_num = i;
        oltatkbak(usrnum, 7);
      }
      /* 1, down and left (the answer goes back the other way) */
      else if (samcar('1')) {
        i = VDA->plr.weapon_num;
        VDA->plr.weapon_num = 1;
        oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
                6, 0);
        VDA->plr.weapon_num = i;
        oltatkbak(usrnum, 4);
      }
      /* 7, up and left (the answer goes back the other way) */
      else if (samcar('7')) {
        i = VDA->plr.weapon_num;
        VDA->plr.weapon_num = 1;
        oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
                7, 0);
        VDA->plr.weapon_num = i;
        oltatkbak(usrnum, 5);
      } else {
        prfmsg(BEEP);
      }
      break;
    case ATTACK:
      /* hit in a direction with the weapon in hand */
      clrprf();
      /* up arrow */
      if (oltuparr()) {
        oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
                0, 0);
        oltatkbak(usrnum, 2);
      }
      /* down arrow */
      else if (oltdnarr()) {
        oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
                2, 0);
        oltatkbak(usrnum, 0);
      }
      /* right arrow */
      else if (oltriarr()) {
        oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
                1, 0);
        oltatkbak(usrnum, 3);
      }
      /* left arrow */
      else if (oltlfarr()) {
        oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
                3, 0);
        oltatkbak(usrnum, 1);
      }
      /* 9, up and right */
      else if (samcar('9')) {
        oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
                4, 0);
        oltatkbak(usrnum, 6);
      }
      /* 3, down and right */
      else if (samcar('3')) {
        oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
                5, 0);
        oltatkbak(usrnum, 7);
      }
      /* 1, down and left */
      else if (samcar('1')) {
        oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
                6, 0);
        oltatkbak(usrnum, 4);
      }
      /* 7, up and left */
      else if (samcar('7')) {
        oltkill(usrnum, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world,
                7, 0);
        oltatkbak(usrnum, 5);
      } else {
        prfmsg(BEEP);
      }
      break;
    case WHTUSR:
      /* give to which user: a letter picks one on the screen */
      if (key_char >= 'A' && key_char <= 'X') {
        if (VDA->detail_num[key_char - 'A'] != 1000 &&
            VDA->detail_num[key_char - 'A'] >= 0) {
          /* the user's number from the screen list; it must be
             within two squares of this player */
          VDA->opponent = VDA->detail_num[key_char - 'A'];
          dist = point_distance(VDA->plr.map_row, VDA->plr.map_col,
                                VDAOF(VDA->opponent)->plr.map_row,
                                VDAOF(VDA->opponent)->plr.map_col);
          if (dist > 2) {
            oltprnmsg(usrnum, "User is too far away!");
            prfmsg(GAME);
            VDA->last_msg = 0;
            break;
          }
          prfmsg(VDA->last_msg = GIVWHT);
          break;
        } else {
          oltprnmsg(usrnum, "That is not another user!");
        }
#endif
      } else {
        oltprnmsg(usrnum, "There is nobody there!");
      }
#ifdef GCWINNT
    } else {
      oltprnmsg(usrnum, "There is nobody there!");
    }
    VDA->last_msg = 0;
    if (i == 0) {
#else
      VDA->last_msg = 0;
      prfmsg(GAME);
      break;
    case ATWHO:
      /* cast on which user: a letter picks one, Y is the caster
         (vda.opponent is the target).  (sic) when the letter is out of
         range or the line is free, i is never set and the test of it
         below reads whatever the register held. */
      if (key_char >= 'A' && key_char <= 'Y') {
        if (key_char == 'Y') {
          VDA->opponent = usrnum;
          i = spell[VDA->spell_num].routine(usrnum);
        } else if (VDA->detail_num[key_char - 'A'] != 1000) {
          VDA->opponent = VDA->detail_num[key_char - 'A'];
          i = spell[VDA->spell_num].routine(usrnum);
        } else {
          oltprnmsg(usrnum, "There is nobody there!");
        }
      } else {
        oltprnmsg(usrnum, "There is nobody there!");
      }
      VDA->last_msg = 0;
      if (i == 0) {
        prfmsg(ERASTA);
        prfmsg(GAME);
      } else {
        prfmsg(RETURN);
      }
      break;
    case ATDIR:
      /* cast in which direction */
      /* i is the direction, -1 while no key was seen */
      i = -1;
      /* up arrow */
      if (oltuparr()) {
        i = 0;
      }
      /* down arrow */
      if (oltdnarr()) {
        i = 2;
      }
      /* right arrow */
      if (oltriarr()) {
        i = 1;
      }
      /* left arrow */
      if (oltlfarr()) {
        i = 3;
      }
      /* 9, up and right */
      if (samcar('9')) {
        i = 4;
      }
      /* 3, down and right */
      if (samcar('3')) {
        i = 5;
      }
      /* 1, down and left */
      if (samcar('1')) {
        i = 6;
      }
      /* 7, up and left */
      if (samcar('7')) {
        i = 7;
      }
      if (i == -1) {
        prfmsg(BEEP);
        break;
      }
      /* the direction goes in vda.choice for the spell to read */
      VDA->last_msg = 0;
      VDA->choice = i;
      spell[VDA->spell_num].routine(usrnum);
#endif
      prfmsg(ERASTA);
      prfmsg(GAME);
#ifdef GCWINNT
      return;
    } else {
      prfmsg(RETURN);
      return;
    }
  case ATDIR:
    i = -1;
    if (oltuparr()) {
      i = 0;
    }
    if (oltdnarr()) {
      i = 2;
    }
    if (oltriarr()) {
      i = 1;
    }
    if (oltlfarr()) {
      i = 3;
    }
    if (samcar('9')) {
      i = 4;
    }
    if (samcar('3')) {
      i = 5;
    }
    if (samcar('1')) {
      i = 6;
    }
    if (samcar('7')) {
      i = 7;
    }
    if (i == -1) {
      prfmsg(BEEP);
      return;
    }
    VDA->last_msg = 0;
    VDA->choice = i; /* (sic) the DOS module casts the spell here */
    prfmsg(ERASTA);
    prfmsg(GAME);
    return;
#else
      break;
#endif
  }
}

#ifdef GCWINNT
/*
Draws the detail panel of the look screen, one screen's worth of 24 detail
lines in four columns of six (columns 4, 23, 43 and 62, rows 2 to 4 -- the
message SWIDET is "ESC[row;colH ESC[1;32;41m c", one coloured letter).  The
panel is drawn in two halves: each call counts the user's flag word
(vda.detail_page) down by one and shows the letters A to L in the first half
when it reaches zero, M to X in the second half otherwise.  After the letters
the routine asks the detail routine of 2:673F to print the twelve lines of
that half (lines 0 to 11 and 12 to 23).
*/
#else
/*
Draws the detail panel of the look screen, one screen's worth of 24 detail
lines in four columns of six (columns 4, 23, 43 and 62, rows 2 to 4 -- the
message SWIDET is "ESC[row;colH ESC[1;32;41m c", one coloured letter).  The
panel is drawn in two halves: each call counts the user's flag word
(vda.detail_page) down by one and shows the letters A to L in the first half
when it reaches zero, M to X in the second half otherwise.  After the letters
the routine asks the detail routine of 2:6BF7 to print the twelve lines of
that half (lines 0 to 11 and 12 to 23).
*/
#endif
/* Show the letter shortcuts on the look screen. */
void EXPORT oltswidet(void) /* show the look-screen letters         */
{
#ifdef GCWINNT
  SHORT i; /* the detail line being printed        */
#else
  int i; /* the detail line being printed        */
#endif

  /* the half counter: one less each call, never below zero */
  VDA->detail_page = abs(VDA->detail_page - 1);
  if (VDA->detail_page == 0) {
    /* the first half: letters A to L */
    prfmsg(SWIDET, 2, 4, 'A');
    prfmsg(SWIDET, 3, 4, 'B');
    prfmsg(SWIDET, 4, 4, 'C');
    prfmsg(SWIDET, 2, 23, 'D');
    prfmsg(SWIDET, 3, 23, 'E');
    prfmsg(SWIDET, 4, 23, 'F');
    prfmsg(SWIDET, 2, 43, 'G');
    prfmsg(SWIDET, 3, 43, 'H');
    prfmsg(SWIDET, 4, 43, 'I');
    prfmsg(SWIDET, 2, 62, 'J');
    prfmsg(SWIDET, 3, 62, 'K');
    prfmsg(SWIDET, 4, 62, 'L');
    outprf(usrnum);
    clrprf();
    /* print the first twelve detail lines */
    for (i = 0; i < 12; i++) {
      oltprndet(usrnum, i);
    }
  } else {
    /* the second half: letters M to X */
    prfmsg(SWIDET, 2, 4, 'M');
    prfmsg(SWIDET, 3, 4, 'N');
    prfmsg(SWIDET, 4, 4, 'O');
    prfmsg(SWIDET, 2, 23, 'P');
    prfmsg(SWIDET, 3, 23, 'Q');
    prfmsg(SWIDET, 4, 23, 'R');
    prfmsg(SWIDET, 2, 43, 'S');
    prfmsg(SWIDET, 3, 43, 'T');
    prfmsg(SWIDET, 4, 43, 'U');
    prfmsg(SWIDET, 2, 62, 'V');
    prfmsg(SWIDET, 3, 62, 'W');
    prfmsg(SWIDET, 4, 62, 'X');
    outprf(usrnum);
    clrprf();
    /* print the last twelve detail lines */
    for (i = 12; i < 24; i++) {
      oltprndet(usrnum, i);
    }
  }
  outprf(usrnum);
  clrprf();
}

#ifdef GCWINNT
/*
Looks at the character or the monster in detail line number line of the
look screen (the answer to LOOKIN, "Type the letter of the character you
want to look at").  The detail line holds a user number (vda.detail_num of the
caller's record) or, when it is negative, a monster (-(slot+1)).  For a
user the routine tells the caller the user's name, level, class and race,
weapon and armour, shield and then the list of items carried, and tells the
looked-at user that the caller is looking.  For a monster it tells the
level and kind, whether it is evil or good (and whom it chases), weapon,
armour, shield and the list it carries.  A thing is an item (number below
1000), a weapon (2000 up to 3000) or ammunition (4000 up to 5000, shown
with its count).  The list is cut into lines of about 60 characters.  The
caller's vda.panel_up is set to 1 for the length of the routine and put back.
*/
/* Enter the look screen for the current player. */
void oltlookin(          
                      SHORT line)
#else
/*
Looks at the character or the monster in detail line number line of the
look screen (the answer to LOOKIN, "Type the letter of the character you
want to look at").  The detail line holds a user number (vda.detail_num of the
caller's record) or, when it is negative, a monster (-(slot+1)).  For a
user the routine tells the caller the user's name, level, class and race,
weapon and armour, shield and then the list of items carried, and tells the
looked-at user that the caller is looking.  For a monster it tells the
level and kind, whether it is evil or good (and whom it chases), weapon,
armour, shield and the list it carries.  A thing is an item (number below
1000), a weapon (2000 up to 3000) or ammunition (4000 up to 5000, shown
with its count).  The list is cut into lines of about 60 characters.  The
caller's vda.panel_up is set to 1 for the length of the routine and put back.
*/
/* Enter the look screen for the current player. */
void EXPORT oltlookin(          /* look at a character or monster       */
                      int line) /*   the detail line chosen             */
#endif
{
#ifdef GCWINNT
  SHORT cnt;        /* how many things are carried */
  SHORT n;         
  SHORT i;         
  SHORT who;        /* the user, or a monster (negative) */
  SHORT flag;       /* 1 when the buffer holds a line */
  char name[30];  /* the name of one thing */
#else
  int i;         /* the carried slot being shown         */
  int cnt;       /* how many things are carried          */
  int who;       /* the user, or a monster (negative)    */
  int flag;      /* 1 when the buffer holds a line       */
  int n;         /* the number of one thing              */
  int saved;     /* the saved panel flag                 */
  char name[30]; /* the name of one thing                */
#endif

  who = VDA->detail_num[line];
#ifdef GCWINNT
  n = VDA->panel_up;
#else
  saved = VDA->panel_up;
#endif
  VDA->panel_up = 1;
  if (who >= 0) {
#ifdef GCWINNT
    
#else
    /* a user: his or her name, level, class and race */
#endif
    setmem(text_buf, 100, 0);
    othuap = uacoff(who);
    sprintf(text_buf,
#ifdef GCWINNT
            "\x1b[35m%s \x1b[36mis a \x1b[32mLevel %hd %s"
#else
            "\x1b[35m%s \x1b[36mis a \x1b[32mLevel %d %s"
#endif
            "\x1b[36m, and %s race is \x1b[32m%s\x1b[36m.",
            VDAOF(who)->plr.name, VDAOF(who)->plr.level,
            pclass[VDAOF(who)->plr.class_num].name,
            othuap->sex == 'M' ? "his" : "her",
            race[VDAOF(who)->plr.race_num].name);
    oltprnmsg(usrnum, text_buf);
#ifdef GCWINNT
    
#else
    /* the weapon (player.weapon_num) and the armour (player.armor_num)
     */
#endif
    setmem(text_buf, 100, 0);
    sprintf(text_buf,
            "\x1b[36m%s weapon is a \x1b[32m%s"
            "\x1b[36m, and %s armor is \x1b[32m%s\x1b[36m.",
            othuap->sex == 'M' ? "His" : "Her",
            weapon[VDAOF(who)->plr.weapon_num].name,
            othuap->sex == 'M' ? "his" : "her",
            armor[VDAOF(who)->plr.armor_num].name);
    oltprnmsg(usrnum, text_buf);
#ifdef GCWINNT
    
#else
    /* the shield (player.shield_num) */
#endif
    setmem(text_buf, 100, 0);
    sprintf(text_buf,
            "\x1b[36m%s is using \x1b[32m%s "
            "\x1b[36mas a shield, and %s is carrying these items:",
            othuap->sex == 'M' ? "He" : "She",
            material[VDAOF(who)->plr.shield_num].name,
            othuap->sex == 'M' ? "He" : "She");
    oltprnmsg(usrnum, text_buf);
#ifdef GCWINNT
    
    VDA->panel_up = n;
#else
    /* the twenty carried things (player.inventory), put in lines of 60
       or so */
    VDA->panel_up = saved;
#endif
    setmem(text_buf, 100, 0);
    cnt = 0;
    flag = 0;
    for (i = 0; i < 20; i++) {
      n = VDAOF(who)->plr.inventory[i];
      if (n != 0) {
        cnt++;
        setmem(name, 15, 0);
#ifdef GCWINNT
        
#else
        /* an item, a weapon or ammunition with its count */
#endif
        if (n < 1000) {
          strcpy(name, item[n].name);
        }
        if (n > 1999 && n < 3000) {
          strcpy(name, weapon[n - 2000].name);
        }
        if (n > 3999 && n < 5000) {
#ifdef GCWINNT
          sprintf(name, "%hd ", VDAOF(who)->plr.ammo_qty[n - 4000]);
#else
          sprintf(name, "%d ", VDAOF(who)->plr.ammo_qty[n - 4000]);
#endif
          strcat(name, ammo[n - 4000].name);
          if (VDAOF(who)->plr.ammo_qty[n - 4000] > 1) {
            strcat(name, "s");
          }
        }
#ifdef GCWINNT
        
        if (i == 0 || flag == 0) {
          strcat(text_buf, name);
        } else {
#else
        /* a comma between things on the same line */
        if (i != 0 && flag != 0) {
#endif
          strcat(text_buf, ", ");
#ifdef GCWINNT
          strcat(text_buf, name);
#endif
        }
#ifndef GCWINNT
        strcat(text_buf, name);
#endif
        flag = 1;
#ifdef GCWINNT
        
#else
        /* a line is full: send it and start the next */
#endif
        if (strlen(text_buf) > 60) {
          flag = 0;
          oltprnmsg(usrnum, text_buf);
          setmem(text_buf, 100, 0);
        }
      }
    }
#ifdef GCWINNT
    
#else
    /* the last, short line; or "Nothing" when there was none */
#endif
    if (cnt == 0) {
      oltprnmsg(usrnum, "\x1b[37mNothing");
    } else if (flag == 1) {
      oltprnmsg(usrnum, text_buf);
    }
#ifdef GCWINNT
    
#else
    /* tell the looked-at user that the caller is looking */
#endif
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "\x1b[32m%s \x1b[33mis looking at you.", VDA->plr.name);
    oltprnmsg(who, text_buf);
  } else {
#ifdef GCWINNT
    
#else
    /* a monster: its level and kind */
#endif
    cur_monster = monster_record_by_slot(-(who + 1));
    setmem(text_buf, 100, 0);
#ifdef GCWINNT
    sprintf(text_buf, "\x1b[36mThis is a \x1b[32mLevel %hd \x1b[35m%s\x1b[36m.",
#else
    sprintf(text_buf, "\x1b[36mThis is a \x1b[32mLevel %d \x1b[35m%s\x1b[36m.",
#endif
            cur_monster->level, monster_name[cur_monster->kind]);
    oltprnmsg(usrnum, text_buf);
#ifdef GCWINNT
    
#else
    /* evil or good (monster.hostile), and whom it chases
       (monster.target) */
#endif
    setmem(text_buf, 100, 0);
    if (cur_monster->hostile != 0) {
      if (cur_monster->target == usrnum) {
        sprintf(text_buf,
                "\x1b[36mIt is an \x1b[35mEVIL "
                "\x1b[36mnpc, and it is chasing you!");
      } else if (cur_monster->target > 0) {
        sprintf(text_buf,
                "\x1b[36mIt is an \x1b[35mEVIL "
                "\x1b[36mnpc, and it is chasing %s!",
                VDAOF(cur_monster->target)->plr.name);
      } else {
        sprintf(text_buf, "\x1b[36mIt is an \x1b[35mEVIL \x1b[36mnpc!");
      }
    } else {
      sprintf(text_buf, "\x1b[36mIt is a \x1b[35mGOOD \x1b[36mnpc.");
    }
    oltprnmsg(usrnum, text_buf);
#ifdef GCWINNT
    
#else
    /* the weapon (monster.weapon_num) and the armour
       (monster.armor_num) */
#endif
    setmem(text_buf, 100, 0);
    sprintf(text_buf,
            "\x1b[36mIts weapon is a \x1b[32m%s"
            "\x1b[36m, and Its armor is \x1b[32m%s\x1b[36m.",
            weapon[cur_monster->weapon_num].name,
            armor[cur_monster->armor_num].name);
    oltprnmsg(usrnum, text_buf);
#ifdef GCWINNT
    
#else
    /* the shield (monster.shield_num) */
#endif
    setmem(text_buf, 100, 0);
    sprintf(text_buf,
            "\x1b[36mIt is using \x1b[32m%s "
            "\x1b[36mas a shield, and It is carrying these items:",
            material[cur_monster->shield_num].name);
    oltprnmsg(usrnum, text_buf);
#ifdef GCWINNT
    
    VDA->panel_up = n;
#else
    /* the twenty carried things (monster.carried), counts at
       monster.ammo_qty */
    VDA->panel_up = saved;
#endif
    setmem(text_buf, 100, 0);
    cnt = 0;
    flag = 0;
    for (i = 0; i < 20; i++) {
      n = cur_monster->carried[i];
      if (n != 0) {
        cnt++;
        setmem(name, 15, 0);
#ifdef GCWINNT
        
#else
        /* an item, a weapon or ammunition with its count */
#endif
        if (n < 1000) {
          strcpy(name, item[n].name);
        }
        if (n > 1999 && n < 3000) {
          strcpy(name, weapon[n - 2000].name);
        }
        if (n > 3999 && n < 5000) {
#ifdef GCWINNT
          sprintf(name, "%hd ", cur_monster->ammo_qty[n - 4000]);
#else
          sprintf(name, "%d ", cur_monster->ammo_qty[n - 4000]);
#endif
          strcat(name, ammo[n - 4000].name);
          if (cur_monster->ammo_qty[n - 4000] > 1) {
            strcat(name, "s");
          }
        }
#ifdef GCWINNT
        
        if (i == 0 || flag == 0) {
          strcat(text_buf, name);
        } else {
#else
        /* a comma between things on the same line */
        if (i != 0 && flag != 0) {
#endif
          strcat(text_buf, ", ");
#ifdef GCWINNT
          strcat(text_buf, name);
#endif
        }
#ifndef GCWINNT
        strcat(text_buf, name);
#endif
        flag = 1;
#ifdef GCWINNT
        
#else
        /* a line is full: send it and start the next */
#endif
        if (strlen(text_buf) > 60) {
          flag = 0;
          oltprnmsg(usrnum, text_buf);
          setmem(text_buf, 100, 0);
        }
      }
    }
#ifdef GCWINNT
    
#else
    /* the last, short line; or "Nothing" when there was none */
#endif
    if (cnt == 0) {
      oltprnmsg(usrnum, "\x1b[37mNothing");
    } else if (flag == 1) {
      oltprnmsg(usrnum, text_buf);
    }
  }
}

#ifdef GCWINNT
/*
The angle (degrees, 0 to 359) of a map square seen from the viewer: the
unit vector (fx,fy) of the square's offset from the centre is turned into
an angle with the arc tangent of fx/fy (zero when fy is zero), changed to
degrees and moved by 90; a negative result gets 360, and a square above
the viewer's row 9 gets another 180.  With flag zero the squares straight
ahead (x = 4) or level (y = 9) are put at the exact angles 90, 270, 0 and
180.
*/
/* The angle (degrees, 0 to 359) of a map square seen from the viewer. */
STATIC SHORT vector_to_angle(     /* angle of a unit vector               */
                             float fx,    /*   its column part                    */
                             float fy,    /*   its row part                       */
                             SHORT x,     /*   the column of the square           */
                             SHORT y,     /*   the row of the square              */
                             SHORT flag)  /*   0 to fix the straight directions   */
#else
/*
The angle (degrees, 0 to 359) of a map square seen from the viewer: the
unit vector (fx,fy) of the square's offset from the centre is turned into
an angle with the arc tangent of fx/fy (zero when fy is zero), changed to
degrees and moved by 90; a negative result gets 360, and a square above
the viewer's row 9 gets another 180.  With flag zero the squares straight
ahead (x = 4) or level (y = 9) are put at the exact angles 90, 270, 0 and
180.  The floating-point arguments are declared old-style so that the
callers pass them as doubles.
*/
/* The angle (degrees, 0 to 359) of a map square seen from the viewer. */
STATIC int vector_to_angle(fx, fy, x, y, flag) /* angle of a unit vector */
float fx; /*   the unit vector's column part      */
float fy; /*   the unit vector's row part         */
int x;    /*   the column of the square           */
int y;    /*   the row of the square              */
int flag; /*   0 to fix the straight directions   */
#endif
{
  float r; /* the ratio, then the angle            */
#ifdef GCWINNT
  SHORT a;   /* the angle in whole degrees           */
#else
  int a;   /* the angle in whole degrees           */
#endif

  /* the ratio of the two parts (zero when the divisor is zero) */
  if (fy == 0) {
    r = 0;
  } else {
    r = fx / fy;
  }
  /* radians to degrees, moved by 90 */
  r = atan(r) * 57.2957;
  r += 90;
  a = r;
  if (a < 0) {
    a += 360;
  }
  if (y < 9) {
    a += 180;
  }
  /* the straight directions have exact angles */
  if (flag == 0) {
    if (x == 4 && y > 9) {
      a = 90;
    }
    if (x == 4 && y < 9) {
      a = 270;
    }
    if (x < 4 && y == 9) {
      a = 0;
    }
    if (x > 4 && y == 9) {
      a = 180;
    }
  }
  return (a);
}

#ifdef GCWINNT
/*
The upper bound of the angle (degrees) at which a map square is seen from
the viewer's place, which is column 4, row 9 of the map window.  The
square (column x, row y) is moved half a square towards one of its corners:
mode 0 picks the corner by the bearing in four
sectors of 90 degrees (turned by 45), mode 1 by the bearing in four quarters,
mode 2 by the column (below 4 or not), mode 3 by the row (below 9 or not),
and modes 4 to 7 are the four corners.  The corner's offset from the centre
is divided by its distance to give a unit vector, and the angle routine of
2:957A turns it into an angle.  A bearing of 0 takes 180 degrees off the
angle, and the result never exceeds the bearing.  The sibling at 2:99AF
turns every corner the other way and keeps the angle at or above the
bearing.
*/
/* Find the upper angular boundary of a map square. */
SHORT EXPORT oltupbond(             /* angle of the upper bond of a square  */
                     SHORT mode,    /*   0 to 7, how the bearing is read    */
                     SHORT x,       /*   column of the square               */
                     SHORT y,       /*   row of the square                  */
                     SHORT bearing) /*   bearing in degrees                 */
#else
/*
The upper bound of the angle (degrees) at which a map square is seen from
the viewer's place, which is column 4, row 9 of the map window.  The
square (column x, row y) is moved half a square towards one of its corners:
mode 0 picks the corner by the bearing in four
sectors of 90 degrees (turned by 45), mode 1 by the bearing in four quarters,
mode 2 by the column (below 4 or not), mode 3 by the row (below 9 or not),
and modes 4 to 7 are the four corners.  The corner's offset from the centre
is divided by its distance to give a unit vector, and the angle routine of
2:9C3A turns it into an angle.  A bearing of 0 takes 180 degrees off the
angle, and the result never exceeds the bearing.  The sibling at 2:A085
turns every corner the other way and keeps the angle at or above the
bearing.
*/
/* Find the upper angular boundary of a map square. */
int EXPORT oltupbond(             /* angle of the upper bond of a square  */
                     int mode,    /*   0 to 7, how the bearing is read    */
                     int x,       /*   column of the square               */
                     int y,       /*   row of the square                  */
                     int bearing) /*   bearing in degrees                 */
#endif
{
  float fy;  /* the corrected row                    */
  float fx;  /* the corrected column                 */
  float len; /* distance from the centre             */
#ifdef GCWINNT
  SHORT a;     /* the angle                            */
#else
  int a;     /* the angle                            */
#endif

  /* start from the square's column and row as floating point */
  fx = x;
  fy = y;
  /* mode 0: the corner follows the bearing, four sectors */
  if (mode == 0) {
    if (bearing >= 315 || bearing < 44) {
      fx = fx - 0.5;
      fy = fy - 0.5;
    }
    if (bearing >= 44 && bearing < 134) {
      fx = fx - 0.5;
      fy = fy + 0.5;
    }
    if (bearing >= 134 && bearing < 224) {
      fx = fx + 0.5;
      fy = fy + 0.5;
    }
    if (bearing >= 224 && bearing < 314) {
      fx = fx + 0.5;
      fy = fy - 0.5;
    }
  }
  /* mode 1: the corner follows the bearing, four quarters */
  if (mode == 1) {
    if (bearing > 0 && bearing < 90) {
      fx = fx - 0.5;
      fy = fy - 0.5;
    }
    if (bearing > 90 && bearing < 180) {
      fx = fx - 0.5;
      fy = fy + 0.5;
    }
    if (bearing > 180 && bearing < 270) {
      fx = fx + 0.5;
      fy = fy + 0.5;
    }
    if (bearing > 270 && bearing < 360) {
      fx = fx + 0.5;
      fy = fy - 0.5;
    }
  }
  /* mode 2: the corner follows the column */
  if (mode == 2) {
    if (x < 4) {
      fx = fx - 0.5;
      fy = fy - 0.5;
    } else {
      fx = fx + 0.5;
      fy = fy + 0.5;
    }
  }
  /* mode 3: the corner follows the row */
  if (mode == 3) {
    if (y < 9) {
      fx = fx + 0.5;
      fy = fy - 0.5;
    } else {
      fx = fx - 0.5;
      fy = fy + 0.5;
    }
  }
  /* modes 4 to 7: the four corners in turn */
  if (mode == 4) {
    fx = fx - 0.5;
    fy = fy - 0.5;
  }
  if (mode == 5) {
    fx = fx - 0.5;
    fy = fy + 0.5;
  }
  if (mode == 6) {
    fx = fx + 0.5;
    fy = fy - 0.5;
  }
  if (mode == 7) {
    fx = fx + 0.5;
    fy = fy + 0.5;
  }
  /* the distance from the centre (column 4, row 9) to the corner */
  len = sqrt((4 - fx) * (4 - fx) + (9 - fy) * (9 - fy));
  /* the corner's offset from the centre, made a unit vector */
  if (len == 0) {
    fx = 0;
  } else {
    fx = (fx - 4.0) / len;
  }
  if (len == 0) {
    fy = 0;
  } else {
    fy = (fy - 9.0) / len;
  }
  /* the angle of that vector */
  a = vector_to_angle(fx, fy, 0, y, 1);
  /* keep the angle on the right side of the bearing */
  if (bearing == 0) {
    a -= 180;
  }
  if (a > bearing) {
    a = bearing;
  }
  return (a);
}

#ifdef GCWINNT
/*
The lower bound of the angle (degrees) at which a map square is seen from
the viewer's place, the sibling of the routine at 2:9655 with every corner
turned the other way (the sector limits are the same, except that mode 0
starts its first sector at 314 here and at 315 in the sibling, so the
sibling leaves the bearing 314 in no sector, sic).  A
bearing of 180 puts 180 degrees back on the angle, and the result is never
below the bearing.
*/
/* Find the lower angular boundary of a map square. */
SHORT EXPORT oltdnbond(             /* angle of the lower bond of a square  */
                     SHORT mode,    /*   0 to 7, how the bearing is read    */
                     SHORT x,       /*   column of the square               */
                     SHORT y,       /*   row of the square                  */
                     SHORT bearing) /*   bearing in degrees                 */
#else
/*
The lower bound of the angle (degrees) at which a map square is seen from
the viewer's place, the sibling of the routine at 2:9D16 with every corner
turned the other way (the sector limits are the same, except that mode 0
starts its first sector at 314 here and at 315 in the sibling, so the
sibling leaves the bearing 314 in no sector, sic).  A
bearing of 180 puts 180 degrees back on the angle, and the result is never
below the bearing.
*/
/* Find the lower angular boundary of a map square. */
int EXPORT oltdnbond(             /* angle of the lower bond of a square  */
                     int mode,    /*   0 to 7, how the bearing is read    */
                     int x,       /*   column of the square               */
                     int y,       /*   row of the square                  */
                     int bearing) /*   bearing in degrees                 */
#endif
{
  float fy;  /* the corrected row                    */
  float fx;  /* the corrected column                 */
  float len; /* distance from the centre             */
#ifdef GCWINNT
  SHORT a;     /* the angle                            */
#else
  int a;     /* the angle                            */
#endif

  /* start from the square's column and row as floating point */
  fx = x;
  fy = y;
  /* mode 0: the corner follows the bearing, four sectors */
  if (mode == 0) {
    if (bearing >= 314 || bearing < 44) {
      fx = fx - 0.5;
      fy = fy + 0.5;
    }
    if (bearing >= 44 && bearing < 134) {
      fx = fx + 0.5;
      fy = fy + 0.5;
    }
    if (bearing >= 134 && bearing < 224) {
      fx = fx + 0.5;
      fy = fy - 0.5;
    }
    if (bearing >= 224 && bearing < 314) {
      fx = fx - 0.5;
      fy = fy - 0.5;
    }
  }
  /* mode 1: the corner follows the bearing, four quarters */
  if (mode == 1) {
    if (bearing > 0 && bearing < 90) {
      fx = fx + 0.5;
      fy = fy + 0.5;
    }
    if (bearing > 90 && bearing < 180) {
      fx = fx + 0.5;
      fy = fy - 0.5;
    }
    if (bearing > 180 && bearing < 270) {
      fx = fx - 0.5;
      fy = fy - 0.5;
    }
    if (bearing > 270 && bearing < 360) {
      fx = fx - 0.5;
      fy = fy + 0.5;
    }
  }
  /* mode 2: the corner follows the column */
  if (mode == 2) {
    if (x < 4) {
      fx = fx - 0.5;
      fy = fy + 0.5;
    } else {
      fx = fx + 0.5;
      fy = fy - 0.5;
    }
  }
  /* mode 3: the corner follows the row */
  if (mode == 3) {
    if (y < 9) {
      fx = fx - 0.5;
      fy = fy - 0.5;
    } else {
      fx = fx + 0.5;
      fy = fy + 0.5;
    }
  }
  /* modes 4 to 7: the four corners in turn */
  if (mode == 4) {
    fx = fx - 0.5;
    fy = fy - 0.5;
  }
  if (mode == 5) {
    fx = fx - 0.5;
    fy = fy + 0.5;
  }
  if (mode == 6) {
    fx = fx + 0.5;
    fy = fy - 0.5;
  }
  if (mode == 7) {
    fx = fx + 0.5;
    fy = fy + 0.5;
  }
  /* the distance from the centre (column 4, row 9) to the corner */
  len = sqrt((4 - fx) * (4 - fx) + (9 - fy) * (9 - fy));
  /* the corner's offset from the centre, made a unit vector */
  if (len == 0) {
    fx = 0;
  } else {
    fx = (fx - 4.0) / len;
  }
  if (len == 0) {
    fy = 0;
  } else {
    fy = (fy - 9.0) / len;
  }
  /* the angle of that vector */
  a = vector_to_angle(fx, fy, 0, y, 1);
  /* keep the angle on the right side of the bearing */
  if (bearing == 180) {
    a += 180;
  }
  if (a < bearing) {
    a = bearing;
  }
  return (a);
}

#ifdef GCWINNT
/*
The 9 x 21 map window (the screen buffer at 5:3820) has been filled in
for a player: work out what that player can see from the middle of it.
The viewer stands at row 4, column 9; rows 0 to 8 and columns 0 to 18 are
used.  The squares are visited in a square spiral that starts at the viewer
and works outwards (one up, one right, two down, two left, three up and so
on) until the corner at row 0, column 0 has been done.  For each square:
  - unless the "sees all" flag is on (the player's player.xray_time above
    zero, else the first word of the options, 5:3F88), the wall letters (the
    IBM box-drawing characters) are joined up according to where the square
    lies from the viewer: on the viewer's row, on the viewer's column, or in
    one of the four quarters;
  - its bearing from the viewer is worked out (the angle of the unit vector
    from the centre, in whole degrees, 0 to 359) and the letter is put back;
  - a wall square shades the bearings it covers, between the lower and upper
    bound the bond routines give, in a table of 360 flags (a corner or a
    tee when the player sees all, every wall otherwise), and the letter of a
    corner or tee becomes a solid block;
  - a square whose bearing is shaded is blanked in the buffer, any other is
    marked with a star in the player's own screen (vda.screen).
*/
#else
/*
The 9 x 21 map window (the screen buffer at 5:2F7D) has been filled in
for a player: work out what that player can see from the middle of it.
The viewer stands at row 4, column 9; rows 0 to 8 and columns 0 to 18 are
used.  The squares are visited in a square spiral that starts at the viewer
and works outwards (one up, one right, two down, two left, three up and so
on) until the corner at row 0, column 0 has been done.  For each square:
  - unless the "sees all" flag is on (the player's player.xray_time above
    zero, else the first word of the options, 5:28B4), the wall letters (the
    IBM box-drawing characters) are joined up according to where the square
    lies from the viewer: on the viewer's row, on the viewer's column, or in
    one of the four quarters;
  - its bearing from the viewer is worked out (the angle of the unit vector
    from the centre, in whole degrees, 0 to 359) and the letter is put back;
  - a wall square shades the bearings it covers, between the lower and upper
    bound the bond routines give, in a table of 360 flags (a corner or a
    tee when the player sees all, every wall otherwise), and the letter of a
    corner or tee becomes a solid block;
  - a square whose bearing is shaded is blanked in the buffer, any other is
    marked with a star in the player's own screen (vda.screen).
*/
#endif
/* Adjust wall glyphs in the rendered map window to match their neighbours. */
void EXPORT oltfixmap(void) /* tidy the map window's wall letters   */
{
#ifdef GCWINNT
  SHORT count;        /* steps taken along the current side   */
  SHORT dir;          /* the side: 0 up, 1 right, 2 down, 3 left*/
  SHORT len;          /* the length of the sides              */
  SHORT sides;        /* sides done at this length (0 or 1)   */
  SHORT cor;          /* the kind of wall, see oltgetcor      */
#else
  int row;          /* the square's row                     */
  int col;          /* the square's column                  */
  int count;        /* steps taken along the current side   */
  int dir;          /* the side: 0 up, 1 right, 2 down, 3 left*/
  int len;          /* the length of the sides              */
  int sides;        /* sides done at this length (0 or 1)   */
  int cor;          /* the kind of wall, see oltgetcor      */
#endif
  char c;           /* the letter of the square             */
  double dist;      /* distance of the square from the viewer */
  double rowd;      /* the row as a double                  */
  double cold;      /* the column as a double               */
  float fa;         /* row part of the unit vector          */
  float fb;         /* column part of the unit vector       */
#ifdef GCWINNT
  SHORT ang;          /* its bearing, 0 to 359                */
  SHORT up;           /* the wall's lower bearing bound       */
  SHORT dn;           /* the wall's upper bearing bound       */
  SHORT sight;        /* "sees all" flag, see above           */
  SHORT visible;      /* zero when the bearing is shaded      */
  SHORT row;          /* the square's row                     */
  SHORT col;          /* the square's column                  */
#else
  int ang;          /* its bearing, 0 to 359                */
  int up;           /* the wall's lower bearing bound       */
  int dn;           /* the wall's upper bearing bound       */
  int sight;        /* "sees all" flag, see above           */
  int visible;      /* zero when the bearing is shaded      */
#endif
  char shadow[360]; /* one flag per bearing, 1 = shaded     */

  setmem(shadow, 360, 0);
  row = 4;
  col = 9;
  count = 0;
  dir = 0;
  len = 1;
  sides = 0;
  do {
    do {
      /* the viewer sees all when player.xray_time is above zero,
         else the first word of the options says */
      if (VDA->plr.xray_time > 0) {
        sight = 1;
      } else {
        sight = option_words[0];
      }
      /* take the next step of the spiral */
      if (dir == 0) {
        row--;
      }
      if (dir == 1) {
        col++;
      }
      if (dir == 2) {
        row++;
      }
      if (dir == 3) {
        col--;
      }
      count++;
      if (count == len) {
        /* turn the corner; every second side is longer */
        count = 0;
        sides++;
        dir++;
        if (dir == 4) {
          dir = 0;
        }
        if (sides == 2) {
          sides = 0;
          len++;
        }
      }
      /* steps that fall outside the buffer are skipped */
    } while (row < 0 || row > 8 || col < 0 || col > 18);
    c = screen_buf[row][col];
    if (sight == 0) {
      /* change the wall letters so that the walls join up when
         shadow from the side, by where the square lies from the
         viewer */
      if (row == 4) {
        if (col > 9) {
          if (c == 206) {
            c = 186;
          }
          if (c == 200) {
            c = 186;
          }
          if (c == 201) {
            c = 186;
          }
          if (c == 203) {
            c = 187;
          }
          if (c == 202) {
            c = 188;
          }
          if (c == 204) {
            c = 186;
          }
        } else if (col < 9) {
          if (c == 206) {
            c = 186;
          }
          if (c == 187) {
            c = 186;
          }
          if (c == 188) {
            c = 186;
          }
          if (c == 203) {
            c = 201;
          }
          if (c == 185) {
            c = 186;
          }
          if (c == 202) {
            c = 200;
          }
        }
      } else if (col == 9) {
        if (row < 4) {
          if (c == 206) {
            c = 205;
          }
          if (c == 200) {
            c = 205;
          }
          if (c == 188) {
            c = 205;
          }
          if (c == 204) {
            c = 201;
          }
          if (c == 185) {
            c = 187;
          }
          if (c == 202) {
            c = 205;
          }
        } else if (row > 4) {
          if (c == 206) {
            c = 205;
          }
          if (c == 201) {
            c = 205;
          }
          if (c == 187) {
            c = 205;
          }
          if (c == 203) {
            c = 205;
          }
          if (c == 185) {
            c = 188;
          }
          if (c == 204) {
            c = 200;
          }
        }
      } else if (row < 4 && col < 9) {
        if (c == 206) {
          c = 201;
        }
        if (c == 200) {
          c = 205;
        }
        if (c == 187) {
          c = 186;
        }
        if (c == 204) {
          c = 201;
        }
        if (c == 185) {
          c = 186;
        }
        if (c == 202) {
          c = 205;
        }
        if (c == 203) {
          c = 201;
        }
      } else if (row < 4 && col > 9) {
        if (c == 206) {
          c = 187;
        }
        if (c == 201) {
          c = 186;
        }
        if (c == 188) {
          c = 205;
        }
        if (c == 204) {
          c = 186;
        }
        if (c == 185) {
          c = 187;
        }
        if (c == 202) {
          c = 205;
        }
        if (c == 203) {
          c = 187;
        }
      } else if (row > 4 && col < 9) {
        if (c == 201) {
          c = 205;
        }
        if (c == 188) {
          c = 186;
        }
        if (c == 204) {
          c = 200;
        }
        if (c == 185) {
          c = 186;
        }
        if (c == 202) {
          c = 200;
        }
        if (c == 203) {
          c = 205;
        }
        if (c == 206) {
          c = 200;
        }
      } else {
        if (c == 206) {
          c = 188;
        }
        if (c == 200) {
          c = 186;
        }
        if (c == 187) {
          c = 205;
        }
        if (c == 204) {
          c = 186;
        }
        if (c == 185) {
          c = 188;
        }
        if (c == 202) {
          c = 188;
        }
        if (c == 203) {
          c = 205;
        }
      }
    }
    /* the square's distance from the viewer (row 4, column 9) and
       the unit vector to it (its offsets divided by the distance) */
    rowd = row;
    cold = col;
    dist = sqrt((4 - rowd) * (4 - rowd) + (9 - cold) * (9 - cold));
    if (dist == 0) {
      fa = 0;
    } else {
      fa = (row - 4) / dist;
    }
    if (dist == 0) {
      fb = 0;
    } else {
      fb = (col - 9) / dist;
    }
    ang = vector_to_angle(fa, fb, row, col, 0);
    screen_buf[row][col] = c;
    /* a square is in the shade when its bearing has been marked */
    if (shadow[ang] == 1) {
      visible = 0;
    } else {
      visible = 1;
    }
    if (iswall(c)) {
      /* a corner or tee, or any wall unless the player sees all,
         shades the bearings it covers */
      if (sight == 0 || c == 0xC0 || c == 0xDA || c == 0xBF || c == 0xD9 ||
          c == 0xC3 || c == 0xC1) {
        cor = oltgetcor(row, col, ang);
        up = oltupbond(cor, row, col, ang);
        dn = oltdnbond(cor, row, col, ang);
        /* nearer than 5 to the viewer the bounds are one wider */
        if (dist < 5) {
          up--;
          dn++;
        }
        if (ang == 0) {
          /* the bearings run through 0: both ends */
          setmem(shadow + 360 + up, 0 - up, 1);
          setmem(shadow, dn + 1, 1);
        } else {
          setmem(shadow + up, dn - up + 1, 1);
        }
      }
      c = screen_buf[row][col];
      if (c == 0xC0 || c == 0xDA || c == 0xBF || c == 0xD9 || c == 0xC3 ||
          c == 193) {
        c = 219;
      }
      screen_buf[row][col] = c;
    }
    if (visible == 0) {
      screen_buf[row][col] = ' ';
    } else {
      VDA->screen[row][col] = '*';
    }
  } while (row != 0 || col != 0);
}

#ifdef GCWINNT
/*
Classify the wall letter at (row,col) of the map buffer for the bearing it
is seen along (0 to 360 degrees).  The answer is the first argument of the
bound routines oltupbond and oltdnbond, which turn it into the range of
bearings the wall shades.  0 is returned in column 0, 2 for the bearings
0 and 180 and for the flat lines (the single and double horizontal lines,
a tee seen from below, a cross-piece on the near side), 3 for the bearings
90 and 270 and for the upright lines, 4 to 7 for a corner seen from the
quarter that matches it (4 lower right, 5 lower left, 6 upper right, 7
upper left, by the bearing's quarter), 1 for the other corners and tees,
and 0 for any other letter.
*/
/* Classify the wall letter at (row,col) of the map buffer for the bearing
 * it is seen along (0 to 360 degrees). */
SHORT oltgetcor(             
                     SHORT row,     
                     SHORT col,     
                     SHORT bearing)
#else
/*
Classify the wall letter at (row,col) of the map buffer for the bearing it
is seen along (0 to 360 degrees).  The answer is the first argument of the
bound routines oltupbond and oltdnbond, which turn it into the range of
bearings the wall shades.  0 is returned in column 0, 2 for the bearings
0 and 180 and for the flat lines (the single and double horizontal lines,
a tee seen from below, a cross-piece on the near side), 3 for the bearings
90 and 270 and for the upright lines, 4 to 7 for a corner seen from the
quarter that matches it (4 lower right, 5 lower left, 6 upper right, 7
upper left, by the bearing's quarter), 1 for the other corners and tees,
and 0 for any other letter.
*/
/* Classify the wall letter at (row,col) of the map buffer for the bearing
 * it is seen along (0 to 360 degrees). */
int EXPORT oltgetcor(             /* kind of wall at a square             */
                     int row,     /*   the square's row                   */
                     int col,     /*   the square's column                */
                     int bearing) /*   the bearing it is seen along       */
#endif
{
#ifdef GCWINNT
  /* Keep the incoming angle live before copying it: BC5 entry-load order. */
  SHORT bearing2; /* second bearing considered for the map square */
  (void)bearing;
  bearing2 = bearing;
  
#else
  /* nothing is drawn in column 0 */
#endif
  if (col == 0) {
    return (0);
  }
#ifdef GCWINNT
  
  if (bearing2 == 0 || bearing2 == 180) {
#else
  /* along the line of the wall the way is open */
  if (bearing == 0 || bearing == 180) {
#endif
    return (2);
  }
#ifdef GCWINNT
  
  if (bearing2 == 90 || bearing2 == 270) {
#else
  /* straight along the wall at the other two bearings: a wall to stop at */
  if (bearing == 90) {
#endif
    return (3);
  }
#ifdef GCWINNT
  
#else
  if (bearing == 270) {
    return (3);
  }
  /* a tee (C3) seen from the side is a wall, one (C1) from below is not */
#endif
  if (screen_buf[row][col] == 195) {
    return (3);
  }
  if (screen_buf[row][col] == 193) {
    return (2);
  }
#ifdef GCWINNT
  
  if (bearing2 > 0 && bearing2 < 90 &&
#else
  /* a corner met from the quarter it opens into (the single or double
     line letters of that corner) */
  if (bearing > 0 && bearing < 90 &&
#endif
      (screen_buf[row][col] == 0xC8 || screen_buf[row][col] == 0xC0)) {
    return (5);
  }
#ifdef GCWINNT
  if (bearing2 > 90 && bearing2 < 180 &&
#else
  if (bearing > 90 && bearing < 180 &&
#endif
      (screen_buf[row][col] == 0xC9 || screen_buf[row][col] == 0xDA)) {
    return (7);
  }
#ifdef GCWINNT
  if (bearing2 > 180 && bearing2 < 270 &&
#else
  if (bearing > 180 && bearing < 270 &&
#endif
      (screen_buf[row][col] == 0xBB || screen_buf[row][col] == 0xBF)) {
    return (6);
  }
#ifdef GCWINNT
  if (bearing2 > 270 && bearing2 < 360 &&
#else
  if (bearing > 270 && bearing < 360 &&
#endif
      (screen_buf[row][col] == 0xBC || screen_buf[row][col] == 0xD9)) {
    return (4);
  }
#ifdef GCWINNT
  
#else
  /* the other corners block the way */
#endif
  if (screen_buf[row][col] == 192) {
    return (1);
  }
  if (screen_buf[row][col] == 218) {
    return (1);
  }
  if (screen_buf[row][col] == 191) {
    return (1);
  }
  if (screen_buf[row][col] == 217) {
    return (1);
  }
#ifdef GCWINNT
  
#else
  /* the single-line straight pieces, and the double-line tees and
     crosses by where they lie from the middle of the window (row 4,
     column 9) */
#endif
  if (screen_buf[row][col] == 196) {
    return (2);
  }
  if (screen_buf[row][col] == 179) {
    return (3);
  }
#ifdef GCWINNT
  
#else
  /* the double-line tees count as a wall on the far side of the middle
     and as a flat line on the near side */
#endif
  if (screen_buf[row][col] == 0xB9 && col < 9) {
    return (3);
  }
  if (screen_buf[row][col] == 0xCC && col > 9) {
    return (3);
  }
  if (screen_buf[row][col] == 0xCA && row < 4) {
    return (2);
  }
  if (screen_buf[row][col] == 0xCB && row > 4) {
    return (2);
  }
#ifdef GCWINNT
  
#else
  /* the double-line corners, tees and the cross block the way */
#endif
  if (screen_buf[row][col] == 187) {
    return (1);
  }
  if (screen_buf[row][col] == 188) {
    return (1);
  }
  if (screen_buf[row][col] == 200) {
    return (1);
  }
  if (screen_buf[row][col] == 201) {
    return (1);
  }
#ifdef GCWINNT
  if (screen_buf[row][col] == 0xB9 || screen_buf[row][col] == 0xCB ||
      screen_buf[row][col] == 0xCA || screen_buf[row][col] == 0xCC) {
#else
  if (screen_buf[row][col] == 185) {
#endif
    return (1);
  }
#ifdef GCWINNT
  
#else
  if (screen_buf[row][col] == 203) {
    return (1);
  }
  if (screen_buf[row][col] == 202) {
    return (1);
  }
  if (screen_buf[row][col] == 204) {
    return (1);
  }
  /* the double-line straight pieces */
#endif
  if (screen_buf[row][col] == 205) {
    return (2);
  }
  if (screen_buf[row][col] == 186) {
    return (3);
  }
  return (0);
}

#ifdef GCWINNT
/*
Load the monsters: the highest monster record number is found (qrybtv
option 63 on the monster file, the record read by its absolute position)
and one more than it is kept as the next free number (5:38FC); then the
three monster caches (worlds 0 to 6, 7 to 13 and 14 to 20) are loaded.
*/
#else
/*
Load the monsters: the highest monster record number is found (qrybtv
option 63 on the monster file, the record read by its absolute position)
and one more than it is kept as the next free number (5:2F5C); then the
three monster caches (worlds 0 to 6, 7 to 13 and 14 to 20) are loaded.
*/
#endif
/* Load the monster caches for every world. */
void EXPORT oltloamon(void) /* load the monsters of every world     */
{
  next_monster_num = 0;
  setbtv(monster_btv);
  if (qrybtv(NULL, 0, 63)) {
#ifdef GCWINNT
    gabbtv(&monster_rec, absbtv(), 0);
#else
    gcrbtv(&monster_rec, 0);
#endif
    next_monster_num = monster_rec.number + 1;
  }
  load_monsters_world_0_6();
  load_monsters_world_7_13();
  load_monsters_world_14_20();
}

#ifdef GCWINNT
/*
The routine that init hands to rtkick: the monsters' turn.  It logs what it
does with log_line_to_file, picks the world to work on (oltworldf, which sets
world_cursor, -1 for none), moves that world's monsters and adds 10 to the
world's entry of the byte table at 5:37A8, runs oltrenter, regains the
players' magic (oltregmag), repairs the ports (oltfixpor) and asks rtkick to
run it again after one second.
*/
#else
/*
The routine that init hands to rtkick: the monsters' turn.  It logs what it
does with log_line_to_file, picks the world to work on (oltworldf, which sets
world_cursor, -1 for none), moves that world's monsters and adds 10 to the
world's entry of the byte table at 5:309E, runs oltrenter, regains the
players' magic (oltregmag), repairs the ports (oltfixpor) and asks rtkick to
run it again after one second.
*/
#endif
/* The routine that init hands to rtkick: the monsters' turn. */
STATIC void monster_kick_routine(void) /* the once-a-second monster routine */
{
  setmbk(msg_file);
#ifndef GCWINNT
  log_line_to_file("Kicking!\n");
#endif
  oltworldf();
#ifndef GCWINNT
  log_line_to_file(spr("World working with: %d\n", world_cursor));
#endif
  if (world_cursor != -1) {
    oltmovmon();
    world_wait[world_cursor] = world_wait[world_cursor] + 10;
  }
  oltrenter();
#ifndef GCWINNT
  log_line_to_file("Regain Magic\n");
#endif
  oltregmag();
  oltfixpor();
#ifndef GCWINNT
  log_line_to_file("Done with RTKICK\n\n");
#endif
  rtkick(1, monster_kick_routine);
}

#ifdef GCWINNT
/*
Move the monsters of the world in play (world_cursor), one turn.  First every
player's "first sight" flag (vda.first_sight) is cleared.  Then each of the 40
monsters of the world is looked at in turn: one that is dead (world -1) is
skipped; one that is held (monster.sleep_count or monster.paralyze_time above
zero) and is a common kind (monster.kind below 61) only counts those down.
Otherwise its monster.invis_time counter runs down, a living monster with
nobody to fight (monster.target = -9999) and no delay (monster.confuse_time)
looks for a player in sight (oltwhocha) and, unless it is an undead who has
been blessed with the holy item, the player is told it has been noticed.  A
target that has moved out of the monster's area is dropped, and the monster is
then moved (oltmoncha chooses a direction for one without a target,
monster.direction otherwise) and every screen is told of it.
*/
#else
/*
Move the monsters of the world in play (world_cursor), one turn.  First every
player's "first sight" flag (vda.first_sight) is cleared.  Then each of the 40
monsters of the world is looked at in turn: one that is dead (world -1) is
skipped; one that is held (monster.sleep_count or monster.paralyze_time above
zero) and is a common kind (monster.kind below 61) only counts those down.
Otherwise its monster.invis_time counter runs down, a living monster with
nobody to fight (monster.target = -9999) and no delay (monster.confuse_time)
looks for a player in sight (oltwhocha) and, unless it is an undead who has
been blessed with the holy item, the player is told it has been noticed.  A
target that has moved out of the monster's area is dropped, and the monster is
then moved (oltmoncha chooses a direction for one without a target,
monster.direction otherwise) and every screen is told of it.
*/
#endif
/* Move the monsters of the world in play (world_cursor), one turn. */
void EXPORT oltmovmon(void) /* one turn of the monsters             */
{
#ifdef GCWINNT
  SHORT i;
  SHORT unum; /* negative user number assigned to the current monster */
  SHORT who; /* movement direction, also used for target lookup on DOS */
#else
  int i;
  int unum; /* negative user number assigned to the current monster */
  int who; /* movement direction, also used for target lookup on DOS */
#endif

  /* forget who has been told of a monster this turn */
  for (i = 0; i < nterms; i++) {
    if (oltingame(i)) {
      VDAOF(i)->first_sight = 0;
    }
  }
#ifndef GCWINNT
  log_line_to_file("Moving Monsters\n");
#endif
  /* the 40 monster slots of the world */
  for (i = 0; i < 40; i++) {
    cur_monster = monster_record_by_world(world_cursor, i);
#ifndef GCWINNT
    log_line_to_file(spr("%d ", i));
#endif
    /* a dead monster has world -1 */
    if (cur_monster->map_world == -1) {
      continue;
    }
    /* a held monster only counts its hold down */
    if ((cur_monster->sleep_count != 0 || cur_monster->paralyze_time != 0) &&
        cur_monster->kind < 61) {
      if (cur_monster->sleep_count != 0) {
        cur_monster->sleep_count--;
      }
      if (cur_monster->paralyze_time != 0) {
        cur_monster->paralyze_time--;
      }
      continue;
    }
    /* its number as a user: -(slot+1), monster.number being the slot */
    unum = -(cur_monster->number + 1);
    if (cur_monster->invis_time != 0) {
      cur_monster->invis_time--;
    }
    /* an idle live monster looks for someone to fight (monster.target
       holds the user it fights, -9999 for nobody) */
    if (cur_monster->hostile == 1 && cur_monster->target == -9999 &&
        cur_monster->confuse_time == 0) {
#ifdef GCWINNT
      cur_monster->target = oltwhocha(cur_monster->map_row, cur_monster->map_col,
                                      cur_monster->map_world);
      if (cur_monster->target >= 0) {
#else
      who = oltwhocha(cur_monster->map_row, cur_monster->map_col,
                      cur_monster->map_world);
      cur_monster->target = who;
      if (who >= 0) {
#endif
        if (!oltundead(cur_monster->kind) ||
            !olthavitm(cur_monster->target, 6)) {
          setmem(text_buf, 100, 0);
          sprintf(text_buf,
                  "\x1b[31mThe \x1b[32m%s \x1b[31mhas noticed you "
                  "are there! Better look out!",
                  monster_name[cur_monster->kind]);
          oltprnmsg(cur_monster->target, text_buf);
        }
      }
    }
    /* give the opponent up when it has left the monster's area */
    if (cur_monster->target != -9999) {
      if (cur_monster->target >= 0) {
        if (!oltinarea(unum, VDAOF(cur_monster->target)->plr.map_row,
                       VDAOF(cur_monster->target)->plr.map_col,
                       VDAOF(cur_monster->target)->plr.map_world)) {
          cur_monster->target = -9999;
        }
      } else {
        if (!oltinarea(cur_monster->target, cur_monster->map_row,
                       cur_monster->map_col, cur_monster->map_world)) {
          cur_monster->target = -9999;
        }
      }
    }
    /* move: a monster with an opponent goes where oltmoncha says, one
       without goes the way of its monster.direction; then tell the
       screens */
    if (cur_monster->target != -9999) {
      who = oltmoncha();
    } else {
      who = cur_monster->direction;
    }
    oltmonupd(cur_monster->number, unum, who);
  }
#ifndef GCWINNT
  log_line_to_file("\n");
#endif
}

#ifdef GCWINNT
/*
A monster has moved on the map: bring every player's screen up to date.  The
monster stood at (oldrow,oldcol) and now stands at (row,col) of the world
given; mon is its number in the detail lists (-(slot+1)).  For each player in
the game the monster is either inside that player's map window (and not
hidden, monster.invis_time) or it is not.  Inside the window the player is
told once about the first sight of a monster (message 195, flagged in the
player's record at vda.first_sight while vda.music_on is set), the monster is
entered in the detail list if it is not already there, its old square is
redrawn and the monster's letter is drawn on its new square.  Outside the
window a monster that was in the detail list is taken out and its old square
is redrawn.
*/
#else
/*
A monster has moved on the map: bring every player's screen up to date.  The
monster stood at (oldrow,oldcol) and now stands at (row,col) of the world
given; mon is its number in the detail lists (-(slot+1)).  For each player in
the game the monster is either inside that player's map window (and not
hidden, monster.invis_time) or it is not.  Inside the window the player is
told once about the first sight of a monster (message 195, flagged in the
player's record at vda.first_sight while vda.music_on is set), the monster is
entered in the detail list if it is not already there, its old square is
redrawn and the monster's letter is drawn on its new square.  Outside the
window a monster that was in the detail list is taken out and its old square
is redrawn.
*/
#endif
/* A monster has moved on the map: bring every player's screen up to date. */
void EXPORT oltupdmon(            /* a monster moved: update the screens  */
#ifdef GCWINNT
                      SHORT oldrow, /*   the map row it left                */
                      SHORT oldcol, /*   the map column it left             */
                      SHORT row,    /*   the map row it moved to            */
                      SHORT col,    /*   the map column it moved to         */
                      SHORT world,  /*   the world number                   */
                      SHORT mon)    /*   its number in the detail lists     */
#else
                      int oldrow, /*   the map row it left                */
                      int oldcol, /*   the map column it left             */
                      int row,    /*   the map row it moved to            */
                      int col,    /*   the map column it moved to         */
                      int world,  /*   the world number                   */
                      int mon)    /*   its number in the detail lists     */
#endif
{
#ifdef GCWINNT
  SHORT i;
  SHORT x;
  SHORT prow; /* map row of the observing player */
  SHORT pcol; /* map column of the observing player */
  SHORT pworld; /* world of the observing player */
  SHORT y;
#else
  int prow; /* map row of the observing player */
  int pcol; /* map column of the observing player */
  int pworld; /* world of the observing player */
  int i;
  int x;
  int y;
#endif

  for (i = 0; i < nterms; i++) {
    if (oltingame(i)) {
      /* where this player stands, player.map_row, player.map_col and
         player.map_world */
      prow = VDAOF(i)->plr.map_row;
      pcol = VDAOF(i)->plr.map_col;
      pworld = VDAOF(i)->plr.map_world;
      if (oltinarea(i, row, col, world) && cur_monster->invis_time == 0) {
        /* the monster is in this player's window */
        if (VDAOF(i)->music_on != 0 && VDAOF(i)->first_sight == 0) {
          VDAOF(i)->first_sight = 1;
          prfmsg(195);
          outprf(i);
          clrprf();
        }
        /* a new sight: enter it in the detail list and draw it;
           one already listed has its old square wiped first */
        if (!oltindet(i, mon)) {
          oltadddet(i, monster_name[cur_monster->kind], mon);
          /* the letter A + its place in the player's list */
          x = row - prow + 11;
          y = col - pcol + 38;
          oltprnchh(i, row, col, world, x, y, oltdetpos(i, mon) + 'A');
        } else {
          x = oldrow - prow + 11;
          y = oldcol - pcol + 38;
          oltprnmpp(i, pworld, oldrow, oldcol, x, y);
          x = row - prow + 11;
          y = col - pcol + 38;
          oltprnchh(i, row, col, world, x, y, oltdetpos(i, mon) + 'A');
        }
      } else if (oltindet(i, mon)) {
        /* it has left this player's window */
        oltdeldet(i, mon);
        x = oldrow - prow + 11;
        y = oldcol - pcol + 38;
        oltprnmpp(i, pworld, oldrow, oldcol, x, y);
      }
    }
  }
}

#ifdef GCWINNT
/*
The character of the map at a place.  The row is wrapped round the map's 48
rows and the column round its 158 columns, then the map routine of the
world's group is asked: worlds 0 to 6, 7 to 13 and 14 to 20 each have
their own map; any other world gives a dollar sign.
*/
#else
/*
The character of the map at a place.  The row is wrapped round the map's 48
rows and the column round its 158 columns, then the map routine of the
world's group is asked: worlds 0 to 6, 7 to 13 and 14 to 20 each have
their own map; any other world gives a dollar sign.
*/
#endif
/* The character of the map at a place. */
char map_char_wrapped(           /* the map character at a place         */
#ifdef GCWINNT
                      SHORT row,   /*   the map row                        */
                      SHORT col,   /*   the map column                     */
                      SHORT world) /*   the world number                   */
#else
                      int row,   /*   the map row                        */
                      int col,   /*   the map column                     */
                      int world) /*   the world number                   */
#endif
{
  /* wrap the place round the map */
  if (row < 0) {
    row += 48;
  }
  if (row > 47) {
    row -= 48;
  }
  if (col < 0) {
    col += 158;
  }
  if (col > 157) {
    col -= 158;
  }
  if (world >= 0 && world <= 6) {
    return (map_char_world_0_6(row, col, world));
  }
  if (world >= 7 && world <= 13) {
    return (map_char_world_7_13(row, col, world));
  }
  if (world >= 14 && world <= 20) {
    return (map_char_world_14_20(row, col, world));
  }
  return ('$');
}

#ifdef GCWINNT
/*
Which way a monster steps to reach the one it fights.  Returns a direction 0
to 7 (0 up, 1, 2, 3 the other three straight ways, 4 to 7 the corners between
them, as the angle routine at 2:957A numbers them).  The monster's target
(monster.target) is dropped when it is an undead monster and the target
carries the item 6, when the target's player.dead is 1 or when its
player.invis_time is not zero; a monster with no target just keeps the
direction it has (monster.direction).  The target is a player (a user number)
or another monster (a negative number); if the player has left the game or
changed world the target is dropped and a random direction is returned.
Otherwise the row and column distances are wrapped round the 48 by 158 map,
made a unit vector, and the angle of that vector chooses the direction.  When
the monster is not already next to the target (distance 1.5 or more) the
direction is kept only if oltchkdir allows the step, else the neighbouring
directions are tried in turn.
*/
/* Which way a monster steps to reach the one it fights. */
SHORT EXPORT oltmoncha(void) /* direction a monster steps to a target*/
#else
/*
Which way a monster steps to reach the one it fights.  Returns a direction 0
to 7 (0 up, 1, 2, 3 the other three straight ways, 4 to 7 the corners between
them, as the angle routine at 2:9C3A numbers them).  The monster's target
(monster.target) is dropped when it is an undead monster and the target
carries the item 6, when the target's player.dead is 1 or when its
player.invis_time is not zero; a monster with no target just keeps the
direction it has (monster.direction).  The target is a player (a user number)
or another monster (a negative number); if the player has left the game or
changed world the target is dropped and a random direction is returned.
Otherwise the row and column distances are wrapped round the 48 by 158 map,
made a unit vector, and the angle of that vector chooses the direction.  When
the monster is not already next to the target (distance 1.5 or more) the
direction is kept only if oltchkdir allows the step, else the neighbouring
directions are tried in turn.
*/
/* Which way a monster steps to reach the one it fights. */
int EXPORT oltmoncha(void) /* direction a monster steps to a target*/
#endif
{
  double dx;  /* row distance to the target           */
  double dy;  /* column distance to the target        */
  double len; /* the distance                         */
  float fx;   /* the row distance as a unit vector    */
  float fy;   /* the column distance as a unit vector */
#ifdef GCWINNT
  SHORT trow;   /* the target's row                     */
  SHORT tcol;   /* the target's column                  */
  SHORT tworld; /* the target's world                   */
  SHORT slot;   /* this monster's slot number           */
  SHORT who;    /* the target                           */
  SHORT dir;    /* the direction                        */
  SHORT a;      /* the angle, in degrees                */
#else
  int trow;   /* the target's row                     */
  int tcol;   /* the target's column                  */
  int tworld; /* the target's world                   */
  int who;    /* the target                           */
  int dir;    /* the direction                        */
  int slot;   /* this monster's slot number           */
  int a;      /* the angle, in degrees                */
#endif

  who = cur_monster->target;
  slot = cur_monster->number;
  /* drop a target that cannot be fought; nobody left to go to: keep
     the direction it has */
  if (cur_monster->target >= 0) {
#ifdef GCWINNT
    if (oltundead(cur_monster->kind) && olthavitm(cur_monster->target, 6)) {
      cur_monster->target = -9999;
    } else if (VDAOF(cur_monster->target)->plr.dead == 1) {
      cur_monster->target = -9999;
    } else if (VDAOF(cur_monster->target)->plr.invis_time != 0) {
#else
    if ((oltundead(cur_monster->kind) && olthavitm(cur_monster->target, 6)) ||
        VDAOF(cur_monster->target)->plr.dead == 1 ||
        VDAOF(cur_monster->target)->plr.invis_time != 0) {
#endif
      cur_monster->target = -9999;
    }
    if (cur_monster->target == -9999) {
      return (cur_monster->direction);
    }
  }
  /* where the target is: a player's place or another monster's */
  if (who >= 0) {
    trow = VDAOF(who)->plr.map_row;
    tcol = VDAOF(who)->plr.map_col;
    tworld = VDAOF(who)->plr.map_world;
  } else {
    cur_monster = monster_record_by_slot(-(who + 1));
    trow = cur_monster->map_row;
    tcol = cur_monster->map_col;
    tworld = cur_monster->map_world;
    cur_monster = monster_record_by_slot(slot);
  }
  /* a player who has gone or is in another world is forgotten */
  if (who >= 0 && (!oltingame(who) || cur_monster->map_world != tworld)) {
    cur_monster->target = -9999;
#ifdef GCWINNT
    return (random(8));
#else
    return ((int)((long)rand() * 8 / 32768L));
#endif
  }
  /* the distances, wrapped round the map */
  dx = trow - cur_monster->map_row;
  dy = tcol - cur_monster->map_col;
  if (dx < -4.0) {
    dx += 48;
  }
  if (dx > 4) {
    dx -= 48;
  }
  if (dy < -9.0) {
    dy += 158;
  }
  if (dy > 9) {
    dy -= 158;
  }
  len = sqrt(dx * dx + dy * dy);
  if (len == 0) {
    fx = 0;
  } else {
    fx = dx / len;
  }
  if (len == 0) {
    fy = 0;
  } else {
    fy = dy / len;
  }
  /* the angle of the unit vector chooses one of the eight directions */
#ifdef GCWINNT
  a = vector_to_angle(fx, fy, (SHORT)(4 + dx), (SHORT)(9 + dy), 0);
#else
  a = vector_to_angle(fx, fy, (int)(4 + dx), (int)(9 + dy), 0);
#endif
  if (a == 0) {
    dir = 0;
  } else if (a == 90) {
    dir = 1;
  } else if (a == 180) {
    dir = 2;
  } else if (a == 270) {
    dir = 3;
  } else if (a > 0 && a < 90) {
    dir = 4;
  } else if (a > 90 && a < 180) {
    dir = 5;
  } else if (a > 180 && a < 270) {
    dir = 6;
  } else if (a > 270 && a < 360) {
    dir = 7;
  }
  /* next to the target: the direction stands */
  if (len < 1.5) {
    return (dir);
  }
  /* otherwise it must be a step the monster can make */
  if (oltchkdir(-(cur_monster->number + 1), dir) == 1) {
    return (dir);
  }
  if (dir > -1 && dir < 4) {
    dir += 4;
  } else if (dir == 7) {
    dir = 0;
  } else {
    dir -= 3;
  }
  if (oltchkdir(-(cur_monster->number + 1), dir) == 1) {
    return (dir);
  }
  if (dir == 0) {
    dir = 3;
  } else if (dir == 4) {
    dir = 7;
  } else {
    dir--;
  }
  return (dir);
}

#ifdef GCWINNT
/*
Who a monster fights at a place: the first player in the game whose map window
holds the place (row, column, world).  A player is not eligible when his
player.dead is 1, or when his player.invis_time is not zero, unless the
monster is of kind 0x2d.  The first pass takes only a player the monster may
attack (oltnotcha says yes for this monster), the second any eligible player.
If there is no player, the other monsters of the world are looked at (not the
monster itself): the first one that is alive (monster.map_world is not -1),
has monster.hostile zero, is not hidden (monster.invis_time zero) and stands
in the area of the place is the answer.  The result is the user number of the
player, -(slot+1) of the monster, or -9999 for nobody.  The current monster
record is put back before returning.
*/
/* Who a monster fights at a place: the first player in the game whose map
 * window holds the place (row, column, world). */
SHORT oltwhocha(           
                     SHORT row,   
                     SHORT col,   
                     SHORT world)
#else
/*
Who a monster fights at a place: the first player in the game whose map window
holds the place (row, column, world).  A player is not eligible when his
player.dead is 1, or when his player.invis_time is not zero, unless the
monster is of kind 0x2d.  The first pass takes only a player the monster may
attack (oltnotcha says yes for this monster), the second any eligible player.
If there is no player, the other monsters of the world are looked at (not the
monster itself): the first one that is alive (monster.map_world is not -1),
has monster.hostile zero, is not hidden (monster.invis_time zero) and stands
in the area of the place is the answer.  The result is the user number of the
player, -(slot+1) of the monster, or -9999 for nobody.  The current monster
record is put back before returning.
*/
/* Who a monster fights at a place: the first player in the game whose map
 * window holds the place (row, column, world). */
int EXPORT oltwhocha(           /* who a monster fights at a place      */
                     int row,   /*   the map row                        */
                     int col,   /*   the map column                     */
                     int world) /*   the world number                   */
#endif
{
#ifdef GCWINNT
  SHORT i;
  SHORT slot;   /* the monster's own slot number */
  SHORT saved; 
#else
  int i;
  int slot;  /* the monster's own slot number        */
  int saved; /* the slot number of the one found     */
#endif

#ifdef GCWINNT
  
  /* Keep the terminal-count import slot ahead of the monster global in
     BC5 register allocation. These references are never evaluated. */
  /* (sic) Keep the compiler\'s local/register allocation. */
  if (0) {
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
    (void)&nterms;
  }
#else
  /* first pass: a player this monster may attack */
#endif
  for (i = 0; i < nterms; i++) {
    if (oltingame(i) && oltinarea(i, row, col, world) &&
        VDAOF(i)->plr.dead != 1 &&
        (VDAOF(i)->plr.invis_time == 0 || cur_monster->kind == 0x2d) &&
        oltnotcha(i, cur_monster->number)) {
      return (i);
    }
  }
#ifdef GCWINNT
  
#else
  /* second pass: any player who is eligible */
#endif
  for (i = 0; i < nterms; i++) {
    if (oltingame(i) && oltinarea(i, row, col, world) &&
        VDAOF(i)->plr.dead != 1 &&
        (VDAOF(i)->plr.invis_time == 0 || cur_monster->kind == 0x2d)) {
      return (i);
    }
  }
#ifdef GCWINNT
  
#else
  /* no player: the other monsters of the world */
#endif
  slot = cur_monster->number;
  for (i = 0; i < 40; i++) {
    if (i != slot) {
      cur_monster = monster_record_by_world(world, i);
      if (cur_monster->map_world != -1 && cur_monster->hostile == 0 &&
          oltinarea(-(cur_monster->number + 1), row, col, world) &&
          cur_monster->invis_time == 0) {
        saved = cur_monster->number;
        cur_monster = monster_record_by_slot(slot);
        return (-(saved + 1));
      }
    }
  }
  cur_monster = monster_record_by_slot(slot);
  return (-9999);
}

#ifdef GCWINNT
/*
Whether a map character fits a kind of domain (2 to 6).  The two characters
0xF7 and 0xEF decide: kind 2 takes only 0xF7, kind 3 only 0xEF, kind 4
neither of them, kind 5 anything but 0xEF and kind 6 anything but 0xF7; any
other kind takes every character.  The result is 1 when the character fits,
else 0.
*/
/* Whether a map character fits a kind of domain (2 to 6). */
SHORT EXPORT oltchkdom(         /* is the character allowed in a domain */
                     SHORT dom, /*   the kind of place, 2 to 6          */
#else
/*
Whether a map character fits a kind of domain (2 to 6).  The two characters
0xF7 and 0xEF decide: kind 2 takes only 0xF7, kind 3 only 0xEF, kind 4
neither of them, kind 5 anything but 0xEF and kind 6 anything but 0xF7; any
other kind takes every character.  The result is 1 when the character fits,
else 0.
*/
/* Whether a map character fits a kind of domain (2 to 6). */
int EXPORT oltchkdom(         /* is the character allowed in a domain */
                     int dom, /*   the kind of place, 2 to 6          */
#endif
                     char ch) /*   the map character                  */
{
  switch (dom) {
    case 2:
      if (ch == 247) {
        return (1);
      }
      return (0);
    case 3:
      if (ch == 239) {
        return (1);
      }
      return (0);
    case 4:
      if (ch != 0xF7 && ch != 0xEF) {
        return (1);
      }
      return (0);
    case 5:
      if (ch != 239) {
        return (1);
      }
      return (0);
    case 6:
      if (ch != 247) {
        return (1);
      }
      return (0);
  }
  return (1);
}

#ifdef GCWINNT
/*
Whether a map character is part of a wall: the box-drawing characters of
the PC character set (single and double lines, corners and tees).  The
result is 1 for a wall, else 0.
*/
/* Whether a map character is part of a wall. */
SHORT iswall(         
                  char ch)
#else
/*
Whether a map character is part of a wall: the box-drawing characters of
the PC character set (single and double lines, corners and tees).  The
result is 1 for a wall, else 0.
*/
/* Whether a map character is part of a wall. */
int EXPORT iswall(         /* is the map character a wall          */
                  char ch) /*   the map character                  */
#endif
{
  if (ch > 0xB8 && ch < 0xBD) {
    return (1);
  }
  if (ch > 0xC7 && ch < 0xCF) {
    return (1);
  }
#ifdef GCWINNT
  if (ch == 0xC4 || ch == 0xB3) return 1;
  if (ch == 219) return 1;
  if (ch == 0xC0 || ch == 0xDA ||
#else
  if (ch == 0xC4 || ch == 0xB3 || ch == 0xDB || ch == 0xC0 || ch == 0xDA ||
#endif
      ch == 0xBF || ch == 0xD9 || ch == 0xC3 || ch == 0xC1) {
    return (1);
  }
  return (0);
}

#ifdef GCWINNT
/*
One turn of a monster.  The values the monster record holds are the ones this
routine reads: monster.confuse_time counts down a state during which the
monster fights nobody (monster.target = -9999) and picks a new random
direction (monster.direction), monster.sleep_count holds the monster still
when it is not zero, monster.target is who it fights (a user number, a
negative monster number, or -9999 for nobody).  A monster that fights someone
either casts a spell (a kind that has one in the spell table, found by
oltmonspl) or attacks (oltkill); when that ends the fight and the monster is
of kind 0x31, the guards, the guards take their prisoner to a jail cell: the
player is moved there (or a monster is put there), the cell is marked occupied
and the player's horse is killed.  A monster that fights nobody takes one step
in the direction dir, wrapping round the 48 by 158 map, if oltchkdir allows
it, else it chooses another direction at random.
*/
#else
/*
One turn of a monster.  The values the monster record holds are the ones this
routine reads: monster.confuse_time counts down a state during which the
monster fights nobody (monster.target = -9999) and picks a new random
direction (monster.direction), monster.sleep_count holds the monster still
when it is not zero, monster.target is who it fights (a user number, a
negative monster number, or -9999 for nobody).  A monster that fights someone
either casts a spell (a kind that has one in the spell table, found by
oltmonspl) or attacks (oltkill); when that ends the fight and the monster is
of kind 0x31, the guards, the guards take their prisoner to a jail cell: the
player is moved there (or a monster is put there), the cell is marked occupied
and the player's horse is killed.  A monster that fights nobody takes one step
in the direction dir, wrapping round the 48 by 158 map, if oltchkdir allows
it, else it chooses another direction at random.
*/
#endif
/* One turn of a monster. */
void EXPORT oltmonupd(          /* one turn of a monster                */
#ifdef GCWINNT
                      SHORT slot, /*   the monster's slot number          */
                      SHORT unum, /*   the user number of the player      */
                      SHORT dir)  /*   the direction to step, 0 to 7      */
#else
                      int slot, /*   the monster's slot number          */
                      int unum, /*   the user number of the player      */
                      int dir)  /*   the direction to step, 0 to 7      */
#endif
{
#ifdef GCWINNT
  SHORT i;
  SHORT cell; /* jail cell selected for a guard arrest */
  SHORT row; /* map row being examined */
  SHORT col; /* map column being examined */
  SHORT saved;
#else
  int row; /* map row being examined */
  int col; /* map column being examined */
  int i;
  int cell; /* jail cell selected for a guard arrest */
  int saved;
#endif

  /* a running state: fight nobody and look in a new direction */
  if (cur_monster->confuse_time > 0) {
    cur_monster->target = -9999;
#ifdef GCWINNT
    cur_monster->direction = random(8);
#else
    cur_monster->direction = (int)((long)rand() * 8 / 32768L);
#endif
    cur_monster->confuse_time--;
  }
  /* a monster that is held (monster.sleep_count not zero) does nothing */
  if (cur_monster->sleep_count == 0) {
    if (cur_monster->target != -9999) {
      /* the monster fights: cast its spell or attack */
      i = oltmonspl(cur_monster->kind);
      if (i > 0) {
        spell[i].routine(-(cur_monster->number + 1));
        i = 1;
      } else {
        i = oltkill(unum, cur_monster->map_row, cur_monster->map_col,
                    cur_monster->map_world, dir, 0);
      }
      if (i == 1) {
        /* the fight is over: look at the monster again */
        cur_monster = monster_record_by_slot(slot);
        if (cur_monster->kind != 49) {
          return;
        }
        /* the guards: find a free jail cell in the world */
        cell = oltgetjail(cur_monster->map_world);
        if (cell == -1) {
          return;
        }
        /* read the jail record of the world */
        setbtv(jail_btv);
#ifdef GCWINNT
        getbtv(&jail_rec, &cur_monster->map_world, 0, 5);
#else
        geqbtv(&jail_rec, &cur_monster->map_world, 0);
#endif
        /* draw the cell's door (0xC5) */
        oltsetpic(jail_rec.cells[cell].door_row, jail_rec.cells[cell].door_col,
                  cur_monster->map_world, 197);
        if (cur_monster->target >= 0) {
          /* a player is taken to the cell */
          oltdedall(cur_monster->target,
                    VDAOF(cur_monster->target)->plr.map_row,
                    VDAOF(cur_monster->target)->plr.map_col,
                    VDAOF(cur_monster->target)->plr.map_world);
          VDAOF(cur_monster->target)->plr.map_row =
              jail_rec.cells[cell].cell_row;
          VDAOF(cur_monster->target)->plr.map_col =
              jail_rec.cells[cell].cell_col;
        } else {
          /* a monster is put in the cell */
          cur_monster = monster_record_by_slot(cur_monster->target);
          cur_monster->map_row = jail_rec.cells[cell].cell_row;
          cur_monster->map_col = jail_rec.cells[cell].cell_col;
          cur_monster = monster_record_by_slot(slot);
        }
        /* a player was taken: mark the cell occupied (0) and clear
           the player's screen lines */
        if (cur_monster->target >= 0) {
          oltsetjail(jail_rec.cells[cell].door_row,
                     jail_rec.cells[cell].door_col, cur_monster->map_world, 0);
          oltwhyast(cur_monster->target);
#ifdef GCWINNT
          setmem(VDAOF(cur_monster->target)->onHoldText, 150, 0);
#else
          setmem(VDAOF(cur_monster->target)->typed_ahead, 150, 0);
#endif
          if (VDAOF(cur_monster->target)->plr.on_horse == 1) {
            /* the player rode a horse: it is killed */
            oltprnmsg(cur_monster->target,
                      "The Guards have just killed your horse!");
            VDAOF(cur_monster->target)->plr.on_horse = 0;
            VDAOF(cur_monster->target)->plr.galloping = 0;
            saved = cur_monster->target;
            cur_monster->target = -9999;
            cur_monster = monster_record_by_slot(VDAOF(saved)->plr.horse_slot);
            cur_monster->dead = 1;
          }
        }
        /* the guards fight nobody now */
        cur_monster->target = -9999;
        return;
      }
    }
    /* the monster fights nobody (or the fight went on) */
    if (oltchkdir(unum, dir) == 1) {
      /* a step in the direction dir */
      row = cur_monster->map_row;
      col = cur_monster->map_col;
      if (dir == 0) {
        row--;
      }
      if (dir == 1) {
        col++;
      }
      if (dir == 2) {
        row++;
      }
      if (dir == 3) {
        col--;
      }
      if (dir == 4) {
        row--;
        col++;
      }
      if (dir == 5) {
        row++;
        col++;
      }
      if (dir == 6) {
        row++;
        col--;
      }
      if (dir == 7) {
        row--;
        col--;
      }
      /* wrap round the map */
      if (row < 0) {
        row += 48;
      }
      if (row > 47) {
        row -= 48;
      }
      if (col < 0) {
        col += 158;
      }
      if (col > 157) {
        col -= 158;
      }
      /* tell the players near the old and the new square */
      oltupdmon(cur_monster->map_row, cur_monster->map_col, row, col,
                cur_monster->map_world, unum);
      cur_monster->map_row = row;
      cur_monster->map_col = col;
    } else {
      /* blocked: choose another direction */
#ifdef GCWINNT
      cur_monster->direction = abs(random(8));
#else
      cur_monster->direction = abs((int)((long)rand() * 8 / 32768L));
#endif
    }
  }
}

#ifdef GCWINNT
/*
The player has pressed Enter on a port.  oltisport finds the port at the
player's square (-1 when there is none).  On a horse the player is told to get
off; else the player is moved to the port's destination (row, column and
world, holeent.dest_row, holeent.dest_col, holeent.dest_world of the port),
the other players are told, the player's detail lines are deleted and the new
map is shown.  Debug lines are sent through log_line_to_file.
*/
#else
/*
The player has pressed Enter on a port.  oltisport finds the port at the
player's square (-1 when there is none).  On a horse the player is told to get
off; else the player is moved to the port's destination (row, column and
world, holeent.dest_row, holeent.dest_col, holeent.dest_world of the port),
the other players are told, the player's detail lines are deleted and the new
map is shown.  Debug lines are sent through log_line_to_file.
*/
#endif
/* The player has pressed Enter on a port. oltisport finds the port at the
 * player's square (-1 when there is none). */
void EXPORT oltenter(void) /* the player enters a port             */
{
#ifdef GCWINNT
  SHORT row; /* map row being examined */
  SHORT col; /* map column being examined */
  SHORT world; /* world number for the current operation */
  SHORT port; /* port selected at the player's location */
  SHORT i;
#else
  int row; /* map row being examined */
  int col; /* map column being examined */
  int world; /* world number for the current operation */
  int port; /* port selected at the player's location */
  int i;
#endif

  /* where the player stands */
  row = VDA->plr.map_row;
  col = VDA->plr.map_col;
  world = VDA->plr.map_world;
#ifndef GCWINNT
  log_line_to_file(spr("Showing map at Enter to %s", usaptr->userid));
#endif
  port = oltisport(row, col, world);
#ifndef GCWINNT
  log_line_to_file(spr("Port is %d\n", port));
#endif
  if (port != -1) {
    if (VDA->plr.on_horse == 1) {
      oltprnmsg(usrnum, "You must get off your horse to do that!");
      return;
    }
    /* move to the port's other end */
    oltgetpor(world);
    VDA->plr.crime = 0;
    VDA->plr.map_row = world_ports[port].dest_row;
    VDA->plr.map_col = world_ports[port].dest_col;
    VDA->plr.map_world = world_ports[port].dest_world;
    /* tell the players who saw the old place and the new one */
#ifndef GCWINNT
    log_line_to_file("Updating others\n");
#endif
    oltupdoth(row, col, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world);
    /* forget the detail lines of the old place */
#ifndef GCWINNT
    log_line_to_file("Deleting details\n");
#endif
    for (i = 0; i < 20; i++) {
      if (VDA->detail_num[i] != 1000) {
        oltdeldet(usrnum, VDA->detail_num[i]);
      }
    }
    /* show the new map */
#ifndef GCWINNT
    log_line_to_file("Displaying on entering");
#endif
    oltdismap();
#ifdef GCWINNT
    prfmsg(GAME);
#else
    log_line_to_file("Done with entering\n");
#endif
  } else {
    /* no port here */
    setmem(text_buf, 100, 0);
    strcpy(text_buf, "\x1b[31mThere is nothing to enter here!");
    oltprnmsg(usrnum, text_buf);
#ifdef GCWINNT
    prfmsg(GAME);
#endif
  }
#ifndef GCWINNT
  prfmsg(GAME);
#endif
}

#ifdef GCWINNT
/*
The monster record of a world and number: the world decides which of the
three monster caches (OLTMON1, 2 and 3, worlds 0-6, 7-13 and 14-20) holds
it; a world outside them gives the spare record monster_rec.
*/
#else
/*
The monster record of a world and number: the world decides which of the
three monster caches (OLTMON1, 2 and 3, worlds 0-6, 7-13 and 14-20) holds
it; a world outside them gives the spare record monster_rec.
*/
#endif
/* The monster record of a world and number. */
struct monster*
monster_record_by_world(           /* the monster record of a world/number */
#ifdef GCWINNT
                        SHORT world, /*   the world, 0 to 20                 */
                        SHORT index) /*   the monster's number in the world  */
#else
                        int world, /*   the world, 0 to 20                 */
                        int index) /*   the monster's number in the world  */
#endif
{
  if (world >= 0 && world <= 6) {
    return (monster_record_world_0_6(world, index));
  }
  if (world >= 7 && world <= 13) {
    return (monster_record_world_7_13(world, index));
  }
  if (world >= 14 && world <= 20) {
    return (monster_record_world_14_20(world, index));
  }
  return (&monster_rec);
}

#ifdef GCWINNT
/*
The monster record of a monster slot.  The slot table holds for each slot
the world and the number in that world (two bytes).
*/
#else
/*
The monster record of a monster slot.  The slot table holds for each slot
the world and the number in that world (two bytes).
*/
#endif
/* The monster record of a monster slot. */
struct monster* monster_record_by_slot(/* the monster record of a slot */
#ifdef GCWINNT
                                       SHORT slot) /*   the slot number */
#else
                                       int slot) /*   the slot number */
#endif
{
#ifdef GCWINNT
  return (monster_record_by_world(monster_slot[slot].world,
                                  monster_slot[slot].index));
#else
  return (monster_record_by_world(monster_slot[slot][SLOT_WORLD],
                                  monster_slot[slot][SLOT_INDEX]));
#endif
}

#ifdef GCWINNT
/*
Is there a monster on a square?  The row and column are wrapped round the
map (48 by 158), then the cache of the world's group is asked.
*/
SHORT EXPORT oltchekonm(           /* 1 when a monster stands on a square  */
                      SHORT row,   /*   the row                            */
                      SHORT col,   /*   the column                         */
                      SHORT world) /*   the world, 0 to 20                 */
#else
/*
Is there a monster on a square?  The row and column are wrapped round the
map (48 by 158), then the cache of the world's group is asked.
*/
int EXPORT oltchekonm(           /* 1 when a monster stands on a square  */
                      int row,   /*   the row                            */
                      int col,   /*   the column                         */
                      int world) /*   the world, 0 to 20                 */
#endif
{
  if (row < 0) {
    row += 48;
  }
  if (row > 47) {
    row -= 48;
  }
  if (col < 0) {
    col += 158;
  }
  if (col > 157) {
    col -= 158;
  }
  if (world >= 0 && world <= 6) {
    return (monster_here_world_0_6(row, col, world));
  }
  if (world >= 7 && world <= 13) {
    return (monster_here_world_7_13(row, col, world));
  }
  if (world >= 14 && world <= 20) {
    return (monster_here_world_14_20(row, col, world));
  }
  return (0);
}

#ifdef GCWINNT
/*
The number of the monster on a square, as -(record number + 1), as
oltchekonm wraps the row and column round the map first.
*/
SHORT EXPORT oltmonnum(           /* the user number of a monster there   */
                     SHORT row,   /*   the row                            */
                     SHORT col,   /*   the column                         */
                     SHORT world) /*   the world, 0 to 20                 */
#else
/*
The number of the monster on a square, as -(record number + 1), as
oltchekonm wraps the row and column round the map first.
*/
int EXPORT oltmonnum(           /* the user number of a monster there   */
                     int row,   /*   the row                            */
                     int col,   /*   the column                         */
                     int world) /*   the world, 0 to 20                 */
#endif
{
  if (row < 0) {
    row += 48;
  }
  if (row > 47) {
    row -= 48;
  }
  if (col < 0) {
    col += 158;
  }
  if (col > 157) {
    col -= 158;
  }
  if (world >= 0 && world <= 6) {
    return (monster_unum_world_0_6(row, col, world));
  }
  if (world >= 7 && world <= 13) {
    return (monster_unum_world_7_13(row, col, world));
  }
  if (world >= 14 && world <= 20) {
    return (monster_unum_world_14_20(row, col, world));
  }
  return (0);
}

#ifdef GCWINNT
/*
The player opens or closes a door.  The eight squares round the player are
searched in the order of the directions 0 to 7 (up, right, down, left and
the four corners) for a closed door, which is a horizontal line (0xC4) or a
vertical line (0xB3) in the map; it is turned into an open one ('\' or
'/').  When there is none the open doors (those '/' and '\') are searched
for in the same way and the first one found is closed again.
*/
/* The player opens or closes a door. */
void oltopens(void)
#else
/*
The player opens or closes a door.  The eight squares round the player are
searched in the order of the directions 0 to 7 (up, right, down, left and
the four corners) for a closed door, which is a horizontal line (0xC4) or a
vertical line (0xB3) in the map; it is turned into an open one ('\' or
'/').  When there is none the open doors (those '/' and '\') are searched
for in the same way and the first one found is closed again.
*/
/* The player opens or closes a door. */
void EXPORT oltopens(void) /* open or close a door next to you     */
#endif
{
#ifdef GCWINNT
  SHORT d;
  SHORT row; /* map row being examined */
  SHORT col; /* map column being examined */
#else
  int d;
  int row; /* map row being examined */
  int col; /* map column being examined */
#endif
  unsigned char c;

#ifdef GCWINNT
  
#else
  /* look at the eight squares round the player for a closed door */
#endif
  for (d = 0; d != 8; d++) {
    row = VDA->plr.map_row;
    col = VDA->plr.map_col;
#ifdef GCWINNT
    
#else
    /* the square in direction d */
#endif
    if (d == 0) {
      row--;
    }
    if (d == 1) {
      col++;
    }
    if (d == 2) {
      row++;
    }
    if (d == 3) {
      col--;
    }
#ifdef GCWINNT
    
#else
    /* directions 4 to 7 are the corners */
#endif
    if (d == 4) {
      row--;
      col++;
    }
    if (d == 5) {
      row++;
      col++;
    }
    if (d == 6) {
      row++;
      col--;
    }
    if (d == 7) {
      row--;
      col--;
    }
#ifdef GCWINNT
    
#else
    /* inside the map: what is drawn there? */
#endif
    if (row >= 0 && row <= 47 && col >= 0 && col <= 157) {
      c = map_char_wrapped(row, col, VDA->plr.map_world);
      if (c == 0xC4 || c == 0xB3) {
        break;
      }
    }
  }
  if (d != 8) {
#ifdef GCWINNT
    
#else
    /* a closed door was found: open it (a horizontal one becomes
       '\\', a vertical one '/') */
#endif
    if (c == 196) {
      oltsetpic(row, col, VDA->plr.map_world, '\\');
    } else {
      oltsetpic(row, col, VDA->plr.map_world, '/');
    }
    oltprnmsg(usrnum, "\x1b[35mYou just opened a door.");
#ifdef GCWINNT
    oltprnmap(VDA->plr.map_world);
    prfmsg(GAME);
    return;
#endif
  } else {
#ifdef GCWINNT
    
#else
    /* no closed door: look for an open one */
#endif
    for (d = 0; d != 8; d++) {
      row = VDA->plr.map_row;
      col = VDA->plr.map_col;
      if (d == 0) {
        row--;
      }
      if (d == 1) {
        col++;
      }
      if (d == 2) {
        row++;
      }
      if (d == 3) {
        col--;
      }
#ifdef GCWINNT
      
#else
      /* directions 4 to 7 are the corners */
#endif
      if (d == 4) {
        row--;
        col++;
      }
      if (d == 5) {
        row++;
        col++;
      }
      if (d == 6) {
        row++;
        col--;
      }
      if (d == 7) {
        row--;
        col--;
      }
      if (row >= 0 && row <= 47 && col >= 0 && col <= 157) {
        c = map_char_wrapped(row, col, VDA->plr.map_world);
        if (c == '/' || c == '\\') {
          break;
        }
      }
    }
#ifdef GCWINNT
    
#else
    /* none of the eight: say so and stop */
#endif
    if (d == 8) {
      setmem(text_buf, 100, 0);
      strcpy(text_buf, "\x1b[31mThere is nothing to open or close here!");
      oltprnmsg(usrnum, text_buf);
      return;
    }
#ifdef GCWINNT
    
#else
    /* draw the closed door (a '/' door is vertical) */
#endif
    if (c == '/') {
      oltsetpic(row, col, VDA->plr.map_world, 179);
    } else {
      oltsetpic(row, col, VDA->plr.map_world, 196);
    }
    oltprnmsg(usrnum, "\x1b[35mYou just closed a door.");
  }
#ifdef GCWINNT
  
#else
  /* show the map with the change */
#endif
  oltprnmap(VDA->plr.map_world);
  prfmsg(GAME);
}

#ifdef GCWINNT
/*
Put a character on the map and show the change.  The map cache of the
world's group (OLTMAP1, 2 or 3) is changed first, then every player in the
game who is in the area of the square is sent the square: oltprnmpp and
oltprnchh with the square's place on that player's screen (the player's
view is centred on row +11 and column +38).
*/
#else
/*
Put a character on the map and show the change.  The map cache of the
world's group (OLTMAP1, 2 or 3) is changed first, then every player in the
game who is in the area of the square is sent the square: oltprnmpp and
oltprnchh with the square's place on that player's screen (the player's
view is centred on row +11 and column +38).
*/
#endif
/* Put a character on the map and show the change. */
void EXPORT oltsetpic(           /* put a character on the map           */
#ifdef GCWINNT
                      SHORT row,   /*   the row                            */
                      SHORT col,   /*   the column                         */
                      SHORT world, /*   the world, 0 to 20                 */
#else
                      int row,   /*   the row                            */
                      int col,   /*   the column                         */
                      int world, /*   the world, 0 to 20                 */
#endif
                      char ch)   /*   the character                      */
{
#ifdef GCWINNT
  SHORT i;
  SHORT dy; /* row offset within the map window */
  SHORT dx; /* column offset within the map window */
#else
  int i;
  int dy; /* row offset within the map window */
  int dx; /* column offset within the map window */
#endif

  if (world >= 0 && world <= 6) {
    set_map_char_world_0_6(row, col, world, ch);
  }
  if (world >= 7 && world <= 13) {
    set_map_char_world_7_13(row, col, world, ch);
  }
  if (world >= 14 && world <= 20) {
    set_map_char_world_14_20(row, col, world, ch);
  }
  for (i = 0; i < nterms; i++) {
    if (oltingame(i) && oltinarea(i, row, col, world)) {
      dy = row - VDAOF(i)->plr.map_row + 11;
      dx = col - VDAOF(i)->plr.map_col + 38;
      oltprnmpp(i, world, row, col, dy, dx);
      oltprnchh(i, VDAOF(i)->plr.map_row, VDAOF(i)->plr.map_col,
                VDAOF(i)->plr.map_world, dy, dx, ch);
    }
  }
}

#ifdef GCWINNT
/*
The player attacks: a sleeping player (player.sleep_count) is told so,
otherwise the attack menu message ATTACK is shown and remembered in
vda.last_msg.
*/
#else
/*
The player attacks: a sleeping player (player.sleep_count) is told so,
otherwise the attack menu message ATTACK is shown and remembered in
vda.last_msg.
*/
#endif
/* Start an attack by the current player. */
void EXPORT oltattack(void) /* the player starts an attack          */
{
  if (VDA->plr.sleep_count != 0) {
    oltprnmsg(usrnum, "You are asleep!");
  } else {
    prfmsg(VDA->last_msg = ATTACK);
  }
}

#ifdef GCWINNT
/*
A player or monster (unum; a negative number is a monster, -(slot+1)) attacks
the first thing in line in a direction from the place (row, col, world).  spl
is 0 for an ordinary attack with the weapon in hand, or a spell number.
oltwhofit finds the target: nothing in range (-9999) or a wall in the way
(-8888) ends the attack with a message to a player.  A monster attacker that
is not fighting this very target is turned away at once (returns 2).  The
attacker's fight partner (vda.opponent) is cleared and the fight state
(player.crime) set to 2.  The target must be within the weapon's reach (the
weapon's float factor against the distance; a spell reaches 999), then a
chance of 20 plus 0.8 per level above the first is rolled against 1 to 100.  A
miss tells a player, and a monster target is made to fight back
(monster.target).  A hit with a shot weapon spends one piece of its ammunition
(a player without any is told "You need more ...", and the attack ends); the
hit points come from olthitoff, are shown to both sides and taken off the
target.  A dead player goes to oltchaded and a dead monster to oltmonded; a
killing player is told, and a killing monster forgets its target
(monster.target).  The attacking player gets the game screen back.  Returns,
for a player, 1 when the target died and 0 when not; for a monster the
"result": 1 normal, 0 nothing in range, 10 a wall, 2 a miss or a refused
attack.  The attack that cannot continue (no ammunition) jumps to the end by a
goto.
*/
/* Resolve an attack against the target in the attacker's line of sight. */
SHORT oltkill(           
                   SHORT unum,  
                   SHORT row,   
                   SHORT col,   
                   SHORT world, 
                   SHORT dir,   
                   SHORT spl)
#else
/*
A player or monster (unum; a negative number is a monster, -(slot+1)) attacks
the first thing in line in a direction from the place (row, col, world).  spl
is 0 for an ordinary attack with the weapon in hand, or a spell number.
oltwhofit finds the target: nothing in range (-9999) or a wall in the way
(-8888) ends the attack with a message to a player.  A monster attacker that
is not fighting this very target is turned away at once (returns 2).  The
attacker's fight partner (vda.opponent) is cleared and the fight state
(player.crime) set to 2.  The target must be within the weapon's reach (the
weapon's float factor against the distance; a spell reaches 999), then a
chance of 20 plus 0.8 per level above the first is rolled against 1 to 100.  A
miss tells a player, and a monster target is made to fight back
(monster.target).  A hit with a shot weapon spends one piece of its ammunition
(a player without any is told "You need more ...", and the attack ends); the
hit points come from olthitoff, are shown to both sides and taken off the
target.  A dead player goes to oltchaded and a dead monster to oltmonded; a
killing player is told, and a killing monster forgets its target
(monster.target).  The attacking player gets the game screen back.  Returns,
for a player, 1 when the target died and 0 when not; for a monster the
"result": 1 normal, 0 nothing in range, 10 a wall, 2 a miss or a refused
attack.  The attack that cannot continue (no ammunition) jumps to the end by a
goto.
*/
/* Resolve an attack against the target in the attacker's line of sight. */
int EXPORT oltkill(           /* an attack on whatever is in line     */
                   int unum,  /*   the attacker, or -(slot+1)         */
                   int row,   /*   the attacker's map row             */
                   int col,   /*   the attacker's map column          */
                   int world, /*   the attacker's world               */
                   int dir,   /*   direction 0 to 7                   */
                   int spl)   /*   0 for the weapon, else a spell     */
#endif
{
#ifdef GCWINNT
  SHORT result;   /* what the caller is told */
  double dist;  /* distance to the target */
  float range;  /* the weapon's reach */
  SHORT dmg;      /* hit points of damage */
  SHORT killed;   /* 1 when the target died */
  SHORT item;     /* weapon (or -(spell+1)) */
  SHORT ok;       /* 1 when ammunition was found */
  SHORT n;       
  SHORT slot;     /* the place holding the ammunition */
  SHORT chance;   /* chance to hit, percent */
  SHORT target;   /* the target's user number */
#else
  int result;  /* what the caller is told              */
  int target;  /* the target's user number             */
  double dist; /* distance to the target               */
  float range; /* the weapon's reach                   */
  int dmg;     /* hit points of damage                 */
  int killed;  /* 1 when the target died               */
  int item;    /* weapon (or -(spell+1))               */
  int ok;      /* 1 when ammunition was found          */
  int n;       /* inventory place                      */
  int slot;    /* the place holding the ammunition     */
  int chance;  /* chance to hit, percent               */
#endif

  result = 1;
  killed = 0;
#ifdef GCWINNT
  
  do {
#else
  /* find what is in line */
#endif
  target = oltwhofit(unum, row, col, world, dir);
  if (unum >= 0) {
    VDAOF(unum)->opponent = 0;
  }
  if (target == -9999) {
#ifdef GCWINNT
    
#else
    /* nothing in range */
#endif
    result = 0;
    if (unum >= 0) {
      setmem(text_buf, 100, 0);
      strcpy(text_buf, "\x1b[31mThere is nothing there to attack!");
      oltprnmsg(unum, text_buf);
    }
  } else if (target == -8888) {
#ifdef GCWINNT
    
#else
    /* a wall in the way */
#endif
    result = 10;
    if (unum >= 0) {
      setmem(text_buf, 100, 0);
      strcpy(text_buf, "\x1b[31mThere is nothing there to attack!");
      oltprnmsg(unum, text_buf);
    }
  } else {
#ifdef GCWINNT
    
#else
    /* a monster fights only the one it is already fighting */
#endif
    if (unum < 0) {
      cur_monster = monster_record_by_slot(-(unum + 1));
      if (cur_monster->target != target) {
        return (2);
      }
    }
    if (unum >= 0) {
      VDAOF(unum)->opponent = target;
      VDAOF(unum)->plr.crime = 2;
    }
#ifdef GCWINNT
    
#else
    /* the weapon's reach against the distance */
#endif
    dist = user_distance(unum, target);
    if (spl == 0) {
      range = weapon_reach(unum);
    } else {
      range = 999.0;
    }
    if (range < dist) {
      result = 2;
      if (unum >= 0) {
        setmem(text_buf, 100, 0);
        strcpy(text_buf,
               "\x1b[31mYou are too far away to attack with "
               "your current weapon!");
        oltprnmsg(unum, text_buf);
      }
    } else {
#ifdef GCWINNT
      
      if (unum >= 0) {
        chance = (VDAOF(unum)->plr.level - 1) * 0.8 + 20;
      } else {
        cur_monster = monster_record_by_slot(-(unum + 1));
        chance = (cur_monster->level - 1) * 0.8 + 20;
      }
      if (random(100) + 1 > chance) {
        
#else
      /* the chance to hit: 20 plus 0.8 per level above one */
      chance =
          (((unum >= 0) ? VDAOF(unum)->plr.level
                        : (cur_monster = monster_record_by_slot(-(unum + 1)),
                           cur_monster->level)) -
           1) *
              0.8 +
          20;
      if ((int)((long)rand() * 100 / 32768L) + 1 > chance) {
        /* a miss */
#endif
        if (unum < 0) {
          result = 2;
          if (target < 0) {
            cur_monster = monster_record_by_slot(-(target + 1));
            cur_monster->target = unum;
          }
        } else {
          oltprnmsg(unum, "You missed!");
          if (target < 0) {
            cur_monster = monster_record_by_slot(-(target + 1));
            cur_monster->target = unum;
          }
        }
      } else {
#ifdef GCWINNT
        
#else
        /* a hit with the weapon in hand or the spell */
#endif
        if (spl == 0) {
          if (unum >= 0) {
            item = VDAOF(unum)->plr.weapon_num;
          } else {
            cur_monster = monster_record_by_slot(-(unum + 1));
            item = cur_monster->weapon_num;
          }
        } else {
          item = -(spl + 1);
        }
        if (spl != 0) {
          oltprowep(unum, target, dir, item);
        }
#ifdef GCWINNT
        
#else
        /* a shot weapon spends one piece of ammunition */
#endif
        if (item > 0 && oltisproj(item)) {
          ok = 1;
          if (unum >= 0) {
            if (item != 1) {
              if (VDAOF(unum)->plr.ammo_qty[weapon[item].ammo_num] == 0) {
                ok = 0;
              } else {
#ifdef GCWINNT
                VDAOF(unum)->plr.ammo_qty[weapon[item].ammo_num] -= 1L;
#else
                VDAOF(unum)->plr.ammo_qty[weapon[item].ammo_num]--;
#endif
              }
            }
          } else {
            cur_monster = monster_record_by_slot(-(unum + 1));
          }
          if (ok == 1) {
            oltprowep(unum, target, dir, item);
            if (unum > 0 && item != 1 &&
                VDAOF(unum)->plr.ammo_qty[weapon[item].ammo_num] == 0) {
#ifdef GCWINNT
              
#else
              /* the last one: take the ammunition
                 out of the pack */
#endif
              for (n = 0; n < 20; n++) {
                if (VDAOF(unum)->plr.inventory[n] ==
                    weapon[item].ammo_num + 4000) {
                  slot = n;
                  break;
                }
              }
              oltinvdel(unum, slot);
            }
          } else {
            result = 2;
            if (unum >= 0) {
              setmem(text_buf, 100, 0);
              sprintf(text_buf, "\x1b[31mYou need more \x1b[32m%ss!",
                      ammo[weapon[item].ammo_num].name);
              oltprnmsg(unum, text_buf);
            }
#ifdef GCWINNT
            break;

#else
            goto done;
#endif
          }
        }
#ifdef GCWINNT
        
#else
        /* the damage, and the news for both sides */
#endif
        dmg = olthitoff(unum, target, spl);
        oltdishit(target);
        if (unum >= 0) {
          setmem(text_buf, 100, 0);
          if (target >= 0) {
            sprintf(text_buf,
                    "\x1b[36mYou hit \x1b[32m%s \x1b[36mfor "
#ifdef GCWINNT
                    "\x1b[32m%hd \x1b[36mhit points!",
#else
                    "\x1b[32m%d \x1b[36mhit points!",
#endif
                    VDAOF(target)->plr.name, dmg);
          } else {
            cur_monster = monster_record_by_slot(-(target + 1));
            sprintf(text_buf,
                    "\x1b[36mYou hit the \x1b[32m%s "
#ifdef GCWINNT
                    "\x1b[36mfor \x1b[32m%hd \x1b[36mhit "
#else
                    "\x1b[36mfor \x1b[32m%d \x1b[36mhit "
#endif
                    "points!",
                    monster_name[cur_monster->kind], dmg);
          }
          oltprnmsg(unum, text_buf);
        }
        if (target >= 0) {
          setmem(text_buf, 100, 0);
          if (unum >= 0) {
            if (spl == 0) {
              sprintf(text_buf,
                      "\x1b[32m%s \x1b[33mhit you with a "
#ifdef GCWINNT
                      "\x1b[32m%s\x1b[33m for %hd points!",
#else
                      "\x1b[32m%s\x1b[33m for %d points!",
#endif
                      VDAOF(unum)->plr.name,
                      weapon[VDAOF(unum)->plr.weapon_num].name, dmg);
            } else {
              sprintf(text_buf,
                      "\x1b[32m%s \x1b[33mjust cast a "
                      "\x1b[32m%s \x1b[33mspell at you "
#ifdef GCWINNT
                      "for %hd points!",
#else
                      "for %d points!",
#endif
                      VDAOF(unum)->plr.name, spell[spl].name, dmg);
            }
          } else {
            cur_monster = monster_record_by_slot(-(unum + 1));
            if (spl != 0) {
              sprintf(text_buf,
                      "The \x1b[32m%s \x1b[33mjust cast a "
                      "\x1b[32m%s \x1b[33mspell at you "
#ifdef GCWINNT
                      "for %hd points!",
#else
                      "for %d points!",
#endif
                      monster_name[cur_monster->kind], spell[spl].name, dmg);
            } else if (cur_monster->weapon_num != 2) {
              sprintf(text_buf,
                      "\x1b[33mThe \x1b[32m%s \x1b[33mhit "
                      "you with a \x1b[32m%s\x1b[33m for "
#ifdef GCWINNT
                      "%hd points!",
#else
                      "%d points!",
#endif
                      monster_name[cur_monster->kind],
                      weapon[cur_monster->weapon_num].name, dmg);
            } else {
              sprintf(text_buf,
                      "\x1b[33mThe \x1b[32m%s \x1b[33mjust "
#ifdef GCWINNT
                      "bit you for %hd points!",
#else
                      "bit you for %d points!",
#endif
                      monster_name[cur_monster->kind], dmg);
            }
          }
          oltprnmsg(target, text_buf);
        }
        if (target >= 0) {
#ifdef GCWINNT
          
#else
          /* a player is hurt; at zero or less he is dead */
#endif
          VDAOF(target)->plr.hit_points -= dmg;
          prfmsg(UPDHIT, l2as(VDAOF(target)->plr.hit_points));
          outprf(target);
          clrprf();
          if (VDAOF(target)->plr.hit_points <= 0) {
            if (unum >= 0) {
              VDAOF(unum)->opponent = 0;
              setmem(text_buf, 100, 0);
              sprintf(text_buf,
                      "\x1b[33mCongradulations, you just "
                      "killed \x1b[32m%s!",
                      VDAOF(target)->plr.name);
              oltprnmsg(unum, text_buf);
            }
            oltchaded(unum, target);
            killed = 1;
          }
        } else {
#ifdef GCWINNT
          
#else
          /* a monster is hurt; at zero or less it is dead */
#endif
          cur_monster = monster_record_by_slot(-(target + 1));
          cur_monster->hit_points -= dmg;
          if (cur_monster->hit_points <= 0) {
            if (unum >= 0) {
              VDAOF(unum)->opponent = 0;
              setmem(text_buf, 100, 0);
              sprintf(text_buf,
                      "\x1b[33mCongradulations, you "
                      "killed the \x1b[32m%s!",
                      monster_name[cur_monster->kind]);
              oltprnmsg(unum, text_buf);
            }
            oltmonded(unum, target);
            killed = 1;
          }
          cur_monster->target = unum;
          if (killed == 1 && unum < 0) {
            cur_monster = monster_record_by_slot(-(unum + 1));
            cur_monster->target = -9999;
          }
        }
      }
    }
  }
#ifdef GCWINNT

  } while (0);

#else
done:
#endif
  if (unum >= 0) {
#ifdef GCWINNT
    
#else
    /* the attacker gets the game screen back */
#endif
    VDAOF(unum)->last_msg = 0;
    if (VDA->last_msg != GETSTUF) {
      oltclrlin(unum, 17, 18);
      prfmsg(GAME);
    }
    return (killed);
  }
  return (result);
}

#ifdef GCWINNT
/*
Look along a direction (0 up, 1 right, 2 down, 3 left, 4 to 7 the four
diagonals) from the place (row, col, world) for the first thing in line.
The straight directions look up to four or ten squares and the diagonals
four.  A square holding a monster or a player (oltchekon, for the caller
unum) is the answer: the number of the monster (oltchekonm) from oltmonnum,
else the number of the player from oltwhoon.  A wall (iswall of the map
character) before that gives -8888, and nothing at all gives -9999.
*/
/* Identify who is fighting the given character. */
SHORT oltwhofit(           
                     SHORT unum,  
                     SHORT row,   
                     SHORT col,   
                     SHORT world, 
                     SHORT dir)
#else
/*
Look along a direction (0 up, 1 right, 2 down, 3 left, 4 to 7 the four
diagonals) from the place (row, col, world) for the first thing in line.
The straight directions look up to four or ten squares and the diagonals
four.  A square holding a monster or a player (oltchekon, for the caller
unum) is the answer: the number of the monster (oltchekonm) from oltmonnum,
else the number of the player from oltwhoon.  A wall (iswall of the map
character) before that gives -8888, and nothing at all gives -9999.
*/
/* Identify who is fighting the given character. */
int EXPORT oltwhofit(           /* what is in line in a direction       */
                     int unum,  /*   the looker                         */
                     int row,   /*   the map row                        */
                     int col,   /*   the map column                     */
                     int world, /*   the world number                   */
                     int dir)   /*   direction 0 to 7                   */
#endif
{
#ifdef GCWINNT
  SHORT i;
  char c; 
#else
  int i;
  char c; /* the map character                    */
#endif

#ifdef GCWINNT
  
  /* BC5 register-priority hints; this block is never evaluated. */
  /* (sic) Keep the compiler\'s local/register allocation. */
  if (0) {
    (void)world;
    (void)world;
    (void)world;
    (void)world;
  }
#else
  /* look along the direction, one square at a time */
#endif
  switch (dir) {
    case 0:
#ifdef GCWINNT
      
      for (i = row - 1; i > row - 5; i--) {
        
#else
      /* up: rows above, four squares */
      for (i = row - 1; row - 5 < i; i--) {
        /* something there: a monster or a player */
#endif
        if (oltchekon(unum, i, col, world)) {
          if (oltchekonm(i, col, world)) {
            return (oltmonnum(i, col, world));
          }
          return (oltwhoon(i, col, world));
        }
        c = map_char_wrapped(i, col, world);
#ifdef GCWINNT
        
#else
        /* a wall stops the look */
#endif
        if (iswall(c)) {
          return (-8888);
#ifndef GCWINNT
        } else {
          continue;
#endif
        }
      }
#ifdef GCWINNT
      return (-9999);
#else
      break;
#endif
    case 1:
#ifdef GCWINNT
      
      for (i = col + 1; i < col + 11; i++) {
#else
      /* right: columns to the right, ten squares */
      for (i = col + 1; col + 11 > i; i++) {
#endif
        if (oltchekon(unum, row, i, world)) {
          if (oltchekonm(row, i, world)) {
            return (oltmonnum(row, i, world));
          }
          return (oltwhoon(row, i, world));
        }
        c = map_char_wrapped(row, i, world);
        if (iswall(c)) {
          return (-8888);
#ifndef GCWINNT
        } else {
          continue;
#endif
        }
      }
#ifdef GCWINNT
      return (-9999);
#else
      break;
#endif
    case 2:
#ifdef GCWINNT
      
      for (i = row + 1; i < row + 5; i++) {
#else
      /* down: rows below, four squares */
      for (i = row + 1; row + 5 > i; i++) {
#endif
        if (oltchekon(unum, i, col, world)) {
          if (oltchekonm(i, col, world)) {
            return (oltmonnum(i, col, world));
          }
          return (oltwhoon(i, col, world));
        }
        c = map_char_wrapped(i, col, world);
        if (iswall(c)) {
          return (-8888);
#ifndef GCWINNT
        } else {
          continue;
#endif
        }
      }
#ifdef GCWINNT
      return (-9999);
#else
      break;
#endif
    case 3:
#ifdef GCWINNT
      
      for (i = col - 1; i > col - 11; i--) {
#else
      /* left: columns to the left, ten squares */
      for (i = col - 1; col - 11 < i; i--) {
#endif
        if (oltchekon(unum, row, i, world)) {
          if (oltchekonm(row, i, world)) {
            return (oltmonnum(row, i, world));
          }
          return (oltwhoon(row, i, world));
        }
        c = map_char_wrapped(row, i, world);
        if (iswall(c)) {
          return (-8888);
#ifndef GCWINNT
        } else {
          continue;
#endif
        }
      }
#ifdef GCWINNT
      return (-9999);
#else
      break;
#endif
    case 4:
#ifdef GCWINNT
      
#else
      /* up and to the right, four steps */
#endif
      for (i = 0; i < 4; i++) {
        col++;
        row--;
        if (oltchekon(unum, row, col, world)) {
          if (oltchekonm(row, col, world)) {
            return (oltmonnum(row, col, world));
          }
          return (oltwhoon(row, col, world));
        }
        c = map_char_wrapped(row, col, world);
        if (iswall(c)) {
          return (-8888);
#ifndef GCWINNT
        } else {
          continue;
#endif
        }
      }
#ifdef GCWINNT
      return (-9999);
#else
      break;
#endif
    case 5:
#ifdef GCWINNT
      
#else
      /* down and to the right, four steps */
#endif
      for (i = 0; i < 4; i++) {
        col++;
        row++;
        if (oltchekon(unum, row, col, world)) {
          if (oltchekonm(row, col, world)) {
            return (oltmonnum(row, col, world));
          }
          return (oltwhoon(row, col, world));
        }
        c = map_char_wrapped(row, col, world);
        if (iswall(c)) {
          return (-8888);
#ifndef GCWINNT
        } else {
          continue;
#endif
        }
      }
#ifdef GCWINNT
      return (-9999);
#else
      break;
#endif
    case 6:
#ifdef GCWINNT
      
#else
      /* down and to the left, four steps */
#endif
      for (i = 0; i < 4; i++) {
        col--;
        row++;
        if (oltchekon(unum, row, col, world)) {
          if (oltchekonm(row, col, world)) {
            return (oltmonnum(row, col, world));
          }
          return (oltwhoon(row, col, world));
        }
        c = map_char_wrapped(row, col, world);
        if (iswall(c)) {
          return (-8888);
#ifndef GCWINNT
        } else {
          continue;
#endif
        }
      }
#ifdef GCWINNT
      return (-9999);
#else
      break;
#endif
    case 7:
#ifdef GCWINNT
      
#else
      /* up and to the left, four steps */
#endif
      for (i = 0; i < 4; i++) {
        col--;
        row--;
        if (oltchekon(unum, row, col, world)) {
          if (oltchekonm(row, col, world)) {
            return (oltmonnum(row, col, world));
          }
          return (oltwhoon(row, col, world));
        }
        c = map_char_wrapped(row, col, world);
        if (iswall(c)) {
          return (-8888);
#ifndef GCWINNT
        } else {
          continue;
#endif
        }
      }
#ifdef GCWINNT
      return (-9999);
#else
      break;
#endif
    default:
      return (-9999);
  }
#ifdef GCWINNT

#else
  /* nothing found */
  return (-9999);
#endif
}

#ifdef GCWINNT
/*
The user number of the player standing on a place, or -1 for nobody.  The
place is wrapped round the 48 by 158 map first; a player counts when he is in
the game (oltingame) and his row (player.map_row), column (player.map_col) and
world (player.map_world) are the place.
*/
/* The user number of the player standing on a place, or -1 for nobody. */
SHORT EXPORT oltwhoon(           /* the player standing on a place       */
                    SHORT row,   /*   the map row                        */
                    SHORT col,   /*   the map column                     */
                    SHORT world) /*   the world number                   */
#else
/*
The user number of the player standing on a place, or -1 for nobody.  The
place is wrapped round the 48 by 158 map first; a player counts when he is in
the game (oltingame) and his row (player.map_row), column (player.map_col) and
world (player.map_world) are the place.
*/
/* The user number of the player standing on a place, or -1 for nobody. */
int EXPORT oltwhoon(           /* the player standing on a place       */
                    int row,   /*   the map row                        */
                    int col,   /*   the map column                     */
                    int world) /*   the world number                   */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  if (row < 0) {
    row += 48;
  }
  if (row > 47) {
    row -= 48;
  }
  if (col < 0) {
    col += 158;
  }
  if (col > 157) {
    col -= 158;
  }
  for (i = 0; i < nterms; i++) {
    if (oltingame(i) && VDAOF(i)->plr.map_row == row &&
        VDAOF(i)->plr.map_col == col && VDAOF(i)->plr.map_world == world) {
      return (i);
    }
  }
  return (-1);
}

#ifdef GCWINNT
/*
The distance between two users on the map, as a double.  A user number of 0 or
more is a player (row player.map_row, column player.map_col), a negative one a
monster (row monster.map_row, column monster.map_col of its record).
*/
#else
/*
The distance between two users on the map, as a double.  A user number of 0 or
more is a player (row player.map_row, column player.map_col), a negative one a
monster (row monster.map_row, column monster.map_col of its record).
*/
#endif
/* The distance between two users on the map, as a double. */
STATIC double user_distance(       /* distance between two users           */
#ifdef GCWINNT
                            SHORT a, /*   the first user                     */
                            SHORT b) /*   the second user                    */
#else
                            int a, /*   the first user                     */
                            int b) /*   the second user                    */
#endif
{
#ifdef GCWINNT
  SHORT r1; /* first combatant's map row */
  SHORT c1;
  SHORT c2;
#else
  int r1; /* first combatant's map row */
  int r2; /* second combatant's map row */
  int c1;
  int c2;
#endif
  double d;

  if (a >= 0) {
    r1 = VDAOF(a)->plr.map_row;
    c1 = VDAOF(a)->plr.map_col;
  } else {
    cur_monster = monster_record_by_slot(-(a + 1));
    r1 = cur_monster->map_row;
    c1 = cur_monster->map_col;
  }
  if (b >= 0) {
#ifdef GCWINNT
    a = VDAOF(b)->plr.map_row;
#else
    r2 = VDAOF(b)->plr.map_row;
#endif
    c2 = VDAOF(b)->plr.map_col;
  } else {
    cur_monster = monster_record_by_slot(-(b + 1));
#ifdef GCWINNT
    a = cur_monster->map_row;
#else
    r2 = cur_monster->map_row;
#endif
    c2 = cur_monster->map_col;
  }
#ifdef GCWINNT
  d = point_distance(r1, c1, a, c2);
#else
  d = point_distance(r1, c1, r2, c2);
#endif
  return (d);
}

#ifdef GCWINNT
/*
The distance between two map points, as a double: the square root of the
sum of the squares of the differences.  The two point parameters are reused
for the differences.
*/
#else
/*
The distance between two map points, as a double: the square root of the
sum of the squares of the differences.  The two point parameters are reused
for the differences.
*/
#endif
/* The distance between two map points, as a double: the square root of the
 * sum of the squares of the differences. */
STATIC double point_distance(        /* distance between two map points      */
#ifdef GCWINNT
                             SHORT x1, /*   first point, column                */
                             SHORT y1, /*   first point, row                   */
                             SHORT x2, /*   second point, column               */
                             SHORT y2) /*   second point, row                  */
#else
                             int x1, /*   first point, column                */
                             int y1, /*   first point, row                   */
                             int x2, /*   second point, column               */
                             int y2) /*   second point, row                  */
#endif
{
  double d;

  x1 = x2 - x1;
  y1 = y2 - y1;
  d = sqrt(x1 * x1 + y1 * y1);
  return (d);
}

#ifdef GCWINNT
/*
The reach of the weapon a combatant holds: the float weapon.range of the weapon
table (1.5 for hand weapons, 99.0 for shot weapons), which the attack routine
compares with the distance to its target.  A user number of 0 or more is a
player (the weapon in hand, player.weapon_num); a negative number is a monster,
stored as -(slot+1), whose weapon is the monster.weapon_num field of its
record.
*/
#else
/*
The reach of the weapon a combatant holds: the float weapon.range of the weapon
table (1.5 for hand weapons, 99.0 for shot weapons), which the attack routine
compares with the distance to its target.  A user number of 0 or more is a
player (the weapon in hand, player.weapon_num); a negative number is a monster,
stored as -(slot+1), whose weapon is the monster.weapon_num field of its
record.
*/
#endif
/* The reach of the weapon a combatant holds. */
STATIC double weapon_reach(          /* weapon reach of a player or monster  */
#ifdef GCWINNT
                           SHORT unum) /*   user number, or -(slot+1)          */
#else
                           int unum) /*   user number, or -(slot+1)          */
#endif
{
#ifdef GCWINNT
  SHORT w; /* equipped weapon used to look up its reach */
#else
  int w; /* equipped weapon used to look up its reach */
#endif

  if (unum >= 0) {
    w = VDAOF(unum)->plr.weapon_num;
  } else {
    cur_monster = monster_record_by_slot(-(unum + 1));
    w = cur_monster->weapon_num;
  }
  return (weapon[w].range);
}

#ifdef GCWINNT
/*
A monster has been killed.  Its record is marked dead (world -1), and the
player who killed it is paid: the monster's eight values are added to the
player's, a better armour or shield it wears is taken over when the player
is strong enough to use it, and the gold, the food and the experience are
added.  A level is gained when the experience reaches the level's price.
Everything the monster carried is put in the player's spoils area, and the
player is shown it, or given it at once when there is room in the pack.
*/
/* A monster has been killed. */
void oltmonded(            
                      SHORT unum,   
                      SHORT monnum)
#else
/*
A monster has been killed.  Its record is marked dead (world -1), and the
player who killed it is paid: the monster's eight values are added to the
player's, a better armour or shield it wears is taken over when the player
is strong enough to use it, and the gold, the food and the experience are
added.  A level is gained when the experience reaches the level's price.
Everything the monster carried is put in the player's spoils area, and the
player is shown it, or given it at once when there is room in the pack.
*/
/* A monster has been killed. */
void EXPORT oltmonded(            /* a monster has been killed            */
                      int unum,   /*   the killer's user number, or -1    */
                      int monnum) /*   the monster's number               */
#endif
{
#ifdef GCWINNT
  SHORT i;
  SHORT n;
  /* (sic) Force the original reload and register lifetime. */
  volatile SHORT exp; /* the experience the kill is worth */
  SHORT k;
#else
  int i;
  int room;   /* free places in the killer's pack     */
  int count;  /* how many things the monster carried  */
  int shield; /* the monster's shield                 */
  int arm;    /* the monster's armour                 */
  int exp;    /* the experience the kill is worth     */
#endif
  long gold; /* gold involved in the transaction or award */
  long need; /* required amount to advance or qualify */
  long lev; /* level used in the award calculation */

#ifdef GCWINNT
  
#else
  /* take the monster off the map; mark it dead and unattacked */
#endif
  oltdedall(monnum, cur_monster->map_row, cur_monster->map_col,
            cur_monster->map_world);
  cur_monster->map_world = -1;
  cur_monster->dead = 1;
  cur_monster->hostile = 0;
  cur_monster->target = -9999;
  if (unum >= 0) {
#ifdef GCWINNT
    
#else
    /* the monster's eight values (monster.ingredients) go to the killer
       (player.ingredients) */
#endif
    for (i = 0; i < 8; i++) {
      VDAOF(unum)->plr.ingredients[i] += cur_monster->ingredients[i];
    }
#ifdef GCWINNT
    
    n = cur_monster->armor_num;
    if (VDAOF(unum)->plr.constitution >= armor[n].need_con &&
        VDAOF(unum)->plr.dexterity >= armor[n].need_dex &&
        VDAOF(unum)->plr.strength >= armor[n].need_str &&
        armor[VDAOF(unum)->plr.armor_num].rating < armor[n].rating) {
#else
    /* take over its armour (monster.armor_num) if the killer is strong
       enough to wear it (strength player.strength, constitution
       player.constitution, dexterity player.dexterity) and it is the
       better one (rating [2]) */
    arm = cur_monster->armor_num;
    if (VDAOF(unum)->plr.constitution >= armor[arm].need_con &&
        VDAOF(unum)->plr.dexterity >= armor[arm].need_dex &&
        VDAOF(unum)->plr.strength >= armor[arm].need_str &&
        armor[VDAOF(unum)->plr.armor_num].rating < armor[arm].rating) {
#endif
      VDAOF(unum)->plr.armor_num = cur_monster->armor_num;
    }
#ifdef GCWINNT
    
    n = cur_monster->shield_num;
    if (VDAOF(unum)->plr.constitution >= material[n].need_con &&
        VDAOF(unum)->plr.dexterity >= material[n].need_dex &&
        VDAOF(unum)->plr.strength >= material[n].need_str &&
        material[VDAOF(unum)->plr.shield_num].rating < material[n].rating) {
      VDAOF(unum)->plr.shield_num = n;
#else
    /* the same for its shield or material (monster.shield_num) */
    shield = cur_monster->shield_num;
    if (VDAOF(unum)->plr.constitution >= material[shield].need_con &&
        VDAOF(unum)->plr.dexterity >= material[shield].need_dex &&
        VDAOF(unum)->plr.strength >= material[shield].need_str &&
        material[VDAOF(unum)->plr.shield_num].rating < material[shield].rating) {
      VDAOF(unum)->plr.shield_num = shield;
#endif
    }
#ifdef GCWINNT
    
#else
    /* pay the killer: its gold (monster.gold, to the killer's
       player.gold) and the food of its record (monster.food, to the
       killer's food, player.food) */
#endif
    gold = cur_monster->gold;
    VDAOF(unum)->plr.gold += cur_monster->gold;
    VDAOF(unum)->plr.food += cur_monster->food;
#ifdef GCWINNT
    
#else
    /* the experience this kill is worth, added to the killer's
       player.experience */
#endif
    exp = oltgetexp(monnum);
    VDAOF(unum)->plr.experience += exp;
#ifdef GCWINNT
    
#else
    /* the next level (player.level plus one), unless the top is reached;
       the class's pclass.exp_scale scales the experience it costs */
#endif
    lev = VDAOF(unum)->plr.level + 1;
    if (lev != 100) {
      need = pclass[VDAOF(unum)->plr.class_num].exp_scale * (lev - 1) +
             lev * lev / 5 * pclass[VDAOF(unum)->plr.class_num].exp_scale;
      if (VDAOF(unum)->plr.experience >= need) {
#ifdef GCWINNT
        VDAOF(unum)->plr.level += 1L;
#else
        VDAOF(unum)->plr.level++;
#endif
        setmem(text_buf, 100, 0);
#ifdef GCWINNT
        sprintf(text_buf, "You are now level %hd.", VDAOF(unum)->plr.level);
#else
        sprintf(text_buf, "You are now level %d.", VDAOF(unum)->plr.level);
#endif
        oltuplev(unum);
        oltprnmsg(unum, text_buf);
      }
    }
#ifdef GCWINNT
    
#else
    /* tell the killer its new armour, shield, gold, food, experience
       and level */
#endif
    prfmsg(UPDARM, armor[VDAOF(unum)->plr.armor_num].name);
    prfmsg(UPDSLD, material[VDAOF(unum)->plr.shield_num].name);
    prfmsg(UPDGOL, l2as(VDAOF(unum)->plr.gold));
    prfmsg(UPDFOD, l2as(VDAOF(unum)->plr.food));
    prfmsg(UPDEXP, l2as(VDAOF(unum)->plr.experience));
    prfmsg(UPDLVL, VDAOF(unum)->plr.level);
    outprf(unum);
    clrprf();
#ifdef GCWINNT
    
#else
    /* say what the kill brought */
#endif
    setmem(text_buf, 100, 0);
#ifdef GCWINNT
    sprintf(text_buf, "You just got %s gold and %hd experience points.",
#else
    sprintf(text_buf, "You just got %s gold and %d experience points.",
#endif
            l2as(gold), exp);
    oltprnmsg(unum, text_buf);
#ifdef GCWINNT
    
    n = oltnuminv(unum);
    k = oltnuminv(monnum);
    n = 20 - n;
    if (k > n) {
      
#else
    /* does what the monster carried fit in the pack of twenty? */
    room = oltnuminv(unum);
    count = oltnuminv(monnum);
    room = 20 - room;
    if (count > room) {
      /* no: show the spoils (name vda.spoils_name, items
         vda.spoils_item, vda.spoils_qty) and let the player choose
         */
#endif
      setmem(VDAOF(unum)->spoils_name, 30, 0);
      strcpy(VDAOF(unum)->spoils_name, monster_name[cur_monster->kind]);
      for (i = 0; i < 20; i++) {
        VDAOF(unum)->spoils_item[i] = cur_monster->carried[i];
      }
      for (i = 0; i < 20; i++) {
        VDAOF(unum)->spoils_qty[i] = cur_monster->ammo_qty[i];
      }
      VDAOF(unum)->panel_up = 0;
      VDAOF(unum)->spoils_shown = 1;
      oltinvent(unum, -9999);
      outprf(unum);
      clrprf();
#ifdef GCWINNT
      prfmsg((*usroff(unum)).substt = GETSTUF);
#else
      prfmsg(user[unum].substt = GETSTUF);
#endif
    } else {
#ifdef GCWINNT
      
#else
      /* yes: put it all in the pack */
#endif
      oltgivinv(unum, monnum);
    }
  }
}

#ifdef GCWINNT
/*
One player (unum) has killed another (dead).  The dead player is told in
flashing red that he has been killed and his death flag (player.dead) is set.
If there is a killer (unum is not negative) he takes over the dead player's
eight values (player.ingredients), his armour (player.armor_num) and shield
(player.shield_num) when he is strong enough to use them and they are better,
his gold (player.gold) and food (player.food), and earns experience
(player.experience) from the dead player's level (player.level).  A level is
gained when the experience reaches the price of the next level (the class's
pclass.exp_scale scales it).  The killer is shown his new equipment and what
the kill brought.  The dead player's items are put in the killer's pack if
they fit in its twenty places, else shown to him as spoils to choose from
(state GETSTUF).  The dead player is then stripped: hit points, gold, food,
weapon, armour, shield and both lists of twenty are cleared, and his status
screen is printed again.
*/
#else
/*
One player (unum) has killed another (dead).  The dead player is told in
flashing red that he has been killed and his death flag (player.dead) is set.
If there is a killer (unum is not negative) he takes over the dead player's
eight values (player.ingredients), his armour (player.armor_num) and shield
(player.shield_num) when he is strong enough to use them and they are better,
his gold (player.gold) and food (player.food), and earns experience
(player.experience) from the dead player's level (player.level).  A level is
gained when the experience reaches the price of the next level (the class's
pclass.exp_scale scales it).  The killer is shown his new equipment and what
the kill brought.  The dead player's items are put in the killer's pack if
they fit in its twenty places, else shown to him as spoils to choose from
(state GETSTUF).  The dead player is then stripped: hit points, gold, food,
weapon, armour, shield and both lists of twenty are cleared, and his status
screen is printed again.
*/
#endif
/* One player (unum) has killed another (dead). */
void EXPORT oltchaded(          /* a player has killed a player         */
#ifdef GCWINNT
                      SHORT unum, /*   the killer's user number, or -1    */
                      SHORT dead) /*   the dead player's user number      */
#else
                      int unum, /*   the killer's user number, or -1    */
                      int dead) /*   the dead player's user number      */
#endif
{
#ifdef GCWINNT
  SHORT i;
  SHORT flag;
  SHORT n;
  SHORT k;
  SHORT a;
  SHORT s;
  SHORT exp; /* experience awarded for the encounter */
#else
  int i;
  int flag;
  int n;
  int k;
  int a;
  int s;
  int exp; /* experience awarded for the encounter */
#endif
  long gold; /* gold involved in the transaction or award */
  long lev; /* level used in the award calculation */
  long need; /* required amount to advance or qualify */

  flag = 0;
  setmem(text_buf, 100, 0);
  strcpy(text_buf, "\x1b[5;31mYOU HAVE JUST BEEN KILLED!!!\x1b[0;1m");
  oltprnmsg(dead, text_buf);
  VDAOF(dead)->plr.dead = 1;
  if (unum >= 0) {
    /* the dead player's eight values (player.ingredients) go to the
       killer */
    for (i = 0; i < 8; i++) {
      VDAOF(unum)->plr.ingredients[i] += VDAOF(dead)->plr.ingredients[i];
    }
    /* take over his armour (player.armor_num) if the killer is strong
       enough to wear it (strength player.strength, constitution
       player.constitution, dexterity player.dexterity) and it is the
       better one (rating [2]) */
    a = VDAOF(dead)->plr.armor_num;
    if (VDAOF(unum)->plr.constitution >= armor[a].need_con &&
        VDAOF(unum)->plr.dexterity >= armor[a].need_dex &&
        VDAOF(unum)->plr.strength >= armor[a].need_str &&
        armor[VDAOF(unum)->plr.armor_num].rating < armor[a].rating) {
      VDAOF(unum)->plr.armor_num = a;
    }
    /* the same for his shield or material (player.shield_num) */
    s = VDAOF(dead)->plr.shield_num;
    if (VDAOF(unum)->plr.constitution >= material[s].need_con &&
        VDAOF(unum)->plr.dexterity >= material[s].need_dex &&
        VDAOF(unum)->plr.strength >= material[s].need_str &&
        material[VDAOF(unum)->plr.shield_num].rating < material[s].rating) {
      VDAOF(unum)->plr.shield_num = s;
    }
    /* his gold (player.gold) and food (player.food) are paid to the
       killer */
    gold = VDAOF(dead)->plr.gold;
    VDAOF(unum)->plr.gold += VDAOF(dead)->plr.gold;
    VDAOF(unum)->plr.food += VDAOF(dead)->plr.food;
    /* the experience: a random part of his level, a level-squared
       part, half the level and a random 0 to 10, plus 10 */
#ifdef GCWINNT
    exp = random(VDAOF(dead)->plr.level) +
#else
    exp = (int)((long)rand() * VDAOF(dead)->plr.level / 32768L) +
#endif
          (VDAOF(dead)->plr.level * VDAOF(dead)->plr.level / 9 +
#ifdef GCWINNT
           VDAOF(dead)->plr.level / 2 + random(11)) +
#else
           VDAOF(dead)->plr.level / 2 + (int)((long)rand() * 11 / 32768L)) +
#endif
          10;
    VDAOF(unum)->plr.experience += exp;
    /* the next level (player.level plus one), unless the top is reached;
       the class's pclass.exp_scale scales the experience it costs */
    lev = VDAOF(unum)->plr.level + 1;
    if (lev != 100) {
      need = pclass[VDAOF(unum)->plr.class_num].exp_scale * (lev - 1) +
             lev * lev / 5 * pclass[VDAOF(unum)->plr.class_num].exp_scale;
      if (VDAOF(unum)->plr.experience >= need) {
#ifdef GCWINNT
        VDAOF(unum)->plr.level += 1L;
#else
        VDAOF(unum)->plr.level++;
#endif
        setmem(text_buf, 100, 0);
#ifdef GCWINNT
        sprintf(text_buf, "You are now level %hd.", VDAOF(unum)->plr.level);
#else
        sprintf(text_buf, "You are now level %d.", VDAOF(unum)->plr.level);
#endif
        oltuplev(unum);
        oltprnmsg(unum, text_buf);
      }
    }
    /* tell the killer his new armour, shield, gold, food and
       experience */
    prfmsg(UPDARM, armor[VDAOF(unum)->plr.armor_num].name);
    prfmsg(UPDSLD, material[VDAOF(unum)->plr.shield_num].name);
    prfmsg(UPDGOL, l2as(VDAOF(unum)->plr.gold));
    prfmsg(UPDFOD, l2as(VDAOF(unum)->plr.food));
    prfmsg(UPDEXP, l2as(VDAOF(unum)->plr.experience));
    outprf(unum);
    clrprf();
    /* say what the kill brought */
    setmem(text_buf, 100, 0);
#ifdef GCWINNT
    sprintf(text_buf, "You just got %s gold and %hd experience points.",
#else
    sprintf(text_buf, "You just got %s gold and %d experience points.",
#endif
            l2as(gold), exp);
    oltprnmsg(unum, text_buf);
    /* does what the dead player carried fit in the killer's pack of
       twenty? */
    n = oltnuminv(unum);
    k = oltnuminv(dead);
    n = 20 - n;
    if (k > n) {
      /* no: show the spoils (name vda.spoils_name, items
         vda.spoils_item, vda.spoils_qty) and let the killer choose
         */
      flag = 1;
      setmem(VDAOF(unum)->spoils_name, 30, 0);
      strcpy(VDAOF(unum)->spoils_name, VDAOF(dead)->plr.name);
      for (i = 0; i < 20; i++) {
        VDAOF(unum)->spoils_item[i] = VDAOF(dead)->plr.inventory[i];
      }
      for (i = 0; i < 20; i++) {
        VDAOF(unum)->spoils_qty[i] = VDAOF(dead)->plr.ammo_qty[i];
      }
      VDAOF(unum)->panel_up = 0;
      VDAOF(unum)->spoils_shown = 1;
      oltinvent(unum, -9999);
      outprf(unum);
      clrprf();
    } else {
      /* yes: put it all in the pack */
      oltgivinv(unum, dead);
    }
  }
  /* strip the dead player: hit points, gold, weapon, armour, shield,
     food and the two lists of twenty */
  VDAOF(dead)->plr.hit_points = 0;
  VDAOF(dead)->plr.gold = 0;
  VDAOF(dead)->plr.weapon_num = 0;
  VDAOF(dead)->plr.armor_num = 0;
  VDAOF(dead)->plr.shield_num = 0;
  VDAOF(dead)->plr.food = 0;
  for (i = 0; i < 20; i++) {
    VDAOF(dead)->plr.ammo_qty[i] = 0;
  }
  for (i = 0; i < 20; i++) {
    VDAOF(dead)->plr.inventory[i] = 0;
  }
  /* print his status screen again */
  prfmsg(UPDHIT, l2as(VDAOF(dead)->plr.hit_points));
  prfmsg(UPDLVL, VDAOF(dead)->plr.level);
  prfmsg(UPDGOL, l2as(VDAOF(dead)->plr.gold));
  prfmsg(UPDFOD, l2as(VDAOF(dead)->plr.food));
  prfmsg(UPDWEA, weapon[VDAOF(dead)->plr.weapon_num].name);
  prfmsg(UPDARM, armor[VDAOF(dead)->plr.armor_num].name);
  prfmsg(UPDSLD, material[VDAOF(dead)->plr.shield_num].name);
  if (VDAOF(dead)->music_on != 0) {
    prfmsg(DEATH);
  }
  prfmsg(GAME);
  outprf(dead);
  clrprf();
  /* the killer who has spoils to choose from goes to the GETSTUF
     state */
  if (flag == 1 && unum >= 0) {
#ifdef GCWINNT
    prfmsg(usroff(unum)->substt = GETSTUF);
#else
    prfmsg(user[unum].substt = GETSTUF);
#endif
    outprf(unum);
    clrprf();
  }
}

#ifdef GCWINNT
/*
A player (or monster) number is gone from the map at a place: every user in
the game who has the number in his monster detail list (oltindet) is shown
the picture of that place cleared (oltprnmpp, with the place's offset from
that user's own position, 11 rows and 38 columns being the middle of his
screen) and the number is taken off his detail list (oltdeldet).
*/
#else
/*
A player (or monster) number is gone from the map at a place: every user in
the game who has the number in his monster detail list (oltindet) is shown
the picture of that place cleared (oltprnmpp, with the place's offset from
that user's own position, 11 rows and 38 columns being the middle of his
screen) and the number is taken off his detail list (oltdeldet).
*/
#endif
/* A player (or monster) number is gone from the map at a place. */
void EXPORT oltdedall(            /* remove a number from every view      */
#ifdef GCWINNT
                      SHORT monnum, /*   the number to take off             */
                      SHORT row,    /*   the place's row                    */
                      SHORT col,    /*   the place's column                 */
                      SHORT world)  /*   the place's world                  */
#else
                      int monnum, /*   the number to take off             */
                      int row,    /*   the place's row                    */
                      int col,    /*   the place's column                 */
                      int world)  /*   the place's world                  */
#endif
{
#ifdef GCWINNT
  SHORT u;
  SHORT drow; /* row offset relative to the viewer */
  SHORT dcol; /* column offset relative to the viewer */
#else
  int u;
  int drow; /* row offset relative to the viewer */
  int dcol; /* column offset relative to the viewer */
#endif

  for (u = 0; u < nterms; u++) {
    if (oltingame(u) && oltindet(u, monnum)) {
      drow = row - VDAOF(u)->plr.map_row + 11;
      dcol = col - VDAOF(u)->plr.map_col + 38;
      oltprnmpp(u, world, row, col, drow, dcol);
      if (oltindet(u, monnum)) {
        oltdeldet(u, monnum);
      }
    }
  }
}

#ifdef GCWINNT
/*
The player fights a monster: the fight partner (vda.opponent) is stored as the
negative of the monster's slot number plus one.  When it is a monster
(negative), the monster is found and its turn is run (oltmonupd) in the
direction dir, and 1 is returned; else 2 is returned.
*/
/* The player fights a monster. */
SHORT EXPORT oltatkbak(          /* the monster hits back                */
                     SHORT unum, /*   the player's user number           */
                     SHORT dir)  /*   the direction                      */
#else
/*
The player fights a monster: the fight partner (vda.opponent) is stored as the
negative of the monster's slot number plus one.  When it is a monster
(negative), the monster is found and its turn is run (oltmonupd) in the
direction dir, and 1 is returned; else 2 is returned.
*/
/* The player fights a monster. */
int EXPORT oltatkbak(          /* the monster hits back                */
                     int unum, /*   the player's user number           */
                     int dir)  /*   the direction                      */
#endif
{
#ifdef GCWINNT
  SHORT who; /* attacker involved in the counterattack */
#else
  int who; /* attacker involved in the counterattack */
#endif

  who = VDAOF(unum)->opponent;
  if (who < 0) {
    cur_monster = monster_record_by_slot(-(who + 1));
    oltmonupd(cur_monster->number, who, dir);
    return (1);
  }
  return (2);
}

#ifdef GCWINNT
/*
Deletes a character from the player file (DIAOLTPL.DAT): the record whose
character name (key 1) is name is read; if it is found it is deleted.
*/
#else
/*
Deletes a character from the player file (DIAOLTPL.DAT): the record whose
character name (key 1) is name is read; if it is found it is deleted.
*/
#endif
/* Deletes a character from the player file (DIAOLTPL.DAT). */
void EXPORT oltdelchr(            /* delete a character                   */
                      char* name) /*   the character name                 */
{
  setbtv(player_btv);
  if (qrybtv(name, 1, 55)) {
#ifdef GCWINNT
    gabbtv(NULL, absbtv(), 1);
#else
    gcrbtv(NULL, 1);
#endif
    delbtv();
  }
}

#ifdef GCWINNT
/*
The list of what a character carries is shown.  The count in the user's
vda.panel_up is first turned by abs(x-1) (so a 1 becomes 0 and a 0 becomes 1);
when it is then 0 the lines from 18 to 24 of the screen are cleared and the
input line is printed again, and that is all.  Otherwise the heading message
INVENT is printed with the owner's name: "You" when the user looks at his own
things, the spoils' monster name (vda.spoils_name) when the second argument is
-9999, a player's name (player.name) when it is a user number, or the
monster's name when it is a negative monster slot (-(slot+1)).  Then the
twenty places of the pack are listed, each a line made by oltprninv: an item
(below 1000) or a weapon (2000 up) shows its name, a shot (4000 up) shows its
count (kept in the counts that follow the pack: player.ammo_qty of a player,
vda.spoils_qty of the spoils, monster.ammo_qty of a monster) and its name with
an s when there is more than one.  The spoils' pack is the twenty ints at
vda.spoils_item of the user's record, a player's is player.inventory and a
monster's is monster.carried.
*/
#else
/*
The list of what a character carries is shown.  The count in the user's
vda.panel_up is first turned by abs(x-1) (so a 1 becomes 0 and a 0 becomes 1);
when it is then 0 the lines from 18 to 24 of the screen are cleared and the
input line is printed again, and that is all.  Otherwise the heading message
INVENT is printed with the owner's name: "You" when the user looks at his own
things, the spoils' monster name (vda.spoils_name) when the second argument is
-9999, a player's name (player.name) when it is a user number, or the
monster's name when it is a negative monster slot (-(slot+1)).  Then the
twenty places of the pack are listed, each a line made by oltprninv: an item
(below 1000) or a weapon (2000 up) shows its name, a shot (4000 up) shows its
count (kept in the counts that follow the pack: player.ammo_qty of a player,
vda.spoils_qty of the spoils, monster.ammo_qty of a monster) and its name with
an s when there is more than one.  The spoils' pack is the twenty ints at
vda.spoils_item of the user's record, a player's is player.inventory and a
monster's is monster.carried.
*/
#endif
/* The list of what a character carries is shown. */
void EXPORT oltinvent(          /* show what somebody carries           */
#ifdef GCWINNT
                      SHORT unum, /*   the user who is shown the list     */
                      SHORT who)  /*   user number, monster slot or -9999 */
#else
                      int unum, /*   the user who is shown the list     */
                      int who)  /*   user number, monster slot or -9999 */
#endif
{
#ifdef GCWINNT
  SHORT i;         /* the place of the pack, 0 to 19       */
  SHORT n;         /* what is there                        */
#else
  int i;         /* the place of the pack, 0 to 19       */
  int n;         /* what is there                        */
#endif
  char name[30]; /* the line for one place               */

  /* turn the count (vda.panel_up): when it comes to 0 the list is closed */
  VDAOF(unum)->panel_up = abs(VDAOF(unum)->panel_up - 1);
  if (VDAOF(unum)->panel_up == 0) {
    oltclrlin(unum, 18, 24);
    oltprnbuf(unum);
    return;
  }
  /* the heading, with the owner's name */
  prfmsg(INVENT);
  if (unum == who) {
    prfmsg(WHOINV, "You");
  } else if (who == -9999) {
    prfmsg(WHOINV, VDAOF(unum)->spoils_name);
  } else if (who >= 0) {
    prfmsg(WHOINV, VDAOF(who)->plr.name);
  } else {
    cur_monster = monster_record_by_slot(-(who + 1));
    prfmsg(WHOINV, monster_name[cur_monster->kind]);
  }
  if (who == -9999) {
    /* the spoils of a fight */
    for (i = 0; i < 20; i++) {
      n = VDAOF(unum)->spoils_item[i];
      if (n != 0) {
        /* the name: an item, a weapon or a shot with its count */
        setmem(name, 30, 0);
        if (n < 1000) {
          strcpy(name, item[n].name);
        }
        if (n > 1999 && n < 3000) {
          strcpy(name, weapon[n - 2000].name);
        }
        if (n > 3999 && n < 5000) {
#ifdef GCWINNT
          sprintf(name, "%hd ", VDAOF(unum)->spoils_qty[n - 4000]);
#else
          sprintf(name, "%d ", VDAOF(unum)->spoils_qty[n - 4000]);
#endif
          strcat(name, ammo[n - 4000].name);
          if (VDAOF(unum)->spoils_qty[n - 4000] > 1) {
            strcat(name, "s");
          }
        }
        oltprninv(unum, i, name);
      }
    }
  } else if (who >= 0) {
    /* another player's pack */
    for (i = 0; i < 20; i++) {
      n = VDAOF(who)->plr.inventory[i];
      if (n != 0) {
        setmem(name, 30, 0);
        if (n < 1000) {
          strcpy(name, item[n].name);
        }
        if (n > 1999 && n < 3000) {
          strcpy(name, weapon[n - 2000].name);
        }
        if (n > 3999 && n < 5000) {
#ifdef GCWINNT
          sprintf(name, "%hd ", VDAOF(who)->plr.ammo_qty[n - 4000]);
#else
          sprintf(name, "%d ", VDAOF(who)->plr.ammo_qty[n - 4000]);
#endif
          strcat(name, ammo[n - 4000].name);
          if (VDAOF(who)->plr.ammo_qty[n - 4000] > 1) {
            strcat(name, "s");
          }
        }
        oltprninv(unum, i, name);
      }
    }
  } else {
    /* a monster's load (item numbers monster.carried, shot counts
       monster.ammo_qty) */
    cur_monster = monster_record_by_slot(-(who + 1));
    for (i = 0; i < 20; i++) {
      n = cur_monster->carried[i];
      if (n != 0) {
        setmem(name, 30, 0);
        if (n < 1000) {
          strcpy(name, item[n].name);
        }
        if (n > 1999 && n < 3000) {
          strcpy(name, weapon[n - 2000].name);
        }
        if (n > 3999 && n < 5000) {
#ifdef GCWINNT
          sprintf(name, "%hd ", cur_monster->ammo_qty[n - 4000]);
#else
          sprintf(name, "%d ", cur_monster->ammo_qty[n - 4000]);
#endif
          strcat(name, ammo[n - 4000].name);
          if (cur_monster->ammo_qty[n - 4000] > 1) {
            strcat(name, "s");
          }
        }
        oltprninv(unum, i, name);
      }
    }
  }
}

#ifdef GCWINNT
/*
One line of the list of things carried is printed.  The twenty places are
laid out on the screen in four columns of five lines: the place number
(0 to 19) gives the screen column (4, 23, 42 or 61, by the block of five)
and the screen row (19 to 23, by the place in the block).  The message
PRNINV is printed with the row, the column and the text, and sent.
*/
#else
/*
One line of the list of things carried is printed.  The twenty places are
laid out on the screen in four columns of five lines: the place number
(0 to 19) gives the screen column (4, 23, 42 or 61, by the block of five)
and the screen row (19 to 23, by the place in the block).  The message
PRNINV is printed with the row, the column and the text, and sent.
*/
#endif
/* One line of the list of things carried is printed. */
void EXPORT oltprninv(            /* print one place of the list          */
#ifdef GCWINNT
                      SHORT unum,   /*   user number                        */
                      SHORT place,  /*   place of the pack, 0 to 19         */
#else
                      int unum,   /*   user number                        */
                      int place,  /*   place of the pack, 0 to 19         */
#endif
                      char* text) /*   the text of the line               */
{
#ifdef GCWINNT
  SHORT col; /* screen column                        */
  SHORT row; /* screen row                           */
#else
  int col; /* screen column                        */
  int row; /* screen row                           */
#endif

  /* the screen column by the block of five places */
  if (place >= 0 && place < 5) {
    col = 4;
  }
  if (place >= 5 && place < 10) {
    col = 23;
  }
  if (place >= 10 && place < 15) {
    col = 42;
  }
  if (place >= 15 && place < 20) {
    col = 61;
  }
  /* the screen row by the place in its block */
  if (place == 0 || place == 5 || place == 10 || place == 15) {
    row = 19;
  }
  if (place == 1 || place == 6 || place == 11 || place == 16) {
    row = 20;
  }
  if (place == 2 || place == 7 || place == 12 || place == 17) {
    row = 21;
  }
  if (place == 3 || place == 8 || place == 13 || place == 18) {
    row = 22;
  }
  if (place == 4 || place == 9 || place == 14 || place == 19) {
    row = 23;
  }
  /* print the line, send it and clear the buffer */
  prfmsg(PRNINV, row, col, text);
  outprf(unum);
  clrprf();
}

#ifdef GCWINNT
/*
The player has typed a letter to choose a place of a list (A is place 0) while
the spoils (the user's vda.spoils_shown is 1) or his own pack is shown.
Spoils: the chosen place must hold something (else a beep); the player must
have a free place in his pack (else the screen lines from 17 to 17 are
cleared, NOROOM is printed and the state goes back to RETURN); the thing is
taken from the spoils, the place is overwritten with a line of dashes, and the
thing is put in the pack; if it is a shot (4000 up) its count in the spoils
(vda.spoils_qty) is added to the pack's counts (player.ammo_qty).  Own pack:
the chosen place must hold something (else a beep); it is emptied and the
place is overwritten with a line of dashes.
*/
#else
/*
The player has typed a letter to choose a place of a list (A is place 0) while
the spoils (the user's vda.spoils_shown is 1) or his own pack is shown.
Spoils: the chosen place must hold something (else a beep); the player must
have a free place in his pack (else the screen lines from 17 to 17 are
cleared, NOROOM is printed and the state goes back to RETURN); the thing is
taken from the spoils, the place is overwritten with a line of dashes, and the
thing is put in the pack; if it is a shot (4000 up) its count in the spoils
(vda.spoils_qty) is added to the pack's counts (player.ammo_qty).  Own pack:
the chosen place must hold something (else a beep); it is emptied and the
place is overwritten with a line of dashes.
*/
#endif
/* Handle a command to select a list slot. */
void EXPORT oltdoswit(void) /* choose a place of a list (command)   */
{
#ifdef GCWINNT
  SHORT slot;  /* the place chosen                     */
  SHORT thing; /* what is taken                        */
#else
  int slot;  /* the place chosen                     */
  int thing; /* what is taken                        */
#endif

  /* the letter typed (key_char) gives the place; A is 0 */
  slot = key_char - 'A';
  if (VDA->spoils_shown == 1) {
    if (oltinvslt(-9999, slot) == 0) {
      prfmsg(BEEP);
    } else {
      /* the pack must have room for what is taken */
      if (oltinvrom(usrnum) == 0) {
        oltclrlin(usrnum, 17, 17);
        prfmsg(NOROOM);
        usrptr->substt = RETURN;
      } else {
        thing = oltinvpic(-9999, slot);
        oltinvdel(-9999, slot);
        oltprninv(usrnum, slot, "---------------");
        oltinvadd(usrnum, thing);
        if (thing > 3999 && thing < 5000) {
          VDA->plr.ammo_qty[thing - 4000] += VDA->spoils_qty[thing - 4000];
        }
      }
    }
  } else {
    /* own pack: drop the thing at the place chosen */
    if (oltinvslt(usrnum, slot) == 0) {
      prfmsg(BEEP);
    } else {
      oltinvdel(usrnum, slot);
      oltprninv(usrnum, slot, "---------------");
    }
  }
}

#ifdef GCWINNT
/*
Is there something in a place of a list?  The list is the spoils (the twenty
ints at vda.spoils_item of the user's record) when the first argument is
-9999, else the pack (player.inventory) of that user.  1 when the place is
used, 0 when it is empty.
*/
/* Is there something in a place of a list? */
SHORT EXPORT oltinvslt(          /* is a place of the list used?         */
                     SHORT who,  /*   user number, or -9999 for spoils   */
                     SHORT slot) /*   the place, 0 to 19                 */
#else
/*
Is there something in a place of a list?  The list is the spoils (the twenty
ints at vda.spoils_item of the user's record) when the first argument is
-9999, else the pack (player.inventory) of that user.  1 when the place is
used, 0 when it is empty.
*/
/* Is there something in a place of a list? */
int EXPORT oltinvslt(          /* is a place of the list used?         */
                     int who,  /*   user number, or -9999 for spoils   */
                     int slot) /*   the place, 0 to 19                 */
#endif
{
  if (who == -9999) {
    if (VDA->spoils_item[slot] != 0) {
      return (1);
    } else {
      return (0);
    }
  } else {
    if (VDAOF(who)->plr.inventory[slot] != 0) {
      return (1);
    } else {
      return (0);
    }
  }
}

#ifdef GCWINNT
/*
Has the user's pack a free place?  1 when one of the twenty places
(player.inventory) holds nothing, else 0.
*/
SHORT EXPORT oltinvrom(          /* room in the pack?                    */
                     SHORT unum) /*   user number                        */
#else
/*
Has the user's pack a free place?  1 when one of the twenty places
(player.inventory) holds nothing, else 0.
*/
int EXPORT oltinvrom(          /* room in the pack?                    */
                     int unum) /*   user number                        */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  for (i = 0; i < 20; i++) {
    if (VDAOF(unum)->plr.inventory[i] == 0) {
      return (1);
    }
  }
  return (0);
}

#ifdef GCWINNT
/*
What is in a place of a list: the spoils (vda.spoils_item of the user's
record) when the first argument is -9999, else the pack (player.inventory) of
that user.
*/
/* What is in a place of a list. */
SHORT EXPORT oltinvpic(          /* what is in the place?                */
                     SHORT who,  /*   user number, or -9999 for spoils   */
                     SHORT slot) /*   the place, 0 to 19                 */
#else
/*
What is in a place of a list: the spoils (vda.spoils_item of the user's
record) when the first argument is -9999, else the pack (player.inventory) of
that user.
*/
/* What is in a place of a list. */
int EXPORT oltinvpic(          /* what is in the place?                */
                     int who,  /*   user number, or -9999 for spoils   */
                     int slot) /*   the place, 0 to 19                 */
#endif
{
  if (who == -9999) {
    return (VDA->spoils_item[slot]);
  }
  return (VDAOF(who)->plr.inventory[slot]);
}

#ifdef GCWINNT
/*
A place of a list is emptied.  Spoils (-9999): the place of vda.spoils_item is
set to 0.  A pack: when it held a shot (above 4000) the count of that shot
(player.ammo_qty) is also cleared, then the place (player.inventory) is set to
0.
*/
#else
/*
A place of a list is emptied.  Spoils (-9999): the place of vda.spoils_item is
set to 0.  A pack: when it held a shot (above 4000) the count of that shot
(player.ammo_qty) is also cleared, then the place (player.inventory) is set to
0.
*/
#endif
/* A place of a list is emptied. */
void EXPORT oltinvdel(          /* empty a place of the list            */
#ifdef GCWINNT
                      SHORT who,  /*   user number, or -9999 for spoils   */
                      SHORT slot) /*   the place, 0 to 19                 */
#else
                      int who,  /*   user number, or -9999 for spoils   */
                      int slot) /*   the place, 0 to 19                 */
#endif
{
  if (who == -9999) {
    VDA->spoils_item[slot] = 0;
  } else {
    if (VDAOF(who)->plr.inventory[slot] > 4000) {
      VDAOF(who)->plr.ammo_qty[VDAOF(who)->plr.inventory[slot] - 4000] = 0;
    }
    VDAOF(who)->plr.inventory[slot] = 0;
  }
}

#ifdef GCWINNT
/*
A thing is put in a user's pack.  A shot (4000 up to 4999) that the user
already has (olthavitm) only has its count raised elsewhere, so nothing is
added; any other thing goes in the first empty place of the twenty
(player.inventory).
*/
#else
/*
A thing is put in a user's pack.  A shot (4000 up to 4999) that the user
already has (olthavitm) only has its count raised elsewhere, so nothing is
added; any other thing goes in the first empty place of the twenty
(player.inventory).
*/
#endif
/* A thing is put in a user's pack. */
void EXPORT oltinvadd(           /* put a thing in the pack              */
#ifdef GCWINNT
                      SHORT unum,  /*   user number                        */
                      SHORT thing) /*   item, weapon or shot number        */
#else
                      int unum,  /*   user number                        */
                      int thing) /*   item, weapon or shot number        */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  if (thing > 3999 && thing < 5000) {
    if (olthavitm(unum, thing)) {
      return;
    }
  }
  for (i = 0; i < 20; i++) {
    if (VDAOF(unum)->plr.inventory[i] == 0) {
      VDAOF(unum)->plr.inventory[i] = thing;
      break;
    }
  }
}

#ifdef GCWINNT
/*
Dead monsters are brought back, one world at a time (world reenter_world, 0 to
19, one per call).  Only when porthole_clock is 0, each of the 40 monsters of
the world is looked at: one that is no longer in its world (monster.map_world
differs) but is still a real monster (monster.kind is not 0) is read again
from the monster file (getbtv) and copied over the cache record; a creature
with a weapon above 6 (monster.weapon_num) gets the last place of its load
(carried[19]) set to 2000 plus that weapon number, a weapon item.  If a player
who is in the game stands in the area of its place (oltinarea on its row
monster.map_row, column monster.map_col and world monster.map_world) the
monster stays dead (monster.map_world = -1) for now.  Then the next world is
taken, wrapping at 20.
*/
#else
/*
Dead monsters are brought back, one world at a time (world reenter_world, 0 to
19, one per call).  Only when porthole_clock is 0, each of the 40 monsters of
the world is looked at: one that is no longer in its world (monster.map_world
differs) but is still a real monster (monster.kind is not 0) is read again
from the monster file (getbtv) and copied over the cache record; a creature
with a weapon above 6 (monster.weapon_num) gets the last place of its load
(carried[19]) set to 2000 plus that weapon number, a weapon item.  If a player
who is in the game stands in the area of its place (oltinarea on its row
monster.map_row, column monster.map_col and world monster.map_world) the
monster stays dead (monster.map_world = -1) for now.  Then the next world is
taken, wrapping at 20.
*/
#endif
/* Dead monsters are brought back, one world at a time (world reenter_world,
 * 0 to 19, one per call). */
void EXPORT oltrenter(void) /* bring the dead monsters back         */
{
#ifdef GCWINNT
  SHORT i;    /* monster of the world, 0 to 39        */
  SHORT j;    /* user number                          */
  /* (sic) Force the original reload and register lifetime. */
  volatile SHORT seen; /* 1 when a player is near              */
#else
  int i;    /* monster of the world, 0 to 39        */
  int j;    /* user number                          */
  int seen; /* 1 when a player is near              */
#endif

  if (porthole_clock == 0) {
#ifndef GCWINNT
    log_line_to_file(spr("Re-Entering monsters: World %d\n", reenter_world));
#endif
    setbtv(monster_btv);
    /* the 40 monsters of this world */
    for (i = 0; i < 40; i++) {
      cur_monster = monster_record_by_world(reenter_world, i);
      if (cur_monster->map_world != reenter_world && cur_monster->kind != 0) {
#ifndef GCWINNT
        log_line_to_file(spr("Monster %d Re-entered\n", i));
#endif
        /* read it from the file and copy it over the cache */
#ifdef GCWINNT
        getbtv(&monster_rec, cur_monster, 0, 5);
#else
        geqbtv(&monster_rec, cur_monster, 0);
#endif
        memcpy(cur_monster, &monster_rec, 200);
        if (cur_monster->weapon_num > 6) {
          cur_monster->carried[19] = cur_monster->weapon_num + 2000;
        }
        /* is a player in the game near its place? */
        seen = 0;
        for (j = 0; j < nterms; j++) {
          if (oltingame(j)) {
            if (oltinarea(j, monster_rec.map_row, monster_rec.map_col,
                          monster_rec.map_world)) {
              seen = 1;
            }
          }
        }
        if (seen == 1) {
          cur_monster->map_world = -1;
        }
      }
    }
    /* on to the next world, wrapping at 20 */
    reenter_world++;
    if (reenter_world == 20) {
      reenter_world = 0;
    }
  }
}

#ifdef GCWINNT
/*
The player boards a horse (command).  He must not be on a horse already
(player.on_horse is 1) or on a boat (player.on_boat is 1).  The eight squares
round him are tried in turn (north, east, south, west, then the four corners,
by the number in dir) as long as they are on the map (rows 0 to 47, columns 0
to 157); the first that has a monster on it (oltchekonm) and whose monster
kind (monster.kind) is 27, the horse, is taken.  When none of the eight has a
horse he is told so.  Otherwise the horse flag (player.on_horse) is set, the
horse's monster slot is kept in player.horse_slot, the horse is taken off the
map (world monster.map_world is -1 and its place is updated), the map is
redrawn and the player is told that he boarded.
*/
#else
/*
The player boards a horse (command).  He must not be on a horse already
(player.on_horse is 1) or on a boat (player.on_boat is 1).  The eight squares
round him are tried in turn (north, east, south, west, then the four corners,
by the number in dir) as long as they are on the map (rows 0 to 47, columns 0
to 157); the first that has a monster on it (oltchekonm) and whose monster
kind (monster.kind) is 27, the horse, is taken.  When none of the eight has a
horse he is told so.  Otherwise the horse flag (player.on_horse) is set, the
horse's monster slot is kept in player.horse_slot, the horse is taken off the
map (world monster.map_world is -1 and its place is updated), the map is
redrawn and the player is told that he boarded.
*/
#endif
/* The player boards a horse (command). */
void EXPORT oltboahrs(void) /* get on a horse (command)             */
{
#ifdef GCWINNT
  SHORT dir; /* which square round him, 0 to 7       */
  SHORT row; /* map row being examined */
  SHORT col; /* map column being examined */
  SHORT slot; /* the monster slot of the horse        */
#else
  int dir; /* which square round him, 0 to 7       */
  int row; /* map row being examined */
  int col; /* map column being examined */
  int slot; /* the monster slot of the horse        */
#endif

  dir = 0;
  /* he may not be on a horse or on a boat already */
  if (VDA->plr.on_horse == 1) {
    oltprnmsg(usrnum, "You are already on a horse!");
  } else if (VDA->plr.on_boat == 1) {
    oltprnmsg(usrnum, "You are on a boat, you can not board a horse!");
  } else {
    /* try the eight squares round him in turn */
    while (dir != 8) {
      row = VDA->plr.map_row;
      col = VDA->plr.map_col;
      /* the square of this direction */
      if (dir == 0) {
        row--;
      }
      if (dir == 1) {
        col++;
      }
      if (dir == 2) {
        row++;
      }
      if (dir == 3) {
        col--;
      }
      if (dir == 4) {
        row--;
        col++;
      }
      if (dir == 5) {
        row++;
        col++;
      }
      if (dir == 6) {
        row++;
        col--;
      }
      if (dir == 7) {
        row--;
        col--;
      }
      if (row >= 0 && row <= 47 && col >= 0 && col <= 157) {
        if (oltchekonm(row, col, VDA->plr.map_world)) {
          slot = -(oltmonnum(row, col, VDA->plr.map_world) + 1);
          cur_monster = monster_record_by_slot(slot);
          if (cur_monster->kind == 27) {
            break;
          }
        }
      }
      dir++;
    }
    /* no horse found, or the horse found is taken */
    if (dir == 8) {
      setmem(text_buf, 100, 0);
      strcpy(text_buf,
             "\x1b[31mThere is no horse "
             "around to board!");
      oltprnmsg(usrnum, text_buf);
    } else {
      /* on the horse: the horse leaves the map */
      VDA->plr.on_horse = 1;
      VDA->plr.horse_slot = slot;
      cur_monster = monster_record_by_slot(slot);
      cur_monster->map_world = -1;
      oltupdmon(cur_monster->map_row, cur_monster->map_col,
                cur_monster->map_row, cur_monster->map_col, -1, -(slot + 1));
      /* redraw the map */
      oltdismap();
      oltprnmsg(usrnum, "\x1b[35mYou just boarded a horse.");
    }
  }
}

#ifdef GCWINNT
/*
The player makes his horse gallop or stop (command).  The scratch message text
is cleared first.  A player who is not on a horse (player.on_horse is 0) is
told so.  Otherwise the gallop flag (player.galloping) is turned by abs(x-1)
and the player is told that the horse gallops (the flag is now 1) or has
stopped.
*/
/* The player makes his horse gallop or stop (command). */
void oltgallup(void)
#else
/*
The player makes his horse gallop or stop (command).  The scratch message text
is cleared first.  A player who is not on a horse (player.on_horse is 0) is
told so.  Otherwise the gallop flag (player.galloping) is turned by abs(x-1)
and the player is told that the horse gallops (the flag is now 1) or has
stopped.
*/
/* The player makes his horse gallop or stop (command). */
void EXPORT oltgallup(void) /* make the horse gallop or stop        */
#endif
{
  setmem(text_buf, 100, 0);
  if (VDA->plr.on_horse == 0) {
    strcpy(text_buf, "\x1b[31mYou are not on a horse!");
#ifdef GCWINNT
    oltprnmsg(usrnum, text_buf);
    return;
#endif
  } else {
    VDA->plr.galloping = abs(VDA->plr.galloping - 1);
    if (VDA->plr.galloping == 1) {
      strcpy(text_buf,
             "\x1b[36mWith a kick of your heels, "
             "you get your horse to gallup!");
#ifdef GCWINNT
      oltprnmsg(usrnum, text_buf);
      return;
#endif
    } else {
      strcpy(text_buf, "\x1b[36mThe horse has now stopped galluping.");
    }
  }
  oltprnmsg(usrnum, text_buf);
}

#ifdef GCWINNT
/*
The player jumps off the horse he is riding.  The scratch message text is
cleared first.  A player who is not on a horse (the horse flag,
player.on_horse, is 0) is told so.  Otherwise the horse's slot
(player.horse_slot) is remembered and the horse flags (player.on_horse,
player.horse_slot, player.galloping) are cleared; the horse becomes a monster
on the map again at the player's place (row player.map_row, column
player.map_col, world player.map_world), which is also its home, the map is
redrawn and the player is told that he jumped off.
*/
#else
/*
The player jumps off the horse he is riding.  The scratch message text is
cleared first.  A player who is not on a horse (the horse flag,
player.on_horse, is 0) is told so.  Otherwise the horse's slot
(player.horse_slot) is remembered and the horse flags (player.on_horse,
player.horse_slot, player.galloping) are cleared; the horse becomes a monster
on the map again at the player's place (row player.map_row, column
player.map_col, world player.map_world), which is also its home, the map is
redrawn and the player is told that he jumped off.
*/
#endif
/* The player jumps off the horse he is riding. */
void EXPORT oltjumpof(void) /* get off the horse (command)          */
{
#ifdef GCWINNT
  SHORT slot; /* the horse's monster slot             */
#else
  int slot; /* the horse's monster slot             */
#endif

  setmem(text_buf, 100, 0);
  if (VDA->plr.on_horse == 0) {
    strcpy(text_buf, "\x1b[31mYou are not on a horse!");
    oltprnmsg(usrnum, text_buf);
  } else {
    slot = VDA->plr.horse_slot;
    VDA->plr.horse_slot = 0;
    VDA->plr.galloping = 0;
    VDA->plr.on_horse = 0;
    strcpy(text_buf, "\x1b[36mYou are now off of your horse.");
    oltprnmsg(usrnum, text_buf);
    cur_monster = monster_record_by_slot(slot);
    cur_monster->map_row = VDA->plr.map_row;
    cur_monster->map_col = VDA->plr.map_col;
    cur_monster->map_world = VDA->plr.map_world;
    cur_monster->home_row = cur_monster->map_row;
    cur_monster->home_col = cur_monster->map_col;
    cur_monster->home_world = cur_monster->map_world;
    oltupdmon(-1, -1, cur_monster->map_row, cur_monster->map_col,
              cur_monster->map_world, -(slot + 1));
    oltdismap();
    oltprnmsg(usrnum, "\x1b[35mYou just jumped off of your horse.");
  }
}

#ifdef GCWINNT
/*
Part of the jail routines: the user's echo is switched on (btuech), the
screen-state word (vda.screen_up) is cleared, the user's mode is set to 14
(btumil) and message 84 is printed with its number kept in vda.last_msg.
*/
#else
/*
Part of the jail routines: the user is put in line input (text_input_on), the
screen-state word (vda.screen_up) is cleared, the user's mode is set to 14
(btumil) and message 84 is printed with its number kept in vda.last_msg.
*/
#endif
/* Part of the jail routines. */
STATIC void reset_input_mode(void) /* back to the plain screen             */
{
#ifdef GCWINNT
  line_input_on();
#else
  text_input_on();
#endif
  VDA->screen_up = 0;
  btumil(usrnum, 14);
  prfmsg(VDA->last_msg = 84);
}

#ifdef GCWINNT
/*
The player has typed a spell word.  The word is looked up in the spell table
(50 spells).  The player must know the spell (its flag byte, player.spell_qty
plus the spell number, is above 0), have the magical power
(player.magic_power, at least twice the spell's spell.level plus 5) and the
wisdom (player.wisdom, at least the spell's wis_needed).  The chance roll (0
to 99) must not exceed the player's level (player.level) minus the spell's
spell.level plus 40.  A spell with spell.aim equal to 0 is cast at once
through its routine and the answer is 1.  Any other spell is remembered in the
user's record (vda.spell_num) and its spell.aim plus 1 is answered, for the
caller to ask for a target.  A failure prints its reason and answers 0 (the
power failure answers 1).
*/
/* The player has typed a spell word. */
STATIC SHORT try_cast_typed_spell(SHORT unum) /* try to cast the spell typed */
#else
/*
The player has typed a spell word.  The word is looked up in the spell table
(50 spells).  The player must know the spell (its flag byte, player.spell_qty
plus the spell number, is above 0), have the magical power
(player.magic_power, at least twice the spell's spell.level plus 5) and the
wisdom (player.wisdom, at least the spell's wis_needed).  The chance roll (0
to 99) must not exceed the player's level (player.level) minus the spell's
spell.level plus 40.  A spell with spell.aim equal to 0 is cast at once
through its routine and the answer is 1.  Any other spell is remembered in the
user's record (vda.spell_num) and its spell.aim plus 1 is answered, for the
caller to ask for a target.  A failure prints its reason and answers 0 (the
power failure answers 1).
*/
/* The player has typed a spell word. */
STATIC int try_cast_typed_spell(int unum) /* try to cast the spell typed */
#endif
{
  char word[15]; /* the word the user typed              */
#ifdef GCWINNT
  SHORT i;         /* spell number                         */
  SHORT chance;    /* the chance of success                */
#else
  int i;         /* spell number                         */
  int chance;    /* the chance of success                */
#endif

  rstrin();
  setmem(word, 15, 0);
  strcpy(word, input);
  /* look the word up among the 50 spells */
  for (i = 0; i < 50; i++) {
    if (sameas(spell[i].name, word)) {
      /* the player must know the spell */
      if (VDAOF(unum)->plr.spell_qty[i] > 0) {
        /* the magical power (player.magic_power) must cover the
           cost */
#ifdef GCWINNT
        if (VDAOF(unum)->plr.magic_power >= spell[i].level * 2 + 10) {
#else
        if (VDAOF(unum)->plr.magic_power >= (spell[i].level + 5) * 2) {
#endif
          /* and the wisdom (player.wisdom) must be enough */
          if (VDAOF(unum)->plr.wisdom < spell[i].wis_needed) {
            oltprnmsg(unum,
                      "\x1b[35mYou are not wise enough "
                      "to cast this spell!");
            return (0);
          }
          /* the spell is used up once, its power is paid */
          VDAOF(unum)->plr.spell_qty[i] += -1;
#ifdef GCWINNT
          VDAOF(unum)->plr.magic_power -= spell[i].level * 2 + 10;
#else
          VDAOF(unum)->plr.magic_power -= (spell[i].level + 5) * 2;
#endif
          /* the chance of success: level, spell, 40 */
          chance = VDAOF(unum)->plr.level - spell[i].level + 40;
#ifdef GCWINNT
          if (random(100) > chance) {
#else
          if ((int)((long)rand() * 100 / 32768L) > chance) {
#endif
            oltprnmsg(unum,
                      "\x1b[35mSpell casting attempt "
                      "has failed!");
            return (0);
          }
          if (spell[i].aim == 0) {
            /* no target needed: cast it now */
            oltprnmsg(unum,
                      "\x1b[35mYou raise your hands "
                      "in the air and!");
            spell[i].routine(unum);
          } else {
            /* a target is needed: remember the spell */
            VDA->spell_num = i;
            return (spell[i].aim + 1);
          }
        } else {
          oltprnmsg(unum,
                    "\x1b[35mYou do not have "
                    "enough magical power!");
        }
        return (1);
      }
      break;
#ifndef GCWINNT
    } else {
      continue;
#endif
    }
  }
  oltprnmsg(unum,
            "\x1b[35mYou raise your hands in the air "
            "and nothing happens!");
  return (0);
}

#ifdef GCWINNT
/*
A monster casts a spell.  The monster in hand (cur_monster) has a delay
counter (monster.nospell_time): while it is above 0 the counter is lowered and
nothing happens.  Otherwise a number 0 to 3 is rolled and, for three kinds of
monster (11, 18 and 45), a spell number is answered: 29 or 15 when the roll is
under 2, and for kind 45 28 on a roll of 1 and 33 on a roll of 2.  The answer
0 means no spell.
*/
/* A monster casts a spell. */
SHORT EXPORT oltmonspl(SHORT kind) /* the spell a monster casts, or 0      */
#else
/*
A monster casts a spell.  The monster in hand (cur_monster) has a delay
counter (monster.nospell_time): while it is above 0 the counter is lowered and
nothing happens.  Otherwise a number 0 to 3 is rolled and, for three kinds of
monster (11, 18 and 45), a spell number is answered: 29 or 15 when the roll is
under 2, and for kind 45 28 on a roll of 1 and 33 on a roll of 2.  The answer
0 means no spell.
*/
/* A monster casts a spell. */
int EXPORT oltmonspl(int kind) /* the spell a monster casts, or 0      */
#endif
{
#ifdef GCWINNT
  SHORT roll; /* 0 to 3                               */
#else
  int roll; /* 0 to 3                               */
#endif

  if (cur_monster->nospell_time != 0) {
    cur_monster->nospell_time--;
#ifdef GCWINNT
    return (0);
#endif
  } else {
#ifdef GCWINNT
    roll = random(4);
#else
    roll = (int)((long)rand() * 4 / 32768L);
#endif
    switch (kind) {
      case 11:
        if (roll < 2) {
          return (29);
        }
        return (0);
      case 18:
        if (roll < 2) {
          return (15);
        }
        return (0);
      case 45:
        if (roll == 1) {
          return (28);
        }
        if (roll == 2) {
          return (33);
        }
#ifdef GCWINNT
        return (0);
#else
        break;
#endif
    }
  }
  return (0);
}

#ifdef GCWINNT
/*
The registration check, asked at start-up and each time a player comes in.
It hands the activation code of the options file, the registration number of
the system and the module's product number to the DialSoft check and returns
its answer: 256 registered, 0 expired, else the days left of the trial.
*/
/*
Run reggam.
*/
SHORT EXPORT reggam(void) /* registered, or days left of the trial */
#else
/*
The registration check of the module (exported as reggam).  It hands the
ACTCOD option, the board's registration number (bturno) and DialSoft's number
for this product to check_code, and answers REGISTERED, or the days left of
the 15-day trial; 0 means the trial is over, and the input routine then
refuses entry.
*/
/* The registration check of the module (exported as reggam). */
int EXPORT reggam(void) /* 1 if registered or activated, else 0 */
#endif
{
#ifdef GCWINNT
  return (check_activation(entered_code, bturno, DIALSOFT_PRODUCT));
#else
  return (check_code(reg_code, bturno, 12));
#endif
}

#ifdef GCWINNT
/*
The player has asked for the information screen (the help).  The menu
number is set to 1, the first help message is shown, then the help text
chosen by that number (HELP is the first of them), and the user goes on in
state 31.
*/
#else
/*
The player has asked for the information screen (the help).  The menu
number is set to 1, the first help message is shown, then the help text
chosen by that number (HELP is the first of them), and the user goes on in
state 31.
*/
#endif
/* The player has asked for the information screen (the help). */
void EXPORT oltinform(void) /* show the information screen          */
{
  VDA->choice = 1;
  prfmsg(HELPSC);
  prfmsg(HELP + VDA->choice);
  usrptr->substt = 31;
}

#ifdef GCWINNT
/*
An empty routine that nothing calls.
*/
#else
/*
An empty routine that nothing calls.
*/
#endif
STATIC void empty_unused_routine(void) /* empty, never called */
{}

#ifdef GCWINNT
/*
A message was injected for a user who is in state 123 (the chat or message
state of this game).  The text in the print buffer is cut into lines of at
most 75 characters at its spaces and printed by oltprnmsg: control
characters become spaces, a carriage return or a line feed ends a line.
When the user has no screen split (vda.panel_up is 0), the five lines kept for
the screen (vda.msg_line, 100 bytes each) are also sent to the user's terminal
at rows 19 to 23, cursor saved before and restored after.  The text
for the caller is left in the print buffer.
*/
/* A message was injected for a user who is in state 123 (the chat or
 * message state of this game). */
short olt_injoth(void)
#else
/*
A message was injected for a user who is in state 123 (the chat or message
state of this game).  The text in the print buffer is cut into lines of at
most 75 characters at its spaces and printed by oltprnmsg: control
characters become spaces, a carriage return or a line feed ends a line.
When the user has no screen split (vda.panel_up is 0), the five lines kept for
the screen (vda.msg_line, 100 bytes each) are also sent to the user's terminal
at rows 19 to 23, cursor saved before and restored after.  The text
for the caller is left in the print buffer.
*/
/* A message was injected for a user who is in state 123 (the chat or
 * message state of this game). */
int olt_injoth(void) /* "injoth" routine of this module      */
#endif
{
  char* p;
#ifdef GCWINNT
  SHORT saved;
  SHORT i;
  SHORT n;
#else
  int saved;
  int i;
  int n;
#endif

#ifdef GCWINNT
  
  if ((*usroff(othusn)).substt != GAME) {
#else
  /* only for a user who is waiting in state 123 */
  if (user[othusn].substt != 123) {
#endif
    return (0);
  }
  strncpy(vdatmp, prfbuf, vdasiz - 1);
  vdatmp[vdasiz - 1] = 0;
#ifdef GCWINNT
  
#else
  /* keep the user's vda.panel_up and set it to 1 while the text is cut */
#endif
  saved = VDAOF(othusn)->panel_up;
  VDAOF(othusn)->panel_up = 1;
  stpans(prfbuf);
#ifdef GCWINNT
  
#else
  /* control characters other than CR and LF become spaces */
#endif
  n = strlen(prfbuf);
  for (i = 0; i < n; i++) {
    if (prfbuf[i] < ' ' && prfbuf[i] != '\r' && prfbuf[i] != '\n') {
      prfbuf[i] = ' ';
    }
  }
#ifdef GCWINNT
  
#else
  /* cut the text into lines of at most 75 characters: the first word
     starts the line */
#endif
  p = prfbuf;
  setmem(text_buf, 100, 0);
  n = oltworlen(p);
  strncat(text_buf, p, n);
  while (*p != '\0') {
    switch (*p) {
      case ' ':
#ifdef GCWINNT
        
#else
        /* a space: the next word goes on this line if it fits */
#endif
        p++;
        n = oltworlen(p);
        if (n + 1 + strlen(text_buf) > 75) {
          oltprnmsg(othusn, text_buf);
          setmem(text_buf, 100, 0);
          while (*p == ' ' || *p == '\r' || *p == '\n') {
            p++;
          }
          strncat(text_buf, p, n);
        } else {
          strcat(text_buf, " ");
          strncat(text_buf, p, n);
        }
        break;
      case '\r':
      case '\n':
#ifdef GCWINNT
        
#else
        /* a line end: print the line and start another */
#endif
        p++;
        oltprnmsg(othusn, text_buf);
        setmem(text_buf, 100, 0);
        while (*p == ' ' || *p == '\r' || *p == '\n') {
          p++;
        }
#ifdef GCWINNT
        if (*p != '\0') {
          n = oltworlen(p);
          strncat(text_buf, p, n);
#else
        if (*p == '\0') {
          break;
#endif
        }
#ifndef GCWINNT
        n = oltworlen(p);
        strncat(text_buf, p, n);
#endif
        break;
      default:
        p++;
    }
  }
#ifdef GCWINNT
  
#else
  /* give the user's vda.panel_up back; 0 means no screen split */
#endif
  VDAOF(othusn)->panel_up = saved;
  if (VDAOF(othusn)->panel_up == 0) {
#ifdef GCWINNT
    
#else
    /* put the five screen lines after the text, in the print buffer */
#endif
    prfptr = prfbuf + strlen(prfbuf);
#ifdef GCWINNT
    *++prfptr = '\0';
#else
    prfptr++;
    *prfptr = '\0';
#endif
    strcat(prfptr, "\x1b[s\x07");
    for (i = 0; i < 5; i++) {
#ifdef GCWINNT
      strcat(prfptr, spr("\x1b[%hd;1H\x1b[K", i + 19));
#else
      strcat(prfptr, spr("\x1b[%d;1H\x1b[K", i + 19));
#endif
      strcat(prfptr, VDAOF(othusn)->msg_line[i]);
    }
    strcat(prfptr, "\x1b[u");
#ifdef GCWINNT
    
#else
    /* send the whole to the user's channel and drop what was
       queued in the print buffer */
#endif
    btuxct(othusn, strlen(prfptr), prfptr);
    clrprf();
  }
  prf(vdatmp);
  return (1);
}

#ifdef GCWINNT
/*
The length of the first word of a text: the characters up to a zero, a
space, a carriage return or a line feed.
*/
SHORT EXPORT oltworlen(            /* length of the first word of a text   */
#else
/*
The length of the first word of a text: the characters up to a zero, a
space, a carriage return or a line feed.
*/
int EXPORT oltworlen(            /* length of the first word of a text   */
#endif
                     char* text) /*   the text                           */
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  for (i = 0;
       text[i] != '\0' && text[i] != ' ' && text[i] != '\r' && text[i] != '\n';
       i++) {
  }
  return (i);
}

#ifdef GCWINNT
/*
The player has gained a level: five times, one of the six abilities is chosen
at random and raised by one (never above 99), and the new value is shown with
the message of that ability.  The chance is rand()*6/32768, so each ability
has the same chance; the player's abilities are player.strength strength,
player.wisdom wisdom, player.intelligence intelligence, player.dexterity
dexterity, player.constitution constitution and player.charisma charisma.
*/
/* The player has gained a level. */
void oltuplev(          
                     SHORT unum)
#else
/*
The player has gained a level: five times, one of the six abilities is chosen
at random and raised by one (never above 99), and the new value is shown with
the message of that ability.  The chance is rand()*6/32768, so each ability
has the same chance; the player's abilities are player.strength strength,
player.wisdom wisdom, player.intelligence intelligence, player.dexterity
dexterity, player.constitution constitution and player.charisma charisma.
*/
/* The player has gained a level. */
void EXPORT oltuplev(          /* raise abilities at random            */
                     int unum) /*   the user number                    */
#endif
{
#ifdef GCWINNT
  SHORT i;
  SHORT k;
#else
  int i;
  int k;
#endif

#ifdef GCWINNT
  
#else
  /* five times: pick one of six abilities, 0 to 5 */
#endif
  for (i = 0; i < 5; i++) {
#ifdef GCWINNT
    k = random(6);
#else
    k = (long)rand() * 6 / 32768L;
#endif
    switch (k) {
      case 0:
#ifdef GCWINNT
        
#else
        /* strength: raise it unless it is already 99, show it */
#endif
        if (VDAOF(unum)->plr.strength != 99) {
#ifdef GCWINNT
          VDAOF(unum)->plr.strength += 1L;
#else
          VDAOF(unum)->plr.strength++;
#endif
        }
        prfmsg(UPDSTR, VDAOF(unum)->plr.strength);
        break;
      case 1:
#ifdef GCWINNT
        
#else
        /* constitution (player.constitution) */
#endif
        if (VDAOF(unum)->plr.constitution != 99) {
#ifdef GCWINNT
          VDAOF(unum)->plr.constitution += 1L;
#else
          VDAOF(unum)->plr.constitution++;
#endif
        }
        prfmsg(UPDCON, VDAOF(unum)->plr.constitution);
        break;
      case 2:
#ifdef GCWINNT
        
#else
        /* dexterity (player.dexterity) */
#endif
        if (VDAOF(unum)->plr.dexterity != 99) {
#ifdef GCWINNT
          VDAOF(unum)->plr.dexterity += 1L;
#else
          VDAOF(unum)->plr.dexterity++;
#endif
        }
        prfmsg(UPDDEX, VDAOF(unum)->plr.dexterity);
        break;
      case 3:
#ifdef GCWINNT
        
#else
        /* charisma */
#endif
        if (VDAOF(unum)->plr.charisma != 99) {
#ifdef GCWINNT
          VDAOF(unum)->plr.charisma += 1L;
#else
          VDAOF(unum)->plr.charisma++;
#endif
        }
        prfmsg(UPDCHA, VDAOF(unum)->plr.charisma);
        break;
      case 4:
#ifdef GCWINNT
        
#else
        /* wisdom (player.wisdom) */
#endif
        if (VDAOF(unum)->plr.wisdom != 99) {
#ifdef GCWINNT
          VDAOF(unum)->plr.wisdom += 1L;
#else
          VDAOF(unum)->plr.wisdom++;
#endif
        }
        prfmsg(UPDWIS, VDAOF(unum)->plr.wisdom);
        break;
      case 5:
#ifdef GCWINNT
        
#else
        /* intelligence (player.intelligence) */
#endif
        if (VDAOF(unum)->plr.intelligence != 99) {
#ifdef GCWINNT
          VDAOF(unum)->plr.intelligence += 1L;
#else
          VDAOF(unum)->plr.intelligence++;
#endif
        }
        prfmsg(UPDINT, VDAOF(unum)->plr.intelligence);
        break;
    }
  }
}

#ifdef GCWINNT
/*
The user chooses "play" from the menu.  The answer of the character check
decides: 0 sends a new user to make a character, 1 starts the game with
the character (vda.char_pick is set to 1), and anything else (a character that
cannot be used) shows the creation message, clears the character part of
the user's record, shows the character and goes back to choosing one.
*/
#else
/*
The user chooses "play" from the menu.  The answer of the character check
decides: 0 sends a new user to make a character, 1 starts the game with
the character (vda.char_pick is set to 1), and anything else (a character that
cannot be used) shows the creation message, clears the character part of
the user's record, shows the character and goes back to choosing one.
*/
#endif
/* The user chooses "play" from the menu. */
void EXPORT oltplay(void) /* start of play                        */
{
#ifdef GCWINNT
  SHORT r;
#else
  int r;
#endif

  r = oltmancha(usaptr);
  if (r == 0) {
    oltmakcha();
  } else if (r == 1) {
    VDA->char_pick = 1;
    oltbegin();
  } else {
    prfmsg(CREATE);
    outprf(usrnum);
    setmem(vdaptr, sizeof(struct player), 0);
    oltprncha();
    prfmsg(usrptr->substt = PIKCHA);
  }
}

#ifdef GCWINNT
/*
A percentage figured from the charisma (player.charisma): the last of the
fifteen option words (index 14) is the base, and the charisma is taken as a
percentage of the distance from the base up to 100.
*/
/* A percentage figured from the charisma (player.charisma). */
SHORT EXPORT oltfigpct(void) /* percentage from the charisma         */
#else
/*
A percentage figured from the charisma (player.charisma): the last of the
fifteen option words (index 14) is the base, and the charisma is taken as a
percentage of the distance from the base up to 100.
*/
/* A percentage figured from the charisma (player.charisma). */
int EXPORT oltfigpct(void) /* percentage from the charisma         */
#endif
{
  long pct; /* percentage used in the calculation */

  pct = 100 - option_words[14];
  pct = pct * VDA->plr.charisma / 100;
  pct = pct + option_words[14];
  return (pct);
}

#ifdef GCWINNT
/*
Back to typed lines: echo on, RETURN ends a line, and the output pauses.
*/
/*
Run line input on.
*/
void line_input_on(void) /* the next answer is a typed line      */
#else
/*
Puts the user's channel in the state for typing a line of text: echo on,
carriage return ends the line, the usual output pause and no trigger count.
*/
void text_input_on(void) /* line input with echo                 */
#endif
{
  echon();
#ifdef GCWINNT
  btutrm(usrnum, '\r');
#else
  btutrm(usrnum, 13);
#endif
  btupbc(usrnum, 20);
  btutrg(usrnum, 0);
  rstrxf();
}

#ifdef GCWINNT
/*
Single keys for the game: no line end, no pause, no echo, and every typed
character is handed over as it comes.
*/
/*
Run key input on.
*/
void key_input_on(void) /* the next answers are single keys     */
#else
/*
Puts the user's channel in the state for single keys: no XON/XOFF, every
character is handed over at once, no output pause and no echo.
*/
void key_input_on(void) /* single keys without echo             */
#endif
{
  btuxnf(usrnum, 0, 0);
  btutrg(usrnum, 255);
  btutrm(usrnum, 0);
  btupbc(usrnum, 0);
  btucpc(usrnum, 0);
  btuech(usrnum, 0);
}
