/***************************************************************************
 *                                                                         *
 *   OLTMON3.C                                                             *
 *                                                                         *
 *   Oltima 2000, the monster cache of worlds 14 to 20.  At start-up the   *
 *   monsters of each world are read from DIAOLTMN.DAT into this object's  *
 *   table, 40 records of 200 bytes for each world, and the monster slot   *
 *   table of the main object is told where each one is.  The game then    *
 *   finds monsters in this table instead of going back to the file.       *
 *   OLTMON1 and OLTMON2 do the same for worlds 0 to 6 and 7 to 13.        *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "oltima.h"
#include "diaolt.h"

struct monster oltmon3_monsters[7][40]; /* the monsters, 40 for each world;
                                        row 0 is world 14 (world-14)    */

#ifdef GCWINNT
/*
Reads the monsters of worlds 14 to 20 from DIAOLTMN.DAT into the table.  For
each world the table rows are cleared, then the file is read in key order
(key 1, the world number) until the world changes or 40 monsters have been
read.  Every monster read is made to fight nobody, and gets an entry in the
monster slot table of the main object, which maps the monster's record
number to its world and its place in that world's row.  Rows the file does
not fill are marked dead (world -1).  Called once from the start-up routine.
*/
#else
/*
Reads the monsters of worlds 14 to 20 from DIAOLTMN.DAT into the table.  For
each world the table rows are cleared, then the file is read in key order
(key 1, the world number) until the world changes or 40 monsters have been
read.  Every monster read is made to fight nobody, and gets an entry in the
monster slot table of the main object, which maps the monster's record
number to its world and its place in that world's row.  Rows the file does
not fill are marked dead (world -1).  Called once from the start-up routine.
*/
#endif
/* Load the persistent monster records into the cache for worlds 14-20. */
void load_monsters_world_14_20(
    void) /* fill the monster cache of worlds 14-20 */
{
#ifdef GCWINNT
  SHORT world, count, i; /* world number for the current operation */
#else
  int world, count, i; /* world number for the current operation */
#endif

  setbtv(monster_btv);
  for (world = 14; world < 21; world++) {
    setmem(oltmon3_monsters[world - 14], 8000, 0);
    count = 0;
    if (qrybtv(&world, 1, 55)) {
      do {
#ifdef GCWINNT
        gabbtv(&monster_rec, absbtv(), 1);
#else
        gcrbtv(&monster_rec, 1);
#endif
        if (monster_rec.map_world != world) {
          break; /* the next world's monsters begin */
        }
        memcpy(&oltmon3_monsters[world - 14][count], &monster_rec, 200);

        /* it is not fighting anyone (monster.target, -9999) */
        oltmon3_monsters[world - 14][count].target = -9999;

        /* a weapon, monster.weapon_num, above 6:
           monster.carried[19], a carried item word, gets 2000
           plus the weapon number */
        if (oltmon3_monsters[world - 14][count].weapon_num > 6) {
          oltmon3_monsters[world - 14][count].carried[19] =
              oltmon3_monsters[world - 14][count].weapon_num + 2000;
        }

        /* the slot table: record number -> world and place */
#ifdef GCWINNT
        monster_slot[oltmon3_monsters[world - 14][count].number].world = world;
        monster_slot[oltmon3_monsters[world - 14][count].number].index = count;
#else
        monster_slot[oltmon3_monsters[world - 14][count].number][SLOT_WORLD] = world;
        monster_slot[oltmon3_monsters[world - 14][count].number][SLOT_INDEX] = count;
#endif
        count++;
      } while (count != 40 && qnpbtv(56));
    }

    /* rows the file did not fill: dead (player.inventory[3]+1, world
       -1; player.inventory[13]+1, 0) */
    for (i = count; i < 40; i++) {
      oltmon3_monsters[world - 14][i].map_world = -1;
      oltmon3_monsters[world - 14][i].dead = 0;
    }
  }
}

#ifdef GCWINNT
/*
*/
#else
/*
*/
#endif
/* Return a pointer to a cached monster record in worlds 14-20. */
struct monster*
monster_record_world_14_20(           /* the cached record of one monster     */
#ifdef GCWINNT
                           SHORT world, /*   world, 14 to 20 */
                           SHORT index) /*   place in that world's row, 0 to 39 */
#else
                           int world, /*   world, 14 to 20 */
                           int index) /*   place in that world's row, 0 to 39 */
#endif
{
  return (&oltmon3_monsters[world - 14][index]);
}

#ifdef GCWINNT
/*
Tells whether a live monster of the cache stands on a map square.  Returns 1
when one of the 40 monsters of the world has the row (monster.map_row), column
(monster.map_col) and world (monster.map_world) given, and 0 when none has or
the square is off the map (rows 0 to 47, columns 0 to 157).
*/
/* Report whether a live monster of the cache stands on a map square. */
SHORT monster_here_world_14_20(         
                             SHORT row, 
                             SHORT column, 
                             SHORT world)
#else
/*
Tells whether a live monster of the cache stands on a map square.  Returns 1
when one of the 40 monsters of the world has the row (monster.map_row), column
(monster.map_col) and world (monster.map_world) given, and 0 when none has or
the square is off the map (rows 0 to 47, columns 0 to 157).
*/
/* Report whether a live monster of the cache stands on a map square. */
int monster_here_world_14_20(         /* is a monster on this square?         */
                             int row, /*   map row                            */
                             int column, /*   map column */
                             int world)  /*   world, 14 to 20  */
#endif
{
#ifdef GCWINNT
  SHORT count; /* number of matching entries */
#else
  int count; /* number of matching entries */
#endif

#ifdef GCWINNT
  if (row < 0 || row > 47 || column < 0 || column > 157) return 0;
#else
  if (row >= 0 && row <= 47 && column >= 0 && column <= 157) {
#endif
    for (count = 0; count < 40; count++) {
      if (oltmon3_monsters[world - 14][count].map_row == row &&
          oltmon3_monsters[world - 14][count].map_col == column &&
          oltmon3_monsters[world - 14][count].map_world == world) {
        return (1);
      }
    }
#ifndef GCWINNT
  }
#endif
  return (0);
}

#ifdef GCWINNT
/*
Finds the monster on a map square and returns its user number: the combat
routines give a monster a negative number, minus its record number
(monster.number) minus one.  Returns 0 when no monster of the world stands on
the square.
*/
/* Find the monster on a map square and returns its user number. */
SHORT monster_unum_world_14_20(         /* the user number of the monster here  */
                             SHORT row, /*   map row                            */
                             SHORT column, /*   map column */
                             SHORT world)  /*   world, 14 to 20  */
#else
/*
Finds the monster on a map square and returns its user number: the combat
routines give a monster a negative number, minus its record number
(monster.number) minus one.  Returns 0 when no monster of the world stands on
the square.
*/
/* Find the monster on a map square and returns its user number. */
int monster_unum_world_14_20(         /* the user number of the monster here  */
                             int row, /*   map row                            */
                             int column, /*   map column */
                             int world)  /*   world, 14 to 20  */
#endif
{
#ifdef GCWINNT
  SHORT count; /* number of matching entries */
#else
  int count; /* number of matching entries */
#endif

  for (count = 0; count < 40; count++) {
    if (oltmon3_monsters[world - 14][count].map_row == row &&
        oltmon3_monsters[world - 14][count].map_col == column &&
        oltmon3_monsters[world - 14][count].map_world == world) {
      return (-(oltmon3_monsters[world - 14][count].number + 1));
    }
  }
  return (0);
}
