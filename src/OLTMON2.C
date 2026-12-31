/***************************************************************************
 *                                                                         *
 *   OLTMON2.C                                                             *
 *                                                                         *
 *   Oltima 2000, the monster cache of worlds 7 to 13.  At start-up the    *
 *   monsters of each world are read from DIAOLTMN.DAT into this object's  *
 *   table, 40 records of 200 bytes for each world, and the monster slot   *
 *   table of the main object is told where each one is.  The game then    *
 *   finds monsters in this table instead of going back to the file.       *
 *   OLTMON1 and OLTMON3 do the same for worlds 0 to 6 and 14 to 20.       *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "oltima.h"
#include "diaolt.h"

struct monster oltmon2_monsters[7][40]; /* the monsters, 40 for each world;
                                        row 0 is world 7 (world-7)     */

#ifdef GCWINNT
/*
Reads the monsters of worlds 7 to 13 from DIAOLTMN.DAT into the table.  For
each world the table rows are cleared, then the file is read in key order
(key 1, the world number) until the world changes or 40 monsters have been
read.  Every monster read is made to fight nobody, and gets an entry in the
monster slot table of the main object, which maps the monster's record
number to its world and its place in that world's row.  Rows the file does
not fill are marked dead (world -1).  Called once from the start-up routine.
*/
#else
/*
Reads the monsters of worlds 7 to 13 from DIAOLTMN.DAT into the table.  For
each world the table rows are cleared, then the file is read in key order
(key 1, the world number) until the world changes or 40 monsters have been
read.  Every monster read is made to fight nobody, and gets an entry in the
monster slot table of the main object, which maps the monster's record
number to its world and its place in that world's row.  Rows the file does
not fill are marked dead (world -1).  Called once from the start-up routine.
*/
#endif
/* Load the persistent monster records into the cache for worlds 7-13. */
void load_monsters_world_7_13(void) /* fill the monster cache of worlds 7-13 */
{
#ifdef GCWINNT
  SHORT world, count, i; /* world number for the current operation */
#else
  int world, count, i; /* world number for the current operation */
#endif

  setbtv(monster_btv);
  for (world = 7; world < 14; world++) {
    setmem(oltmon2_monsters[world - 7], 8000, 0);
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
        memcpy(&oltmon2_monsters[world - 7][count], &monster_rec, 200);

        /* it is not fighting anyone (player.inventory[11]+1,
           -9999) */
        oltmon2_monsters[world - 7][count].target = -9999;

        /* a weapon, item.desc[51], above 6: item.desc[47], a
           carried item word, gets 2000 plus the weapon number */
        if (oltmon2_monsters[world - 7][count].weapon_num > 6) {
          oltmon2_monsters[world - 7][count].carried[19] =
              oltmon2_monsters[world - 7][count].weapon_num + 2000;
        }

        /* the slot table: record number -> world and place */
#ifdef GCWINNT
        monster_slot[oltmon2_monsters[world - 7][count].number].world = world;
        monster_slot[oltmon2_monsters[world - 7][count].number].index = count;
#else
        monster_slot[oltmon2_monsters[world - 7][count].number][SLOT_WORLD] = world;
        monster_slot[oltmon2_monsters[world - 7][count].number][SLOT_INDEX] = count;
#endif
        count++;
      } while (count != 40 && qnpbtv(56));
    }

    /* rows the file did not fill: dead (player.inventory[3]+1, world
       -1; player.inventory[13]+1, 0) */
    for (i = count; i < 40; i++) {
      oltmon2_monsters[world - 7][i].map_world = -1;
      oltmon2_monsters[world - 7][i].dead = 0;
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
/* Return a pointer to a cached monster record in worlds 7-13. */
struct monster*
monster_record_world_7_13(           /* the cached record of one monster     */
#ifdef GCWINNT
                          SHORT world, /*   world, 7 to 13                      */
                          SHORT index) /*   place in that world's row, 0 to 39 */
#else
                          int world, /*   world, 7 to 13                      */
                          int index) /*   place in that world's row, 0 to 39 */
#endif
{
  return (&oltmon2_monsters[world - 7][index]);
}

#ifdef GCWINNT
/*
Tells whether a live monster of the cache stands on a map square.  Returns 1
when one of the 40 monsters of the world has the row (monster.map_row), column
(monster.map_col) and world (monster.map_world) given, and 0 when none has or
the square is off the map (rows 0 to 47, columns 0 to 157).
*/
/* Report whether a live monster of the cache stands on a map square. */
SHORT monster_here_world_7_13(         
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
int monster_here_world_7_13(         /* is a monster on this square?         */
                            int row, /*   map row                            */
                            int column, /*   map column */
                            int world)  /*   world, 7 to 13  */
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
      if (oltmon2_monsters[world - 7][count].map_row == row &&
          oltmon2_monsters[world - 7][count].map_col == column &&
          oltmon2_monsters[world - 7][count].map_world == world) {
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
SHORT monster_unum_world_7_13(         /* the user number of the monster here  */
                            SHORT row, /*   map row                            */
                            SHORT column, /*   map column */
                            SHORT world)  /*   world, 7 to 13  */
#else
/*
Finds the monster on a map square and returns its user number: the combat
routines give a monster a negative number, minus its record number
(monster.number) minus one.  Returns 0 when no monster of the world stands on
the square.
*/
/* Find the monster on a map square and returns its user number. */
int monster_unum_world_7_13(         /* the user number of the monster here  */
                            int row, /*   map row                            */
                            int column, /*   map column */
                            int world)  /*   world, 7 to 13  */
#endif
{
#ifdef GCWINNT
  SHORT count; /* number of matching entries */
#else
  int count; /* number of matching entries */
#endif

  for (count = 0; count < 40; count++) {
    if (oltmon2_monsters[world - 7][count].map_row == row &&
        oltmon2_monsters[world - 7][count].map_col == column &&
        oltmon2_monsters[world - 7][count].map_world == world) {
      return (-(oltmon2_monsters[world - 7][count].number + 1));
    }
  }
  return (0);
}
