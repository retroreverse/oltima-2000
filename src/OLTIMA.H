/***************************************************************************
 *                                                                         *
 *   OLTIMA.H                                                              *
 *                                                                         *
 *   Oltima 2000 1.01, a role-playing game module for The Major BBS.  The  *
 *   module is built from eight source objects: OLTMAIN (the start-up,     *
 *   the module block, the input routine, the registration and activation  *
 *   code check, the status line, the map, the characters, monsters and    *
 *   combat, and the variables the other objects share), OLTMAGIC (the     *
 *   spells, items, shops, stealing, jail, ports and bank), and the six    *
 *   small caches OLTMON1-3 (monsters) and OLTMAP1-3 (maps).  This header  *
 *   holds what they share: the record layouts, the variables more than    *
 *   one object uses, the prototypes of every function called from another *
 *   object, and the tables of game data that OLTMAIN and OLTMAGIC both    *
 *   start with.                                                           *
 *                                                                         *
 *   The exported functions have the original's names; every other name    *
 *   says what the code does with the thing, taken from its uses and from  *
 *   the game's messages.  The prototypes take their parameter names from  *
 *   the function definitions.  A record field that no code reads (the     *
 *   unused bytes at the end of a record, a value only stored once) keeps  *
 *   the name unk_ and its offset, and its comment says so.                *
 *                                                                         *
 *   Include order for the C files: "gcomm.h", "majorbbs.h", "oltima.h",   *
 *   "ttiolt.h".  OLTMAIN.C defines OLTMAIN_OWNER before this include: it  *
 *   then defines the data tables, the module block and (itself) the       *
 *   variables below.  OLTMAGIC.C defines OLTMAGIC_TABLES and gets the     *
 *   same tables without the module block.  The other objects get neither. *
 *                                                                         *
 ***************************************************************************/

#ifndef OLTIMA_H
#define OLTIMA_H

/*--- records --------------------------------------------------------------*/

/*
Reaching the volatile record.  The kernel keeps one struct vda per user
(dclvda(sizeof(struct vda)), called at 2:3084 in _OLTMEMORY).  The current
user's is vdaptr, any user's is vdaoff(unum); both are plain char pointers in
the SDK header, so the module reads them through these two macros.  The
original reloaded the pointer for every field it touched (the code calls
vdaoff once per statement), which is what these macros give.
*/
#define VDA ((struct vda*)vdaptr)
#define VDAOF(unum) ((struct vda*)vdaoff(unum))

/*
The monster record, 200 bytes: one record of TTIOLTMN.DAT (opnbtv size 0xC8
at 2:0044; keys: an int at +0 and the world, an int at +76).  OLTMON1-3 keep
seven worlds of 40 of them each; OLTMAIN keeps one more as the record buffer
(monster_rec), and cur_monster points at the monster being worked on.  A
negative user number in the combat routines means a monster: the slot is
-(unum + 1), see monster_record_by_slot.  Where a monster and a player share a
quantity the two records hold it at different offsets; 2:C779 (a monster
dies) is the place where one is added into the other.
*/
struct monster {      /* monster, 200 */
  int number;         /* +0x00  the record number, key 0 */
  int kind;           /* +0x02  the kind: index into the 68 name
                              pointers */
  int abilities[6];   /* +0x04  six abilities in the player order;
                              a blow uses [0] strength, [2]
                              constitution and [4] dexterity */
  long hit_points;    /* +0x10  its hit points, cut by every hit */
  long gold;          /* +0x14  its gold: added to the killer */
  int carried[20];    /* +0x18  what it carries: item numbers (4000
                              up ammunition) */
  int level;          /* +0x40  its level, 1 to 99 in the file */
  int weapon_num;     /* +0x42  index into the weapon table */
  int armor_num;      /* +0x44  index into the armour table (0 to
                              5) */
  int shield_num;     /* +0x46  index into the material table (0 to
                              5) */
  int map_row;        /* +0x48  map row, 0 to 47 */
  int map_col;        /* +0x4A  map column, 0 to 157 */
  int map_world;      /* +0x4C  world number; -1 when dead, key
                              1 */
  int home_row;       /* +0x4E  row it started in (a copy of
                              map_row) */
  int home_col;       /* +0x50  column it started in (a copy of
                              map_col) */
  int home_world;     /* +0x52  world it started in (a copy of
                              map_world) */
  int food;           /* +0x54  food it gives the killer (added to
                              the killer's food) */
  int range;          /* +0x56  how far from home it may wander,
                              999 in most records */
  int domain;         /* +0x58  where it may walk, 0 to 6
                              (oltchkdom) */
  int hostile;        /* +0x5A  1 = it attacks; 0 after CHARM */
  int target;         /* +0x5C  who it fights: a user number or
                              -9999 */
  int direction;      /* +0x5E  the way it walks, 0 to 7 */
  int dead;           /* +0x60  1 once it is dead */
  int ammo_qty[20];   /* +0x62  count of each ammunition kind it
                              carries */
  int ingredients[8]; /* +0x8A  ingredients it gives the killer
                              (added to the killer's counts) */
  int sleep_count;    /* +0x9A  turns left asleep */
  int armor_boost;    /* +0x9C  armour boost, -10 to 10 (HELP,
                              VOODOO) */
  int invis_time;     /* +0x9E  turns left hidden */
  int paralyze_time;  /* +0xA0  paralysis left */
  int confuse_time;   /* +0xA2  confusion left */
  int nospell_time;   /* +0xA4  turns it cannot cast
                              (NEGATEMAGIC) */
  int exp_pct;        /* +0xA6  per cent of the usual experience,
                              20 to 150 in the file */
  char unk_0xA8[32];  /* +0xA8  (no code reads these bytes) */
};

/*
One port ("hole") of a world: 20 bytes, twenty to a record of TTIOLTHL.DAT
(field ports of the record) and twenty to a world of the map caches (field
ports of the world).  Six words are copied (4:08FD-0983); the last eight
bytes are zero in every shipped record and nothing reads them.
*/
struct holeent {    /* holeent, 20 */
  int state;        /* +0x00  state: 1 steady, 2 lit, 3 blank
                            (they blink) */
  int row;          /* +0x02  map row, 0 to 47 */
  int col;          /* +0x04  map column, 0 to 157 */
  int dest_row;     /* +0x06  destination row */
  int dest_col;     /* +0x08  destination column */
  int dest_world;   /* +0x0A  destination world */
  char unk_0x0C[8]; /* +0x0C  (no code reads these bytes) */
};

/*
One jail cell of a world: 15 bytes, twenty to a record of TTIOLTJL.DAT (field
cells of the record) and twenty to a world of the map caches (field cells of
the world).  Five words are
copied (4:0A13-0A7C); the last five bytes are never read.
*/
struct jailent {    /* jailent, 15 */
  int door_row;     /* +0x00  map row of the cell door (nonzero
                            when the cell exists) */
  int door_col;     /* +0x02  map column of the cell door */
  int cell_row;     /* +0x04  row inside the cell */
  int cell_col;     /* +0x06  column inside the cell */
  int occupied;     /* +0x08  occupied: 1 when a prisoner is in
                            it */
  char unk_0x0A[5]; /* +0x0A  (no code reads these bytes) */
};

/*
One world of the map caches OLTMAP1-3, 0x2120 bytes (imul 0x2120 at 4:0AE7);
seven of them per object.  The map is 48 rows of 162 bytes (a text row of 160
characters and the zero byte the loader stores at [160], strcpy'd out of the
map records at 4:075C; the last byte of a row is never used), the twenty
ports and, behind a flag that says the jail file was read, the twenty jail
cells.
*/
struct world {              /* world, 8480 */
  int number;               /* +0x00  the world number */
  char map[48][162];        /* +0x02  the map: 48 rows of 162 bytes */
  struct holeent ports[20]; /* +0x1E62  the twenty ports */
  int jail_read;            /* +0x1FF2  1 when the jail record was
                                    read */
  struct jailent cells[20]; /* +0x1FF4  the twenty jail cells */
};

/*
The map record, 1946 bytes: one record of TTIOLTMP.DAT (opnbtv size 0x79A at
2:00B2, key an int at +0); the buffer sits behind the seven worlds of each
OLTMAP object (10:E7E0).  A world is four records (keys n, n+100, n+200 and
n+300 for world n), twelve map rows of 162 bytes each (4:0744-0761).
*/
struct maprec {       /* maprec, 1946 */
  int number;         /* +0x00  the record number, key 0 */
  char rows[12][162]; /* +0x02  twelve map rows of 162 bytes */
};

/*
The player record of TTIOLTPL.DAT.  The file says 450 bytes but the module
opens it with 452 (opnbtv at 2:005A), the record buffer player_rec is 452
bytes (5:3FA6 up to the monster pointer at 5:416A) and _OLTMAKCHA clears 452
bytes of the volatile record (setmem(vdaptr,0x1C4,0) at 2:426F).  Keys: the
user-id as a string at +0, 30 bytes (duplicates allowed), and the name at +30,
15 bytes.  It sits at the start of struct vda, so a loaded character is the
current user's volatile record.  Notes marked (msg) take the meaning from the
message the field is printed with (UPDSTR ...).
*/
struct player {        /* player, 452 */
  char userid[30];     /* +0x00  the user-id, key 0 */
  char name[15];       /* +0x1E  the character name, key 1 */
  int strength;        /* +0x2D  ability 1 (msg UPDSTR); class and
                               race add to it at creation */
  int intelligence;    /* +0x2F  ability 3 (msg UPDINT) */
  int constitution;    /* +0x31  ability 5 (msg UPDCON) */
  int wisdom;          /* +0x33  ability 2 (msg UPDWIS) */
  int dexterity;       /* +0x35  ability 4 (msg UPDDEX) */
  int charisma;        /* +0x37  ability 6 (msg UPDCHA) */
  long experience;     /* +0x39  experience (msg UPDEXP) */
  long hit_points;     /* +0x3D  hit points, 200 at creation (msg
                               UPDHIT) */
  long gold;           /* +0x41  gold, 300 at creation (msg
                               UPDGOL) */
  int inventory[20];   /* +0x45  the pack: twenty item numbers (2000
                               up weapons, 4000 up ammunition) */
  int level;           /* +0x6D  the level, 1 at creation (msg
                               UPDLVL) */
  int class_num;       /* +0x6F  class: index into the class
                               table */
  int race_num;        /* +0x71  race: index into the race table */
  int weapon_num;      /* +0x73  weapon in hand: index into the
                               weapon table (msg UPDWEA) */
  int armor_num;       /* +0x75  armour: index into the armour table
                               (msg UPDARM) */
  int shield_num;      /* +0x77  shield: index into the material
                               table (msg UPDSLD) */
  int map_row;         /* +0x79  map row, 16 at creation */
  int map_col;         /* +0x7B  map column, 37 at creation */
  int map_world;       /* +0x7D  world number, 0 at creation */
  int unk_0x7F;        /* +0x7F  only stored (0 at creation), never
                               read */
  int ingredients[8];  /* +0x81  count of each of the eight
                               ingredients (regents); monsters add
                               theirs */
  long food;           /* +0x91  food, 250 at creation (msg
                               UPDFOD) */
  int step_count;      /* +0x95  steps taken; every fifth uses a
                               unit of food */
  int ammo_qty[20];    /* +0x97  count of each kind of ammunition
                               held, by ammunition number */
  int dead;            /* +0xBF  1 = dead */
  int on_horse;        /* +0xC1  1 = riding a horse */
  int horse_slot;      /* +0xC3  monster slot of the horse ridden */
  int galloping;       /* +0xC5  1 = the horse gallops */
  int on_boat;         /* +0xC7  1 = on a boat (the frigate) */
  char spell_qty[50];  /* +0xC9  how many of each of the fifty
                               spells made */
  int magic_power;     /* +0xFB  magic power left; full (magic_max)
                               at creation */
  int magic_max;       /* +0xFD  top magic power, from the class
                               table */
  int spell_level_adj; /* +0xFF  added to every spell level, from
                               the class table */
  int crime;           /* +0x101  why arrested: 1 stealing, 2
                               fighting, 3 vandalism */
  int burn_count;      /* +0x103  turns left on fire */
  int poison_count;    /* +0x105  turns of poison left */
  int sleep_count;     /* +0x107  turns left asleep */
  int armor_boost;     /* +0x109  armour boost, -10 to 10 (HELP,
                               VOODOO) */
  int invis_time;      /* +0x10B  invisibility left, 999 = for
                               good */
  int light_time;      /* +0x10D  light left, 999 = for good */
  int owl_eyes;        /* +0x10F  1 while owl eyes shows the map */
  int xray_time;       /* +0x111  x-ray sight left, 999 = for
                               good */
  int paralyze_time;   /* +0x113  paralysis left */
  long max_hit_points; /* +0x115  top hit points, 200 at creation */
  long bank_gold;      /* +0x119  gold in the bank */
  char unk_0x11D[167]; /* +0x11D  (no code reads these bytes) */
};

/*
The record of TTIOLTJL.DAT, 350 bytes (opnbtv size 0x15E at 2:0070, key an
int at +0, the world); the buffer is jail_rec.  Twenty cells (field cells) and
48 bytes nobody reads.
*/
struct jail {               /* jail, 350 */
  int world_num;            /* +0x00  the world, key 0 */
  struct jailent cells[20]; /* +0x02  the twenty jail cells */
  char unk_0x12E[48];       /* +0x12E  (no code reads these bytes) */
};

/*
One line of the high-score table: 75 bytes, five to a record of
TTIOLTHI.DAT (field best).  The fields are the ones 2:F5A6 stores.
*/
struct hientry {      /* hientry, 75 */
  char char_name[15]; /* +0x00  the character name (player
                              name) */
  char userid[30];    /* +0x0F  the user-id (usaptr->userid) */
  int level;          /* +0x2D  the level */
  long experience;    /* +0x2F  the experience */
  char unk_0x33[24];  /* +0x33  (no code reads these bytes) */
};

/*
The record of TTIOLTHI.DAT, 400 bytes (opnbtv size 0x190 at 2:0086, key an
int at +0, the class), five lines of the table (field best); the buffer is the
OLTMAIN variable at 5:3A74 (2:F0DD, 2:F5A6).
*/
struct hiscore {          /* hiscore, 400 */
  int class_num;          /* +0x00  the class, key 0 */
  struct hientry best[5]; /* +0x02  the five best, highest first */
  char unk_0x179[23];     /* +0x179  (no code reads these bytes) */
};

/*
The volatile per-user record, 0x7B3 bytes: dclvda(0x7B3) at 2:3084
(in _OLTMEMORY).  It starts with the player record (452 bytes) and goes on with
what the session needs: the visible players' names, the notes of the status
lines, the screen the user sees, the state of the menus, and the area the
spoils of a fight are put in.
*/
struct vda {                /* vda, 1971 */
  struct player plr;        /* +0x00  the character record, 452 bytes */
  char detail_text[24][18]; /* +0x1C4  24 detail lines "%c %-14.14s" (18
                                    bytes each) */
  int detail_num[24];       /* +0x374  their numbers (1000 = free) */
  int detail_page;          /* +0x3A4  0 = the first page of the details
                                    is shown */
  char msg_line[5][100];    /* +0x3A6  the five message lines of 100
                                    bytes */
  int choice;               /* +0x59A  the number the user picked: menu
                                    line, direction, stat, mark-up */
  int points_left;          /* +0x59C  points still to give at creation,
                                    30 at the start */
  int screen_up;            /* +0x59E  1 once a game screen is up (1
                                    after logon) */
  int panel_up;             /* +0x5A0  1 while a panel (inventory, help)
                                    covers the messages */
  int last_msg;             /* +0x5A2  the message last shown; the state
                                    the user is in */
  int saved_row;            /* +0x5A4  map row when the character was
                                    shown (copy of map_row) */
  int saved_col;            /* +0x5A6  map column then */
  int saved_world;          /* +0x5A8  world then */
  char unk_0x5AA[2];        /* +0x5AA  (no code reads these bytes) */
  char typed_ahead[150];    /* +0x5AC  text typed while the cycle ran,
                                    cleared at logon */
  int has_typed;            /* +0x642  1 when typed_ahead holds text */
  char screen[9][21];       /* +0x644  the map window, 9 rows of 21 (a
                                    copy of screen_buf) */
  int opponent;             /* +0x701  user number the fight is with;
                                    negative = a monster slot */
  int spoils_qty[20];       /* +0x703  spoils: count of each item
                                    (monster ammo_qty) */
  int spoils_item[20];      /* +0x72B  spoils: twenty item numbers
                                    (monster carried) */
  int spoils_shown;         /* +0x753  spoils present: 1 while they are
                                    shown */
  char spoils_name[30];     /* +0x755  spoils: the name of the monster */
  int spell_num;            /* +0x773  the spell being cast */
  int shop;                 /* +0x775  the shop the player is in */
  char item_text[30];       /* +0x777  the list line, e.g. "3-WEPN:
                                    Dagger" */
  int item_num;             /* +0x795  number of the thing in its
                                    table */
  int item_kind;            /* +0x797  what sort: 1 weapon, 2 shield, 3
                                    armour ... */
  int price;                /* +0x799  the price of the thing */
  int item_level;           /* +0x79B  the level it takes */
  int item_class;           /* +0x79D  the class it takes, -1 = any */
  int quantity;             /* +0x79F  how many were asked for */
  int stay_open;            /* +0x7A1  1 when the shop stays open after
                                    the sale */
  int need_dex;             /* +0x7A3  least dexterity it takes */
  int need_str;             /* +0x7A5  least strength it takes */
  int need_con;             /* +0x7A7  least constitution it takes */
  int see_hidden;           /* +0x7A9  1 after DISCLOSE: hidden monsters
                                    show */
  int char_pick;            /* +0x7AB  the character picked from the
                                    list */
  int music_on;             /* +0x7AD  1 when the music is on */
  char first_sight;         /* +0x7AF  set once the player was told of a
                                    sight */
  char invis_shown;         /* +0x7B0  1 once INVIS was sent for the
                                    invisibility */
  char light_mins;          /* +0x7B1  minutes of light last shown */
  char unk_0x7B2;           /* +0x7B2  (no code reads these bytes) */
};

/*
The record of TTIOLTHL.DAT, 500 bytes (opnbtv size 0x1F4 at 2:009C, key an
int at +0, the world); the buffer is hole_rec.  Twenty ports (field ports),
98 bytes nobody reads.
*/
struct hole {               /* hole, 500 */
  int world_num;            /* +0x00  the world, key 0 */
  struct holeent ports[20]; /* +0x02  the twenty ports */
  char unk_0x192[98];       /* +0x192  (no code reads these bytes) */
};

/*--- the types of the game tables ---------------------------------------*/

struct monslot { /* monster slot, 2 bytes               */
  char world;    /*   world the monster lives in        */
  char index;    /*   its number in that world's cache  */
};

struct ingredient { /* spell ingredient, 17 bytes          */
  char name[15];    /*   name                              */
  int price;        /*   price in the spell shop           */
};

/*
The three six-value arrays of a class and the one of a race are in the order of
the creation screen: strength, wisdom, intelligence, dexterity, constitution,
charisma.
*/
struct pclass {        /* character class, 54 bytes           */
  char name[10];       /*   name                              */
  int stat_min[6];     /*   lowest ability values at creation */
  int stat_max[6];     /*   highest ability values            */
  int stat_bonus[6];   /*   added to the abilities at creation*/
  int steal_base;      /*   base chance to steal              */
  int magic_max;       /*   top magic power (player magic_max)*/
  int spell_level_adj; /*   added to the level of every spell */
  int exp_scale;       /*   scales the experience per level   */
};

struct race {        /* character race, 22 bytes            */
  char name[10];     /*   name                              */
  int stat_bonus[6]; /*   added to the abilities (15 in one)*/
};

struct armor {   /* armour kind, 31 bytes               */
  char name[15]; /*   name                              */
  int price;     /*   price in the armour shop          */
  int for_sale;  /*   1 = the shop sells it             */
  int rating;    /*   the higher, the better it protects*/
  int level;     /*   least level to wear it            */
  int need_str;  /*   least strength to wear it         */
  int need_con;  /*   least constitution to wear it     */
  int need_dex;  /*   least dexterity to wear it        */
  int class_num; /*   class it needs, -1 = any          */
};

struct material { /* material, 26 bytes                  */
  char name[10];  /*   name                              */
  int price;      /*   price in the armour shop          */
  int for_sale;   /*   1 = the shop sells it             */
  int rating;     /*   the higher, the better it protects*/
  int level;      /*   least level to use it             */
  int need_str;   /*   least strength to use it          */
  int need_con;   /*   least constitution to use it      */
  int need_dex;   /*   least dexterity to use it         */
  int class_num;  /*   class it needs, -1 = any          */
};

struct weapon {  /* weapon, 38 bytes                    */
  char name[16]; /*   name                              */
  int price;     /*   price in the weapon shop          */
  int for_sale;  /*   1 = the shop sells it             */
  int damage;    /*   weapon factor of a blow           */
  float range;   /*   1.5 hand weapons, 99.0 shot weapons*/
  int level;     /*   least level to use it             */
  int class_num; /*   class it needs, -1 = any          */
  int need_dex;  /*   least dexterity to use it         */
  int need_str;  /*   least strength to use it          */
  int need_con;  /*   least constitution to use it      */
  int ammo_num;  /*   ammunition it shoots, -1 = none   */
};

struct ammo {    /* ammunition or spell shot, 20 bytes  */
  char name[15]; /*   name                              */
  char symbol;   /*   character drawn for the shot      */
  int for_sale;  /*   1 = the shop sells it             */
  int price;     /*   price in the weapon shop          */
};

struct spell {              /* spell, 111 bytes                    */
  char name[15];            /*   command word                      */
  char desc[60];            /*   one-line description              */
  int aim;                  /*   0 none, 1 a person, 2 a direction  */
  int level;                /*   the level of the spell            */
  int ingredients[8];       /*   1 = needs that ingredient         */
  int magic_needed;         /*   least magic power to make it      */
  int int_needed;           /*   least intelligence to make it     */
  int wis_needed;           /*   least wisdom to cast it           */
  int class_num;            /*   class it needs, -1 = any          */
  int ammo_num;             /*   shot drawn for it (ammo table)    */
  int damage;               /*   weapon factor when it harms       */
  int (*routine)(int unum); /*   routine that casts it             */
};

struct item {                /* special item, 91 bytes              */
  char name[15];             /*   name                              */
  char desc[60];             /*   one-line description              */
  int for_sale;              /*   1 = the magic shop sells it       */
  int price;                 /*   price in the magic shop           */
  int level;                 /*   least level to use it             */
  int class_num;             /*   class it needs, -1 = any          */
  int unk_0x53;              /*   (never read)                      */
  int usable;                /*   0 = it cannot be used by itself   */
  void (*routine)(int unum); /*   routine that uses it, or NULL     */
};

struct drink {   /* tavern drink or shop offer, 19 bytes*/
  char name[13]; /*   name                              */
  int unk_0x0D;  /*   (never read)                      */
  int price;     /*   price                             */
  int amount;    /*   food or hit points it gives       */
};

/*--- variables the objects share ---------------------------------------*/

/* data segment 5: OLTMAIN defines OLTMAIN_OWNER before this include */
#ifndef OLTMAIN_OWNER

/*
5:2803: the monster slot table: a pair of bytes (world, index in that
world: struct monslot) for each slot, filled by the monster caches
OLTMON1-3 (4:00F3-010F) and read by 2:B672, 2000 pairs is the span up to
the next shared variable (an upper bound), 6 uses in
OLTMON1,OLTMON2,OLTMON3
*/
extern struct monslot monster_slot[2000];

/*
5:37A3: the YORHOR option character, shown for a rider on a horse or a
boat; 1 uses in OLTMAGIC
*/
extern char horse_symbol;

/*
5:37A4: the TIMEWARP option character, also the lit porthole; 3 uses in
OLTMAGIC
*/
extern char timewarp_symbol;

/*
5:37A5: the CASTLE option character; 2 uses in OLTMAGIC
*/
extern char castle_symbol;

/*
5:37A6: the YORCHA option character, shown for a player on foot; 1 uses in
OLTMAGIC
*/
extern char foot_symbol;

/*
5:37A8: one cooldown counter for each of the twenty worlds (oltworldf lowers
them), 7 uses in OLTMAGIC
*/
extern char world_wait[20];

/*
5:37BC: a 100-byte text buffer (the screen buffer 5:3820 follows it and
is OLTMAIN's own), 102 uses in OLTMAGIC
*/
extern char text_buf[100];

/*
5:38F4: the world the monster loop works on (-1 = none yet); 25 uses in
OLTMAGIC
*/
extern int world_cursor;

/*
5:38F8: the porthole clock, counted up to 15; 3 uses in OLTMAGIC
*/
extern int porthole_clock;

/*
5:38FE: 1 while the log file OLTIMA.LOG is written (the sysop's key toggles
it); 1 uses in OLTMAGIC
*/
extern int log_on;

/*
5:3900: the user number of the sysop who toggled the log; the log lines go
to that screen; 1 uses in OLTMAGIC
*/
extern int log_user;

/*
5:3916: the jail record buffer (TTIOLTJL.DAT, 350 bytes: gabbtv at 4:09E5);
the high-score buffer (400 bytes, 5:3A74) follows it in OLTMAIN's data and
is not shared.  18 uses in OLTMAP1,OLTMAP2,OLTMAP3
*/
extern struct jail jail_rec;

/*
5:3C04: the hole (port) record buffer (TTIOLTHL.DAT, 500 bytes: gabbtv at
4:08DC), 21 uses in OLTMAP1,OLTMAP2,OLTMAP3
*/
extern struct hole hole_rec;

/*
5:3DF8: the twenty ports of the world in play, a copy of world.ports
(memcpy 4:0BFE-0C1E, 400 bytes), 25 uses in
OLTMAGIC,OLTMAP1,OLTMAP2,OLTMAP3
*/
extern struct holeent world_ports[20];

/*
5:3F88: fifteen words filled from options by _OLTINIVAR (2:30C2-31AB), 30
bytes; the 452-byte player record buffer (5:3FA6, gabbtv at 2:4327) follows
it in OLTMAIN's data and is not shared.  19 uses in OLTMAGIC
*/
extern int option_words[15];

/*
5:416A: far pointer to the monster record that 2:B672 returns (words map_row,
map_col, map_world are read through it, OLTMAGIC 3:0092 ...), 225 uses
in OLTMAGIC
*/
extern struct monster* cur_monster;

/*
5:416E: the monster record buffer (200 bytes = the TTIOLTMN.DAT record,
the word map_world is the world, OLTMON1 4:0078), 9 uses in
OLTMON1,OLTMON2,OLTMON3
*/
extern struct monster monster_rec;

/*
5:423E: the Btrieve file pointer of TTIOLTMN.DAT (monsters, opnbtv in
init 2:0044), used by OLTMON1-3, 3 uses in OLTMON1,OLTMON2,OLTMON3
*/
extern BTVFILE* monster_btv;

/*
5:4242: the Btrieve file pointer of TTIOLTMP.DAT (maps, opnbtv in init
2:0044), used by OLTMAP1-3, 3 uses in OLTMAP1,OLTMAP2,OLTMAP3
*/
extern BTVFILE* map_btv;

/*
5:4246: the Btrieve file pointer of TTIOLTJL.DAT (jail, opnbtv in init
2:0044), used by OLTMAP1-3, 3 uses in OLTMAP1,OLTMAP2,OLTMAP3
*/
extern BTVFILE* jail_btv;

/*
5:424A: the Btrieve file pointer of TTIOLTHL.DAT (holes, opnbtv in init
2:0044), used by OLTMAP1-3, 3 uses in OLTMAP1,OLTMAP2,OLTMAP3
*/
extern BTVFILE* hole_btv;

#endif

/*--- OLTMAIN (code segment 2, 125 public functions) -----------------------*/

void EXPORT init__oltini(void);                                 /* 2:0000 */
void EXPORT oltadddet(int unum, char* name, int detail);        /* 2:663C */
void EXPORT oltaddval(void);                                    /* 2:3AD2 */
void EXPORT oltarnhih(void);                                    /* 2:F7F3 */
void EXPORT oltattack(void);                                    /* 2:BAC5 */
void EXPORT oltbegin(void);                                     /* 2:3224 */
void EXPORT oltboahrs(void);                                    /* 2:DFC0 */
void EXPORT oltchaded(int unum, int dead);                      /* 2:CCFC */
void EXPORT oltclrhlp(void);                                    /* 2:FA01 */
void EXPORT oltclrlin(int unum, int first, int last);           /* 2:472B */
void EXPORT oltcrecha(void);                                    /* 2:465B */
void EXPORT oltcycle(void);                                     /* 2:32FD */
void EXPORT oltdedall(int monnum, int row, int col, int world); /* 2:D54D */
void EXPORT oltdelcha(void);                                    /* 2:470B */
void EXPORT oltdelchr(char* name);                              /* 2:D634 */
void EXPORT oltdeldet(int unum, int detail);                    /* 2:6BC2 */
void EXPORT oltdismap(void);                                    /* 2:4CDE */
void EXPORT oltdoswit(void);                                    /* 2:DB5F */
void EXPORT oltenter(void);                                     /* 2:B41A */
void EXPORT oltextusr(void);                                    /* 2:353D */
void EXPORT oltfinishc(void);                                   /* 2:3E40 */
void EXPORT oltfirstt(void);                                    /* 2:62D7 */
void EXPORT oltfixmap(void);                                    /* 2:9D0B */
void EXPORT oltgallup(void);                                    /* 2:E185 */
void EXPORT oltgochar(void);                                    /* 2:45D1 */
void EXPORT oltgomenu(void);                                    /* 2:442F */
void EXPORT olthighsc(void);                                    /* 2:42A8 */
void EXPORT olthlpmen(void);                                    /* 2:6F53 */
void EXPORT oltinfgam(int page);                                /* 2:4B83 */
void EXPORT oltinform(void);                                    /* 2:E972 */
void EXPORT oltinivar(void);                                    /* 2:308F */
void EXPORT oltinvadd(int unum, int thing);                     /* 2:DE12 */
void EXPORT oltinvdel(int who, int slot);                       /* 2:DD7D */
void EXPORT oltinvent(int unum, int who);                       /* 2:D680 */
void EXPORT oltjumpof(void);                                    /* 2:E216 */
void EXPORT oltloacha(int which);                               /* 2:4AE7 */
void EXPORT oltloamon(void);                                    /* 2:A446 */
void EXPORT oltloamap(void);                                    /* 2:3067 */
void EXPORT oltlookin(int line);                                /* 2:8E26 */
void EXPORT oltmakcha(void);                                    /* 2:4262 */
void EXPORT oltmemory(void);                                    /* 2:307E */
void EXPORT oltminmax(void);                                    /* 2:3774 */
void EXPORT oltmonded(int unum, int monnum);                    /* 2:C779 */
void EXPORT oltmonupd(int slot, int unum, int dir);             /* 2:AFFE */
void EXPORT oltmovmon(void);                                    /* 2:A53B */
void EXPORT oltnomove(int reason);                              /* 2:610A */
void EXPORT oltopens(void);                                     /* 2:B78A */
void EXPORT oltplay(void);                                      /* 2:EFB7 */
void EXPORT oltprnbuf(int unum);                                /* 2:6FDC */
void EXPORT oltprncha(void);                                    /* 2:42E1 */
void EXPORT oltprnchh(int unum, int row, int col, int world, int x, int y,
                      char ch);
void EXPORT oltprndet(int unum, int detail);            /* 2:673F */
void EXPORT oltprngiv(int giver, int taker, int what);  /* 2:F87C */
void EXPORT oltprnhih(int which);                       /* 2:F0AE */
void EXPORT oltprninf(int unum);                        /* 2:4842 */
void EXPORT oltprninv(int unum, int place, char* text); /* 2:DA8B */
void EXPORT oltprnmap(int world);                       /* 2:4D9C */
void EXPORT oltprnmpp(int unum, int world, int row, int col, int x, int y);
void EXPORT oltprnmsg(int unum, char* text);                 /* 2:703F */
void EXPORT oltprnval(void);                                 /* 2:39FB */
void EXPORT oltremcha(int which);                            /* 2:478A */
void EXPORT oltrenter(void);                                 /* 2:DE7C */
void EXPORT oltsavcha(void);                                 /* 2:4550 */
void EXPORT oltsentlk(int unum);                             /* 2:7151 */
void EXPORT oltsetdet(void);                                 /* 2:61ED */
void EXPORT oltsetpic(int row, int col, int world, char ch); /* 2:B9A1 */
void EXPORT oltsubstt(void);                                 /* 2:73DC */
void EXPORT oltsubval(void);                                 /* 2:3C89 */
void EXPORT oltswidet(void);                                 /* 2:8BEA */
void EXPORT oltswitch(void);                                 /* 2:7241 */
void EXPORT olttalkin(void);                                 /* 2:70F7 */
void EXPORT oltupdhih(void);                                 /* 2:F5A6 */
void EXPORT oltupdmon(int oldrow, int oldcol, int row, int col, int world,
                      int mon);
void EXPORT oltupdoth(int orow, int ocol, int nrow, int ncol, int world);
void EXPORT oltuplev(int unum);                              /* 2:EE10 */
void EXPORT oltwelcom(void);                                 /* 2:4213 */
int EXPORT iswall(char ch);                                  /* 2:AFB4 */
int EXPORT oltatkbak(int unum, int dir);                     /* 2:D5E4 */
int EXPORT oltchekon(int unum, int row, int col, int world); /* 2:6E94 */
int EXPORT oltchekonm(int row, int col, int world);          /* 2:B69E */
int EXPORT oltchkdir(int unum, int dir);                     /* 2:5534 */
int EXPORT oltchkdom(int dom, char ch);                      /* 2:AF58 */
int EXPORT oltchkkey(void);                                  /* 2:355D */
int EXPORT oltdetpos(int unum, int detail);                  /* 2:694B */
int EXPORT oltdnarr(void);                                   /* 2:371D */
int EXPORT oltfigpct(void);                                  /* 2:F04D */
int EXPORT oltgetcor(int row, int col, int bearing);         /* 2:A2B1 */
int EXPORT oltgetexp(int unum);                              /* 2:F90E */
int EXPORT oltinarea(int unum, int row, int col, int world); /* 2:63EA */
int EXPORT oltindet(int unum, int detail);                   /* 2:6B88 */
int EXPORT oltingame(int unum);                              /* 2:6E4D */
int EXPORT oltinvpic(int who, int slot);                     /* 2:DD38 */
int EXPORT oltinvrom(int unum);                              /* 2:DD01 */
int EXPORT oltinvslt(int who, int slot);                     /* 2:DCAF */
int EXPORT oltkill(int unum, int row, int col, int world, int dir, int spl);
int EXPORT oltlfarr(void);                                 /* 2:373A */
int EXPORT oltmancha(struct usracc* usa);                  /* 2:44B7 */
int EXPORT oltmoncha(void);                                /* 2:AA02 */
int EXPORT oltmonnum(int row, int col, int world);         /* 2:B714 */
int EXPORT oltmonspl(int kind);                            /* 2:E583 */
int EXPORT oltnotcha(int unum, int slot);                  /* 2:F999 */
int EXPORT oltqeqchn(char* name);                          /* 2:34CB */
int EXPORT oltqeqpla(struct usracc* usa);                  /* 2:3504 */
int EXPORT oltriarr(void);                                 /* 2:3757 */
int EXPORT oltstatus(void);                                /* 2:176A */
int EXPORT oltuparr(void);                                 /* 2:3700 */
int EXPORT oltupbond(int mode, int x, int y, int bearing); /* 2:9655 */
int EXPORT oltdnbond(int mode, int x, int y, int bearing); /* 2:99AF */
int EXPORT oltwhocha(int row, int col, int world);         /* 2:ADD1 */
int EXPORT oltwhofit(int unum, int row, int col, int world, int dir);
int EXPORT oltwhoon(int row, int col, int world);              /* 2:C58C */
int EXPORT oltworlen(char* text);                              /* 2:EDD3 */
int EXPORT reggam(void);                                       /* 2:E603 */
int EXPORT samcar(char ch);                                    /* 2:3AB6 */
int olt_logon(void);                                           /* 2:011D */
int olt_input(void);                                           /* 2:0127 */
void olt_status_input(void);                                   /* 2:2ED7 */
void olt_hangup(void);                                         /* 2:2F19 */
void olt_delete_account(char* userid);                         /* 2:2F89 */
void olt_shutdown(void);                                       /* 2:2FD7 */
void olt_midnight_cleanup(void);                               /* 2:305F */
char map_char_wrapped(int row, int col, int world);            /* 2:A98C */
struct monster* monster_record_by_world(int world, int index); /* 2:B620 */
struct monster* monster_record_by_slot(int slot);              /* 2:B672 */
int olt_injoth(void);                                          /* 2:E9C4 */

/*--- OLTMAGIC (code segment 3, 101 public functions) ----------------------*/

void EXPORT oltadditm(void);                                      /* 3:2B3B */
void EXPORT oltbankin(void);                                      /* 3:8626 */
void EXPORT oltconjure(int slot);                                 /* 3:81A3 */
void EXPORT oltdelinv(int unum, int thing);                       /* 3:833A */
void EXPORT oltdishit(int unum);                                  /* 3:0000 */
void EXPORT oltdsplin(void);                                      /* 3:08BE */
void EXPORT oltfinish(void);                                      /* 3:86BC */
void EXPORT oltfixpor(void);                                      /* 3:461B */
void EXPORT oltgetpor(int world);                                 /* 3:4716 */
void EXPORT oltgivinv(int to, int from);                          /* 3:1E79 */
void EXPORT oltmusic(void);                                       /* 3:01EB */
void EXPORT oltprnbwt(void);                                      /* 3:3239 */
void EXPORT oltprnstl(int thing, int victim);                     /* 3:90F5 */
void EXPORT oltprowep(int shooter, int target, int dir, int wpn); /* 3:1ABE */
void EXPORT oltpurgod(void);                                      /* 3:1FC4 */
void EXPORT oltpuritm(int list, int n);                           /* 3:2950 */
void EXPORT oltpurlst(int list);                                  /* 3:234D */
void EXPORT oltpurmsg(void);                                      /* 3:21BE */
void EXPORT oltqikspl(void);                                      /* 3:0864 */
void EXPORT oltregmag(void);                                      /* 3:056A */
void EXPORT oltremitm(int unum, int item);                        /* 3:3DC4 */
void EXPORT oltreenter(void);                                     /* 3:2178 */
void EXPORT oltsavpor(int world);                                 /* 3:4759 */
void EXPORT oltselgod(void);                                      /* 3:8370 */
void EXPORT oltsetjail(int row, int col, int world, int value);   /* 3:3E5A */
void EXPORT oltsteal(void);                                       /* 3:3FDC */
void EXPORT oltstlitm(int sym);                                   /* 3:8731 */
void EXPORT oltwhtlev(int level);                                 /* 3:0FA4 */
void EXPORT oltwhyast(int unum);                                  /* 3:3EBD */
void EXPORT oltworldf(void);                                      /* 3:8007 */
int EXPORT oltgetjail(int world);                                 /* 3:3E12 */
int EXPORT oltgetlsx(int n);                                      /* 3:31FF */
int EXPORT oltgetlsy(int n);                                      /* 3:321F */
int EXPORT olthaslit(int unum);                                   /* 3:47D4 */
int EXPORT olthavitm(int unum, int item);                         /* 3:3D8B */
int EXPORT olthitoff(int att, int def, int spl);                  /* 3:09FF */
int EXPORT oltinarea2(int unum, int row, int col, int world);     /* 3:7EA7 */
int EXPORT oltindark(int unum);                                   /* 3:479C */
int EXPORT oltisport(int row, int col, int world);                /* 3:1F6F */
int EXPORT oltisproj(int wpn);                                    /* 3:1A9E */
int EXPORT oltnuminv(int unum);                                   /* 3:1DFF */
int EXPORT oltonworld(int world);                                 /* 3:7FC2 */
int EXPORT oltundead(int kind);                                   /* 3:7F8E */
int cast_food(int unum);                                          /* 3:0245 */
int cast_water(int unum);                                         /* 3:02F2 */
void prompt_make_spell(void);                                     /* 3:034F */
void make_spell_from_word(void);                                  /* 3:03A9 */
int cast_cure(int unum);                                          /* 3:0E42 */
int cast_beam(int unum);                                          /* 3:0F57 */
int cast_damage(int unum);                                        /* 3:4230 */
int cast_magic_arrow(int unum);                                   /* 3:4339 */
int cast_break_wall(int unum);                                    /* 3:4431 */
void use_special_item(int unum, int which);                       /* 3:4543 */
int cast_repel_undead(int unum);                                  /* 3:4842 */
int cast_unsleep(int unum);                                       /* 3:4949 */
int cast_owl_eyes(int unum);                                      /* 3:49EC */
int cast_toxic(int unum);                                         /* 3:4A44 */
int cast_sleep(int unum);                                         /* 3:4BFA */
int cast_resurrect(int unum);                                     /* 3:4D87 */
int cast_help(int unum);                                          /* 3:4EBF */
int cast_voodoo(int unum);                                        /* 3:4F08 */
int cast_fireball(int unum);                                      /* 3:5045 */
int cast_great_light(int unum);                                   /* 3:519F */
int cast_awake_all(int unum);                                     /* 3:51EA */
int cast_sleep_all(int unum);                                     /* 3:5368 */
int cast_eagle_eyes(int unum);                                    /* 3:54E3 */
int cast_summon(int unum);                                        /* 3:5AAF */
int cast_disable(int unum);                                       /* 3:5BE5 */
int cast_great_cure(int unum);                                    /* 3:5E10 */
int cast_unseen(int unum);                                        /* 3:5EE0 */
int cast_xray(int unum);                                          /* 3:5F7D */
int cast_negate_magic(int unum);                                  /* 3:5FCF */
int cast_explode(int unum);                                       /* 3:615A */
int cast_invisible(int unum);                                     /* 3:642B */
int cast_bolt(int unum);                                          /* 3:64D8 */
int cast_paralyze(int unum);                                      /* 3:6640 */
int cast_steal(int unum);                                         /* 3:68AB */
int cast_disclose(int unum);                                      /* 3:68D0 */
int cast_charm(int unum);                                         /* 3:6923 */
int cast_seen(int unum);                                          /* 3:6A0D */
int cast_crazy(int unum);                                         /* 3:6B90 */
int cast_firestorm(int unum);                                     /* 3:6C74 */
int cast_blizzard(int unum);                                      /* 3:6D78 */
int cast_save_all(int unum);                                      /* 3:6E7C */
int cast_hurricane(int unum);                                     /* 3:6FF9 */
int cast_scare(int unum);                                         /* 3:70FD */
int cast_teleport(int unum);                                      /* 3:7215 */
int cast_kill(int unum);                                          /* 3:73E7 */
int cast_hide_all(int unum);                                      /* 3:74EB */
int cast_swear_all(int unum);                                     /* 3:7842 */
int cast_wizard_eye(int unum);                                    /* 3:79C4 */
int cast_tornado(int unum);                                       /* 3:7A06 */
int cast_charm_all(int unum);                                     /* 3:7B0A */
int cast_crazy_all(int unum);                                     /* 3:7BC4 */
int cast_bright_light(int unum);                                  /* 3:7C75 */
int cast_slime(int unum);                                         /* 3:7CBB */
void use_torch(int unum);                                         /* 3:82DF */
void use_healing_potion(int unum);                                /* 3:84DB */
void use_great_potion(int unum);                                  /* 3:858F */
void steal_from_square_ahead(void);                               /* 3:8A59 */
void log_line_to_file(char* text);                                /* 3:91FD */

/*--- OLTMON1 (code segment 4, 4 public functions) -------------------------*/

void load_monsters_world_0_6(void);                             /* 4:0000 */
struct monster* monster_record_world_0_6(int world, int index); /* 4:0176 */
int monster_here_world_0_6(int row, int column, int world);     /* 4:0197 */
int monster_unum_world_0_6(int row, int column, int world);     /* 4:01F5 */

/*--- OLTMON2 (code segment 4, 4 public functions) -------------------------*/

void load_monsters_world_7_13(void);                             /* 4:0241 */
struct monster* monster_record_world_7_13(int world, int index); /* 4:03B7 */
int monster_here_world_7_13(int row, int column, int world);     /* 4:03D8 */
int monster_unum_world_7_13(int row, int column, int world);     /* 4:0436 */

/*--- OLTMON3 (code segment 4, 4 public functions) -------------------------*/

void load_monsters_world_14_20(void);                             /* 4:0482 */
struct monster* monster_record_world_14_20(int world, int index); /* 4:05F8 */
int monster_here_world_14_20(int row, int column, int world);     /* 4:0619 */
int monster_unum_world_14_20(int row, int column, int world);     /* 4:0677 */

/*--- OLTMAP1 (code segment 4, 8 public functions) -------------------------*/

void load_maps_world_0_6(void);                                    /* 4:06C3 */
char map_char_world_0_6(int row, int col, int world);              /* 4:0AC2 */
int port_at_world_0_6(int row, int col, int world);                /* 4:0B00 */
void set_map_char_world_0_6(int row, int col, int world, char ch); /* 4:0B4D */
int jail_cell_taken_0_6(int world);                                /* 4:0B73 */
void set_jail_cell_0_6(int row, int col, int world, int value);    /* 4:0BAE */
void ports_from_world_0_6(int world);                              /* 4:0BED */
void ports_to_world_0_6(int world);                                /* 4:0C29 */

/*--- OLTMAP2 (code segment 4, 8 public functions) -------------------------*/

void load_maps_world_7_13(void);                                    /* 4:0C6E */
char map_char_world_7_13(int row, int col, int world);              /* 4:1070 */
int port_at_world_7_13(int row, int col, int world);                /* 4:10AE */
void set_map_char_world_7_13(int row, int col, int world, char ch); /* 4:10FB */
int jail_cell_taken_7_13(int world);                                /* 4:1121 */
void set_jail_cell_7_13(int row, int col, int world, int value);    /* 4:115C */
void ports_from_world_7_13(int world);                              /* 4:119B */
void ports_to_world_7_13(int world);                                /* 4:11D7 */

/*--- OLTMAP3 (code segment 4, 8 public functions) -------------------------*/

void load_maps_world_14_20(void);                       /* 4:121C */
char map_char_world_14_20(int row, int col, int world); /* 4:161E */
int port_at_world_14_20(int row, int col, int world);   /* 4:165C */
void set_map_char_world_14_20(int row, int col, int world,
                              char ch);                           /* 4:16A9 */
int jail_cell_taken_14_20(int world);                             /* 4:16CF */
void set_jail_cell_14_20(int row, int col, int world, int value); /* 4:170A */
void ports_from_world_14_20(int world);                           /* 4:1749 */
void ports_to_world_14_20(int world);                             /* 4:1785 */

/*--- the tables of game data --------------------------------------------*/

/*
Both OLTMAIN and OLTMAGIC start their data segment with the same 0x27C6
bytes: the tables below.  OLTMAIN has the module block between the two parts
(OLTMAIN_OWNER); OLTMAGIC defines OLTMAGIC_TABLES to get the tables alone;
the other objects take neither.  The tables are static, so that both
objects can have their own copy.  The strings of the monster-name table are
the first literals of each object.
*/
#if defined(OLTMAIN_OWNER) || defined(OLTMAGIC_TABLES)

/*
Borland C reports a static that is never used when it reaches the end of the
file, so "unused variable" warnings stay off for the rest of the file that
includes the tables.
*/
#pragma warn - use

/*
The monster names, 68 of them (the first strings of each object).  They are
program strings, kept letter for letter as the original has them, whatever a
name may look like.
*/
static char* monster_name[68] = {
    "Acid Slug",    "Alligator",     "Balron",       "Bat",
    "Bird",         "Bradle",        "Cat",          "Cleric",
    "Corpser",      "Bull",          "Cyclops",      "Daemon",
    "Deer",         "Devil",         "Dog",          "Dragon",
    "Drake",        "Fighter",       "Gargoyle",     "Gazer",
    "Ghost",        "Ghoul",         "Giant",        "Goblin",
    "Golem",        "Gremlin",       "Griffen",      "Horse",
    "Hydra",        "Mane",          "Man-O-War",    "Orc",
    "Pincher",      "Rabbit",        "Rat",          "Rotworm",
    "Sea Serpent",  "Serpent",       "Sheep",        "Skeleton",
    "Giant Squid",  "Thief",         "Titan",        "Troll",
    "Wisp",         "Wizard",        "Wolf",         "Wyvern",
    "Zombie",       "Guard",         "Slime",        "Giant Ant",
    "Headless",     "Insect Swarm",  "Mimic",        "Mongbat",
    "Mouse",        "Reaper",        "Scorpion",     "Snake",
    "Spider",       "Red Dragon",    "Green Dragon", "Blue Dragon",
    "Black Dragon", "Purple Dragon", "Gold Dragon",  "Silver Dragon"};

/*
The ingredients of the spell-casting shops, 8 of them.
*/
static struct ingredient ingredient[8] = {
    {"Snake Venom", 5}, {"Goats Eyes", 2},    {"Nutmeg", 2},
    {"Seasalt", 1},     {"Blue Mushroom", 1}, {"Widows Silk", 2},
    {"Lizard Tail", 2}, {"Volcanic Ash", 4}};

/*
Terrain values at which the player is in the dark (OLTINDARK compares the
word player.map_world of the per-user record with each of the 8).
*/
static int dark_place[8] = {3, 7, 9, 12, 14, 16, 17, 20};

/*
The seven outdoor worlds; EAGLEEYES works only in one of them (OLTMAGIC
3:552F).
*/
static int outdoor_world[7] = {0, 4, 5, 8, 10, 11, 18};

/*
The six character classes.
*/
static struct pclass pclass[6] = {{"Fighter",
                                   {10, 10, 10, 10, 10, 10},
                                   {99, 99, 99, 99, 99, 99},
                                   {10, 0, 0, 0, 0, 0},
                                   40,
                                   35,
                                   3,
                                   1500},
                                  {"Wizard",
                                   {10, 10, 10, 10, 10, 10},
                                   {99, 99, 99, 99, 99, 99},
                                   {0, 10, 0, 0, 0, 0},
                                   25,
                                   130,
                                   0,
                                   2500},
                                  {"Bard",
                                   {10, 10, 10, 10, 10, 10},
                                   {99, 99, 99, 99, 99, 99},
                                   {5, 5, 0, 0, 0, 0},
                                   60,
                                   50,
                                   1,
                                   1500},
                                  {"Cavalier",
                                   {10, 10, 10, 10, 10, 10},
                                   {99, 99, 99, 99, 99, 99},
                                   {5, 0, 0, 5, 0, 0},
                                   40,
                                   35,
                                   2,
                                   1250},
                                  {"Thief",
                                   {10, 10, 10, 10, 10, 10},
                                   {99, 99, 99, 99, 99, 99},
                                   {0, 0, 0, 10, 0, 0},
                                   95,
                                   35,
                                   4,
                                   1000},
                                  {"Cleric",
                                   {10, 10, 10, 10, 10, 10},
                                   {99, 99, 99, 99, 99, 99},
                                   {0, 0, 10, 0, 0, 0},
                                   45,
                                   130,
                                   0,
                                   2500}};

/*
The six races.
*/
static struct race race[6] = {
    {"Elf", {0, 0, 0, 0, 0, 15}},    {"Dwarf", {0, 0, 0, 15, 0, 0}},
    {"Human", {0, 0, 15, 0, 0, 0}},  {"Halfling", {0, 0, 0, 0, 15, 0}},
    {"Hobbit", {0, 15, 0, 0, 0, 0}}, {"Half-Orc", {15, 0, 0, 0, 0, 0}}};

/*
The six armour kinds.
*/
static struct armor armor[6] = {
    {"Skin", 0, 0, 0, 0, 0, 0, 0, -1},
    {"Cloth", 75, 1, 20, 0, 10, 10, 10, -1},
    {"Leather", 250, 1, 50, 0, 10, 15, 10, -1},
    {"Chain", 725, 1, 100, 0, 15, 20, 15, -1},
    {"Plate", 1000, 1, 140, 0, 20, 25, 25, -1},
    {"Dragon Scales", 0, 0, 500, 99, 100, 100, 100, -2}};

/*
The eight materials.
*/
static struct material material[8] = {
    {"Nothing", 0, 0, 0, 0, 0, 0, 0, -1},
    {"Iron", 50, 1, 30, 0, 10, 10, 10, -1},
    {"Copper", 125, 1, 75, 0, 10, 15, 20, -1},
    {"Bronze", 500, 1, 100, 5, 30, 20, 20, -1},
    {"Gold", 1000, 1, 150, 7, 40, 30, 30, -1},
    {"Jewel", 2000, 1, 200, 10, 50, 30, 40, -1},
    {"Diamond", 2500, 0, 250, 15, 60, 50, 50, -1},
    {"Fighters", 3000, 0, 400, 15, 70, 50, 50, 0}};

/*
The 31 weapons (the first eight are the natural weapons of monsters).
*/
static struct weapon weapon[31] = {
    {"Fist", 0, 0, 45, 1.5, 0, -1, 0, 0, 0, -1},
    {"Cannons", 0, 0, 150, 99.0, 0, -1, 0, 0, 0, 0},
    {"Bite", 0, 0, 45, 1.5, 0, -1, 99, 99, 99, -1},
    {"Hoof", 0, 0, 45, 1.5, 0, -1, 99, 99, 99, -1},
    {"Tail", 0, 0, 45, 1.5, 0, -1, 99, 99, 99, -1},
    {"Wing", 0, 0, 45, 1.5, 0, -1, 99, 99, 99, -1},
    {"Fireballs", 0, 0, 200, 99.0, 100, -2, 100, 100, 100, 6},
    {"Staff", 50, 1, 55, 1.5, 0, -1, 0, 0, 0, -1},
    {"Dagger", 75, 1, 60, 1.5, 0, -1, 0, 0, 0, -1},
    {"Club", 125, 1, 75, 1.5, 0, -1, 0, 0, 0, -1},
    {"Sling", 100, 1, 70, 3.0, 0, -1, 15, 10, 10, 0},
    {"Mace", 200, 1, 100, 1.5, 0, -1, 15, 15, 15, -1},
    {"Axe", 250, 1, 125, 1.5, 0, -1, 15, 20, 15, -1},
    {"Short Sword", 275, 1, 135, 1.5, 0, -1, 20, 15, 15, -1},
    {"Bow", 200, 1, 120, 99.0, 0, -1, 15, 15, 20, 1},
    {"Crossbow", 250, 1, 150, 99.0, 0, -1, 20, 20, 20, 1},
    {"Flame Oil", 275, 1, 170, 99.0, 0, -1, 25, 20, 20, 4},
    {"Halberd", 300, 0, 170, 2.0, 0, -1, 25, 25, 25, -1},
    {"War Hammer", 325, 0, 200, 2.0, 5, -1, 25, 30, 30, -1},
    {"Long Sword", 375, 0, 215, 2.0, 5, -1, 30, 30, 25, -1},
    {"Battle Axe", 400, 0, 230, 2.0, 5, -1, 30, 30, 30, -1},
    {"Trident", 450, 0, 175, 3.0, 5, -1, 30, 30, 30, -1},
    {"Silver Bow", 500, 0, 140, 99.0, 5, -1, 35, 20, 25, 2},
    {"Golden Bow", 550, 0, 180, 99.0, 15, -1, 35, 20, 35, 3},
    {"Silver Crossbow", 560, 0, 150, 99.0, 5, -1, 35, 25, 25, 3},
    {"Golden Crossbow", 600, 0, 190, 99.0, 15, -1, 35, 25, 35, 3},
    {"Dragon Slayer", 700, 0, 190, 2.0, 25, -1, 40, 40, 40, 3},
    {"Magical Wip", 800, 0, 240, 2.0, 25, -1, 40, 40, 40, -1},
    {"Magical Sword", 900, 0, 275, 1.0, 30, -1, 50, 50, 50, -1},
    {"Singing Sword", 1000, 0, 350, 2.0, 35, -1, 50, 50, 50, -1},
    {"Dragons Breath", 0, 0, 500, 5.0, 100, -2, 100, 100, 100, 6}};

/*
Ammunition and the four spell shots.
*/
static struct ammo ammo[9] = {
    {"Stone", 249, 1, 5},         {"Arrow", 179, 1, 5},
    {"Silver Arrow", 179, 1, 10}, {"Golden Arrow", 179, 0, 10},
    {"Oil Flask", 42, 1, 5},      {"Ice", 15, 0, 0},
    {"Fire", 42, 0, 0},           {"Lightning", 4, 0, 0},
    {"Wind", 240, 0, 0}};

#ifdef OLTMAIN_OWNER
/*
The module interface block, handed to register_module by the start-up
routine.  The description is filled in at run time from the module's .MDF
file; the routines are those of the module block of the original.
*/
struct module oltima_module = {
    /* 5:0A56  module interface block       */
    "",                   /*   name, from TTIOLT.MDF at init      */
    olt_logon,            /*   user logon supplemental routine    */
    olt_input,            /*   input routine if selected          */
    olt_status_input,     /*   status-input routine               */
    olt_injoth,           /*   "injoth" routine for this module   */
    NULL,                 /*   user logoff supplemental routine   */
    olt_hangup,           /*   hangup (lost carrier) routine      */
    olt_midnight_cleanup, /*   midnight cleanup routine           */
    olt_delete_account,   /*   delete-account routine             */
    olt_shutdown          /*   finish-up (sys shutdown) routine   */
};
#endif

/*
The spell table: 50 spells, the last of them "SLIME".
*/
static struct spell spell[50] = {
    {"FOOD",
     "Creates food propertional to your level.",
     0,
     1,
     {0, 0, 1, 1, 1, 0, 0, 0},
     0,
     0,
     0,
     -1,
     0,
     0,
     cast_food},
    {"WATER",
     "Douses you in water extinguishing all flames.",
     0,
     1,
     {1, 0, 1, 0, 0, 0, 0, 0},
     0,
     0,
     0,
     -1,
     0,
     0,
     cast_water},
    {"DAMAGE",
     "Inflicts moderate damage on an opponent.",
     2,
     1,
     {0, 0, 0, 0, 0, 1, 1, 0},
     0,
     0,
     0,
     -1,
     0,
     60,
     cast_damage},
    {"CURE",
     "Minimal heal spell.",
     1,
     1,
     {0, 0, 0, 1, 0, 0, 1, 0},
     0,
     0,
     0,
     -1,
     0,
     0,
     cast_cure},
    {"OWLEYES",
     "Detects the presence of creatures in the dark.",
     0,
     1,
     {0, 0, 0, 0, 0, 1, 0, 1},
     0,
     0,
     0,
     -1,
     0,
     0,
     cast_owl_eyes},
    {"REPELUNDEAD",
     "Causes all undead to dissapear.",
     0,
     1,
     {0, 0, 0, 0, 0, 0, 0, 1},
     0,
     0,
     0,
     -1,
     0,
     0,
     cast_repel_undead},
    {"UNSLEEP",
     "Undoes a sleep or a poison spell cast upon you.",
     0,
     1,
     {0, 0, 1, 1, 0, 0, 0, 0},
     0,
     0,
     0,
     -1,
     0,
     0,
     cast_unsleep},
    {"RESURECT",
     "Brings a user back to life.",
     1,
     1,
     {0, 1, 1, 1, 1, 0, 1, 1},
     0,
     0,
     0,
     -1,
     0,
     0,
     cast_resurrect},
    {"BEAM",
     "Illuminates a darkened area for a short time.",
     0,
     2,
     {0, 0, 0, 0, 0, 0, 0, 1},
     0,
     0,
     0,
     -1,
     0,
     0,
     cast_beam},
    {"MAGICARROW",
     "Fires a moderatly damaging arrow.",
     2,
     3,
     {1, 0, 0, 0, 0, 0, 0, 1},
     0,
     0,
     0,
     -1,
     1,
     90,
     cast_magic_arrow},
    {"TOXIC",
     "Poisons your opponent with a toxic venom.",
     1,
     4,
     {1, 1, 0, 0, 0, 1, 0, 0},
     0,
     0,
     0,
     -1,
     1,
     5,
     cast_toxic},
    {"SLEEP",
     "Puts a user or monster to sleep for a while.",
     1,
     5,
     {1, 0, 0, 0, 0, 1, 1, 0},
     0,
     0,
     0,
     -1,
     0,
     0,
     cast_sleep},
    {"BREAKWALL",
     "Breaks a wall if you are standing next to it.",
     2,
     6,
     {1, 0, 0, 0, 0, 0, 0, 1},
     0,
     0,
     0,
     -1,
     0,
     0,
     cast_break_wall},
    {"HELP",
     "Increase protectiveness of your armor.",
     0,
     7,
     {0, 0, 1, 1, 0, 0, 0, 1},
     0,
     0,
     0,
     -1,
     0,
     0,
     cast_help},
    {"VODOO",
     "Reduces the effectiveness of a foes armor.",
     1,
     8,
     {0, 0, 1, 0, 0, 1, 0, 1},
     40,
     0,
     0,
     -1,
     0,
     0,
     cast_voodoo},
    {"FIREBALL",
     "Hurls a fireball at someone.",
     2,
     9,
     {1, 0, 0, 0, 0, 0, 0, 1},
     40,
     0,
     0,
     -1,
     6,
     100,
     cast_fireball},
    {"GREATLIGHT",
     "Provides long lasting light.",
     0,
     10,
     {0, 0, 0, 0, 1, 0, 0, 1},
     40,
     0,
     0,
     -1,
     0,
     0,
     cast_great_light},
    {"AWAKEALL",
     "Awakes all sleeping in the area.",
     0,
     11,
     {0, 0, 1, 1, 0, 0, 0, 0},
     40,
     0,
     0,
     -1,
     0,
     0,
     cast_awake_all},
    {"SLEEPALL",
     "Puts all in area to sleep.",
     0,
     12,
     {0, 0, 0, 1, 0, 0, 1, 0},
     40,
     0,
     0,
     -1,
     0,
     0,
     cast_sleep_all},
    {"EAGLEEYES",
     "See the world through eagle eyes.",
     0,
     13,
     {0, 0, 0, 0, 1, 1, 0, 0},
     40,
     0,
     0,
     -1,
     0,
     0,
     cast_eagle_eyes},
    {"SUMMON",
     "Summons a 'GOOD' NPC to your side in battle.",
     1,
     14,
     {0, 0, 0, 0, 1, 0, 1, 0},
     40,
     0,
     0,
     -1,
     0,
     0,
     cast_summon},
    {"DISABLE",
     "Inflicts a wound, almost killing its target.",
     1,
     15,
     {0, 0, 0, 0, 1, 1, 1, 0},
     40,
     0,
     0,
     -1,
     0,
     0,
     cast_disable},
    {"GREATCURE",
     "Totally heals yours or someone elses character.",
     1,
     16,
     {0, 0, 0, 1, 1, 0, 1, 0},
     40,
     0,
     0,
     -1,
     0,
     0,
     cast_great_cure},
    {"UNSEEN",
     "Make yourself invisible for a short time.",
     0,
     17,
     {1, 0, 0, 0, 0, 1, 1, 0},
     40,
     0,
     0,
     -1,
     0,
     0,
     cast_unseen},
    {"XRAY",
     "Allows you to see through walls for a short time.",
     0,
     18,
     {0, 0, 0, 0, 1, 0, 0, 1},
     40,
     0,
     0,
     -1,
     0,
     0,
     cast_xray},
    {"NEGATEMAGIC",
     "Temporarily stops casting of spells from its target.",
     1,
     19,
     {0, 0, 1, 0, 1, 0, 0, 1},
     70,
     0,
     0,
     -1,
     0,
     0,
     cast_negate_magic},
    {"EXPLODE",
     "Creates a powerful explosion hurting all.",
     0,
     20,
     {1, 1, 0, 0, 1, 0, 0, 1},
     70,
     0,
     0,
     -1,
     0,
     0,
     cast_explode},
    {"INVISIBLE",
     "Causes you to dissapear for a long time.",
     0,
     21,
     {0, 1, 0, 0, 0, 1, 0, 1},
     70,
     0,
     0,
     -1,
     0,
     0,
     cast_invisible},
    {"BOLT",
     "Fires a bolt of lightning at a target.",
     2,
     22,
     {1, 0, 0, 0, 1, 0, 0, 1},
     70,
     0,
     0,
     -1,
     7,
     150,
     cast_bolt},
    {"PARALYZE",
     "Paralyze an opponent for a short time.",
     1,
     23,
     {1, 0, 0, 0, 0, 1, 1, 1},
     70,
     0,
     0,
     -1,
     0,
     0,
     cast_paralyze},
    {"STEAL",
     "Take something from its target.",
     1,
     24,
     {0, 1, 0, 0, 0, 1, 1, 0},
     70,
     0,
     0,
     -1,
     0,
     0,
     cast_steal},
    {"DISCLOSE",
     "Makes the unseen seen for a brief time.",
     0,
     25,
     {0, 0, 0, 0, 1, 1, 1, 0},
     70,
     0,
     0,
     -1,
     0,
     0,
     cast_disclose},
    {"CHARM",
     "Changes a monster from EVIL to GOOD.",
     1,
     26,
     {1, 0, 0, 0, 0, 1, 1, 0},
     70,
     0,
     0,
     -1,
     0,
     0,
     cast_charm},
    {"SEEN",
     "Makes everything that is invisible visible.",
     0,
     27,
     {0, 0, 0, 0, 1, 1, 1, 1},
     70,
     0,
     0,
     -1,
     0,
     0,
     cast_seen},
    {"CRAZY",
     "Confuses a monster for a short time.",
     1,
     28,
     {0, 0, 0, 0, 1, 1, 0, 0},
     70,
     0,
     0,
     -1,
     0,
     0,
     cast_crazy},
    {"FIRESTORM",
     "Shoots a wind of flame in opponents direction.",
     2,
     29,
     {0, 1, 0, 0, 1, 0, 0, 1},
     70,
     0,
     0,
     -1,
     6,
     175,
     cast_firestorm},
    {"BLIZZARD",
     "Shoots a hail storm in opponents direction.",
     2,
     30,
     {1, 1, 0, 0, 1, 0, 0, 0},
     70,
     0,
     0,
     -1,
     5,
     200,
     cast_blizzard},
    {"SAVEALL",
     "Increases armor of all nearby.",
     0,
     31,
     {0, 0, 1, 1, 1, 0, 0, 1},
     70,
     0,
     0,
     -1,
     0,
     0,
     cast_save_all},
    {"HURRICANE",
     "Sends a gale in the direction of a foe.",
     2,
     32,
     {0, 1, 0, 0, 1, 1, 0, 1},
     70,
     0,
     0,
     -1,
     8,
     250,
     cast_hurricane},
    {"SCARE",
     "Causes a monster to dissapear in fear.",
     1,
     33,
     {0, 0, 1, 0, 1, 1, 0, 0},
     70,
     0,
     0,
     -1,
     0,
     0,
     cast_scare},
    {"TELEPORT",
     "Teleports you to the nearest Stairway/Castle/Dungeon...",
     0,
     34,
     {1, 0, 0, 1, 0, 0, 0, 1},
     70,
     0,
     0,
     -1,
     0,
     0,
     cast_teleport},
    {"KILL",
     "Sends a lethal bolt of energy at something.",
     2,
     35,
     {1, 0, 0, 0, 0, 1, 0, 1},
     70,
     0,
     0,
     -1,
     7,
     300,
     cast_kill},
    {"HIDEALL",
     "All present become unseen for a short time.",
     0,
     36,
     {1, 1, 0, 0, 1, 1, 0, 0},
     70,
     0,
     0,
     -1,
     0,
     0,
     cast_hide_all},
    {"SWEARALL",
     "Reduces the effectiveness of armor of all around.",
     0,
     37,
     {0, 0, 1, 0, 1, 1, 0, 1},
     70,
     0,
     0,
     -1,
     0,
     0,
     cast_swear_all},
    {"WIZARDEYE",
     "Allows you to see through walls for a long time.",
     0,
     38,
     {1, 1, 0, 0, 1, 1, 1, 1},
     70,
     0,
     0,
     1,
     0,
     0,
     cast_wizard_eye},
    {"TORNADO",
     "Sends a lethal wind in the direction of your opponent.",
     2,
     39,
     {0, 1, 0, 0, 1, 1, 0, 1},
     70,
     0,
     0,
     1,
     8,
     325,
     cast_tornado},
    {"CHARMALL",
     "Changes all evil in area to good.",
     0,
     40,
     {1, 0, 0, 0, 1, 1, 1, 0},
     70,
     0,
     0,
     1,
     0,
     0,
     cast_charm_all},
    {"CRAZYALL",
     "Confuses all monsters in the area for a short time.",
     0,
     41,
     {1, 1, 0, 0, 1, 1, 0, 1},
     70,
     0,
     0,
     5,
     0,
     0,
     cast_crazy_all},
    {"BRIGHTLIGHT",
     "Produces eternal light.",
     0,
     42,
     {1, 0, 0, 1, 1, 0, 0, 1},
     70,
     0,
     0,
     5,
     0,
     0,
     cast_bright_light},
    {"SLIME",
     "Changes all evil in area to slime.",
     0,
     43,
     {0, 1, 0, 0, 1, 1, 0, 0},
     70,
     0,
     0,
     5,
     0,
     0,
     cast_slime}};

/*
The special items, 18 of them.
*/
static struct item item[18] = {
    {"Nothing", "Nothing", 0, 0, 0, -1, 0, 0, NULL},
    {"Jail Key", "Opens one jail door.", 0, 0, 0, -1, 0, 0, NULL},
    {"Boat gate key", "Allows you to pass through one boat gate.", 0, 0, 0, -1,
     0, 0, NULL},
    {"Hiking Boots", "Allows you to walk through the mountains.", 1, 2500, 0,
     -1, 0, 0, NULL},
    {"Wizards Staff", "Does not drain your magical powers when casting spells.",
     0, 2000, 0, -1, 0, 0, NULL},
    {"Clerics Rod", "Does not drain your magical powers when casting spells.",
     0, 2000, 0, -1, 0, 0, NULL},
    {"Amulet", "Protects you from the undead.", 1, 1500, 0, -1, 0, 0, NULL},
    {"Torch", "Illuminates a darkened area for 10 minutes.", 1, 5, 0, -1, 0, 1,
     use_torch},
    {"Charm", "This is a Charm", 0, 1000, 0, -1, 0, 0, NULL},
    {"Healing Potion", "Restores some of your health.", 1, 50, 0, -1, 0, 1,
     use_healing_potion},
    {"Great Potion", "Restores your health fully", 1, 125, 0, -1, 0, 1,
     use_great_potion},
    {"Red Ring", "First ring out of 7 possible.", 0, 0, 0, -1, 0, 0, NULL},
    {"Green Ring", "Second ring out of 7 possible.", 0, 0, 0, -1, 0, 0, NULL},
    {"Blue Ring", "Third ring out of 7 possible.", 0, 0, 0, -1, 0, 0, NULL},
    {"Black Ring", "Forth Ring out of 7 possible.", 0, 0, 0, -1, 0, 0, NULL},
    {"Purple Ring", "Fifth Ring out of 7 possible.", 0, 0, 0, -1, 0, 0, NULL},
    {"Silver Ring", "Sixth Ring out of 7 possible.", 0, 0, 0, -1, 0, 0, NULL},
    {"Golden Ring", "Seventh Ring out of 7 possible.", 0, 0, 0, -1, 0, 0,
     NULL}};

/*
The three worlds whose bartender gives a hint with a drink (BARHINT).
*/
static int bar_world[3] = {1, 6, 15};

/*
The tavern drinks, the unit offers and the hit-point offers: 18 entries.
*/
static struct drink drink[18] = {
    {"Beer", 0, 10, 1},          {"Wine", 0, 12, 1},
    {"Whiskey", 0, 14, 1},       {"Brandy", 0, 16, 1},
    {"Whatever", 0, 18, 2},      {"10 Units", 0, 3, 10},
    {"50 Units", 0, 10, 50},     {"100 Units", 0, 15, 100},
    {"200 Units", 0, 25, 200},   {"300 Units", 0, 35, 300},
    {"500 Units", 0, 45, 500},   {"1 Hitpoint", 0, 1000, 1},
    {"3 Hitpoints", 0, 3000, 3}, {"5 Hitpoints", 0, 5000, 5},
    {"7 Hitpoints", 0, 7000, 7}, {"8 Hitpoints", 0, 8000, 8},
    {"9 Hitpoints", 0, 9000, 9}, {"10 Hitpoints", 0, 10000, 10}};

#endif

#endif
