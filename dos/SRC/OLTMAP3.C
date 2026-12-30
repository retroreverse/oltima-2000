/***************************************************************************
 *                                                                         *
 *   OLTMAP3.C                                                             *
 *                                                                         *
 *   Oltima 2000, the map cache of worlds 14 to 20.  At start-up the maps, *
 *   ports and jail cells of each world are read from DIAOLTMP.DAT,        *
 *   DIAOLTHL.DAT and DIAOLTJL.DAT into this object's table of seven       *
 *   worlds, and the game then reads map squares, ports and jail cells     *
 *   from the table instead of going back to the files.  OLTMAP1 and       *
 *   OLTMAP2 do the same for worlds 0 to 6 and 7 to 13.                    *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "oltima.h"
#include "diaolt.h"

struct maprec oltmap3_rec;     /* one map record read from the file  */
struct world oltmap3_world[7]; /* the cache, one entry per world     */

/*
Reads the seven worlds from the files into the cache.  For each world the
cache entry is cleared and, when the map file (key 0, the world number) has
the world, its map is built from four records, keys n, n+100, n+200 and n+300,
of twelve rows each: every row is copied in with strcpy and closed with a zero
at [160].  The ports (DIAOLTHL.DAT) are copied word by word, or cleared when
the file has no record for the world.  The jail cells (DIAOLTJL.DAT) are
copied the same way and the jail flag (world.jail_read) is set to 1; with no
record the cells are cleared and the flag is 0.  Called once from the start-up
routine.
Original address: 4:1376.
*/
void load_maps_world_14_20(void) /* fill the map cache of worlds 14-20 */
{
  int w, i, r; /* world, row or cell, record key */

  for (w = 14; w < 21; w++) {
    /* the map: read the first record, then three more */
    setbtv(map_btv);
    setmem(&oltmap3_world[w - 14], sizeof(struct world), 0);
    if (qeqbtv(&w, 0)) {
      gcrbtv(&oltmap3_rec, 0);
      oltmap3_world[w - 14].number = w;
      /* each row: 160 characters, then a zero byte */
      for (i = 0; i < 12; i++) {
        strcpy(oltmap3_world[w - 14].map[i], oltmap3_rec.rows[i]);
        oltmap3_world[w - 14].map[i][160] = 0;
      }
      /* rows 12 to 23 */
      r = w + 100;
      geqbtv(&oltmap3_rec, &r, 0);
      for (i = 12; i < 24; i++) {
        strcpy(oltmap3_world[w - 14].map[i], oltmap3_rec.rows[i - 12]);
        oltmap3_world[w - 14].map[i][160] = 0;
      }
      /* rows 24 to 35 */
      r = w + 200;
      geqbtv(&oltmap3_rec, &r, 0);
      for (i = 24; i < 36; i++) {
        strcpy(oltmap3_world[w - 14].map[i], oltmap3_rec.rows[i - 24]);
        oltmap3_world[w - 14].map[i][160] = 0;
      }
      /* rows 36 to 47 */
      r = w + 300;
      geqbtv(&oltmap3_rec, &r, 0);
      for (i = 36; i < 48; i++) {
        strcpy(oltmap3_world[w - 14].map[i], oltmap3_rec.rows[i - 36]);
        oltmap3_world[w - 14].map[i][160] = 0;
      }
    }
    /* the ports of the world, or none */
    setbtv(hole_btv);
    if (qeqbtv(&w, 0)) {
      gcrbtv(&hole_rec, 0);
      /* a port: six words, state, row, column and destination */
      for (i = 0; i < 20; i++) {
        oltmap3_world[w - 14].ports[i].state = hole_rec.ports[i].state;
        oltmap3_world[w - 14].ports[i].row = hole_rec.ports[i].row;
        oltmap3_world[w - 14].ports[i].col = hole_rec.ports[i].col;
        oltmap3_world[w - 14].ports[i].dest_row = hole_rec.ports[i].dest_row;
        oltmap3_world[w - 14].ports[i].dest_col = hole_rec.ports[i].dest_col;
        oltmap3_world[w - 14].ports[i].dest_world =
            hole_rec.ports[i].dest_world;
      }
    } else {
      setmem(oltmap3_world[w - 14].ports, sizeof(oltmap3_world[w - 14].ports),
             0);
    }
    /* the jail cells of the world, or none */
    setbtv(jail_btv);
    if (qeqbtv(&w, 0)) {
      gcrbtv(&jail_rec, 0);
      oltmap3_world[w - 14].jail_read = 1;
      /* a cell: five words, rows, columns and occupied mark */
      for (i = 0; i < 20; i++) {
        oltmap3_world[w - 14].cells[i].door_row = jail_rec.cells[i].door_row;
        oltmap3_world[w - 14].cells[i].door_col = jail_rec.cells[i].door_col;
        oltmap3_world[w - 14].cells[i].cell_row = jail_rec.cells[i].cell_row;
        oltmap3_world[w - 14].cells[i].cell_col = jail_rec.cells[i].cell_col;
        oltmap3_world[w - 14].cells[i].occupied = jail_rec.cells[i].occupied;
      }
    } else {
      setmem(oltmap3_world[w - 14].cells, sizeof(oltmap3_world[w - 14].cells),
             0);
      oltmap3_world[w - 14].jail_read = 0;
    }
  }
}

/*
Reads one square of a map.  Returns the map character at the row (0 to 47)
and column (0 to 157) of the world, or a blank when the square is off the map.
Original address: 4:17AF.
*/
char map_char_world_14_20(           /* the map character on a square        */
                          int row,   /*   map row                            */
                          int col,   /*   map column                         */
                          int world) /*   world, 14 to 20                     */
{
  if (row >= 0 && row < 48 && col >= 0 && col < 158) {
    return (oltmap3_world[world - 14].map[row][col]);
  }
  return (' ');
}

/*
Finds the port on a map square.  Returns the number (0 to 19) of the port of
the world that stands at the row (holeent.row) and column (holeent.col) given
and is in state 1 or 2 (holeent.state), or -1 when there is none.
Original address: 4:17F1.
*/
int port_at_world_14_20(           /* which port is on this square?        */
                        int row,   /*   map row                            */
                        int col,   /*   map column                         */
                        int world) /*   world, 14 to 20                     */
{
  int i;

  for (i = 0; i < 20; i++) {
    if (oltmap3_world[world - 14].ports[i].row == row &&
        oltmap3_world[world - 14].ports[i].col == col &&
        (oltmap3_world[world - 14].ports[i].state == 1 ||
         oltmap3_world[world - 14].ports[i].state == 2)) {
      return (i);
    }
  }
  return (-1);
}

/*
Stores a character on a square of a map (the square is not range checked).
Original address: 4:1846.
*/
void set_map_char_world_14_20(/* put a character on the map           */
                              int row,   /*   map row   */
                              int col,   /*   map column   */
                              int world, /*   world, 14 to 20 */
                              char ch)   /*   the character   */
{
  oltmap3_world[world - 14].map[row][col] = ch;
}

/*
Finds an occupied jail cell.  Returns the number (0 to 19) of the first cell
of the world that exists (jailent.door_row not zero) and holds a prisoner
(jailent.occupied is 1), or -1 when no cell is occupied.
Original address: 4:1870.
*/
int jail_cell_taken_14_20(           /* which jail cell holds a prisoner?    */
                          int world) /*   world, 14 to 20                     */
{
  int i;

  for (i = 0; i < 20; i++) {
    if (oltmap3_world[world - 14].cells[i].door_row != 0 &&
        oltmap3_world[world - 14].cells[i].occupied == 1) {
      return (i);
    }
  }
  return (-1);
}

/*
Sets the occupied mark (jailent.occupied) of every jail cell of the world
whose row (jailent.door_row) and column (jailent.door_col) are the ones given.
Original address: 4:18B2.
*/
void set_jail_cell_14_20(           /* mark a jail cell occupied or free    */
                         int row,   /*   cell row                           */
                         int col,   /*   cell column                        */
                         int world, /*   world, 14 to 20                     */
                         int value) /*   1 occupied, 0 free                 */
{
  int i;

  for (i = 0; i < 20; i++) {
    if (oltmap3_world[world - 14].cells[i].door_row == row &&
        oltmap3_world[world - 14].cells[i].door_col == col) {
      oltmap3_world[world - 14].cells[i].occupied = value;
    }
  }
}

/*
Copies the twenty ports of a world out of the cache into the working table
of the ports of the world in play.
Original address: 4:18F7.
*/
void ports_from_world_14_20(/* load the working ports from the cache */
                            int world) /*   world, 14 to 20 */
{
  setmem(world_ports, sizeof(world_ports), 0);
  memcpy(world_ports, oltmap3_world[world - 14].ports, sizeof(world_ports));
}

/*
Copies the working table of the ports back into the cache entry of a world.
Original address: 4:1937.
*/
void ports_to_world_14_20(           /* store the working ports in the cache */
                          int world) /*   world, 14 to 20                     */
{
  setmem(oltmap3_world[world - 14].ports, sizeof(world_ports), 0);
  memcpy(oltmap3_world[world - 14].ports, world_ports, sizeof(world_ports));
}
