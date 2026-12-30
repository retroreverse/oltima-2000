/***************************************************************************
 *                                                                         *
 *   OLTMON1.C                                                             *
 *                                                                         *
 *   Oltima 2000, the monster cache of worlds 0 to 6.  At start-up the     *
 *   monsters of each world are read from DIAOLTMN.DAT into this object's  *
 *   table, 40 records of 200 bytes for each world, and the monster slot   *
 *   table of the main object is told where each one is.  The game then    *
 *   finds monsters in this table instead of going back to the file.       *
 *   OLTMON2 and OLTMON3 do the same for worlds 7 to 13 and 14 to 20.      *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "oltima.h"
#include "diaolt.h"

struct monster oltmon1_monsters[7][40]; /* the monsters, 40 for each world  */

/*
Reads the monsters of worlds 0 to 6 from DIAOLTMN.DAT into the table.  For
each world the table rows are cleared, then the file is read in key order
(key 1, the world number) until the world changes or 40 monsters have been
read.  Every monster read is made to fight nobody, and gets an entry in the
monster slot table of the main object, which maps the monster's record
number to its world and its place in that world's row.  Rows the file does
not fill are marked dead (world -1).  Called once from the start-up routine.
Original address: 4:0000.
*/
void load_monsters_world_0_6(void) /* fill the monster cache of worlds 0-6 */
{
  int world, count, i;

  setbtv(monster_btv);
  world = 0;
  for (; world < 7; world++) {
    setmem(oltmon1_monsters[world], 8000, 0);
    count = 0;
    if (qrybtv(&world, 1, 55)) {
      do {
        gcrbtv(&monster_rec, 1);
        if (monster_rec.map_world != world) {
          break; /* the next world's monsters begin */
        }
        memcpy(&oltmon1_monsters[world][count], &monster_rec, 200);

        /* it is not fighting anyone (monster.target, -9999) */
        oltmon1_monsters[world][count].target = -9999;

        /* a weapon, monster.weapon_num, above 6:
           monster.carried[19], a carried item word, gets 2000
           plus the weapon number */
        if (oltmon1_monsters[world][count].weapon_num > 6) {
          oltmon1_monsters[world][count].carried[19] =
              oltmon1_monsters[world][count].weapon_num + 2000;
        }

        /* the slot table: record number -> world and place */
        monster_slot[oltmon1_monsters[world][count].number][SLOT_WORLD] = world;
        monster_slot[oltmon1_monsters[world][count].number][SLOT_INDEX] = count;
        count++;
      } while (count != 40 && qnpbtv(56));
    }

    /* rows the file did not fill: dead (monster.map_world, world -1;
       monster.dead, 0) */
    for (i = count; i < 40; i++) {
      oltmon1_monsters[world][i].map_world = -1;
      oltmon1_monsters[world][i].dead = 0;
    }
  }
}

/*
Original address: 4:0194.
*/
struct monster*
monster_record_world_0_6(           /* the cached record of one monster     */
                         int world, /*   world, 0 to 6                      */
                         int index) /*   place in that world's row, 0 to 39 */
{
  return (&oltmon1_monsters[world][index]);
}

/*
Tells whether a live monster of the cache stands on a map square.  Returns 1
when one of the 40 monsters of the world has the row (monster.map_row), column
(monster.map_col) and world (monster.map_world) given, and 0 when none has or
the square is off the map (rows 0 to 47, columns 0 to 157).
Original address: 4:01B9.
*/
int monster_here_world_0_6(         /* is a monster on this square?         */
                           int row, /*   map row                            */
                           int column, /*   map column */
                           int world) /*   world, 0 to 6                      */
{
  int count;

  if (row >= 0 && row <= 47 && column >= 0 && column <= 157) {
    for (count = 0; count < 40; count++) {
      if (oltmon1_monsters[world][count].map_row == row &&
          oltmon1_monsters[world][count].map_col == column &&
          oltmon1_monsters[world][count].map_world == world) {
        return (1);
      }
    }
  }
  return (0);
}

/*
Finds the monster on a map square and returns its user number: the combat
routines give a monster a negative number, minus its record number
(monster.number) minus one.  Returns 0 when no monster of the world stands on
the square.
Original address: 4:0222.
*/
int monster_unum_world_0_6(         /* the user number of the monster here  */
                           int row, /*   map row                            */
                           int column, /*   map column */
                           int world) /*   world, 0 to 6                      */
{
  int count;

  for (count = 0; count < 40; count++) {
    if (oltmon1_monsters[world][count].map_row == row &&
        oltmon1_monsters[world][count].map_col == column &&
        oltmon1_monsters[world][count].map_world == world) {
      return (-(oltmon1_monsters[world][count].number + 1));
    }
  }
  return (0);
}
