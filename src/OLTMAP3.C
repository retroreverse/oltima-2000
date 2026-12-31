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

#ifdef GCWINNT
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
*/
#else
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
*/
#endif
/* Load maps, ports and jail cells into the cache for worlds 14-20. */
void load_maps_world_14_20(void) /* fill the map cache of worlds 14-20 */
{
#ifdef GCWINNT
  SHORT w, r, i; /* world, record key, row or cell */
#else
  int w, i, r; /* world, row or cell, record key */
#endif

  for (w = 14; w < 21; w++) {
    /* the map: read the first record, then three more */
    setbtv(map_btv);
    setmem(&oltmap3_world[w - 14], sizeof(struct world), 0);
    if (qeqbtv(&w, 0)) {
#ifdef GCWINNT
      gabbtv(&oltmap3_rec, absbtv(), 0);
#else
      gcrbtv(&oltmap3_rec, 0);
#endif
      oltmap3_world[w - 14].number = w;
      /* each row: 160 characters, then a zero byte */
      for (i = 0; i < 12; i++) {
        strcpy(oltmap3_world[w - 14].map[i], oltmap3_rec.rows[i]);
        oltmap3_world[w - 14].map[i][160] = 0;
      }
      /* rows 12 to 23 */
      r = w + 100;
#ifdef GCWINNT
      getbtv(&oltmap3_rec, &r, 0, 5);
#else
      geqbtv(&oltmap3_rec, &r, 0);
#endif
      for (i = 12; i < 24; i++) {
        strcpy(oltmap3_world[w - 14].map[i], oltmap3_rec.rows[i - 12]);
        oltmap3_world[w - 14].map[i][160] = 0;
      }
      /* rows 24 to 35 */
      r = w + 200;
#ifdef GCWINNT
      getbtv(&oltmap3_rec, &r, 0, 5);
#else
      geqbtv(&oltmap3_rec, &r, 0);
#endif
      for (i = 24; i < 36; i++) {
        strcpy(oltmap3_world[w - 14].map[i], oltmap3_rec.rows[i - 24]);
        oltmap3_world[w - 14].map[i][160] = 0;
      }
      /* rows 36 to 47 */
      r = w + 300;
#ifdef GCWINNT
      getbtv(&oltmap3_rec, &r, 0, 5);
#else
      geqbtv(&oltmap3_rec, &r, 0);
#endif
      for (i = 36; i < 48; i++) {
        strcpy(oltmap3_world[w - 14].map[i], oltmap3_rec.rows[i - 36]);
        oltmap3_world[w - 14].map[i][160] = 0;
      }
    }
    /* the ports of the world, or none */
    setbtv(hole_btv);
    if (qeqbtv(&w, 0)) {
#ifdef GCWINNT
      gabbtv(&hole_rec, absbtv(), 0);
#else
      gcrbtv(&hole_rec, 0);
#endif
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
#ifdef GCWINNT
      gabbtv(&jail_rec, absbtv(), 0);
#else
      gcrbtv(&jail_rec, 0);
#endif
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

#ifdef GCWINNT
/*
Reads one square of a map.  Returns the map character at the row (0 to 47)
and column (0 to 157) of the world, or a blank when the square is off the map.
*/
#else
/*
Reads one square of a map.  Returns the map character at the row (0 to 47)
and column (0 to 157) of the world, or a blank when the square is off the map.
*/
#endif
/* Read a map tile from the cache for worlds 14-20. */
char map_char_world_14_20(           /* the map character on a square        */
#ifdef GCWINNT
                          SHORT row,   /*   map row                            */
                          SHORT col,   /*   map column                         */
                          SHORT world) /*   world, 14 to 20                     */
#else
                          int row,   /*   map row                            */
                          int col,   /*   map column                         */
                          int world) /*   world, 14 to 20                     */
#endif
{
  if (row >= 0 && row < 48 && col >= 0 && col < 158) {
    return (oltmap3_world[world - 14].map[row][col]);
  }
  return (' ');
}

#ifdef GCWINNT
/*
Finds the port on a map square.  Returns the number (0 to 19) of the port of
the world that stands at the row (holeent.row) and column (holeent.col) given
and is in state 1 or 2 (holeent.state), or -1 when there is none.
*/
/* Find the port on a map square. */
SHORT port_at_world_14_20(           
                        SHORT row,   
                        SHORT col,   
                        SHORT world)
#else
/*
Finds the port on a map square.  Returns the number (0 to 19) of the port of
the world that stands at the row (holeent.row) and column (holeent.col) given
and is in state 1 or 2 (holeent.state), or -1 when there is none.
*/
/* Find the port on a map square. */
int port_at_world_14_20(           /* which port is on this square?        */
                        int row,   /*   map row                            */
                        int col,   /*   map column                         */
                        int world) /*   world, 14 to 20                     */
#endif
{
#ifdef GCWINNT
  SHORT i;

  /* BC5 register-priority hints; this block is never evaluated. */
  /* (sic) Keep the compiler\'s local/register allocation. */
  if (0) {
    (void)row;
    (void)row;
    (void)col;
    (void)col;
  }
#else
  int i;
#endif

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

#ifdef GCWINNT
/*
Stores a character on a square of a map (the square is not range checked).
*/
#else
/*
Stores a character on a square of a map (the square is not range checked).
*/
#endif
/* Update a map tile in the cache for worlds 14-20. */
void set_map_char_world_14_20(/* put a character on the map           */
#ifdef GCWINNT
                              SHORT row,   /*   map row   */
                              SHORT col,   /*   map column   */
                              SHORT world, /*   world, 14 to 20 */
#else
                              int row,   /*   map row   */
                              int col,   /*   map column   */
                              int world, /*   world, 14 to 20 */
#endif
                              char ch)   /*   the character   */
{
  oltmap3_world[world - 14].map[row][col] = ch;
}

#ifdef GCWINNT
/*
Finds an occupied jail cell.  Returns the number (0 to 19) of the first cell
of the world that exists (jailent.door_row not zero) and holds a prisoner
(jailent.occupied is 1), or -1 when no cell is occupied.
*/
/* Find an occupied jail cell. */
SHORT jail_cell_taken_14_20(           /* which jail cell holds a prisoner?    */
                          SHORT world) /*   world, 14 to 20                     */
#else
/*
Finds an occupied jail cell.  Returns the number (0 to 19) of the first cell
of the world that exists (jailent.door_row not zero) and holds a prisoner
(jailent.occupied is 1), or -1 when no cell is occupied.
*/
/* Find an occupied jail cell. */
int jail_cell_taken_14_20(           /* which jail cell holds a prisoner?    */
                          int world) /*   world, 14 to 20                     */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  for (i = 0; i < 20; i++) {
    if (oltmap3_world[world - 14].cells[i].door_row != 0 &&
        oltmap3_world[world - 14].cells[i].occupied == 1) {
      return (i);
    }
  }
  return (-1);
}

#ifdef GCWINNT
/*
Sets the occupied mark (jailent.occupied) of every jail cell of the world
whose row (jailent.door_row) and column (jailent.door_col) are the ones given.
*/
#else
/*
Sets the occupied mark (jailent.occupied) of every jail cell of the world
whose row (jailent.door_row) and column (jailent.door_col) are the ones given.
*/
#endif
/* Set the occupancy flag of a cached jail cell in worlds 14-20. */
void set_jail_cell_14_20(           /* mark a jail cell occupied or free    */
#ifdef GCWINNT
                         SHORT row,   /*   cell row                           */
                         SHORT col,   /*   cell column                        */
                         SHORT world, /*   world, 14 to 20                     */
                         SHORT value) /*   1 occupied, 0 free                 */
#else
                         int row,   /*   cell row                           */
                         int col,   /*   cell column                        */
                         int world, /*   world, 14 to 20                     */
                         int value) /*   1 occupied, 0 free                 */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  for (i = 0; i < 20; i++) {
    if (oltmap3_world[world - 14].cells[i].door_row == row &&
        oltmap3_world[world - 14].cells[i].door_col == col) {
      oltmap3_world[world - 14].cells[i].occupied = value;
    }
  }
}

#ifdef GCWINNT
/*
Copies the twenty ports of a world out of the cache into the working table
of the ports of the world in play.
*/
#else
/*
Copies the twenty ports of a world out of the cache into the working table
of the ports of the world in play.
*/
#endif
/* Copy cached port records into the working table for worlds 14-20. */
void ports_from_world_14_20(/* load the working ports from the cache */
#ifdef GCWINNT
                            SHORT world) /*   world, 14 to 20 */
#else
                            int world) /*   world, 14 to 20 */
#endif
{
  setmem(world_ports, sizeof(world_ports), 0);
  memcpy(world_ports, oltmap3_world[world - 14].ports, sizeof(world_ports));
}

#ifdef GCWINNT
/*
Copies the working table of the ports back into the cache entry of a world.
*/
#else
/*
Copies the working table of the ports back into the cache entry of a world.
*/
#endif
/* Copy working port records back into the cache for worlds 14-20. */
void ports_to_world_14_20(           /* store the working ports in the cache */
#ifdef GCWINNT
                          SHORT world) /*   world, 14 to 20                     */
#else
                          int world) /*   world, 14 to 20                     */
#endif
{
  setmem(oltmap3_world[world - 14].ports, sizeof(world_ports), 0);
  memcpy(oltmap3_world[world - 14].ports, world_ports, sizeof(world_ports));
}
