#ifdef GCWINNT
/***************************************************************************
 *                                                                         *
 *   OLTIMA.H                                                              *
 *                                                                         *
 *   Oltima 2000 2.00 (DialSoft), a role-playing game module for           *
 *   Worldgroup NT, reconstructed from the C of the DOS module.  The       *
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
 *   Function blocks cite NT virtual addresses. Field annotations give NT
 *   offsets measured by BCC32 with the production headers and flags.
 *   Segmented addresses and byte counts in old prose refer to DOS.
 *   onHoldText retains its old DOS offset below its explicit NT annotation.
 *                                                                         *
 *   Include order for the C files: "gcomm.h", "majorbbs.h", "oltima.h",   *
 *   "diaolt.h".  OLTMAIN.C defines OLTMAIN_OWNER before this include: it  *
 *   then defines the data tables, the module block and (itself) the       *
 *   variables below.  OLTMAGIC.C defines OLTMAGIC_TABLES and gets its     *
 *   own copy of the tables.  The other objects get neither.               *
 *                                                                         *
 ***************************************************************************/
#else
/***************************************************************************
 *                                                                         *
 *   OLTIMA.H                                                              *
 *                                                                         *
 *   Oltima 2000 2.00 (DialSoft), a role-playing game module for The Major *
 *   BBS.  The module is built from eight source objects: OLTMAIN (the      *
 *   start-up, the module block, the input routine, the registration       *
 *   check, the status line, the map, the characters, monsters and combat, *
 *   and the variables the other objects share), OLTMAGIC (the spells,     *
 *   items, shops, stealing, jail, ports, bank and high scores), and the   *
 *   six small caches OLTMON1-3 (monsters) and OLTMAP1-3 (maps).  This     *
 *   header holds what they share: the record layouts, the variables more  *
 *   than one object uses, the prototypes of every function called from    *
 *   another object, and the tables of game data that OLTMAIN and OLTMAGIC *
 *   both start with.                                                      *
 *                                                                         *
 *   The exported functions have the original's names; every other name    *
 *   says what the code does with the thing, taken from its uses and from  *
 *   the game's messages.  The prototypes take their parameter names from  *
 *   the function definitions.  A record field that no code reads (the     *
 *   unused bytes at the end of a record, a value only stored once) keeps  *
 *   the name unk_ and its offset, and its comment says so.                *
 *                                                                         *
 *   Include order for the C files: "gcomm.h", "majorbbs.h", "oltima.h",   *
 *   "diaolt.h".  OLTMAIN.C defines OLTMAIN_OWNER before this include: it  *
 *   then defines the data tables, the module block and (itself) the       *
 *   variables below.  OLTMAGIC.C defines OLTMAGIC_TABLES and gets the     *
 *   same tables without the module block.  The other objects get neither. *
 *                                                                         *
 ***************************************************************************/
#endif

#ifndef OLTIMA_H
#define OLTIMA_H

#ifdef GCWINNT
/*
The Worldgroup 3 SDK names of the Btrieve and memory calls of the 6.x kernel.
*/
#define opnbtv(name, size) dfaOpen(name, size, NULL)
#define clsbtv(file) dfaClose(file)
#define setbtv(file) dfaSetBlk(file)
#define rstbtv() dfaRstBlk()
#define absbtv() dfaAbs()
#define qrybtv(key, num, op) dfaQuery(key, num, op)
#define qeqbtv(key, num) dfaQueryEQ(key, num)
#define qnpbtv(op) dfaQueryNP(op)
#define gabbtv(rec, pos, num) dfaGetAbs(rec, pos, num)
#define getbtv(rec, key, num, op) dfaGetLock(rec, key, num, op, 0)
#define insbtv(rec) dfaInsert(rec)
#define updbtv(rec) dfaUpdate(rec)
#define delbtv() dfaDelete()
typedef struct dfablk BTVFILE;
#define STATIC static

#endif
/*--- records --------------------------------------------------------------*/

#ifdef GCWINNT
/*
Reaching the volatile record.  The kernel keeps one struct vda per user
(dclvda(sizeof(struct vda)), called at 2:3084 in _OLTMEMORY).  The current
user's is vdaptr, any user's is vdaoff(unum); both are plain char pointers in
the SDK header, so the module reads them through these two macros.  The
original reloaded the pointer for every field it touched (the code calls
vdaoff once per statement), which is what these macros give.
*/
#else
/*
Reaching the volatile record.  The kernel keeps one struct vda per user
(dclvda(sizeof(struct vda)), called in oltmemory).  The current user's is
vdaptr, any user's is vdaoff(unum); both are plain char pointers in the SDK
header, so the module reads them through these two macros.  The original
reloaded the pointer for every field it touched (the code calls vdaoff once
per statement), which is what these macros give.
*/
#endif
#define VDA ((struct vda*)vdaptr)
#define VDAOF(unum) ((struct vda*)vdaoff(unum))

#ifdef GCWINNT
/*
The monster record, 200 bytes: one record of DIAOLTMN.DAT (opnbtv size 0xC8
at 2:0044; keys: an int at +0 and the world, an int at +76).  OLTMON1-3 keep
seven worlds of 40 of them each; OLTMAIN keeps one more as the record buffer
(monster_rec), and cur_monster points at the monster being worked on.  A
negative user number in the combat routines means a monster: the slot is
-(unum + 1), see monster_record_by_slot.  Where a monster and a player share a
quantity the two records hold it at different offsets; 2:C779 (a monster
dies) is the place where one is added into the other.
*/
/* NT record size: 0xC8 bytes. */
#else
/*
The monster record, 200 bytes: one record of DIAOLTMN.DAT (opnbtv size 0xC8;
keys: an int at +0 and the world, an int at +76).  OLTMON1-3 keep seven
worlds of 40 of them each; OLTMAIN keeps one more as the record buffer
(monster_rec), and cur_monster points at the monster being worked on.  A
negative user number in the combat routines means a monster: the slot is
-(unum + 1), see monster_record_by_slot.  Where a monster and a player share
a quantity the two records hold it at different offsets; 2:D1E5 (a monster
dies) is the place where one is added into the other.
*/
#endif
struct monster {      /* monster, 200 */
#ifdef GCWINNT
  SHORT number;         /* +0x00  the record number, key 0 */
  SHORT kind;           /* +0x02  the kind: index into the 68 name
                              pointers */
  SHORT abilities[6];   /* +0x04  six abilities in the player order;
                              a blow uses [0] strength, [2]
                              constitution and [4] dexterity */
#else
  int number;         /* +0x00  the record number, key 0 */
  int kind;           /* +0x02  the kind: index into the 68 name
                              pointers */
  int abilities[6];   /* +0x04  six abilities in the player order;
                              a blow uses [0] strength, [2]
                              constitution and [4] dexterity */
#endif
  long hit_points;    /* +0x10  its hit points, cut by every hit */
  long gold;          /* +0x14  its gold: added to the killer */
#ifdef GCWINNT
  SHORT carried[20];    /* +0x18  what it carries: item numbers (4000
                              up ammunition) */
  SHORT level;          /* +0x40  its level, 1 to 99 in the file */
  SHORT weapon_num;     /* +0x42  index into the weapon table */
  SHORT armor_num;      /* +0x44  index into the armour table (0 to
                              5) */
  SHORT shield_num;     /* +0x46  index into the material table (0 to
                              5) */
  SHORT map_row;        /* +0x48  map row, 0 to 47 */
  SHORT map_col;        /* +0x4A  map column, 0 to 157 */
  SHORT map_world;      /* +0x4C  world number; -1 when dead, key
                              1 */
  SHORT home_row;       /* +0x4E  row it started in (a copy of
                              map_row) */
  SHORT home_col;       /* +0x50  column it started in (a copy of
                              map_col) */
  SHORT home_world;     /* +0x52  world it started in (a copy of
                              map_world) */
  SHORT food;           /* +0x54  food it gives the killer (added to
                              the killer's food) */
  SHORT range;          /* +0x56  how far from home it may wander,
                              999 in most records */
  SHORT domain;         /* +0x58  where it may walk, 0 to 6
                              (oltchkdom) */
  SHORT hostile;        /* +0x5A  1 = it attacks; 0 after CHARM */
  SHORT target;         /* +0x5C  who it fights: a user number or
                              -9999 */
  SHORT direction;      /* +0x5E  the way it walks, 0 to 7 */
  SHORT dead;           /* +0x60  1 once it is dead */
  SHORT ammo_qty[20];   /* +0x62  count of each ammunition kind it
                              carries */
  SHORT ingredients[8]; /* +0x8A  ingredients it gives the killer
                              (added to the killer's counts) */
  SHORT sleep_count;    /* +0x9A  turns left asleep */
  SHORT armor_boost;    /* +0x9C  armour boost, -10 to 10 (HELP,
                              VOODOO) */
  SHORT invis_time;     /* +0x9E  turns left hidden */
  SHORT paralyze_time;  /* +0xA0  paralysis left */
  SHORT confuse_time;   /* +0xA2  confusion left */
  SHORT nospell_time;   /* +0xA4  turns it cannot cast
                              (NEGATEMAGIC) */
  SHORT exp_pct;        /* +0xA6  per cent of the usual experience,
                              20 to 150 in the file */
  /* (sic) unread in DIAOLT.DLL */
#else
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
#endif
  char unk_0xA8[32];  /* +0xA8  (no code reads these bytes) */
};

#ifdef GCWINNT
/*
One port ("hole") of a world: 20 bytes, twenty to a record of DIAOLTHL.DAT
(field ports of the record) and twenty to a world of the map caches (field
ports of the world).  Six words are copied (4:08FD-0983); the last eight
bytes are zero in every shipped record and nothing reads them.
*/
/* NT record size: 0x14 bytes. */
#else
/*
One port ("hole") of a world: 20 bytes, twenty to a record of DIAOLTHL.DAT
(field ports of the record) and twenty to a world of the map caches (field
ports of the world).  Six words are copied by the map loaders; the last eight
bytes are zero in every shipped record and nothing reads them.
*/
#endif
struct holeent {    /* holeent, 20 */
#ifdef GCWINNT
  SHORT state;        /* +0x00  state: 1 steady, 2 lit, 3 blank
                            (they blink) */
  SHORT row;          /* +0x02  map row, 0 to 47 */
  SHORT col;          /* +0x04  map column, 0 to 157 */
  SHORT dest_row;     /* +0x06  destination row */
  SHORT dest_col;     /* +0x08  destination column */
  SHORT dest_world;   /* +0x0A  destination world */
  /* (sic) unread in DIAOLT.DLL */
#else
  int state;        /* +0x00  state: 1 steady, 2 lit, 3 blank
                            (they blink) */
  int row;          /* +0x02  map row, 0 to 47 */
  int col;          /* +0x04  map column, 0 to 157 */
  int dest_row;     /* +0x06  destination row */
  int dest_col;     /* +0x08  destination column */
  int dest_world;   /* +0x0A  destination world */
#endif
  char unk_0x0C[8]; /* +0x0C  (no code reads these bytes) */
};

#ifdef GCWINNT
/*
One jail cell of a world: 15 bytes, twenty to a record of DIAOLTJL.DAT (field
cells of the record) and twenty to a world of the map caches (field cells of
the world).  Five words are
copied (4:0A13-0A7C); the last five bytes are never read.
*/
/* Packed to 15 bytes (matching DOS & shipped ELWOLTJL.BCR 350-byte record; fixes OLT-PORT-01). */
#pragma pack(push, 1)
#else
/*
One jail cell of a world: 15 bytes, twenty to a record of DIAOLTJL.DAT (field
cells of the record) and twenty to a world of the map caches (field cells of
the world).  Five words are copied by the map loaders; the last five bytes
are never read.
*/
#endif
struct jailent {    /* jailent, 15 */
#ifdef GCWINNT
  SHORT door_row;     /* +0x00  map row of the cell door (nonzero
                            when the cell exists) */
  SHORT door_col;     /* +0x02  map column of the cell door */
  SHORT cell_row;     /* +0x04  row inside the cell */
  SHORT cell_col;     /* +0x06  column inside the cell */
  SHORT occupied;     /* +0x08  occupied: 1 when a prisoner is in
                            it */
  /* (sic) unread in DIAOLT.DLL */
#else
  int door_row;     /* +0x00  map row of the cell door (nonzero
                            when the cell exists) */
  int door_col;     /* +0x02  map column of the cell door */
  int cell_row;     /* +0x04  row inside the cell */
  int cell_col;     /* +0x06  column inside the cell */
  int occupied;     /* +0x08  occupied: 1 when a prisoner is in
                            it */
#endif
  char unk_0x0A[5]; /* +0x0A  (no code reads these bytes) */
};
#ifdef GCWINNT
#pragma pack(pop)
#endif

#ifdef GCWINNT
/*
One world of the map caches OLTMAP1-3, 0x2120 bytes (imul 0x2120 at 4:0AE7);
seven of them per object.  The map is 48 rows of 162 bytes (a text row of 160
characters and the zero byte the loader stores at [160], strcpy'd out of the
map records at 4:075C; the last byte of a row is never used), the twenty
ports and, behind a flag that says the jail file was read, the twenty jail
cells.
*/
/* NT record size: 0x2134 bytes. */
#else
/*
One world of the map caches OLTMAP1-3, 0x2120 bytes; seven of them per
object.  The map is 48 rows of 162 bytes (a text row of 160 characters and
the zero byte the loader stores at [160], strcpy'd out of the map records;
the last byte of a row is never used), the twenty ports and, behind a flag
that says the jail file was read, the twenty jail cells.
*/
#endif
struct world {              /* world, 8480 */
#ifdef GCWINNT
  SHORT number;               /* +0x00  the world number */
#else
  int number;               /* +0x00  the world number */
#endif
  char map[48][162];        /* +0x02  the map: 48 rows of 162 bytes */
  struct holeent ports[20]; /* +0x1E62  the twenty ports */
#ifdef GCWINNT
  SHORT jail_read;            /* +0x1FF2  1 when the jail record was
                                    read */
#else
  int jail_read;            /* +0x1FF2  1 when the jail record was
                                    read */
#endif
  struct jailent cells[20]; /* +0x1FF4  the twenty jail cells */
};

#ifdef GCWINNT
/*
The map record, 1946 bytes: one record of DIAOLTMP.DAT (opnbtv size 0x79A at
2:00B2, key an int at +0); the buffer sits behind the seven worlds of each
OLTMAP object (10:E7E0).  A world is four records (keys n, n+100, n+200 and
n+300 for world n), twelve map rows of 162 bytes each (4:0744-0761).
*/
/* NT record size: 0x79A bytes. */
#else
/*
The map record, 1946 bytes: one record of DIAOLTMP.DAT (opnbtv size 0x79A,
key an int at +0); each OLTMAP object has a buffer for one.  A world is four
records (keys n, n+100, n+200 and n+300 for world n), twelve map rows of 162
bytes each.
*/
#endif
struct maprec {       /* maprec, 1946 */
#ifdef GCWINNT
  SHORT number;         /* +0x00  the record number, key 0 */
#else
  int number;         /* +0x00  the record number, key 0 */
#endif
  char rows[12][162]; /* +0x02  twelve map rows of 162 bytes */
};

#ifdef GCWINNT
/*
The player record of DIAOLTPL.DAT.  The file says 450 bytes but the module
opens it with 452 (opnbtv at 2:005A), the record buffer player_rec is 452
bytes (5:3FA6 up to the monster pointer at 5:416A) and _OLTMAKCHA clears 452
bytes of the volatile record (setmem(vdaptr,0x1C4,0) at 2:426F).  Keys: the
user-id as a string at +0, 30 bytes (duplicates allowed), and the name at +30,
15 bytes.  It sits at the start of struct vda, so a loaded character is the
current user's volatile record.  Notes marked (msg) take the meaning from the
message the field is printed with (UPDSTR ...).
*/
/* NT record size: 0x1C8 bytes. */
#else
/*
The player record of DIAOLTPL.DAT.  The file says 450 bytes but the module
opens it with 452, the record buffer player_rec is 452 bytes and oltmakcha
clears 452 bytes of the volatile record.  Keys: the user-id as a string at
+0, 30 bytes (duplicates allowed), and the name at +30, 15 bytes.  It sits at
the start of struct vda, so a loaded character is the current user's volatile
record.  Notes marked (msg) take the meaning from the message the field is
printed with (UPDSTR ...).
*/
#endif
struct player {        /* player, 452 */
  char userid[30];     /* +0x00  the user-id, key 0 */
  char name[15];       /* +0x1E  the character name, key 1 */
#ifdef GCWINNT
  SHORT strength;        /* +0x2E  ability 1 (msg UPDSTR); class and
                               race add to it at creation */
  SHORT intelligence;    /* +0x30  ability 3 (msg UPDINT) */
  SHORT constitution;    /* +0x32  ability 5 (msg UPDCON) */
  SHORT wisdom;          /* +0x34  ability 2 (msg UPDWIS) */
  SHORT dexterity;       /* +0x36  ability 4 (msg UPDDEX) */
  SHORT charisma;        /* +0x38  ability 6 (msg UPDCHA) */
  long experience;     /* +0x3C  experience (msg UPDEXP) */
  long hit_points;     /* +0x40  hit points, 200 at creation (msg
                               UPDHIT) */
  long gold;           /* +0x44  gold, 300 at creation (msg
                               UPDGOL) */
  SHORT inventory[20];   /* +0x48  the pack: twenty item numbers (2000
                               up weapons, 4000 up ammunition) */
  SHORT level;           /* +0x70  the level, 1 at creation (msg
                               UPDLVL) */
  SHORT class_num;       /* +0x72  class: index into the class
                               table */
  SHORT race_num;        /* +0x74  race: index into the race table */
  SHORT weapon_num;      /* +0x76  weapon in hand: index into the
                               weapon table (msg UPDWEA) */
  SHORT armor_num;       /* +0x78  armour: index into the armour table
                               (msg UPDARM) */
  SHORT shield_num;      /* +0x7A  shield: index into the material
                               table (msg UPDSLD) */
  SHORT map_row;         /* +0x7C  map row, 16 at creation */
  SHORT map_col;         /* +0x7E  map column, 37 at creation */
  SHORT map_world;       /* +0x80  world number, 0 at creation */
  /* (sic) unread in DIAOLT.DLL */
  SHORT unk_0x7F;        /* +0x82  only stored (0 at creation), never
                               read */
  SHORT ingredients[8];  /* +0x84  count of each of the eight
                               ingredients (regents); monsters add
                               theirs */
  long food;           /* +0x94  food, 250 at creation (msg
                               UPDFOD) */
  SHORT step_count;      /* +0x98  steps taken; every fifth uses a
                               unit of food */
  SHORT ammo_qty[20];    /* +0x9A  count of each kind of ammunition
                               held, by ammunition number */
  SHORT dead;            /* +0xC2  1 = dead */
  SHORT on_horse;        /* +0xC4  1 = riding a horse */
  SHORT horse_slot;      /* +0xC6  monster slot of the horse ridden */
  SHORT galloping;       /* +0xC8  1 = the horse gallops */
  SHORT on_boat;         /* +0xCA  1 = on a boat (the frigate) */
  char spell_qty[50];  /* +0xCC  how many of each of the fifty
                               spells made */
  SHORT magic_power;     /* +0xFE  magic power left; full (magic_max)
                               at creation */
  SHORT magic_max;       /* +0x100  top magic power, from the class
                               table */
  SHORT spell_level_adj; /* +0x102  added to every spell level, from
                               the class table */
  SHORT crime;           /* +0x104  why arrested: 1 stealing, 2
                               fighting, 3 vandalism */
  SHORT burn_count;      /* +0x106  turns left on fire */
  SHORT poison_count;    /* +0x108  turns of poison left */
  SHORT sleep_count;     /* +0x10A  turns left asleep */
  SHORT armor_boost;     /* +0x10C  armour boost, -10 to 10 (HELP,
                               VOODOO) */
  SHORT invis_time;      /* +0x10E  invisibility left, 999 = for
                               good */
  SHORT light_time;      /* +0x110  light left, 999 = for good */
  SHORT owl_eyes;        /* +0x112  1 while owl eyes shows the map */
  SHORT xray_time;       /* +0x114  x-ray sight left, 999 = for
                               good */
  SHORT paralyze_time;   /* +0x116  paralysis left */
  long max_hit_points; /* +0x118  top hit points, 200 at creation */
  long bank_gold;      /* +0x11C  gold in the bank */
  /* (sic) unread in DIAOLT.DLL */
  char unk_0x11D[167]; /* +0x120  (no code reads these bytes) */
#else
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
#endif
};

#ifdef GCWINNT
/*
The record of DIAOLTJL.DAT, 350 bytes (opnbtv size 0x15E at 2:0070, key an
int at +0, the world); the buffer is jail_rec.  Twenty cells (field cells) and
48 bytes nobody reads.
*/
/* Packed to 350 bytes (matching DOS & shipped ELWOLTJL.BCR; fixes OLT-PORT-01). */
#pragma pack(push, 1)
#else
/*
The record of DIAOLTJL.DAT, 350 bytes (opnbtv size 0x15E, key an int at +0,
the world); the buffer is jail_rec.  Twenty cells (field cells) and 48 bytes
nobody reads.
*/
#endif
struct jail {               /* jail, 350 */
#ifdef GCWINNT
  SHORT world_num;            /* +0x00  the world, key 0 */
#else
  int world_num;            /* +0x00  the world, key 0 */
#endif
  struct jailent cells[20]; /* +0x02  the twenty jail cells */
#ifdef GCWINNT
  /* (sic) unread in DIAOLT.DLL */
  char unk_0x12E[48];       /* +0x142  (no code reads these bytes) */
#else
  char unk_0x12E[48];       /* +0x12E  (no code reads these bytes) */
#endif
};
#ifdef GCWINNT
#pragma pack(pop)
#endif

#ifdef GCWINNT
/*
One line of the high-score table: 75 bytes, five to a record of
DIAOLTHI.DAT (field best).  The fields are the ones 2:F5A6 stores.
*/
/* NT record size: 0x4C bytes. */
#else
/*
One line of the high-score table: 75 bytes, five to a record of
DIAOLTHI.DAT (field best).  The fields are the ones 3:9F58 stores.
*/
#endif
struct hientry {      /* hientry, 75 */
  char char_name[15]; /* +0x00  the character name (player
                              name) */
  char userid[30];    /* +0x0F  the user-id (usaptr->userid) */
#ifdef GCWINNT
  SHORT level;          /* +0x2E  the level */
  long experience;    /* +0x30  the experience */
  /* (sic) unread in DIAOLT.DLL */
  char unk_0x33[24];  /* +0x34  (no code reads these bytes) */
#else
  int level;          /* +0x2D  the level */
  long experience;    /* +0x2F  the experience */
  char unk_0x33[24];  /* +0x33  (no code reads these bytes) */
#endif
};

#ifdef GCWINNT
/*
The record of DIAOLTHI.DAT, 400 bytes (opnbtv size 0x190 at 2:0086, key an
int at +0, the class), five lines of the table (field best); the buffer is the
OLTMAIN variable at 5:3A74 (2:F0DD, 2:F5A6).
*/
/* NT record size: 0x198 bytes. */
#else
/*
The record of DIAOLTHI.DAT, 400 bytes (opnbtv size 0x190, key an int at +0,
the class), five lines of the table (field best); the buffer is the OLTMAIN
variable hiscore_rec, used by the high score routines of OLTMAGIC.
*/
#endif
struct hiscore {          /* hiscore, 400 */
#ifdef GCWINNT
  SHORT class_num;          /* +0x00  the class, key 0 */
  struct hientry best[5]; /* +0x04  the five best, highest first */
  /* (sic) unread in DIAOLT.DLL */
  char unk_0x179[23];     /* +0x180  (no code reads these bytes) */
#else
  int class_num;          /* +0x00  the class, key 0 */
  struct hientry best[5]; /* +0x02  the five best, highest first */
  char unk_0x179[23];     /* +0x179  (no code reads these bytes) */
#endif
};

#ifdef GCWINNT
/*
The volatile per-user record, 0x7B3 bytes: dclvda(0x7B3) at 2:3084
(in _OLTMEMORY).  It starts with the player record (452 bytes) and goes on with
what the session needs: the visible players' names, the notes of the status
lines, the screen the user sees, the state of the menus, and the area the
spoils of a fight are put in.
*/
/* NT record size: 0x7B8 bytes. */
#else
/*
The volatile per-user record, 0x7B3 bytes: dclvda(0x7B3) in oltmemory.  It
starts with the player record (452 bytes) and goes on with what the session
needs: the visible players' names, the notes of the status lines, the screen
the user sees, the state of the menus, and the area the spoils of a fight are
put in.
*/
#endif
struct vda {                /* vda, 1971 */
  struct player plr;        /* +0x00  the character record, 452 bytes */
#ifdef GCWINNT
  char detail_text[24][18]; /* +0x1C8  24 detail lines "%c %-14.14s" (18
                                    bytes each) */
  SHORT detail_num[24];       /* +0x378  their numbers (1000 = free) */
  SHORT detail_page;          /* +0x3A8  0 = the first page of the details
                                    is shown */
  char msg_line[5][100];    /* +0x3AA  the five message lines of 100
                                    bytes */
  SHORT choice;               /* +0x59E  the number the user picked: menu
                                    line, direction, stat, mark-up */
  SHORT points_left;          /* +0x5A0  points still to give at creation,
                                    30 at the start */
  SHORT screen_up;            /* +0x5A2  1 once a game screen is up (1
                                    after logon) */
  SHORT panel_up;             /* +0x5A4  1 while a panel (inventory, help)
                                    covers the messages */
  SHORT last_msg;             /* +0x5A6  the message last shown; the state
                                    the user is in */
  SHORT saved_row;            /* +0x5A8  map row when the character was
                                    shown (copy of map_row) */
  SHORT saved_col;            /* +0x5AA  map column then */
  SHORT saved_world;          /* +0x5AC  world then */
  /* (sic) unread in DIAOLT.DLL */
  char unk_0x5AA[2];        /* +0x5AE  (no code reads these bytes) */
  /* NT +0x5B0; (sic) Keep onHoldText, trial and key: BCC32 heap layout. */
  char onHoldText[150];    /* +0x5AC  text typed while the cycle ran,
                                    cleared at logon */
  SHORT has_typed;            /* +0x646  1 when onHoldText holds text */
  char screen[9][21];       /* +0x648  the map window, 9 rows of 21 (a
                                    copy of screen_buf) */
  SHORT opponent;             /* +0x706  user number the fight is with;
                                    negative = a monster slot */
  SHORT spoils_qty[20];       /* +0x708  spoils: count of each item
                                    (monster ammo_qty) */
  SHORT spoils_item[20];      /* +0x730  spoils: twenty item numbers
                                    (monster carried) */
  SHORT spoils_shown;         /* +0x758  spoils present: 1 while they are
                                    shown */
  char spoils_name[30];     /* +0x75A  spoils: the name of the monster */
  SHORT spell_num;            /* +0x778  the spell being cast */
  SHORT shop;                 /* +0x77A  the shop the player is in */
  char item_text[30];       /* +0x77C  the list line, e.g. "3-WEPN:
                                    Dagger" */
  SHORT item_num;             /* +0x79A  number of the thing in its
                                    table */
  SHORT item_kind;            /* +0x79C  what sort: 1 weapon, 2 shield, 3
                                    armour ... */
  SHORT price;                /* +0x79E  the price of the thing */
  SHORT item_level;           /* +0x7A0  the level it takes */
  SHORT item_class;           /* +0x7A2  the class it takes, -1 = any */
  SHORT quantity;             /* +0x7A4  how many were asked for */
  SHORT stay_open;            /* +0x7A6  1 when the shop stays open after
                                    the sale */
  SHORT need_dex;             /* +0x7A8  least dexterity it takes */
  SHORT need_str;             /* +0x7AA  least strength it takes */
  SHORT need_con;             /* +0x7AC  least constitution it takes */
  SHORT see_hidden;           /* +0x7AE  1 after DISCLOSE: hidden monsters
                                    show */
  SHORT char_pick;            /* +0x7B0  the character picked from the
                                    list */
  SHORT music_on;             /* +0x7B2  1 when the music is on */
  char first_sight;         /* +0x7B4  set once the player was told of a
                                    sight */
  char invis_shown;         /* +0x7B5  1 once INVIS was sent for the
                                    invisibility */
  char light_mins;          /* +0x7B6  minutes of light last shown */
  /* (sic) unread in DIAOLT.DLL */
  char unk_0x7B2;           /* +0x7B7  (no code reads these bytes) */
#else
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
#endif
};

#ifdef GCWINNT
/*
The record of DIAOLTHL.DAT, 500 bytes (opnbtv size 0x1F4 at 2:009C, key an
int at +0, the world); the buffer is hole_rec.  Twenty ports (field ports),
98 bytes nobody reads.
*/
/* NT record size: 0x1F4 bytes. */
#else
/*
The record of DIAOLTHL.DAT, 500 bytes (opnbtv size 0x1F4, key an int at +0,
the world); the buffer is hole_rec.  Twenty ports (field ports), 98 bytes
nobody reads.
*/
#endif
struct hole {               /* hole, 500 */
#ifdef GCWINNT
  SHORT world_num;            /* +0x00  the world, key 0 */
#else
  int world_num;            /* +0x00  the world, key 0 */
#endif
  struct holeent ports[20]; /* +0x02  the twenty ports */
#ifdef GCWINNT
  /* (sic) unread in DIAOLT.DLL */
#endif
  char unk_0x192[98];       /* +0x192  (no code reads these bytes) */
#ifdef GCWINNT
};

/*
The trial record of a DialSoft product in the system's generic database
(WGSGEN2.DAT): owner and product number are the two halves of its keys.
*/
#define DIALSOFT_PRODUCT 13 /* Oltima 2000 */
/* NT record size: 0x3A bytes. */
struct trial {     /* trial, 58 bytes                     */
  CHAR owner[30]; /* +0x00 (NT) */   /*   always "D"                        */
  CHAR product[26]; /* +0x1E (NT) */ /*   the product number                */
  SHORT first_day; /* +0x38 (NT) */  /*   cofdat() day of the first start   */
#endif
};

/*--- the types of the game tables ---------------------------------------*/

#ifdef GCWINNT
/* NT record size: 0x2 bytes. */
struct monslot { /* monster slot, 2 bytes               */
  char world; /* +0x00 (NT) */    /*   world the monster lives in        */
  char index; /* +0x01 (NT) */    /*   its number in that world's cache  */
};
#else
/* the two bytes of a monster slot (monster_slot)                         */
#define SLOT_WORLD 0 /* world the monster lives in          */
#define SLOT_INDEX 1 /* its number in that world's cache    */
#endif

#ifdef GCWINNT
/* NT record size: 0x12 bytes. */
#endif
struct ingredient { /* spell ingredient, 17 bytes          */
#ifdef GCWINNT
  char name[15]; /* +0x00 (NT) */    /*   name                              */
  SHORT price; /* +0x10 (NT) */        /*   price in the spell shop           */
#else
  char name[15];    /*   name                              */
  int price;        /*   price in the spell shop           */
#endif
};

/*
The three six-value arrays of a class and the one of a race are in the order of
the creation screen: strength, wisdom, intelligence, dexterity, constitution,
charisma.
*/
#ifdef GCWINNT
/* NT record size: 0x36 bytes. */
#endif
struct pclass {        /* character class, 54 bytes           */
#ifdef GCWINNT
  char name[10]; /* +0x00 (NT) */       /*   name                              */
  SHORT stat_min[6]; /* +0x0A (NT) */     /*   lowest ability values at creation */
  SHORT stat_max[6]; /* +0x16 (NT) */     /*   highest ability values            */
  SHORT stat_bonus[6]; /* +0x22 (NT) */   /*   added to the abilities at creation*/
  SHORT steal_base; /* +0x2E (NT) */      /*   base chance to steal              */
  SHORT magic_max; /* +0x30 (NT) */       /*   top magic power (player magic_max)*/
  SHORT spell_level_adj; /* +0x32 (NT) */ /*   added to the level of every spell */
  SHORT exp_scale; /* +0x34 (NT) */       /*   scales the experience per level   */
#else
  char name[10];       /*   name                              */
  int stat_min[6];     /*   lowest ability values at creation */
  int stat_max[6];     /*   highest ability values            */
  int stat_bonus[6];   /*   added to the abilities at creation*/
  int steal_base;      /*   base chance to steal              */
  int magic_max;       /*   top magic power (player magic_max)*/
  int spell_level_adj; /*   added to the level of every spell */
  int exp_scale;       /*   scales the experience per level   */
#endif
};

#ifdef GCWINNT
/* NT record size: 0x16 bytes. */
#endif
struct race {        /* character race, 22 bytes            */
#ifdef GCWINNT
  char name[10]; /* +0x00 (NT) */     /*   name                              */
  SHORT stat_bonus[6]; /* +0x0A (NT) */ /*   added to the abilities (15 in one)*/
#else
  char name[10];     /*   name                              */
  int stat_bonus[6]; /*   added to the abilities (15 in one)*/
#endif
};

#ifdef GCWINNT
/* NT record size: 0x20 bytes. */
#endif
struct armor {   /* armour kind, 31 bytes               */
#ifdef GCWINNT
  char name[15]; /* +0x00 (NT) */ /*   name                              */
  SHORT price; /* +0x10 (NT) */     /*   price in the armour shop          */
  SHORT for_sale; /* +0x12 (NT) */  /*   1 = the shop sells it             */
  SHORT rating; /* +0x14 (NT) */    /*   the higher, the better it protects*/
  SHORT level; /* +0x16 (NT) */     /*   least level to wear it            */
  SHORT need_str; /* +0x18 (NT) */  /*   least strength to wear it         */
  SHORT need_con; /* +0x1A (NT) */  /*   least constitution to wear it     */
  SHORT need_dex; /* +0x1C (NT) */  /*   least dexterity to wear it        */
  SHORT class_num; /* +0x1E (NT) */ /*   class it needs, -1 = any          */
#else
  char name[15]; /*   name                              */
  int price;     /*   price in the armour shop          */
  int for_sale;  /*   1 = the shop sells it             */
  int rating;    /*   the higher, the better it protects*/
  int level;     /*   least level to wear it            */
  int need_str;  /*   least strength to wear it         */
  int need_con;  /*   least constitution to wear it     */
  int need_dex;  /*   least dexterity to wear it        */
  int class_num; /*   class it needs, -1 = any          */
#endif
};

#ifdef GCWINNT
/* NT record size: 0x1A bytes. */
#endif
struct material { /* material, 26 bytes                  */
#ifdef GCWINNT
  char name[10]; /* +0x00 (NT) */  /*   name                              */
  SHORT price; /* +0x0A (NT) */      /*   price in the armour shop          */
  SHORT for_sale; /* +0x0C (NT) */   /*   1 = the shop sells it             */
  SHORT rating; /* +0x0E (NT) */     /*   the higher, the better it protects*/
  SHORT level; /* +0x10 (NT) */      /*   least level to use it             */
  SHORT need_str; /* +0x12 (NT) */   /*   least strength to use it          */
  SHORT need_con; /* +0x14 (NT) */   /*   least constitution to use it      */
  SHORT need_dex; /* +0x16 (NT) */   /*   least dexterity to use it         */
  SHORT class_num; /* +0x18 (NT) */  /*   class it needs, -1 = any          */
#else
  char name[10];  /*   name                              */
  int price;      /*   price in the armour shop          */
  int for_sale;   /*   1 = the shop sells it             */
  int rating;     /*   the higher, the better it protects*/
  int level;      /*   least level to use it             */
  int need_str;   /*   least strength to use it          */
  int need_con;   /*   least constitution to use it      */
  int need_dex;   /*   least dexterity to use it         */
  int class_num;  /*   class it needs, -1 = any          */
#endif
};

#ifdef GCWINNT
/* NT record size: 0x28 bytes. */
#endif
struct weapon {  /* weapon, 38 bytes                    */
#ifdef GCWINNT
  char name[16]; /* +0x00 (NT) */ /*   name                              */
  SHORT price; /* +0x10 (NT) */     /*   price in the weapon shop          */
  SHORT for_sale; /* +0x12 (NT) */  /*   1 = the shop sells it             */
  SHORT damage; /* +0x14 (NT) */    /*   weapon factor of a blow           */
  float range; /* +0x18 (NT) */   /*   1.5 hand weapons, 99.0 shot weapons*/
  SHORT level; /* +0x1C (NT) */     /*   least level to use it             */
  SHORT class_num; /* +0x1E (NT) */ /*   class it needs, -1 = any          */
  SHORT need_dex; /* +0x20 (NT) */  /*   least dexterity to use it         */
  SHORT need_str; /* +0x22 (NT) */  /*   least strength to use it          */
  SHORT need_con; /* +0x24 (NT) */  /*   least constitution to use it      */
  SHORT ammo_num; /* +0x26 (NT) */  /*   ammunition it shoots, -1 = none   */
#else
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
#endif
};

#ifdef GCWINNT
/* NT record size: 0x14 bytes. */
#endif
struct ammo {    /* ammunition or spell shot, 20 bytes  */
#ifdef GCWINNT
  char name[15]; /* +0x00 (NT) */ /*   name                              */
  char symbol; /* +0x0F (NT) */   /*   character drawn for the shot      */
  SHORT for_sale; /* +0x10 (NT) */  /*   1 = the shop sells it             */
  SHORT price; /* +0x12 (NT) */     /*   price in the weapon shop          */
#else
  char name[15]; /*   name                              */
  char symbol;   /*   character drawn for the shot      */
  int for_sale;  /*   1 = the shop sells it             */
  int price;     /*   price in the weapon shop          */
#endif
};

#ifdef GCWINNT
/* NT record size: 0x70 bytes. */
#endif
struct spell {              /* spell, 111 bytes                    */
#ifdef GCWINNT
  char name[15]; /* +0x00 (NT) */            /*   command word                      */
  char desc[60]; /* +0x0F (NT) */            /*   one-line description              */
  SHORT aim; /* +0x4C (NT) */                  /*   0 none, 1 a person, 2 a direction  */
  SHORT level; /* +0x4E (NT) */                /*   the level of the spell            */
  SHORT ingredients[8]; /* +0x50 (NT) */       /*   1 = needs that ingredient         */
  SHORT magic_needed; /* +0x60 (NT) */         /*   least magic power to make it      */
  SHORT int_needed; /* +0x62 (NT) */           /*   least intelligence to make it     */
  SHORT wis_needed; /* +0x64 (NT) */           /*   least wisdom to cast it           */
  SHORT class_num; /* +0x66 (NT) */            /*   class it needs, -1 = any          */
  SHORT ammo_num; /* +0x68 (NT) */             /*   shot drawn for it (ammo table)    */
  SHORT damage; /* +0x6A (NT) */               /*   weapon factor when it harms       */
  SHORT (*routine)(SHORT unum); /* +0x6C (NT) */ /*   routine that casts it             */
#else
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
#endif
};

#ifdef GCWINNT
/* NT record size: 0x5C bytes. */
#endif
struct item {                /* special item, 91 bytes              */
#ifdef GCWINNT
  char name[15]; /* +0x00 (NT) */             /*   name                              */
  char desc[60]; /* +0x0F (NT) */             /*   one-line description              */
  SHORT for_sale; /* +0x4C (NT) */              /*   1 = the magic shop sells it       */
  SHORT price; /* +0x4E (NT) */                 /*   price in the magic shop           */
  SHORT level; /* +0x50 (NT) */                 /*   least level to use it             */
  SHORT class_num; /* +0x52 (NT) */             /*   class it needs, -1 = any          */
  /* (sic) unread in DIAOLT.DLL */
  SHORT unk_0x53; /* +0x54 (NT) */              /*   (never read)                      */
  SHORT usable; /* +0x56 (NT) */                /*   0 = it cannot be used by itself   */
  void (*routine)(SHORT unum); /* +0x58 (NT) */ /*   routine that uses it, or NULL     */
#else
  char name[15];             /*   name                              */
  char desc[60];             /*   one-line description              */
  int for_sale;              /*   1 = the magic shop sells it       */
  int price;                 /*   price in the magic shop           */
  int level;                 /*   least level to use it             */
  int class_num;             /*   class it needs, -1 = any          */
  int unk_0x53;              /*   (never read)                      */
  int usable;                /*   0 = it cannot be used by itself   */
  void (*routine)(int unum); /*   routine that uses it, or NULL     */
#endif
};

#ifdef GCWINNT
/* NT record size: 0x14 bytes. */
struct drink {   /* tavern drink or shop offer, 19 bytes*/
  char name[13]; /* +0x00 (NT) */ /*   name                              */
  /* (sic) unread in DIAOLT.DLL */
  SHORT unk_0x0D; /* +0x0E (NT) */  /*   (never read)                      */
  SHORT price; /* +0x10 (NT) */     /*   price                             */
  SHORT amount; /* +0x12 (NT) */    /*   food or hit points it gives       */
#else
struct drink {   /* drink, food or healing offer, 19  */
  char name[13]; /*   name                              */
  int unk_0x0D;  /*   (never read)                      */
  int price;     /*   price                             */
  int amount;    /*   food or hit points it gives       */
#endif
};

/*--- variables the objects share ---------------------------------------*/

/* data segment 5: OLTMAIN defines OLTMAIN_OWNER before this include */
#ifndef OLTMAIN_OWNER

#ifdef GCWINNT
/*
5:2803: the monster slot table: a pair of bytes (world, index in that
world: struct monslot) for each slot, filled by the monster caches
OLTMON1-3 (4:00F3-010F) and read by 2:B672, 2000 pairs is the span up to
the next shared variable (an upper bound), 6 uses in
OLTMON1,OLTMON2,OLTMON3
*/
extern struct monslot monster_slot[2000]; /* monster slots (world, index) */
#else
/*
5:30B7: the monster slot table: a pair of bytes (world, index in that world:
SLOT_WORLD, SLOT_INDEX) for each slot, filled by the monster caches OLTMON1-3
and read by 2:BF0C, 2000 pairs is the span up to the next shared variable (an
upper bound), used by OLTMON1,OLTMON2,OLTMON3
*/
extern char monster_slot[2000][2]; /* monster slots (world, index) */
#endif

#ifdef GCWINNT
/*
5:37A3: the YORHOR option character, shown for a rider on a horse or a
boat; 1 uses in OLTMAGIC
*/
#else
/*
5:30B6: the YORHOR option character, shown for a rider on a horse or a boat;
used by OLTMAGIC
*/
#endif
extern char horse_symbol; /* option YORHOR (chropt 6) */

#ifdef GCWINNT
/*
5:37A4: the TIMEWARP option character, also the lit porthole; 3 uses in
OLTMAGIC
*/
#else
/*
5:30B5: the TIMEWARP option character, also the lit porthole; used by
OLTMAGIC
*/
#endif
extern char timewarp_symbol; /* option TIMEWARP (chropt 8) */

#ifdef GCWINNT
/*
5:37A5: the CASTLE option character; 2 uses in OLTMAGIC
*/
#else
/*
5:30B4: the CASTLE option character; used by OLTMAGIC
*/
#endif
extern char castle_symbol; /* option CASTLE (chropt 7) */

#ifdef GCWINNT
/*
5:37A6: the YORCHA option character, shown for a player on foot; 1 uses in
OLTMAGIC
*/
#else
/*
5:30B3: the YORCHA option character, shown for a player on foot; used by
OLTMAGIC
*/
#endif
extern char foot_symbol; /* option YORCHA (chropt 5) */

#ifdef GCWINNT
/*
5:37A8: one cooldown counter for each of the twenty worlds (oltworldf lowers
them), 7 uses in OLTMAGIC
*/
#else
/*
5:309E: one cooldown counter for each of the twenty worlds (oltworldf lowers
them), used by OLTMAGIC
*/
#endif
extern char world_wait[20]; /* cooldown of each world */

#ifdef GCWINNT
/*
5:37BC: a 100-byte text buffer (the screen buffer 5:3820 follows it and
is OLTMAIN's own), 102 uses in OLTMAGIC
*/
#else
/*
5:303A: a 100-byte text buffer, used by OLTMAGIC
*/
#endif
extern char text_buf[100]; /* general text buffer */

#ifdef GCWINNT
/*
5:38F4: the world the monster loop works on (-1 = none yet); 25 uses in
OLTMAGIC
*/
extern SHORT world_cursor; /* world the monster loop is on */
#else
/*
5:2F64: the world the monster loop works on (-1 = none yet); used by OLTMAGIC
*/
extern int world_cursor; /* world the monster loop is on */
#endif

#ifdef GCWINNT
/*
5:38F8: the porthole clock, counted up to 15; 3 uses in OLTMAGIC
*/
extern SHORT porthole_clock; /* calls counted, 15 blinks them */
#else
/*
5:2F60: the porthole clock, counted up to 15; used by OLTMAGIC
*/
extern int porthole_clock; /* calls counted, 15 blinks them */
#endif

#ifdef GCWINNT
/*
5:38FE: 1 while the log file OLTIMA.LOG is written (the sysop's key toggles
it); 1 uses in OLTMAGIC
*/
extern SHORT log_on; /* 1 while OLTIMA.LOG is written */
#else
/*
5:2F5A: 1 while the log file OLTIMA.LOG is written (the sysop's key toggles
it); used by OLTMAGIC
*/
extern int log_on; /* 1 while OLTIMA.LOG is written */
#endif

#ifdef GCWINNT
/*
5:3900: the user number of the sysop who toggled the log; the log lines go
to that screen; 1 uses in OLTMAGIC
*/
extern SHORT log_user; /* sysop the log lines go to */
#else
/*
5:2F58: the user number of the sysop who toggled the log; the log lines go to
that screen; used by OLTMAGIC
*/
extern int log_user; /* sysop the log lines go to */
#endif

#ifdef GCWINNT
/*
5:3916: the jail record buffer (DIAOLTJL.DAT, 350 bytes: gabbtv at 4:09E5);
the high-score buffer (400 bytes, 5:3A74) follows it in OLTMAIN's data and
is not shared.  18 uses in OLTMAP1,OLTMAP2,OLTMAP3
*/
#else
/*
5:2DE6: the jail record buffer (DIAOLTJL.DAT, 350 bytes); used by
OLTMAP1,OLTMAP2,OLTMAP3
*/
#endif
extern struct jail jail_rec; /* jail record buffer, 370 bytes */

#ifdef GCWINNT
/*
5:3C04: the hole (port) record buffer (DIAOLTHL.DAT, 500 bytes: gabbtv at
4:08DC), 21 uses in OLTMAP1,OLTMAP2,OLTMAP3
*/
#else
/*
5:2A62: the hole (port) record buffer (DIAOLTHL.DAT, 500 bytes), used by
OLTMAP1,OLTMAP2,OLTMAP3
*/
#endif
extern struct hole hole_rec; /* port record buffer, 500 bytes */

#ifdef GCWINNT
/*
5:3DF8: the twenty ports of the world in play, a copy of world.ports
(memcpy 4:0BFE-0C1E, 400 bytes), 25 uses in
OLTMAGIC,OLTMAP1,OLTMAP2,OLTMAP3
*/
#else
/*
5:28D2: the twenty ports of the world in play, a copy of world.ports (400
bytes), used by OLTMAGIC,OLTMAP1,OLTMAP2,OLTMAP3
*/
#endif
extern struct holeent world_ports[20]; /* the ports of the world in play */

#ifdef GCWINNT
/*
5:3F88: fifteen words filled from options by _OLTINIVAR (2:30C2-31AB), 30
bytes; the 452-byte player record buffer (5:3FA6, gabbtv at 2:4327) follows
it in OLTMAIN's data and is not shared.  19 uses in OLTMAGIC
*/
extern SHORT option_words[15]; /* fifteen words from the options */
#else
/*
5:28B4: fifteen words filled from options by oltinivar, 30 bytes; used by
OLTMAGIC
*/
extern int option_words[15]; /* fifteen words from the options */
#endif

#ifdef GCWINNT
/*
5:416A: far pointer to the monster record that 2:B672 returns (words map_row,
map_col, map_world are read through it, OLTMAGIC 3:0092 ...), 225 uses
in OLTMAGIC
*/
#else
/*
5:26EC: far pointer to the monster record that 2:BF0C returns (words map_row,
map_col, map_world are read through it), used by OLTMAGIC
*/
#endif
extern struct monster* cur_monster; /* the monster being worked on */

#ifdef GCWINNT
/*
5:416E: the monster record buffer (200 bytes = the DIAOLTMN.DAT record,
the word map_world is the world, OLTMON1 4:0078), 9 uses in
OLTMON1,OLTMON2,OLTMON3
*/
#else
/*
5:2624: the monster record buffer (200 bytes = the DIAOLTMN.DAT record, the
word map_world is the world, see OLTMON1), used by OLTMON1,OLTMON2,OLTMON3
*/
#endif
extern struct monster monster_rec; /* monster record buffer, 200 bytes */

#ifdef GCWINNT
/*
5:423E: the Btrieve file pointer of DIAOLTMN.DAT (monsters, opnbtv in
init 2:0044), used by OLTMON1-3, 3 uses in OLTMON1,OLTMON2,OLTMON3
*/
#else
/*
5:2618: the Btrieve file pointer of DIAOLTMN.DAT (monsters, opened by init),
used by OLTMON1,OLTMON2,OLTMON3
*/
#endif
extern BTVFILE* monster_btv; /* monster file DIAOLTMN.DAT */

#ifdef GCWINNT
/*
5:4242: the Btrieve file pointer of DIAOLTMP.DAT (maps, opnbtv in init
2:0044), used by OLTMAP1-3, 3 uses in OLTMAP1,OLTMAP2,OLTMAP3
*/
#else
/*
5:2614: the Btrieve file pointer of DIAOLTMP.DAT (maps, opened by init), used
by OLTMAP1,OLTMAP2,OLTMAP3
*/
#endif
extern BTVFILE* map_btv; /* map file DIAOLTMP.DAT */

#ifdef GCWINNT
/*
5:4246: the Btrieve file pointer of DIAOLTJL.DAT (jail, opnbtv in init
2:0044), used by OLTMAP1-3, 3 uses in OLTMAP1,OLTMAP2,OLTMAP3
*/
#else
/*
5:2610: the Btrieve file pointer of DIAOLTJL.DAT (jail, opened by init), used
by OLTMAP1,OLTMAP2,OLTMAP3
*/
#endif
extern BTVFILE* jail_btv; /* jail file DIAOLTJL.DAT */

#ifdef GCWINNT
/*
5:424A: the Btrieve file pointer of DIAOLTHL.DAT (holes, opnbtv in init
2:0044), used by OLTMAP1-3, 3 uses in OLTMAP1,OLTMAP2,OLTMAP3
*/
#else
/*
5:260C: the Btrieve file pointer of DIAOLTHL.DAT (holes, opened by init),
used by OLTMAP1,OLTMAP2,OLTMAP3
*/
#endif
extern BTVFILE* hole_btv; /* holes file DIAOLTHL.DAT */

#ifdef GCWINNT
/* the player and high-score files and the high-score buffer, for the score
   list in OLTMAGIC */
extern BTVFILE* player_btv; /* player file DIAOLTPL.DAT */
#else
/*
The high score file (DIAOLTHI.DAT) and its 400-byte record buffer, used by
the high score routines, which are in OLTMAGIC in this release.
*/
#endif
extern BTVFILE* hiscore_btv; /* high score file DIAOLTHI.DAT */
extern struct hiscore hiscore_rec; /* high score buffer, 408 bytes */

#endif

#ifdef GCWINNT
/*--- OLTMAIN (code segment 2, 125 public functions) -----------------------*/
#else
/*--- OLTMAIN (code segment 2, public functions) ----------------------------*/
#endif

#ifdef GCWINNT
void EXPORT init__diaolt(void);                                 /* 2:0000 */
void EXPORT oltadddet(SHORT unum, char* name, SHORT detail);        /* 2:663C */
void EXPORT oltaddval(void);                                    /* 2:3AD2 */
void EXPORT oltarnhih(void);                                    /* 2:F7F3 */
void EXPORT oltattack(void);                                    /* 2:BAC5 */
void EXPORT oltbegin(void);                                     /* 2:3224 */
void EXPORT oltboahrs(void);                                    /* 2:DFC0 */
void EXPORT oltchaded(SHORT unum, SHORT dead);                      /* 2:CCFC */
void EXPORT oltclrhlp(void);                                    /* 2:FA01 */
void EXPORT oltclrlin(SHORT unum, SHORT first, SHORT last);           /* 2:472B */
void EXPORT oltcrecha(void);                                    /* 2:465B */
void EXPORT oltcycle(void);                                     /* 2:32FD */
void EXPORT oltdedall(SHORT monnum, SHORT row, SHORT col, SHORT world); /* 2:D54D */
void EXPORT oltdelcha(void);                                    /* 2:470B */
void EXPORT oltdelchr(char* name);                              /* 2:D634 */
void EXPORT oltdeldet(SHORT unum, SHORT detail);                    /* 2:6BC2 */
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
void EXPORT oltinfgam(SHORT page);                                /* 2:4B83 */
void EXPORT oltinform(void);                                    /* 2:E972 */
void EXPORT oltinivar(void);                                    /* 2:308F */
void EXPORT oltinvadd(SHORT unum, SHORT thing);                     /* 2:DE12 */
void EXPORT oltinvdel(SHORT who, SHORT slot);                       /* 2:DD7D */
void EXPORT oltinvent(SHORT unum, SHORT who);                       /* 2:D680 */
void EXPORT oltjumpof(void);                                    /* 2:E216 */
void EXPORT oltloacha(SHORT which);                               /* 2:4AE7 */
void EXPORT oltloamon(void);                                    /* 2:A446 */
void EXPORT oltloamap(void);                                    /* 2:3067 */
void EXPORT oltlookin(SHORT line);                                /* 2:8E26 */
void EXPORT oltmakcha(void);                                    /* 2:4262 */
void EXPORT oltmemory(void);                                    /* 2:307E */
void EXPORT oltminmax(void);                                    /* 2:3774 */
void EXPORT oltmonded(SHORT unum, SHORT monnum);                    /* 2:C779 */
void EXPORT oltmonupd(SHORT slot, SHORT unum, SHORT dir);             /* 2:AFFE */
void EXPORT oltmovmon(void);                                    /* 2:A53B */
void EXPORT oltnomove(SHORT reason);                              /* 2:610A */
void EXPORT oltopens(void);                                     /* 2:B78A */
void EXPORT oltplay(void);                                      /* 2:EFB7 */
void EXPORT oltprnbuf(SHORT unum);                                /* 2:6FDC */
void EXPORT oltprncha(void);                                    /* 2:42E1 */
void EXPORT oltprnchh(SHORT unum, SHORT row, SHORT col, SHORT world, SHORT x, SHORT y,
#else
void EXPORT init__oltini(void);                                 /* 2:0000 */
void EXPORT oltadddet(int unum, char* name, int detail);        /* 2:6AD9 */
void EXPORT oltaddval(void);                                    /* 2:3DA7 */
void EXPORT oltattack(void);                                    /* 2:C3E6 */
void EXPORT oltbegin(void);                                     /* 2:346A */
void EXPORT oltboahrs(void);                                    /* 2:EBF0 */
void EXPORT oltchaded(int unum, int dead);                      /* 2:D7D2 */
void EXPORT oltclrlin(int unum, int first, int last);           /* 2:4A18 */
void EXPORT oltcrecha(void);                                    /* 2:494F */
void EXPORT oltcycle(void);                                     /* 2:3547 */
void EXPORT oltdedall(int monnum, int row, int col, int world); /* 2:E0B6 */
void EXPORT oltdelcha(void);                                    /* 2:49F4 */
void EXPORT oltdelchr(char* name);                              /* 2:E1C4 */
void EXPORT oltdeldet(int unum, int detail);                    /* 2:7106 */
void EXPORT oltdismap(void);                                    /* 2:5001 */
void EXPORT oltdoswit(void);                                    /* 2:E741 */
void EXPORT oltenter(void);                                     /* 2:BC98 */
void EXPORT oltextusr(void);                                    /* 2:379D */
void EXPORT oltfinishc(void);                                   /* 2:411B */
void EXPORT oltfirstt(void);                                    /* 2:6742 */
void EXPORT oltfixmap(void);                                    /* 2:A3F5 */
void EXPORT oltgallup(void);                                    /* 2:EDE1 */
void EXPORT oltgochar(void);                                    /* 2:48C1 */
void EXPORT oltgomenu(void);                                    /* 2:4713 */
void EXPORT olthighsc(void);                                    /* 2:456A */
void EXPORT olthlpmen(void);                                    /* 2:74EB */
void EXPORT oltinfgam(int page);                                /* 2:4EA7 */
void EXPORT oltinform(void);                                    /* 2:F2B8 */
void EXPORT oltinivar(void);                                    /* 2:32D3 */
void EXPORT oltinvadd(int unum, int thing);                     /* 2:EA1F */
void EXPORT oltinvdel(int who, int slot);                       /* 2:E985 */
void EXPORT oltinvent(int unum, int who);                       /* 2:E216 */
void EXPORT oltjumpof(void);                                    /* 2:EE76 */
void EXPORT oltloacha(int which);                               /* 2:4DF9 */
void EXPORT oltloamon(void);                                    /* 2:ABBA */
void EXPORT oltloamap(void);                                    /* 2:32A3 */
void EXPORT oltlookin(int line);                                /* 2:94A1 */
void EXPORT oltmakcha(void);                                    /* 2:4520 */
void EXPORT oltmemory(void);                                    /* 2:32BE */
void EXPORT oltminmax(void);                                    /* 2:3A3D */
void EXPORT oltmonded(int unum, int monnum);                    /* 2:D1E5 */
void EXPORT oltmonupd(int slot, int unum, int dir);             /* 2:B833 */
void EXPORT oltmovmon(void);                                    /* 2:ACB9 */
void EXPORT oltnomove(int reason);                              /* 2:655A */
void EXPORT oltopens(void);                                     /* 2:C030 */
void EXPORT oltplay(void);                                      /* 2:F93A */
void EXPORT oltprnbuf(int unum);                                /* 2:7578 */
void EXPORT oltprncha(void);                                    /* 2:45A7 */
void EXPORT oltprnchh(int unum, int row, int col, int world, int x, int y,
#endif
                      char ch);
#ifdef GCWINNT
void EXPORT oltprndet(SHORT unum, SHORT detail);            /* 2:673F */
void EXPORT oltprngiv(SHORT giver, SHORT taker, SHORT what);  /* 2:F87C */
void EXPORT oltprnhih(SHORT which);                       /* 2:F0AE */
void EXPORT oltprninf(SHORT unum);                        /* 2:4842 */
void EXPORT oltprninv(SHORT unum, SHORT place, char* text); /* 2:DA8B */
void EXPORT oltprnmap(SHORT world);                       /* 2:4D9C */
void EXPORT oltprnmpp(SHORT unum, SHORT world, SHORT row, SHORT col, SHORT x, SHORT y);
void EXPORT oltprnmsg(SHORT unum, char* text);                 /* 2:703F */
void EXPORT oltprnval(void);                                 /* 2:39FB */
void EXPORT oltremcha(SHORT which);                            /* 2:478A */
void EXPORT oltrenter(void);                                 /* 2:DE7C */
void EXPORT oltsavcha(void);                                 /* 2:4550 */
void EXPORT oltsentlk(SHORT unum);                             /* 2:7151 */
void EXPORT oltsetdet(void);                                 /* 2:61ED */
void EXPORT oltsetpic(SHORT row, SHORT col, SHORT world, char ch); /* 2:B9A1 */
void EXPORT oltsubstt(void);                                 /* 2:73DC */
void EXPORT oltsubval(void);                                 /* 2:3C89 */
void EXPORT oltswidet(void);                                 /* 2:8BEA */
void EXPORT oltswitch(void);                                 /* 2:7241 */
void EXPORT olttalkin(void);                                 /* 2:70F7 */
void EXPORT oltupdhih(void);                                 /* 2:F5A6 */
void EXPORT oltupdmon(SHORT oldrow, SHORT oldcol, SHORT row, SHORT col, SHORT world,
                      SHORT mon);
void EXPORT oltupdoth(SHORT orow, SHORT ocol, SHORT nrow, SHORT ncol, SHORT world);
void EXPORT oltuplev(SHORT unum);                              /* 2:EE10 */
void EXPORT oltwelcom(void);                                 /* 2:4213 */
SHORT EXPORT iswall(char ch);                                  /* 2:AFB4 */
SHORT EXPORT oltatkbak(SHORT unum, SHORT dir);                     /* 2:D5E4 */
SHORT EXPORT oltchekon(SHORT unum, SHORT row, SHORT col, SHORT world); /* 2:6E94 */
SHORT EXPORT oltchekonm(SHORT row, SHORT col, SHORT world);          /* 2:B69E */
SHORT EXPORT oltchkdir(SHORT unum, SHORT dir);                     /* 2:5534 */
SHORT EXPORT oltchkdom(SHORT dom, char ch);                      /* 2:AF58 */
SHORT EXPORT oltchkkey(void);                                  /* 2:355D */
SHORT EXPORT oltdetpos(SHORT unum, SHORT detail);                  /* 2:694B */
SHORT EXPORT oltdnarr(void);                                   /* 2:371D */
SHORT EXPORT oltfigpct(void);                                  /* 2:F04D */
SHORT EXPORT oltgetcor(SHORT row, SHORT col, SHORT bearing);         /* 2:A2B1 */
SHORT EXPORT oltgetexp(SHORT unum);                              /* 2:F90E */
SHORT EXPORT oltinarea(SHORT unum, SHORT row, SHORT col, SHORT world); /* 2:63EA */
SHORT EXPORT oltindet(SHORT unum, SHORT detail);                   /* 2:6B88 */
SHORT EXPORT oltingame(SHORT unum);                              /* 2:6E4D */
SHORT EXPORT oltinvpic(SHORT who, SHORT slot);                     /* 2:DD38 */
SHORT EXPORT oltinvrom(SHORT unum);                              /* 2:DD01 */
SHORT EXPORT oltinvslt(SHORT who, SHORT slot);                     /* 2:DCAF */
SHORT EXPORT oltkill(SHORT unum, SHORT row, SHORT col, SHORT world, SHORT dir, SHORT spl);
SHORT EXPORT oltlfarr(void);                                 /* 2:373A */
SHORT EXPORT oltmancha(struct usracc* usa);                  /* 2:44B7 */
SHORT EXPORT oltmoncha(void);                                /* 2:AA02 */
SHORT EXPORT oltmonnum(SHORT row, SHORT col, SHORT world);         /* 2:B714 */
SHORT EXPORT oltmonspl(SHORT kind);                            /* 2:E583 */
SHORT EXPORT oltnotcha(SHORT unum, SHORT slot);                  /* 2:F999 */
SHORT EXPORT oltqeqchn(char* name);                          /* 2:34CB */
SHORT EXPORT oltqeqpla(struct usracc* usa);                  /* 2:3504 */
SHORT EXPORT oltriarr(void);                                 /* 2:3757 */
SHORT EXPORT oltstatus(void);                                /* 2:176A */
SHORT EXPORT oltuparr(void);                                 /* 2:3700 */
SHORT EXPORT oltupbond(SHORT mode, SHORT x, SHORT y, SHORT bearing); /* 2:9655 */
SHORT EXPORT oltdnbond(SHORT mode, SHORT x, SHORT y, SHORT bearing); /* 2:99AF */
SHORT EXPORT oltwhocha(SHORT row, SHORT col, SHORT world);         /* 2:ADD1 */
SHORT EXPORT oltwhofit(SHORT unum, SHORT row, SHORT col, SHORT world, SHORT dir);
SHORT EXPORT oltwhoon(SHORT row, SHORT col, SHORT world);              /* 2:C58C */
SHORT EXPORT oltworlen(char* text);                              /* 2:EDD3 */
SHORT check_activation(CHAR* entered, CHAR* regnum, SHORT product);
SHORT trial_days_left(SHORT product);
SHORT EXPORT reggam(void);                                       /* 2:E603 */
SHORT EXPORT samcar(char ch);                                    /* 2:3AB6 */
void line_input_on(void);
void key_input_on(void);
SHORT olt_logon(void);                                           /* 2:011D */
SHORT olt_input(void);                                           /* 2:0127 */
void olt_status_input(void);                                   /* 2:2ED7 */
void olt_hangup(void);                                         /* 2:2F19 */
void olt_delete_account(char* userid);                         /* 2:2F89 */
void olt_shutdown(void);                                       /* 2:2FD7 */
void olt_midnight_cleanup(void);                               /* 2:305F */
char map_char_wrapped(SHORT row, SHORT col, SHORT world);            /* 2:A98C */
struct monster* monster_record_by_world(SHORT world, SHORT index); /* 2:B620 */
struct monster* monster_record_by_slot(SHORT slot);              /* 2:B672 */
SHORT olt_injoth(void);                                          /* 2:E9C4 */
#else
void EXPORT oltprndet(int unum, int detail);            /* 2:6BF7 */
void EXPORT oltprninf(int unum);                        /* 2:4B50 */
void EXPORT oltprninv(int unum, int place, char* text); /* 2:E669 */
void EXPORT oltprnmap(int world);                       /* 2:50C9 */
void EXPORT oltprnmpp(int unum, int world, int row, int col, int x, int y);
void EXPORT oltprnmsg(int unum, char* text);                 /* 2:75E5 */
void EXPORT oltprnval(void);                                 /* 2:3CC8 */
void EXPORT oltremcha(int which);                            /* 2:4A81 */
void EXPORT oltrenter(void);                                 /* 2:EA95 */
void EXPORT oltsavcha(void);                                 /* 2:483A */
void EXPORT oltsentlk(int unum);                             /* 2:7700 */
void EXPORT oltsetdet(void);                                 /* 2:6641 */
void EXPORT oltsetpic(int row, int col, int world, char ch); /* 2:C29F */
void EXPORT oltsubstt(void);                                 /* 2:79AE */
void EXPORT oltsubval(void);                                 /* 2:3F61 */
void EXPORT oltswidet(void);                                 /* 2:924F */
void EXPORT oltswitch(void);                                 /* 2:7806 */
void EXPORT olttalkin(void);                                 /* 2:76B1 */
void EXPORT oltupdmon(int oldrow, int oldcol, int row, int col, int world,
                      int mon);
void EXPORT oltupdoth(int orow, int ocol, int nrow, int ncol, int world);
void EXPORT oltuplev(int unum);                              /* 2:F76C */
void EXPORT oltwelcom(void);                                 /* 2:44F2 */
int EXPORT iswall(char ch);                                  /* 2:B7EC */
int EXPORT oltatkbak(int unum, int dir);                     /* 2:E169 */
int EXPORT oltchekon(int unum, int row, int col, int world); /* 2:7410 */
int EXPORT oltchekonm(int row, int col, int world);          /* 2:BF3C */
int EXPORT oltchkdir(int unum, int dir);                     /* 2:58B7 */
int EXPORT oltchkdom(int dom, char ch);                      /* 2:B79B */
int EXPORT oltchkkey(void);                                  /* 2:37C1 */
int EXPORT oltdetpos(int unum, int detail);                  /* 2:6E3D */
int EXPORT oltdnarr(void);                                   /* 2:39DA */
int EXPORT oltfigpct(void);                                  /* 2:F9D4 */
int EXPORT oltgetcor(int row, int col, int bearing);         /* 2:A9DD */
int EXPORT oltinarea(int unum, int row, int col, int world); /* 2:6859 */
int EXPORT oltindet(int unum, int detail);                   /* 2:70C2 */
int EXPORT oltingame(int unum);                              /* 2:73C5 */
int EXPORT oltinvpic(int who, int slot);                     /* 2:E93F */
int EXPORT oltinvrom(int unum);                              /* 2:E8FE */
int EXPORT oltinvslt(int who, int slot);                     /* 2:E8AB */
int EXPORT oltkill(int unum, int row, int col, int world, int dir, int spl);
int EXPORT oltlfarr(void);                                 /* 2:39FB */
int EXPORT oltmancha(struct usracc* usa);                  /* 2:4790 */
int EXPORT oltmoncha(void);                                /* 2:B1DA */
int EXPORT oltmonnum(int row, int col, int world);         /* 2:BFB6 */
int EXPORT oltmonspl(int kind);                            /* 2:F215 */
int EXPORT oltqeqchn(char* name);                          /* 2:3723 */
int EXPORT oltqeqpla(struct usracc* usa);                  /* 2:3760 */
int EXPORT oltriarr(void);                                 /* 2:3A1C */
int EXPORT oltstatus(void);                                /* 2:197A */
int EXPORT oltuparr(void);                                 /* 2:39B9 */
int EXPORT oltupbond(int mode, int x, int y, int bearing); /* 2:9D16 */
int EXPORT oltdnbond(int mode, int x, int y, int bearing); /* 2:A085 */
int EXPORT oltwhocha(int row, int col, int world);         /* 2:B5E0 */
int EXPORT oltwhofit(int unum, int row, int col, int world, int dir);
int EXPORT oltwhoon(int row, int col, int world);              /* 2:CFC6 */
int EXPORT oltworlen(char* text);                              /* 2:F730 */
int EXPORT reggam(void);                                       /* 2:F295 */
int EXPORT samcar(char ch);                                    /* 2:3D87 */
int olt_logon(void);                                           /* 2:03A4 */
int olt_input(void);                                           /* 2:03AB */
void olt_status_input(void);                                   /* 2:3106 */
void olt_hangup(void);                                         /* 2:314A */
void olt_delete_account(char* userid);                         /* 2:31BE */
void olt_shutdown(void);                                       /* 2:3212 */
void olt_midnight_cleanup(void);                               /* 2:329E */
char map_char_wrapped(int row, int col, int world);            /* 2:B160 */
struct monster* monster_record_by_world(int world, int index); /* 2:BEB6 */
struct monster* monster_record_by_slot(int slot);              /* 2:BF0C */
void text_input_on(void);                                      /* 2:FA35 */
void key_input_on(void);                                       /* 2:FA87 */
int olt_injoth(void);                                          /* 2:F30B */
#endif

#ifdef GCWINNT
/*--- OLTMAGIC (code segment 3, 101 public functions) ----------------------*/
#else
/*--- OLTMAGIC (code segment 3, public functions) ---------------------------*/
#endif

#ifdef GCWINNT
void EXPORT oltadditm(void);                                      /* 3:2B3B */
void EXPORT oltbankin(void);                                      /* 3:8626 */
void EXPORT oltconjure(SHORT slot);                                 /* 3:81A3 */
void EXPORT oltdelinv(SHORT unum, SHORT thing);                       /* 3:833A */
void EXPORT oltdishit(SHORT unum);                                  /* 3:0000 */
void EXPORT oltdsplin(void);                                      /* 3:08BE */
void EXPORT oltfinish(void);                                      /* 3:86BC */
void EXPORT oltfixpor(void);                                      /* 3:461B */
void EXPORT oltgetpor(SHORT world);                                 /* 3:4716 */
void EXPORT oltgivinv(SHORT to, SHORT from);                          /* 3:1E79 */
void EXPORT oltmusic(void);                                       /* 3:01EB */
void EXPORT oltprnbwt(void);                                      /* 3:3239 */
void EXPORT oltprnstl(SHORT thing, SHORT victim);                     /* 3:90F5 */
void EXPORT oltprowep(SHORT shooter, SHORT target, SHORT dir, SHORT wpn); /* 3:1ABE */
void EXPORT oltpurgod(void);                                      /* 3:1FC4 */
void EXPORT oltpuritm(SHORT list, SHORT n);                           /* 3:2950 */
void EXPORT oltpurlst(SHORT list);                                  /* 3:234D */
void EXPORT oltpurmsg(void);                                      /* 3:21BE */
void EXPORT oltqikspl(void);                                      /* 3:0864 */
void EXPORT oltregmag(void);                                      /* 3:056A */
void EXPORT oltremitm(SHORT unum, SHORT item);                        /* 3:3DC4 */
void EXPORT oltreenter(void);                                     /* 3:2178 */
void EXPORT oltsavpor(SHORT world);                                 /* 3:4759 */
void EXPORT oltselgod(void);                                      /* 3:8370 */
void EXPORT oltsetjail(SHORT row, SHORT col, SHORT world, SHORT value);   /* 3:3E5A */
void EXPORT oltsteal(void);                                       /* 3:3FDC */
void EXPORT oltstlitm(SHORT sym);                                   /* 3:8731 */
void EXPORT oltwhtlev(SHORT level);                                 /* 3:0FA4 */
void EXPORT oltwhyast(SHORT unum);                                  /* 3:3EBD */
void EXPORT oltworldf(void);                                      /* 3:8007 */
SHORT EXPORT oltgetjail(SHORT world);                                 /* 3:3E12 */
SHORT EXPORT oltgetlsx(SHORT n);                                      /* 3:31FF */
SHORT EXPORT oltgetlsy(SHORT n);                                      /* 3:321F */
SHORT EXPORT olthaslit(SHORT unum);                                   /* 3:47D4 */
SHORT EXPORT olthavitm(SHORT unum, SHORT item);                         /* 3:3D8B */
SHORT EXPORT olthitoff(SHORT att, SHORT def, SHORT spl);                  /* 3:09FF */
SHORT EXPORT oltinarea2(SHORT unum, SHORT row, SHORT col, SHORT world);     /* 3:7EA7 */
SHORT EXPORT oltindark(SHORT unum);                                   /* 3:479C */
SHORT EXPORT oltisport(SHORT row, SHORT col, SHORT world);                /* 3:1F6F */
SHORT EXPORT oltisproj(SHORT wpn);                                    /* 3:1A9E */
SHORT EXPORT oltnuminv(SHORT unum);                                   /* 3:1DFF */
SHORT EXPORT oltonworld(SHORT world);                                 /* 3:7FC2 */
SHORT EXPORT oltundead(SHORT kind);                                   /* 3:7F8E */
SHORT cast_food(SHORT unum);                                          /* 3:0245 */
SHORT cast_water(SHORT unum);                                         /* 3:02F2 */
void prompt_make_spell(void);                                     /* 3:034F */
void make_spell_from_word(void);                                  /* 3:03A9 */
SHORT cast_cure(SHORT unum);                                          /* 3:0E42 */
SHORT cast_beam(SHORT unum);                                          /* 3:0F57 */
SHORT cast_damage(SHORT unum);                                        /* 3:4230 */
SHORT cast_magic_arrow(SHORT unum);                                   /* 3:4339 */
SHORT cast_break_wall(SHORT unum);                                    /* 3:4431 */
void use_special_item(SHORT unum, SHORT which);                       /* 3:4543 */
SHORT cast_repel_undead(SHORT unum);                                  /* 3:4842 */
SHORT cast_unsleep(SHORT unum);                                       /* 3:4949 */
SHORT cast_owl_eyes(SHORT unum);                                      /* 3:49EC */
SHORT cast_toxic(SHORT unum);                                         /* 3:4A44 */
SHORT cast_sleep(SHORT unum);                                         /* 3:4BFA */
SHORT cast_resurrect(SHORT unum);                                     /* 3:4D87 */
SHORT cast_help(SHORT unum);                                          /* 3:4EBF */
SHORT cast_voodoo(SHORT unum);                                        /* 3:4F08 */
SHORT cast_fireball(SHORT unum);                                      /* 3:5045 */
SHORT cast_great_light(SHORT unum);                                   /* 3:519F */
SHORT cast_awake_all(SHORT unum);                                     /* 3:51EA */
SHORT cast_sleep_all(SHORT unum);                                     /* 3:5368 */
SHORT cast_eagle_eyes(SHORT unum);                                    /* 3:54E3 */
SHORT cast_summon(SHORT unum);                                        /* 3:5AAF */
SHORT cast_disable(SHORT unum);                                       /* 3:5BE5 */
SHORT cast_great_cure(SHORT unum);                                    /* 3:5E10 */
SHORT cast_unseen(SHORT unum);                                        /* 3:5EE0 */
SHORT cast_xray(SHORT unum);                                          /* 3:5F7D */
SHORT cast_negate_magic(SHORT unum);                                  /* 3:5FCF */
SHORT cast_explode(SHORT unum);                                       /* 3:615A */
SHORT cast_invisible(SHORT unum);                                     /* 3:642B */
SHORT cast_bolt(SHORT unum);                                          /* 3:64D8 */
SHORT cast_paralyze(SHORT unum);                                      /* 3:6640 */
SHORT cast_steal(SHORT unum);                                         /* 3:68AB */
SHORT cast_disclose(SHORT unum);                                      /* 3:68D0 */
SHORT cast_charm(SHORT unum);                                         /* 3:6923 */
SHORT cast_seen(SHORT unum);                                          /* 3:6A0D */
SHORT cast_crazy(SHORT unum);                                         /* 3:6B90 */
SHORT cast_firestorm(SHORT unum);                                     /* 3:6C74 */
SHORT cast_blizzard(SHORT unum);                                      /* 3:6D78 */
SHORT cast_save_all(SHORT unum);                                      /* 3:6E7C */
SHORT cast_hurricane(SHORT unum);                                     /* 3:6FF9 */
SHORT cast_scare(SHORT unum);                                         /* 3:70FD */
SHORT cast_teleport(SHORT unum);                                      /* 3:7215 */
SHORT cast_kill(SHORT unum);                                          /* 3:73E7 */
SHORT cast_hide_all(SHORT unum);                                      /* 3:74EB */
SHORT cast_swear_all(SHORT unum);                                     /* 3:7842 */
SHORT cast_wizard_eye(SHORT unum);                                    /* 3:79C4 */
SHORT cast_tornado(SHORT unum);                                       /* 3:7A06 */
SHORT cast_charm_all(SHORT unum);                                     /* 3:7B0A */
SHORT cast_crazy_all(SHORT unum);                                     /* 3:7BC4 */
SHORT cast_bright_light(SHORT unum);                                  /* 3:7C75 */
SHORT cast_slime(SHORT unum);                                         /* 3:7CBB */
void use_torch(SHORT unum);                                         /* 3:82DF */
void use_healing_potion(SHORT unum);                                /* 3:84DB */
void use_great_potion(SHORT unum);                                  /* 3:858F */
void steal_from_square_ahead(void);                               /* 3:8A59 */
void log_line_to_file(char* text);                                /* 3:91FD */
#else
void EXPORT oltadditm(void);                                      /* 3:2DAE */
void EXPORT oltarnhih(void);                                    /* 3:A21F */
void EXPORT oltbankin(void);                                      /* 3:8C3E */
void EXPORT oltconjure(int slot);                                 /* 3:879E */
void EXPORT oltclrhlp(void);                                    /* 3:A49B */
void EXPORT oltdelinv(int unum, int thing);                       /* 3:893C */
void EXPORT oltdishit(int unum);                                  /* 3:0000 */
void EXPORT oltdsplin(void);                                      /* 3:0989 */
void EXPORT oltfinish(void);                                      /* 3:8CD8 */
void EXPORT oltfixpor(void);                                      /* 3:4905 */
void EXPORT oltgetpor(int world);                                 /* 3:4A18 */
void EXPORT oltgivinv(int to, int from);                          /* 3:2000 */
void EXPORT oltmusic(void);                                       /* 3:022D */
void EXPORT oltprnbwt(void);                                      /* 3:34BA */
void EXPORT oltprngiv(int giver, int taker, int what);  /* 3:A2D2 */
void EXPORT oltprnhih(int which);                       /* 3:995B */
void EXPORT oltprnstl(int thing, int victim);                     /* 3:97C3 */
void EXPORT oltprowep(int shooter, int target, int dir, int wpn); /* 3:1BD5 */
void EXPORT oltpurgod(void);                                      /* 3:2162 */
void EXPORT oltpuritm(int list, int n);                           /* 3:2B70 */
void EXPORT oltpurlst(int list);                                  /* 3:24E8 */
void EXPORT oltpurmsg(void);                                      /* 3:2364 */
void EXPORT oltqikspl(void);                                      /* 3:093A */
void EXPORT oltregmag(void);                                      /* 3:05E9 */
void EXPORT oltremitm(int unum, int item);                        /* 3:4040 */
void EXPORT oltreenter(void);                                     /* 3:231A */
void EXPORT oltsavpor(int world);                                 /* 3:4A67 */
void EXPORT oltselgod(void);                                      /* 3:897E */
void EXPORT oltsetjail(int row, int col, int world, int value);   /* 3:40E4 */
void EXPORT oltsteal(void);                                       /* 3:428F */
void EXPORT oltstlitm(int sym);                                   /* 3:8D51 */
void EXPORT oltupdhih(void);                                 /* 3:9F58 */
void EXPORT oltwhtlev(int level);                                 /* 3:10B8 */
void EXPORT oltwhyast(int unum);                                  /* 3:4154 */
void EXPORT oltworldf(void);                                      /* 3:85EC */
int EXPORT oltgetexp(int unum);                              /* 3:A36F */
int EXPORT oltgetjail(int world);                                 /* 3:4098 */
int EXPORT oltgetlsx(int n);                                      /* 3:3486 */
int EXPORT oltgetlsy(int n);                                      /* 3:34A3 */
int EXPORT olthaslit(int unum);                                   /* 3:4AF8 */
int EXPORT olthavitm(int unum, int item);                         /* 3:3FFD */
int EXPORT olthitoff(int att, int def, int spl);                  /* 3:0AE6 */
int EXPORT oltinarea2(int unum, int row, int col, int world);     /* 3:8477 */
int EXPORT oltindark(int unum);                                   /* 3:4AB6 */
int EXPORT oltisport(int row, int col, int world);                /* 3:2109 */
int EXPORT oltisproj(int wpn);                                    /* 3:1BB1 */
int EXPORT oltnotcha(int unum, int slot);                  /* 3:A40A */
int EXPORT oltnuminv(int unum);                                   /* 3:1F6F */
int EXPORT oltonworld(int world);                                 /* 3:8599 */
int EXPORT oltundead(int kind);                                   /* 3:8568 */
int cast_food(int unum);                                          /* 3:028B */
int cast_water(int unum);                                         /* 3:0346 */
void prompt_make_spell(void);                                     /* 3:03A8 */
void make_spell_from_word(void);                                  /* 3:03F7 */
int cast_cure(int unum);                                          /* 3:0F4F */
int cast_beam(int unum);                                          /* 3:1068 */
int cast_damage(int unum);                                        /* 3:44E9 */
int cast_magic_arrow(int unum);                                   /* 3:45F9 */
int cast_break_wall(int unum);                                    /* 3:46F8 */
void use_special_item(int unum, int which);                       /* 3:4821 */
int cast_repel_undead(int unum);                                  /* 3:4B79 */
int cast_unsleep(int unum);                                       /* 3:4C8A */
int cast_owl_eyes(int unum);                                      /* 3:4D3C */
int cast_toxic(int unum);                                         /* 3:4D99 */
int cast_sleep(int unum);                                         /* 3:4F52 */
int cast_resurrect(int unum);                                     /* 3:50E0 */
int cast_help(int unum);                                          /* 3:5224 */
int cast_voodoo(int unum);                                        /* 3:5272 */
int cast_fireball(int unum);                                      /* 3:53B4 */
int cast_great_light(int unum);                                   /* 3:551A */
int cast_awake_all(int unum);                                     /* 3:5569 */
int cast_sleep_all(int unum);                                     /* 3:5708 */
int cast_eagle_eyes(int unum);                                    /* 3:58A2 */
int cast_summon(int unum);                                        /* 3:5ECC */
int cast_disable(int unum);                                       /* 3:6029 */
int cast_great_cure(int unum);                                    /* 3:6256 */
int cast_unseen(int unum);                                        /* 3:632A */
int cast_xray(int unum);                                          /* 3:63CA */
int cast_negate_magic(int unum);                                  /* 3:641F */
int cast_explode(int unum);                                       /* 3:65AB */
int cast_invisible(int unum);                                     /* 3:68A9 */
int cast_bolt(int unum);                                          /* 3:6959 */
int cast_paralyze(int unum);                                      /* 3:6ACD */
int cast_steal(int unum);                                         /* 3:6D3C */
int cast_disclose(int unum);                                      /* 3:6D5E */
int cast_charm(int unum);                                         /* 3:6DB5 */
int cast_seen(int unum);                                          /* 3:6EA0 */
int cast_crazy(int unum);                                         /* 3:7046 */
int cast_firestorm(int unum);                                     /* 3:712B */
int cast_blizzard(int unum);                                      /* 3:7236 */
int cast_save_all(int unum);                                      /* 3:7341 */
int cast_hurricane(int unum);                                     /* 3:74E8 */
int cast_scare(int unum);                                         /* 3:75F3 */
int cast_teleport(int unum);                                      /* 3:770C */
int cast_kill(int unum);                                          /* 3:78F4 */
int cast_hide_all(int unum);                                      /* 3:79FF */
int cast_swear_all(int unum);                                     /* 3:7DAF */
int cast_wizard_eye(int unum);                                    /* 3:7F54 */
int cast_tornado(int unum);                                       /* 3:7F9A */
int cast_charm_all(int unum);                                     /* 3:80A5 */
int cast_crazy_all(int unum);                                     /* 3:8169 */
int cast_bright_light(int unum);                                  /* 3:8227 */
int cast_slime(int unum);                                         /* 3:8270 */
void use_torch(int unum);                                         /* 3:88DE */
void use_healing_potion(int unum);                                /* 3:8AED */
void use_great_potion(int unum);                                  /* 3:8BA4 */
void steal_from_square_ahead(void);                               /* 3:90AF */
void log_line_to_file(char* text);                                /* 3:98D6 */
#endif

/*--- OLTMON1 (code segment 4, 4 public functions) -------------------------*/

void load_monsters_world_0_6(void);                             /* 4:0000 */
#ifdef GCWINNT
struct monster* monster_record_world_0_6(SHORT world, SHORT index); /* 4:0176 */
SHORT monster_here_world_0_6(SHORT row, SHORT column, SHORT world);     /* 4:0197 */
SHORT monster_unum_world_0_6(SHORT row, SHORT column, SHORT world);     /* 4:01F5 */
#else
struct monster* monster_record_world_0_6(int world, int index); /* 4:0194 */
int monster_here_world_0_6(int row, int column, int world);     /* 4:01B9 */
int monster_unum_world_0_6(int row, int column, int world);     /* 4:0222 */
#endif

/*--- OLTMON2 (code segment 4, 4 public functions) -------------------------*/

#ifdef GCWINNT
void load_monsters_world_7_13(void);                             /* 4:0241 */
struct monster* monster_record_world_7_13(SHORT world, SHORT index); /* 4:03B7 */
SHORT monster_here_world_7_13(SHORT row, SHORT column, SHORT world);     /* 4:03D8 */
SHORT monster_unum_world_7_13(SHORT row, SHORT column, SHORT world);     /* 4:0436 */
#else
void load_monsters_world_7_13(void);                             /* 4:0277 */
struct monster* monster_record_world_7_13(int world, int index); /* 4:040E */
int monster_here_world_7_13(int row, int column, int world);     /* 4:0433 */
int monster_unum_world_7_13(int row, int column, int world);     /* 4:049C */
#endif

/*--- OLTMON3 (code segment 4, 4 public functions) -------------------------*/

#ifdef GCWINNT
void load_monsters_world_14_20(void);                             /* 4:0482 */
struct monster* monster_record_world_14_20(SHORT world, SHORT index); /* 4:05F8 */
SHORT monster_here_world_14_20(SHORT row, SHORT column, SHORT world);     /* 4:0619 */
SHORT monster_unum_world_14_20(SHORT row, SHORT column, SHORT world);     /* 4:0677 */
#else
void load_monsters_world_14_20(void);                             /* 4:04F1 */
struct monster* monster_record_world_14_20(int world, int index); /* 4:0688 */
int monster_here_world_14_20(int row, int column, int world);     /* 4:06AD */
int monster_unum_world_14_20(int row, int column, int world);     /* 4:0716 */
#endif

/*--- OLTMAP1 (code segment 4, 8 public functions) -------------------------*/

#ifdef GCWINNT
void load_maps_world_0_6(void);                                    /* 4:06C3 */
char map_char_world_0_6(SHORT row, SHORT col, SHORT world);              /* 4:0AC2 */
SHORT port_at_world_0_6(SHORT row, SHORT col, SHORT world);                /* 4:0B00 */
void set_map_char_world_0_6(SHORT row, SHORT col, SHORT world, char ch); /* 4:0B4D */
SHORT jail_cell_taken_0_6(SHORT world);                                /* 4:0B73 */
void set_jail_cell_0_6(SHORT row, SHORT col, SHORT world, SHORT value);    /* 4:0BAE */
void ports_from_world_0_6(SHORT world);                              /* 4:0BED */
void ports_to_world_0_6(SHORT world);                                /* 4:0C29 */
#else
void load_maps_world_0_6(void);                                    /* 4:076B */
char map_char_world_0_6(int row, int col, int world);              /* 4:0BA1 */
int port_at_world_0_6(int row, int col, int world);                /* 4:0BE3 */
void set_map_char_world_0_6(int row, int col, int world, char ch); /* 4:0C38 */
int jail_cell_taken_0_6(int world);                                /* 4:0C62 */
void set_jail_cell_0_6(int row, int col, int world, int value);    /* 4:0CA4 */
void ports_from_world_0_6(int world);                              /* 4:0CE9 */
void ports_to_world_0_6(int world);                                /* 4:0D29 */
#endif

/*--- OLTMAP2 (code segment 4, 8 public functions) -------------------------*/

#ifdef GCWINNT
void load_maps_world_7_13(void);                                    /* 4:0C6E */
char map_char_world_7_13(SHORT row, SHORT col, SHORT world);              /* 4:1070 */
SHORT port_at_world_7_13(SHORT row, SHORT col, SHORT world);                /* 4:10AE */
void set_map_char_world_7_13(SHORT row, SHORT col, SHORT world, char ch); /* 4:10FB */
SHORT jail_cell_taken_7_13(SHORT world);                                /* 4:1121 */
void set_jail_cell_7_13(SHORT row, SHORT col, SHORT world, SHORT value);    /* 4:115C */
void ports_from_world_7_13(SHORT world);                              /* 4:119B */
void ports_to_world_7_13(SHORT world);                                /* 4:11D7 */
#else
void load_maps_world_7_13(void);                                    /* 4:0D6F */
char map_char_world_7_13(int row, int col, int world);              /* 4:11A8 */
int port_at_world_7_13(int row, int col, int world);                /* 4:11EA */
void set_map_char_world_7_13(int row, int col, int world, char ch); /* 4:123F */
int jail_cell_taken_7_13(int world);                                /* 4:1269 */
void set_jail_cell_7_13(int row, int col, int world, int value);    /* 4:12AB */
void ports_from_world_7_13(int world);                              /* 4:12F0 */
void ports_to_world_7_13(int world);                                /* 4:1330 */
#endif

/*--- OLTMAP3 (code segment 4, 8 public functions) -------------------------*/

#ifdef GCWINNT
void load_maps_world_14_20(void);                       /* 4:121C */
char map_char_world_14_20(SHORT row, SHORT col, SHORT world); /* 4:161E */
SHORT port_at_world_14_20(SHORT row, SHORT col, SHORT world);   /* 4:165C */
void set_map_char_world_14_20(SHORT row, SHORT col, SHORT world,
                              char ch);                           /* 4:16A9 */
SHORT jail_cell_taken_14_20(SHORT world);                             /* 4:16CF */
void set_jail_cell_14_20(SHORT row, SHORT col, SHORT world, SHORT value); /* 4:170A */
void ports_from_world_14_20(SHORT world);                           /* 4:1749 */
void ports_to_world_14_20(SHORT world);                             /* 4:1785 */
#else
void load_maps_world_14_20(void);                       /* 4:1376 */
char map_char_world_14_20(int row, int col, int world); /* 4:17AF */
int port_at_world_14_20(int row, int col, int world);   /* 4:17F1 */
void set_map_char_world_14_20(int row, int col, int world,
                              char ch);                           /* 4:1846 */
int jail_cell_taken_14_20(int world);                             /* 4:1870 */
void set_jail_cell_14_20(int row, int col, int world, int value); /* 4:18B2 */
void ports_from_world_14_20(int world);                           /* 4:18F7 */
void ports_to_world_14_20(int world);                             /* 4:1937 */
#endif

/*--- the tables of game data --------------------------------------------*/

#ifdef GCWINNT
/*
OLTMAIN and OLTMAGIC each start their data with their own copy of the tables
below, up to the special items.  OLTMAIN (OLTMAIN_OWNER) has the module block
between two of them and the races at the end; OLTMAGIC (OLTMAGIC_TABLES) has
the bar worlds, drinks, ingredients, dark places and outdoor worlds at the
end; the other objects take none.  The strings of the monster-name table are
the first literals of each object.
*/
#else
/*
The tables that both OLTMAIN and OLTMAGIC use.  Each of the two objects has
its own static copy at the start of its data segment; OLTMAIN has the module
block between the two parts (OLTMAIN_OWNER), OLTMAGIC defines OLTMAGIC_TABLES
to get the tables alone, and the other objects take neither.  A table that
only one object uses is defined in that object's own file.  The strings of
the monster-name table are the first literals of each object.
*/
#endif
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
static char* monster_name[68] = { /* display names indexed by monster kind */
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
The six armour kinds.
*/
static struct armor armor[6] = { /* armour definitions and requirements */
    {"Skin", 0, 0, 0, 0, 0, 0, 0, -1},
    {"Cloth", 75, 1, 20, 0, 10, 10, 10, -1},
    {"Leather", 250, 1, 50, 0, 10, 15, 10, -1},
    {"Chain", 725, 1, 100, 0, 15, 20, 15, -1},
    {"Plate", 1000, 1, 140, 0, 20, 25, 25, -1},
    {"Dragon Scales", 0, 0, 500, 99, 100, 100, 100, -2}};

/*
The eight materials.
*/
static struct material material[8] = { /* shield material definitions and requirements */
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
static struct weapon weapon[31] = { /* weapon definitions and requirements */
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
static struct ammo ammo[9] = { /* ammunition definitions and shop prices */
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
struct module oltima_module = { /* callbacks and description registered with the host */
#ifdef GCWINNT
    /* 5:0A56  module interface block       */
#else
    /* 5:092C  module interface block       */
#endif
    "",                   /*   name, from DIAOLT.MDF at init      */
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
static struct spell spell[50] = { /* spell definitions and dispatch routines */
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
static struct item item[18] = { /* item definitions and use routines */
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

#ifdef GCWINNT
#ifdef OLTMAIN_OWNER
/*
The six races.
*/
static struct race race[6] = { /* character race names and ability bonuses */
    {"Elf", {0, 0, 0, 0, 0, 15}},    {"Dwarf", {0, 0, 0, 15, 0, 0}},
    {"Human", {0, 0, 15, 0, 0, 0}},  {"Halfling", {0, 0, 0, 0, 15, 0}},
    {"Hobbit", {0, 15, 0, 0, 0, 0}}, {"Half-Orc", {15, 0, 0, 0, 0, 0}}};
#endif

#ifdef OLTMAGIC_TABLES
/*
The three worlds whose bartender gives a hint with a drink (BARHINT).
*/
static SHORT bar_world[3] = {1, 6, 15}; /* marks worlds with a tavern */

/*
The tavern drinks, the unit offers and the hit-point offers: 18 entries.
*/
static struct drink drink[18] = { /* tavern drink definitions and prices */
    {"Beer", 0, 10, 1},          {"Wine", 0, 12, 1},
    {"Whiskey", 0, 14, 1},       {"Brandy", 0, 16, 1},
    {"Whatever", 0, 18, 2},      {"10 Units", 0, 3, 10},
    {"50 Units", 0, 10, 50},     {"100 Units", 0, 15, 100},
    {"200 Units", 0, 25, 200},   {"300 Units", 0, 35, 300},
    {"500 Units", 0, 45, 500},   {"1 Hitpoint", 0, 1000, 1},
    {"3 Hitpoints", 0, 3000, 3}, {"5 Hitpoints", 0, 5000, 5},
    {"7 Hitpoints", 0, 7000, 7}, {"8 Hitpoints", 0, 8000, 8},
    {"9 Hitpoints", 0, 9000, 9}, {"10 Hitpoints", 0, 10000, 10}};

/*
The ingredients of the spell-casting shops, 8 of them.
*/
static struct ingredient ingredient[8] = { /* spell ingredient definitions and prices */
    {"Snake Venom", 5}, {"Goats Eyes", 2},    {"Nutmeg", 2},
    {"Seasalt", 1},     {"Blue Mushroom", 1}, {"Widows Silk", 2},
    {"Lizard Tail", 2}, {"Volcanic Ash", 4}};

/*
Terrain values at which the player is in the dark (OLTINDARK compares the
word player.map_world of the per-user record with each of the 8).
*/
static SHORT dark_place[8] = {3, 7, 9, 12, 14, 16, 17, 20}; /* marks worlds affected by darkness */

/*
The seven outdoor worlds; EAGLEEYES works only in one of them (OLTMAGIC
3:552F).
*/
static SHORT outdoor_world[7] = {0, 4, 5, 8, 10, 11, 18}; /* marks worlds considered outdoors */
#endif
#endif

#endif
#ifdef GCWINNT

#endif
#endif
