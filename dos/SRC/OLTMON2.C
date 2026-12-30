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

/*
Reads the monsters of worlds 7 to 13 from DIAOLTMN.DAT into the table.  For
each world the table rows are cleared, then the file is read in key order
(key 1, the world number) until the world changes or 40 monsters have been
read.  Every monster read is made to fight nobody, and gets an entry in the
monster slot table of the main object, which maps the monster's record
number to its world and its place in that world's row.  Rows the file does
not fill are marked dead (world -1).  Called once from the start-up routine.
Original address: 4:0277.
*/
void load_monsters_world_7_13(void) /* fill the monster cache of worlds 7-13 */
{
  int world, count, i;

  setbtv(monster_btv);
  for (world = 7; world < 14; world++) {
    setmem(oltmon2_monsters[world - 7], 8000, 0);
    count = 0;
    if (qrybtv(&world, 1, 55)) {
      do {
        gcrbtv(&monster_rec, 1);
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
        monster_slot[oltmon2_monsters[world - 7][count].number][SLOT_WORLD] = world;
        monster_slot[oltmon2_monsters[world - 7][count].number][SLOT_INDEX] = count;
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

/*
Original address: 4:040E.
*/
struct monster*
monster_record_world_7_13(           /* the cached record of one monster     */
                          int world, /*   world, 7 to 13                      */
                          int index) /*   place in that world's row, 0 to 39 */
{
  return (&oltmon2_monsters[world - 7][index]);
}

/*
Tells whether a live monster of the cache stands on a map square.  Returns 1
when one of the 40 monsters of the world has the row (monster.map_row), column
(monster.map_col) and world (monster.map_world) given, and 0 when none has or
the square is off the map (rows 0 to 47, columns 0 to 157).
Original address: 4:0433.
*/
int monster_here_world_7_13(         /* is a monster on this square?         */
                            int row, /*   map row                            */
                            int column, /*   map column */
                            int world)  /*   world, 7 to 13  */
{
  int count;

  if (row >= 0 && row <= 47 && column >= 0 && column <= 157) {
    for (count = 0; count < 40; count++) {
      if (oltmon2_monsters[world - 7][count].map_row == row &&
          oltmon2_monsters[world - 7][count].map_col == column &&
          oltmon2_monsters[world - 7][count].map_world == world) {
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
Original address: 4:049C.
*/
int monster_unum_world_7_13(         /* the user number of the monster here  */
                            int row, /*   map row                            */
                            int column, /*   map column */
                            int world)  /*   world, 7 to 13  */
{
  int count;

  for (count = 0; count < 40; count++) {
    if (oltmon2_monsters[world - 7][count].map_row == row &&
        oltmon2_monsters[world - 7][count].map_col == column &&
        oltmon2_monsters[world - 7][count].map_world == world) {
      return (-(oltmon2_monsters[world - 7][count].number + 1));
    }
  }
  return (0);
}
