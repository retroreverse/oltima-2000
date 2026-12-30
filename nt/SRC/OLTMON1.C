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
Original address: 0x0041BCC0.
*/
void load_monsters_world_0_6(void)
{
  SHORT world, count, i;

  setbtv(monster_btv);
  for (world = 0; world < 7; world++) {
    setmem(oltmon1_monsters[world], 8000, 0);
    count = 0;
    if (qrybtv(&world, 1, 55)) {
      do {
        gabbtv(&monster_rec, absbtv(), 1);
        if (monster_rec.map_world != world) {
          break; 
        }
        memcpy(&oltmon1_monsters[world][count], &monster_rec, 200);

        
        oltmon1_monsters[world][count].target = -9999;

        
        if (oltmon1_monsters[world][count].weapon_num > 6) {
          oltmon1_monsters[world][count].carried[19] =
              oltmon1_monsters[world][count].weapon_num + 2000;
        }

        
        monster_slot[oltmon1_monsters[world][count].number].world = world;
        monster_slot[oltmon1_monsters[world][count].number].index = count;
        count++;
      } while (count != 40 && qnpbtv(56));
    }

    
    for (i = count; i < 40; i++) {
      oltmon1_monsters[world][i].map_world = -1;
      oltmon1_monsters[world][i].dead = 0;
    }
  }
}

/*
Original address: 0x0041BE88.
*/
struct monster*
monster_record_world_0_6(           /* the cached record of one monster     */
                         SHORT world, /*   world, 0 to 6                      */
                         SHORT index) /*   place in that world's row, 0 to 39 */
{
  return (&oltmon1_monsters[world][index]);
}

/*
Tells whether a live monster of the cache stands on a map square.  Returns 1
when one of the 40 monsters of the world has the row (monster.map_row), column
(monster.map_col) and world (monster.map_world) given, and 0 when none has or
the square is off the map (rows 0 to 47, columns 0 to 157).
Original address: 0x0041BEA9.
*/
SHORT monster_here_world_0_6(         
                           SHORT row, 
                           SHORT column, 
                           SHORT world)
{
  SHORT count;

  if (row < 0 || row > 47 || column < 0 || column > 157) return 0;
    for (count = 0; count < 40; count++) {
      if (oltmon1_monsters[world][count].map_row == row &&
          oltmon1_monsters[world][count].map_col == column &&
          oltmon1_monsters[world][count].map_world == world) {
        return (1);
      }
    }
  return (0);
}

/*
Finds the monster on a map square and returns its user number: the combat
routines give a monster a negative number, minus its record number
(monster.number) minus one.  Returns 0 when no monster of the world stands on
the square.
Original address: 0x0041BF46.
*/
SHORT monster_unum_world_0_6(         /* the user number of the monster here  */
                           SHORT row, /*   map row                            */
                           SHORT column, /*   map column */
                           SHORT world) /*   world, 0 to 6                      */
{
  SHORT count;

  for (count = 0; count < 40; count++) {
    if (oltmon1_monsters[world][count].map_row == row &&
        oltmon1_monsters[world][count].map_col == column &&
        oltmon1_monsters[world][count].map_world == world) {
      return (-(oltmon1_monsters[world][count].number + 1));
    }
  }
  return (0);
}
