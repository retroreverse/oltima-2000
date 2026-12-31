/***************************************************************************
 *                                                                         *
 *   OLTMAGIC.C                                                            *
 *                                                                         *
 *   Oltima 2000, the second object: spells, items, shops, stealing, the   *
 *   jail, the ports, the bank and the OLTIMA.LOG file.  It has no         *
 *   variables of its own; the game tables come from the shared header and *
 *   the variables it uses belong to the main object.                      *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#define OLTMAGIC_TABLES /* the tables alone, externs visible */
#include "oltima.h"
#include "diaolt.h"

#ifdef GCWINNT
/*
Shows everyone near a place that someone has been hit.  unum is the one who
was hit: a player (0 or more), or a monster (-(slot+1)).  The place (row, col,
world) is where he stands: a player's from his record (player.map_row,
player.map_col, player.map_world), a monster's from its record
(monster.map_row, monster.map_col, monster.map_world).  A player who was hit
is told so first when his flag vda.music_on is 1 (message GOTHIT).  Then each
other player in the game who is in the same area gets the hit shown twice
(PRNCHA3, then PRNCHA1), as a character on the screen at the place relative to
his own position (the row offset 11 and the column offset 38, the character
0x41 plus the direction oltdetpos gives).
*/
#else
/*
The three worlds whose bartender gives a hint with a drink (BARHINT).
*/
static int bar_world[3] = {1, 6, 15}; /* marks worlds with a tavern */

/*
The tavern drinks, the food offers and the hit-point offers.
*/
static struct drink drink[5] = {{"Beer", 0, 10, 1},
                                {"Wine", 0, 12, 1},
                                {"Whiskey", 0, 14, 1},
                                {"Brandy", 0, 16, 1},
                                {"Whatever", 0, 18, 2}};

static struct drink food[6] = { /* food choices at the shop */
    {"10 Units", 0, 3, 10},    {"50 Units", 0, 10, 50},
    {"100 Units", 0, 15, 100}, {"200 Units", 0, 25, 200},
    {"300 Units", 0, 35, 300}, {"500 Units", 0, 45, 500}};

static struct drink healing[7] = { /* healing options offered to the player */
    {"1 Hitpoint", 0, 1000, 1},  {"3 Hitpoints", 0, 3000, 3},
    {"5 Hitpoints", 0, 5000, 5}, {"7 Hitpoints", 0, 7000, 7},
    {"8 Hitpoints", 0, 8000, 8}, {"9 Hitpoints", 0, 9000, 9},
    {"10 Hitpoints", 0, 10000, 10}};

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
static int dark_place[8] = {3, 7, 9, 12, 14, 16, 17, 20}; /* marks worlds affected by darkness */

/*
The seven outdoor worlds; EAGLEEYES works only in one of them.
*/
static int outdoor_world[7] = {0, 4, 5, 8, 10, 11, 18}; /* marks worlds considered outdoors */

/*
Shows everyone near a place that someone has been hit.  unum is the one who
was hit: a player (0 or more), or a monster (-(slot+1)).  The place (row, col,
world) is where he stands: a player's from his record (player.map_row,
player.map_col, player.map_world), a monster's from its record
(monster.map_row, monster.map_col, monster.map_world).  A player who was hit
is told so first when his flag vda.music_on is 1 (message GOTHIT).  Then each
other player in the game who is in the same area gets the hit shown twice
(PRNCHA3, then PRNCHA1), as a character on the screen at the place relative to
his own position (the row offset 11 and the column offset 38, the character
0x41 plus the direction oltdetpos gives).
*/
#endif
/* Show everyone near a place that someone has been hit. unum is the one who
 * was hit. */
void EXPORT oltdishit(          /* show a hit to the people near        */
#ifdef GCWINNT
                      SHORT unum) /*   who was hit                        */
#else
                      int unum) /*   who was hit                        */
#endif
{
#ifdef GCWINNT
  SHORT row; /* where he stands                      */
  SHORT col; /* map column being examined */
  SHORT world; /* world number for the current operation */
  SHORT x; /* screen place for the watcher         */
  SHORT y;
  SHORT i;
#else
  int row; /* where he stands                      */
  int col; /* map column being examined */
  int world; /* world number for the current operation */
  int i;
  int x; /* screen place for the watcher         */
  int y;
#endif

  if (unum >= 0) {
    row = VDAOF(unum)->plr.map_row;
    col = VDAOF(unum)->plr.map_col;
    world = VDAOF(unum)->plr.map_world;
    if (VDAOF(unum)->music_on == 1) {
      prfmsg(GOTHIT);
      outprf(unum);
      clrprf();
    }
  } else {
    /* a monster: its place comes from its record */
    cur_monster = monster_record_by_slot(-(unum + 1));
    row = cur_monster->map_row;
    col = cur_monster->map_col;
    world = cur_monster->map_world;
  }
  /* first pass: the hit as one character (PRNCHA3) */
  for (i = 0; i < nterms; i++) {
    if (oltingame(i) && i != unum && oltinarea(i, row, col, world)) {
      x = row - VDAOF(i)->plr.map_row + 11;
      y = col - VDAOF(i)->plr.map_col + 38;
      prfmsg(PRNCHA3, x, y, oltdetpos(i, unum) + 65);
      outprf(i);
      clrprf();
    }
  }
  /* second pass: the same place again as the other message (PRNCHA1) */
  for (i = 0; i < nterms; i++) {
    if (oltingame(i) && i != unum && oltinarea(i, row, col, world)) {
      x = row - VDAOF(i)->plr.map_row + 11;
      y = col - VDAOF(i)->plr.map_col + 38;
      prfmsg(PRNCHA1, x, y, oltdetpos(i, unum) + 65);
      outprf(i);
      clrprf();
    }
  }
}

#ifdef GCWINNT
/*
Switches a player's music on or off: the flag vda.music_on flips between 1
and 0 (the new value is the absolute value of the old one less one) and the
player is told whether the music is now on or off.
*/
#else
/*
Switches a player's music on or off: the flag vda.music_on flips between 1
and 0 (the new value is the absolute value of the old one less one) and the
player is told whether the music is now on or off.
*/
#endif
/* Switches a player's music on or off. */
void EXPORT oltmusic(void) /* switch the music on or off           */
{
  VDA->music_on = abs(VDA->music_on - 1);
  if (VDA->music_on == 1) {
    oltprnmsg(usrnum, "Music is now ON");
  } else {
    oltprnmsg(usrnum, "Music is now OFF");
  }
}

#ifdef GCWINNT
/*
The spell FOOD (spell table entry 0).  The caster gets his level times 15
more units of food (player.food), is shown the new food total (UPDFOD) and
is told how many units he made.
*/
/* The spell FOOD (spell table entry 0). */
SHORT cast_food(          /* the spell FOOD                       */
              SHORT unum) /*   the caster                         */
#else
/*
The spell FOOD (spell table entry 0).  The caster gets his level times 15
more units of food (player.food), is shown the new food total (UPDFOD) and
is told how many units he made.
*/
/* The spell FOOD (spell table entry 0). */
int cast_food(          /* the spell FOOD                       */
              int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT made; /* units of food made                   */
#else
  int made; /* units of food made                   */
#endif

  made = VDAOF(unum)->plr.level * 15;
  VDAOF(unum)->plr.food += made;
  prfmsg(UPDFOD, l2as(VDAOF(unum)->plr.food));
  outprf(unum);
  clrprf();
  setmem(text_buf, 100, 0);
  sprintf(text_buf, "\x1b[35mYou have just created %d units of food!", made);
  oltprnmsg(unum, text_buf);
  return (0);
}

#ifdef GCWINNT
/*
The spell WATER (spell table entry 1).  It puts out a fire on the caster:  the
flag player.burn_count is the burning state.  If he is not on fire the spell
only wastes his time.
*/
/* The spell WATER (spell table entry 1). */
SHORT cast_water(          
               SHORT unum)
#else
/*
The spell WATER (spell table entry 1).  It puts out a fire on the caster:  the
flag player.burn_count is the burning state.  If he is not on fire the spell
only wastes his time.
*/
/* The spell WATER (spell table entry 1). */
int cast_water(          /* the spell WATER                      */
               int unum) /*   the caster                         */
#endif
{
  if (VDAOF(unum)->plr.burn_count == 0) {
    setmem(text_buf, 100, 0);
    oltprnmsg(unum, "\x1b[35mYou are not on fire! You just wasted a spell!");
#ifdef GCWINNT
    return (0);
#endif
  } else {
    VDAOF(unum)->plr.burn_count = 0;
    oltprnmsg(unum, "\x1b[35mYou just doused the flames off of your body!");
  }
  return (0);
}

#ifdef GCWINNT
/*
Goes back to the plain screen and asks for a new spell to be created
(message MAKSPL).
*/
#else
/*
Goes back to the plain screen and asks for a new spell to be created
(message MAKSPL).
*/
#endif
/* Goes back to the plain screen and asks for a new spell to be created
 * (message MAKSPL). */
void prompt_make_spell(void) /* ask for a spell to create            */
{
#ifdef GCWINNT
  line_input_on();
#else
  text_input_on();
#endif
  VDA->screen_up = 0;
  btumil(usrnum, 14);
  prfmsg(VDA->last_msg = MAKSPL);
}

#ifdef GCWINNT
/*
The player types a spell word to create that spell (a spell is made from
regents).  The word is looked up in the spell table (50 spells).  A spell
can be made only when
    - its first value (spell.magic_needed, the least magic power needed, 0 =
      none) is within the player's magic power (player.magic_max), and its
      fourth value (spell.class_num, a class, -1 = any) is his class
      (player.class_num),
    - his level (player.level) is at least the spell's level (spell.level)
      plus player.spell_level_adj,
    - his intelligence (player.intelligence) is at least the spell's second
      value (spell.int_needed),
    - he holds the regents it needs: of the eight flags at spell.ingredients,
      each one that is 1 needs one of the player's eight regent counts
      (player.ingredients).
Then one of each regent is used up, the count of that spell (the byte for the
spell at player.spell_qty) goes up by one and the player is told how many he
has.  Any failure is answered with its reason.
*/
#else
/*
The player types a spell word to create that spell (a spell is made from
regents).  The word is looked up in the spell table (50 spells).  A spell
can be made only when
    - its first value (spell.magic_needed, the least magic power needed, 0 =
      none) is within the player's magic power (player.magic_max), and its
      fourth value (spell.class_num, a class, -1 = any) is his class
      (player.class_num),
    - his level (player.level) is at least the spell's level (spell.level)
      plus player.spell_level_adj,
    - his intelligence (player.intelligence) is at least the spell's second
      value (spell.int_needed),
    - he holds the regents it needs: of the eight flags at spell.ingredients,
      each one that is 1 needs one of the player's eight regent counts
      (player.ingredients).
Then one of each regent is used up, the count of that spell (the byte for the
spell at player.spell_qty) goes up by one and the player is told how many he
has.  Any failure is answered with its reason.
*/
#endif
/* The player types a spell word to create that spell (a spell is made from
 * regents). */
void make_spell_from_word(void) /* create a spell from regents          */
{
  char word[16]; /* the spell word typed                 */
#ifdef GCWINNT
  SHORT i;         /* the spell                            */
  SHORT j;         /* the regent                           */
#else
  int i;         /* the spell                            */
  int j;         /* the regent                           */
#endif

  /* take a copy of the word typed */
  rstrin();
  setmem(word, 15, 0);
  strcpy(word, input);
  for (i = 0; i < 50; i++) {
    if (sameas(spell[i].name, word)) {
      /* the magic power and the class it asks for */
      if (spell[i].magic_needed != 0) {
        if (spell[i].magic_needed > VDA->plr.magic_max) {
          oltprnmsg(usrnum,
                    "\x1b[31mThat spell is beyond "
                    "your scope of magical powers!");
          return;
        }
        if (spell[i].class_num != -1 &&
            VDA->plr.class_num != spell[i].class_num) {
          oltprnmsg(usrnum,
                    "\x1b[31mThat spell is beyond "
                    "your scope of magical powers!");
          return;
        }
      }
      if (spell[i].level + VDA->plr.spell_level_adj > VDA->plr.level) {
        oltprnmsg(usrnum,
                  "\x1b[31mYour level is too low to "
                  "create that spell!");
        return;
      }
      if (spell[i].int_needed > VDA->plr.intelligence) {
        oltprnmsg(usrnum,
                  "\x1b[31mYou are not intelligent "
                  "enough to create that spell!");
        return;
      }
      /* every regent the spell needs must be in the pack */
      for (j = 0; j < 8; j++) {
        if (spell[i].ingredients[j] == 1 && VDA->plr.ingredients[j] == 0) {
          oltprnmsg(usrnum,
                    "\x1b[31mYou don't have the "
                    "neccesary regents to create this spell!");
          return;
        }
      }
      /* use up one of each, and count the spell made */
      for (j = 0; j < 8; j++) {
        if (spell[i].ingredients[j] == 1) {
          VDA->plr.ingredients[j]--;
        }
      }
      VDA->plr.spell_qty[i] = VDA->plr.spell_qty[i] + 1;
      setmem(text_buf, 100, 0);
      sprintf(text_buf,
              "\x1b[36mSpell has been created.  "
              "You now have \x1b[32m%d \x1b[36mof those spells",
              VDA->plr.spell_qty[i]);
      oltprnmsg(usrnum, text_buf);
      return;
    }
  }
  oltprnmsg(usrnum, "\x1b[35mWhat spell is that?");
}

#ifdef GCWINNT
/*
Called for every player each time round (once a game tick, as the module's
upkeep).  For every player in the game it counts down the things that wear
off:
    - the magic power (player.magic_power) comes back by the player's level
      divided by 33 plus one, up to the full power (player.magic_max); the
      player is told when it is full again,
    - the sleep (player.sleep_count) counts down to 0 and the player wakes up,
    - the invisibility (player.invis_time, 999 = for good) counts down and, at
      0, he is told it has worn off (UNINVIS) and the flag vda.invis_shown is
      cleared,
    - the light (player.light_time, 999 = for good) counts down; its minutes
      left ((turns + 59) / 60) are shown (LIGHT) when they change and when it
      is gone (UNLIGHT) the byte vda.light_mins is cleared,
    - the player.xray_time (999 = for good) counts down with no message,
    - the paralysis (player.paralyze_time) counts down and the player is told
      when it has worn off.
*/
/* Called for every player each time round (once a game tick, as the
 * module's upkeep). */
void oltregmag(void)
#else
/*
Called for every player each time round (once a game tick, as the module's
upkeep).  For every player in the game it counts down the things that wear
off:
    - the magic power (player.magic_power) comes back by the player's level
      divided by 33 plus one, up to the full power (player.magic_max); the
      player is told when it is full again,
    - the sleep (player.sleep_count) counts down to 0 and the player wakes up,
    - the invisibility (player.invis_time, 999 = for good) counts down and, at
      0, he is told it has worn off (UNINVIS) and the flag vda.invis_shown is
      cleared,
    - the light (player.light_time, 999 = for good) counts down; its minutes
      left ((turns + 59) / 60) are shown (LIGHT) when they change and when it
      is gone (UNLIGHT) the byte vda.light_mins is cleared,
    - the player.xray_time (999 = for good) counts down with no message,
    - the paralysis (player.paralyze_time) counts down and the player is told
      when it has worn off.
*/
/* Called for every player each time round (once a game tick, as the
 * module's upkeep). */
void EXPORT oltregmag(void) /* regain magic, wear off effects       */
#endif
{
#ifdef GCWINNT
  SHORT mins;  /* the light's minutes left */
  SHORT i;    
#else
  int i;    /* the user                             */
  int mins; /* the light's minutes left             */
#endif

#ifdef GCWINNT
  
#else
  /* every player in the game, one after the other */
#endif
  for (i = 0; i < nterms; i++) {
    if (oltingame(i)) {
#ifdef GCWINNT
      
#else
      /* the magic power comes back */
#endif
      if (VDAOF(i)->plr.magic_power != VDAOF(i)->plr.magic_max) {
        VDAOF(i)->plr.magic_power += VDAOF(i)->plr.level / 33 + 1;
        if (VDAOF(i)->plr.magic_power > VDAOF(i)->plr.magic_max) {
          VDAOF(i)->plr.magic_power = VDAOF(i)->plr.magic_max;
        }
        if (VDAOF(i)->plr.magic_power == VDAOF(i)->plr.magic_max) {
          oltprnmsg(i,
                    "You have regained your full magical "
                    "powers!");
        }
      }
#ifdef GCWINNT
      
#else
      /* sleep */
#endif
      if (VDAOF(i)->plr.sleep_count != 0) {
#ifdef GCWINNT
        VDAOF(i)->plr.sleep_count -= 1L;
#else
        VDAOF(i)->plr.sleep_count--;
#endif
        if (VDAOF(i)->plr.sleep_count == 0) {
          oltprnmsg(i, "You have just awaken");
        }
      }
#ifdef GCWINNT
      
#else
      /* invisibility */
#endif
      if (VDAOF(i)->plr.invis_time != 0 && VDAOF(i)->plr.invis_time != 999) {
#ifdef GCWINNT
        VDAOF(i)->plr.invis_time -= 1L;
#else
        VDAOF(i)->plr.invis_time--;
#endif
        if (VDAOF(i)->plr.invis_time == 0) {
          oltprnmsg(i,
                    "The INVISIBLE spell has worn off, "
                    "you can now be seen again");
          prfmsg(UNINVIS);
          outprf(i);
          clrprf();
          VDAOF(i)->invis_shown = 0;
        }
      }
#ifdef GCWINNT
      
#else
      /* light: the minutes left are shown when they change */
#endif
      if (VDAOF(i)->plr.light_time != 0 && VDAOF(i)->plr.light_time != 999) {
#ifdef GCWINNT
        VDAOF(i)->plr.light_time -= 1L;
#else
        VDAOF(i)->plr.light_time--;
#endif
        mins = (VDAOF(i)->plr.light_time + 59) / 60;
        if (mins == 0) {
          prfmsg(UNLIGHT);
          outprf(i);
          clrprf();
          VDAOF(i)->light_mins = 0;
        }
        if (VDAOF(i)->light_mins != mins) {
          VDAOF(i)->light_mins = mins;
          prfmsg(LIGHT, mins);
          outprf(i);
          clrprf();
        }
      }
      if (VDAOF(i)->plr.xray_time != 0 && VDAOF(i)->plr.xray_time != 999) {
#ifdef GCWINNT
        VDAOF(i)->plr.xray_time -= 1L;
#else
        VDAOF(i)->plr.xray_time--;
#endif
      }
#ifdef GCWINNT
      
#else
      /* paralysis */
#endif
      if (VDAOF(i)->plr.paralyze_time != 0) {
#ifdef GCWINNT
        VDAOF(i)->plr.paralyze_time -= 1L;
#else
        VDAOF(i)->plr.paralyze_time--;
#endif
        if (VDAOF(i)->plr.paralyze_time == 0) {
          oltprnmsg(i,
                    "You have regained your strength, "
                    "the paralysis has worn off!");
        }
      }
    }
  }
}

#ifdef GCWINNT
/*
Goes back to the plain screen and asks for a spell word to be looked up
(message QIKSPL).
*/
#else
/*
Goes back to the plain screen and asks for a spell word to be looked up
(message QIKSPL).
*/
#endif
/* Goes back to the plain screen and asks for a spell word to be looked up
 * (message QIKSPL). */
void EXPORT oltqikspl(void) /* ask for a spell to look up           */
{
#ifdef GCWINNT
  line_input_on();
#else
  text_input_on();
#endif
  VDA->screen_up = 0;
  btumil(usrnum, 29);
  prfmsg(VDA->last_msg = QIKSPL);
}

#ifdef GCWINNT
/*
Looks up a typed word and shows what the game knows about it.  The word is
matched first against the 50 spells and then against the 18 special items.  A
spell the player is not yet strong enough for (the first value
spell.magic_needed is above his magic power player.magic_max) is refused;
otherwise the line shows
    (level) NAME: description
with the level the spell takes (spell.level plus the player's
player.spell_level_adj).  An item's line shows the item's value item.level in
the brackets.
*/
#else
/*
Looks up a typed word and shows what the game knows about it.  The word is
matched first against the 50 spells and then against the 18 special items.  A
spell the player is not yet strong enough for (the first value
spell.magic_needed is above his magic power player.magic_max) is refused;
otherwise the line shows
    (level) NAME: description
with the level the spell takes (spell.level plus the player's
player.spell_level_adj).  An item's line shows the item's value item.level in
the brackets.
*/
#endif
/* Looks up a typed word and shows what the game knows about it. */
void EXPORT oltdsplin(void) /* describe a spell or an item          */
{
  char word[30]; /* the word typed                       */
#ifdef GCWINNT
  SHORT i;         /* the spell or the item                */
#else
  int i;         /* the spell or the item                */
#endif

  /* take a copy of the word typed */
  rstrin();
  setmem(word, 30, 0);
  strcpy(word, input);
  /* first the spells */
  for (i = 0; i < 50; i++) {
    if (sameas(spell[i].name, word)) {
      if (spell[i].magic_needed != 0 &&
          spell[i].magic_needed > VDA->plr.magic_max) {
        oltprnmsg(usrnum,
                  "\x1b[31mThat spell is beyond "
                  "your scope of magical powers!");
        return;
      }
      setmem(text_buf, 100, 0);
      sprintf(text_buf, "\x1b[31m(%d) \x1b[36m%s: \x1b[33m%s",
              spell[i].level + VDA->plr.spell_level_adj, spell[i].name,
              spell[i].desc);
      oltprnmsg(usrnum, text_buf);
      return;
    }
  }
  /* then the special items */
  for (i = 0; i < 18; i++) {
    if (sameas(item[i].name, word)) {
      setmem(text_buf, 100, 0);
      sprintf(text_buf, "\x1b[31m(%d) \x1b[36m%s: \x1b[33m%s", item[i].level,
              item[i].name, item[i].desc);
      oltprnmsg(usrnum, text_buf);
      return;
    }
  }
  oltprnmsg(usrnum, "\x1b[35mSorry, no information on that!");
}

#ifdef GCWINNT
/*
The hit points one blow takes off.  att and def are the fighters, each a
user number or, when negative, a monster (-(slot+1)); spl is 0 for a blow
with the weapon in hand, or the number of the spell in the spell table.  A
fighter's strength is read off the record into floats (a player's from the
volatile record, a monster's from the monster record, which holds the
same quantities at other places):
    the level (player.level, monster.level), the three ability scores that
    count (player.strength, player.constitution, player.dexterity, monster
    abilities[0], [2], [4]), the weapon's factor (the weapon table's third
    value for the weapon in hand: player.weapon_num, monster.weapon_num, the
    weapon's third value weapon.damage, 45 for the fist and 150 for the
    cannons; or the spell's last value spell.damage, 60 for DAMAGE up to 325
    for TORNADO, 0 for spells that do no harm), and, for the defender, the
    armour and material values (player.shield_num for both, monster.armor_num
    and monster.shield_num) with the armour's bonus (player
    player.armor_boost, monster.armor_boost).
The attack is the weapon factor times a weighted sum of level and
abilities (0.01, 0.0075, 0.005, 0.0025); a player holding weapon 1 (the
cannons) and no spell rolls 25 to 49 instead.  The defence is another
weighted sum (0.01, 0.005, 0.0025, 0.0005) times half the sum of the armour
and material values.  The difference, never below 0, is the top of the
damage: it returns half of it plus a random part of the other half.
*/
/* The hit points one blow takes off. att and def are the fighters, each a
 * user number or, when negative, a monster (-(slot+1)). */
SHORT olthitoff(         
                     SHORT att, 
                     SHORT def, 
                     SHORT spl)
#else
/*
The hit points one blow takes off.  att and def are the fighters, each a
user number or, when negative, a monster (-(slot+1)); spl is 0 for a blow
with the weapon in hand, or the number of the spell in the spell table.  A
fighter's strength is read off the record into floats (a player's from the
volatile record, a monster's from the monster record, which holds the
same quantities at other places):
    the level (player.level, monster.level), the three ability scores that
    count (player.strength, player.constitution, player.dexterity, monster
    abilities[0], [2], [4]), the weapon's factor (the weapon table's third
    value for the weapon in hand: player.weapon_num, monster.weapon_num, the
    weapon's third value weapon.damage, 45 for the fist and 150 for the
    cannons; or the spell's last value spell.damage, 60 for DAMAGE up to 325
    for TORNADO, 0 for spells that do no harm), and, for the defender, the
    armour and material values (player.shield_num for both, monster.armor_num
    and monster.shield_num) with the armour's bonus (player
    player.armor_boost, monster.armor_boost).
The attack is the weapon factor times a weighted sum of level and
abilities (0.01, 0.0075, 0.005, 0.0025); a player holding weapon 1 (the
cannons) and no spell rolls 25 to 49 instead.  The defence is another
weighted sum (0.01, 0.005, 0.0025, 0.0005) times half the sum of the armour
and material values.  The difference, never below 0, is the top of the
damage: it returns half of it plus a random part of the other half.
*/
/* The hit points one blow takes off. att and def are the fighters, each a
 * user number or, when negative, a monster (-(slot+1)). */
int EXPORT olthitoff(         /* hit points for one blow              */
                     int att, /*   the attacker, or -(slot+1)         */
                     int def, /*   the defender, or -(slot+1)         */
                     int spl) /*   spell number, 0 = weapon           */
#endif
{
#ifdef GCWINNT
  float a_lvl, d_lvl;         /* the two levels */
  float a_str, a_dex, a_con;  /* attacker: str, dex, con */
  float d_str, d_dex, d_con;  /* defender: the same */
  float wfact;                /* the attacker's weapon factor */
  float d_mat, d_arm;         /* the defender's material and armour */
  float attack, defence;      /* the two strengths */
  SHORT bare;                   /* a player holds weapon 1, no spell */
#else
  float a_lvl, d_lvl;        /* the two levels                       */
  float a_str, a_dex, a_con; /* attacker: str, dex, con */
  float d_str, d_dex, d_con; /* defender: the same                   */
  float wfact;               /* the attacker's weapon factor         */
  float d_mat, d_arm;        /* the defender's material and armour   */
  float attack, defence;     /* the two strengths                    */
  int points;                /* the hit points                       */
  int bare;                  /* a player holds weapon 1, no spell    */
#endif

  bare = 0;
  if (att >= 0) {
    a_lvl = VDAOF(att)->plr.level;
    a_str = VDAOF(att)->plr.strength;
    a_dex = VDAOF(att)->plr.dexterity;
    a_con = VDAOF(att)->plr.constitution;
    if (spl) {
      wfact = spell[spl].damage;
    } else {
      wfact = weapon[VDAOF(att)->plr.weapon_num].damage;
      if (VDAOF(att)->plr.weapon_num == 1) {
        bare = 1;
      }
    }
  } else {
    cur_monster = monster_record_by_slot(-(att + 1));
    a_lvl = cur_monster->level;
    a_str = cur_monster->abilities[0];
    a_dex = cur_monster->abilities[4];
    a_con = cur_monster->abilities[2];
    if (spl) {
      wfact = spell[spl].damage;
    } else {
      wfact = weapon[cur_monster->weapon_num].damage;
    }
  }
  if (def >= 0) {
    d_lvl = VDAOF(def)->plr.level;
    d_mat = material[VDAOF(def)->plr.shield_num].rating;
    d_arm =
        armor[VDAOF(def)->plr.shield_num].rating + VDAOF(def)->plr.armor_boost;
    d_str = VDAOF(def)->plr.strength;
    d_dex = VDAOF(def)->plr.dexterity;
    d_con = VDAOF(def)->plr.constitution;
  } else {
    cur_monster = monster_record_by_slot(-(def + 1));
    d_lvl = cur_monster->level;
    d_mat = material[cur_monster->shield_num].rating;
    d_arm = armor[cur_monster->armor_num].rating + cur_monster->armor_boost;
    d_str = cur_monster->abilities[0];
    d_dex = cur_monster->abilities[4];
    d_con = cur_monster->abilities[2];
  }
  attack = a_lvl * 0.01 + a_str * 0.0075 + a_con * 0.005 + a_dex * 0.0025;
  attack = wfact * attack;
  if (bare == 1) {
#ifdef GCWINNT
    attack = (random(25)) + 25;
#else
    attack = (int)((long)rand() * 25 / 32768L) + 25;
#endif
  }
  defence = d_lvl * 0.01 + d_str * 0.005 + d_con * 0.0025 + d_dex * 0.0005;
  defence = (d_arm + d_mat) / 2 * defence;
  attack -= defence;
#ifdef GCWINNT
  def = (SHORT)attack;
  if (def < 0) {
    def = 0;
#else
  points = (int)attack;
  if (points < 0) {
    points = 0;
#endif
  }
#ifdef GCWINNT
  def = (random((def - def / 2))) + def / 2;
  return (def);
#else
  points = (int)((long)rand() * (points - points / 2) / 32768L) + points / 2;
  return (points);
#endif
}

#ifdef GCWINNT
/*
The healing spell.  If the caster is fighting someone (vda.opponent is the
user number, negative when nobody), that user's hit points (player.hit_points,
a long) are raised by half the way up to the full number
(player.max_hit_points, a long), the new hit points are shown to him and he is
told he feels better.  The caster is told the spell is cast.
*/
/* The healing spell. */
SHORT cast_cure(          /* the spell CURE                       */
              SHORT unum) /*   the caster                         */
#else
/*
The healing spell.  If the caster is fighting someone (vda.opponent is the
user number, negative when nobody), that user's hit points (player.hit_points,
a long) are raised by half the way up to the full number
(player.max_hit_points, a long), the new hit points are shown to him and he is
told he feels better.  The caster is told the spell is cast.
*/
/* The healing spell. */
int cast_cure(          /* the spell CURE                       */
              int unum) /*   the caster                         */
#endif
{
  if (VDA->opponent >= 0) {
    VDAOF(VDA->opponent)->plr.hit_points +=
        (VDAOF(VDA->opponent)->plr.max_hit_points -
         VDAOF(VDA->opponent)->plr.hit_points) /
        2;
    prfmsg(UPDHIT, l2as(VDAOF(VDA->opponent)->plr.hit_points));
    outprf(VDA->opponent);
    clrprf();
    oltprnmsg(VDA->opponent, "\x1b[35mYou feel a little better now.");
  }
  oltprnmsg(unum, "Spell is cast!");
  return (0);
}

#ifdef GCWINNT
/*
The spell BEAM.  Sets the caster's player word player.light_time to the option
SPLLGT (the first of the fifteen option words), redraws the map of his world
and tells him he can see everything around him for a bit.
*/
/* The spell BEAM. */
SHORT cast_beam(          /* the spell BEAM                       */
              SHORT unum) /*   the caster                         */
#else
/*
The spell BEAM.  Sets the caster's player word player.light_time to the option
SPLLGT (the first of the fifteen option words), redraws the map of his world
and tells him he can see everything around him for a bit.
*/
/* The spell BEAM. */
int cast_beam(          /* the spell BEAM                       */
              int unum) /*   the caster                         */
#endif
{
  VDAOF(unum)->plr.light_time = option_words[3];
  oltprnmap(VDA->plr.map_world);
  oltprnmsg(unum, "You can now see everthing around you for a bit!");
  return (0);
}

#ifdef GCWINNT
/*
Shows the character's spells of one level on the spell screen.  The level (1
to 8) picks one of eight pages.  A page lists the spells of that level that
the character has learned, in two columns of up to four lines (column 10 on
the left, column 50 on the right, screen lines 20 to 23).  Each line is the
spell's name and the number the character has of it, taken from the fifty
spell bytes at player.spell_qty of the character record (one byte per spell,
spells 0 to 49).  The routine first clears screen lines 17 to 24, prints the
heading (message LEVEL), draws the page, prints ERASTA and leaves the user in
the PUSRET state.  The page layout is one run of tests per level, written out
in full as the original has it.
*/
#else
/*
Shows the character's spells of one level on the spell screen.  The level (1
to 8) picks one of eight pages.  A page lists the spells of that level that
the character has learned, in two columns of up to four lines (column 10 on
the left, column 50 on the right, screen lines 20 to 23).  Each line is the
spell's name and the number the character has of it, taken from the fifty
spell bytes at player.spell_qty of the character record (one byte per spell,
spells 0 to 49).  The routine first clears screen lines 17 to 24, prints the
heading (message LEVEL), draws the page, prints ERASTA and leaves the user in
the PUSRET state.  The page layout is one run of tests per level, written out
in full as the original has it.
*/
#endif
/* Show the character's spells of one level on the spell screen. */
void EXPORT oltwhtlev(           /* show the spells of one level         */
#ifdef GCWINNT
                      SHORT level) /*   spell level, 1 to 8                */
#else
                      int level) /*   spell level, 1 to 8                */
#endif
{
  VDA->panel_up = 1; /* a panel covers the messages */
  /* clear the screen lines the page is drawn on, then the heading */
  oltclrlin(usrnum, 17, 24);
  prfmsg(LEVEL, level);
  switch (level) {
    case 1:
      /* level 1 spells, in screen order:
         FOOD, WATER, DAMAGE, CURE,
         OWLEYES, REPELUNDEAD, UNSLEEP, RESURECT */
      if (VDA->plr.spell_qty[0] > 0) {
        prfmsg(PRNSPL, 20, 10, VDA->plr.spell_qty[0], spell[0].name);
      }
      if (VDA->plr.spell_qty[1] > 0) {
        prfmsg(PRNSPL, 21, 10, VDA->plr.spell_qty[1], spell[1].name);
      }
      if (VDA->plr.spell_qty[2] > 0) {
        prfmsg(PRNSPL, 22, 10, VDA->plr.spell_qty[2], spell[2].name);
      }
      if (VDA->plr.spell_qty[3] > 0) {
        prfmsg(PRNSPL, 23, 10, VDA->plr.spell_qty[3], spell[3].name);
      }
      /* the right-hand column (column 50) */
      if (VDA->plr.spell_qty[4] > 0) {
        prfmsg(PRNSPL, 20, 50, VDA->plr.spell_qty[4], spell[4].name);
      }
      if (VDA->plr.spell_qty[5] > 0) {
        prfmsg(PRNSPL, 21, 50, VDA->plr.spell_qty[5], spell[5].name);
      }
      if (VDA->plr.spell_qty[6] > 0) {
        prfmsg(PRNSPL, 22, 50, VDA->plr.spell_qty[6], spell[6].name);
      }
      if (VDA->plr.spell_qty[7] > 0) {
        prfmsg(PRNSPL, 23, 50, VDA->plr.spell_qty[7], spell[7].name);
      }
      break;
    case 2:
      /* level 2 spells, in screen order:
         BEAM, MAGICARROW, TOXIC, SLEEP, BREAKWALL, HELP */
      if (VDA->plr.spell_qty[8] > 0) {
        prfmsg(PRNSPL, 20, 10, VDA->plr.spell_qty[8], spell[8].name);
      }
      if (VDA->plr.spell_qty[9] > 0) {
        prfmsg(PRNSPL, 21, 10, VDA->plr.spell_qty[9], spell[9].name);
      }
      if (VDA->plr.spell_qty[10] > 0) {
        prfmsg(PRNSPL, 22, 10, VDA->plr.spell_qty[10], spell[10].name);
      }
      /* the right-hand column (column 50) */
      if (VDA->plr.spell_qty[11] > 0) {
        prfmsg(PRNSPL, 20, 50, VDA->plr.spell_qty[11], spell[11].name);
      }
      if (VDA->plr.spell_qty[12] > 0) {
        prfmsg(PRNSPL, 21, 50, VDA->plr.spell_qty[12], spell[12].name);
      }
      if (VDA->plr.spell_qty[13] > 0) {
        prfmsg(PRNSPL, 22, 50, VDA->plr.spell_qty[13], spell[13].name);
      }
      break;
    case 3:
      /* level 3 spells, in screen order:
         VODOO, FIREBALL, GREATLIGHT, AWAKEALL,
         SLEEPALL, EAGLEEYES */
      if (VDA->plr.spell_qty[14] > 0) {
        prfmsg(PRNSPL, 20, 10, VDA->plr.spell_qty[14], spell[14].name);
      }
      if (VDA->plr.spell_qty[15] > 0) {
        prfmsg(PRNSPL, 21, 10, VDA->plr.spell_qty[15], spell[15].name);
      }
      if (VDA->plr.spell_qty[16] > 0) {
        prfmsg(PRNSPL, 22, 10, VDA->plr.spell_qty[16], spell[16].name);
      }
      /* the right-hand column (column 50) */
      if (VDA->plr.spell_qty[17] > 0) {
        prfmsg(PRNSPL, 20, 50, VDA->plr.spell_qty[17], spell[17].name);
      }
      if (VDA->plr.spell_qty[18] > 0) {
        prfmsg(PRNSPL, 21, 50, VDA->plr.spell_qty[18], spell[18].name);
      }
      if (VDA->plr.spell_qty[19] > 0) {
        prfmsg(PRNSPL, 22, 50, VDA->plr.spell_qty[19], spell[19].name);
      }
      break;
    case 4:
      /* level 4 spells, in screen order:
         SUMMON, DISABLE, GREATCURE, UNSEEN,
         XRAY, NEGATEMAGIC */
      if (VDA->plr.spell_qty[20] > 0) {
        prfmsg(PRNSPL, 20, 10, VDA->plr.spell_qty[20], spell[20].name);
      }
      if (VDA->plr.spell_qty[21] > 0) {
        prfmsg(PRNSPL, 21, 10, VDA->plr.spell_qty[21], spell[21].name);
      }
      if (VDA->plr.spell_qty[22] > 0) {
        prfmsg(PRNSPL, 22, 10, VDA->plr.spell_qty[22], spell[22].name);
      }
      /* the right-hand column (column 50) */
      if (VDA->plr.spell_qty[23] > 0) {
        prfmsg(PRNSPL, 20, 50, VDA->plr.spell_qty[23], spell[23].name);
      }
      if (VDA->plr.spell_qty[24] > 0) {
        prfmsg(PRNSPL, 21, 50, VDA->plr.spell_qty[24], spell[24].name);
      }
      if (VDA->plr.spell_qty[25] > 0) {
        prfmsg(PRNSPL, 22, 50, VDA->plr.spell_qty[25], spell[25].name);
      }
      break;
    case 5:
      /* level 5 spells, in screen order:
         EXPLODE, INVISIBLE, BOLT, PARALYZE,
         STEAL, DISCLOSE */
      if (VDA->plr.spell_qty[26] > 0) {
        prfmsg(PRNSPL, 20, 10, VDA->plr.spell_qty[26], spell[26].name);
      }
      if (VDA->plr.spell_qty[27] > 0) {
        prfmsg(PRNSPL, 21, 10, VDA->plr.spell_qty[27], spell[27].name);
      }
      if (VDA->plr.spell_qty[28] > 0) {
        prfmsg(PRNSPL, 22, 10, VDA->plr.spell_qty[28], spell[28].name);
      }
      /* the right-hand column (column 50) */
      if (VDA->plr.spell_qty[29] > 0) {
        prfmsg(PRNSPL, 20, 50, VDA->plr.spell_qty[29], spell[29].name);
      }
      if (VDA->plr.spell_qty[30] > 0) {
        prfmsg(PRNSPL, 21, 50, VDA->plr.spell_qty[30], spell[30].name);
      }
      if (VDA->plr.spell_qty[31] > 0) {
        prfmsg(PRNSPL, 22, 50, VDA->plr.spell_qty[31], spell[31].name);
      }
      break;
    case 6:
      /* level 6 spells, in screen order:
         CHARM, SEEN, CRAZY, FIRESTORM, BLIZZARD, SAVEALL */
      if (VDA->plr.spell_qty[32] > 0) {
        prfmsg(PRNSPL, 20, 10, VDA->plr.spell_qty[32], spell[32].name);
      }
      if (VDA->plr.spell_qty[33] > 0) {
        prfmsg(PRNSPL, 21, 10, VDA->plr.spell_qty[33], spell[33].name);
      }
      if (VDA->plr.spell_qty[34] > 0) {
        prfmsg(PRNSPL, 22, 10, VDA->plr.spell_qty[34], spell[34].name);
      }
      /* the right-hand column (column 50) */
      if (VDA->plr.spell_qty[35] > 0) {
        prfmsg(PRNSPL, 20, 50, VDA->plr.spell_qty[35], spell[35].name);
      }
      if (VDA->plr.spell_qty[36] > 0) {
        prfmsg(PRNSPL, 21, 50, VDA->plr.spell_qty[36], spell[36].name);
      }
      if (VDA->plr.spell_qty[37] > 0) {
        prfmsg(PRNSPL, 22, 50, VDA->plr.spell_qty[37], spell[37].name);
      }
      break;
    case 7:
      /* level 7 spells, in screen order:
         HURRICANE, SCARE, TELEPORT, KILL,
         HIDEALL, SWEARALL */
      if (VDA->plr.spell_qty[38] > 0) {
        prfmsg(PRNSPL, 20, 10, VDA->plr.spell_qty[38], spell[38].name);
      }
      if (VDA->plr.spell_qty[39] > 0) {
        prfmsg(PRNSPL, 21, 10, VDA->plr.spell_qty[39], spell[39].name);
      }
      if (VDA->plr.spell_qty[40] > 0) {
        prfmsg(PRNSPL, 22, 10, VDA->plr.spell_qty[40], spell[40].name);
      }
      /* the right-hand column (column 50) */
      if (VDA->plr.spell_qty[41] > 0) {
        prfmsg(PRNSPL, 20, 50, VDA->plr.spell_qty[41], spell[41].name);
      }
      if (VDA->plr.spell_qty[42] > 0) {
        prfmsg(PRNSPL, 21, 50, VDA->plr.spell_qty[42], spell[42].name);
      }
      if (VDA->plr.spell_qty[43] > 0) {
        prfmsg(PRNSPL, 22, 50, VDA->plr.spell_qty[43], spell[43].name);
      }
      break;
    case 8:
      /* level 8 spells, in screen order:
         WIZARDEYE, TORNADO, CHARMALL, CRAZYALL,
         BRIGHTLIGHT, SLIME */
      if (VDA->plr.spell_qty[44] > 0) {
        prfmsg(PRNSPL, 20, 10, VDA->plr.spell_qty[44], spell[44].name);
      }
      if (VDA->plr.spell_qty[45] > 0) {
        prfmsg(PRNSPL, 21, 10, VDA->plr.spell_qty[45], spell[45].name);
      }
      if (VDA->plr.spell_qty[46] > 0) {
        prfmsg(PRNSPL, 22, 10, VDA->plr.spell_qty[46], spell[46].name);
      }
      /* the right-hand column (column 50) */
      if (VDA->plr.spell_qty[47] > 0) {
        prfmsg(PRNSPL, 20, 50, VDA->plr.spell_qty[47], spell[47].name);
      }
      if (VDA->plr.spell_qty[48] > 0) {
        prfmsg(PRNSPL, 21, 50, VDA->plr.spell_qty[48], spell[48].name);
      }
      if (VDA->plr.spell_qty[49] > 0) {
        prfmsg(PRNSPL, 22, 50, VDA->plr.spell_qty[49], spell[49].name);
      }
      break;
  }
  /* the closing line, then wait in the PUSRET state */
  prfmsg(ERASTA);
  prfmsg(VDA->last_msg = PUSRET);
}

#ifdef GCWINNT
/*
Tells whether a weapon fires something.  A weapon's last value
(weapon.ammo_num, the sixth of its tail values) is the number of the
ammunition it shoots, or -1 for a weapon that shoots nothing.  Returns 1 when
it shoots.
*/
/* Report whether a weapon fires something. */
SHORT oltisproj(         
                     SHORT wpn)
#else
/*
Tells whether a weapon fires something.  A weapon's last value
(weapon.ammo_num, the sixth of its tail values) is the number of the
ammunition it shoots, or -1 for a weapon that shoots nothing.  Returns 1 when
it shoots.
*/
/* Report whether a weapon fires something. */
int EXPORT oltisproj(         /* does the weapon shoot?               */
                     int wpn) /*   number in the weapon table         */
#endif
{
#ifdef GCWINNT
  if (weapon[wpn].ammo_num != -1) return 1;
  return 0;
#else
  return (weapon[wpn].ammo_num != -1);
#endif
}

#ifdef GCWINNT
/*
A shot flies across the map and is drawn on every screen that can see it.
shooter and target are user numbers or, when negative, monsters (-(slot+1));
dir is the direction, 0 to 7 (0 up the screen, 1 right, 2 down, 3 left, 4 up
and right, 5 down and right, 6 down and left, 7 up and left); wpn is the
weapon in the weapon table or, when negative, a spell (-(number+1)) in the
spell table.  The ammunition table row of the weapon (weapon.ammo_num) or of
the spell (spell.ammo_num) gives the character that is drawn (ammo.symbol of
the ammunition row); a vertical or horizontal shot is drawn as the vertical or
horizontal bar whatever the row says, a diagonal one as a slash.  From the
shooter's square the shot steps once per round of the loop and each time every
player in the game who sees the square gets it drawn (oltprnchh) and then the
plain map put back (oltprnmpp) once the next step is taken.  It stops on the
target's square or after ten steps.  The first time a player on the map is hit
by a shot, the vda.first_sight flag of his volatile record is set and he is
told (message PROFIR); the flags are all cleared when the routine starts.
*/
#else
/*
A shot flies across the map and is drawn on every screen that can see it.
shooter and target are user numbers or, when negative, monsters (-(slot+1));
dir is the direction, 0 to 7 (0 up the screen, 1 right, 2 down, 3 left, 4 up
and right, 5 down and right, 6 down and left, 7 up and left); wpn is the
weapon in the weapon table or, when negative, a spell (-(number+1)) in the
spell table.  The ammunition table row of the weapon (weapon.ammo_num) or of
the spell (spell.ammo_num) gives the character that is drawn (ammo.symbol of
the ammunition row); a vertical or horizontal shot is drawn as the vertical or
horizontal bar whatever the row says, a diagonal one as a slash.  From the
shooter's square the shot steps once per round of the loop and each time every
player in the game who sees the square gets it drawn (oltprnchh) and then the
plain map put back (oltprnmpp) once the next step is taken.  It stops on the
target's square or after ten steps.  The first time a player on the map is hit
by a shot, the vda.first_sight flag of his volatile record is set and he is
told (message PROFIR); the flags are all cleared when the routine starts.
*/
#endif
/* Animate a projectile travelling from its attacker to its target. */
void EXPORT oltprowep(             /* fly a shot from one fighter to another */
#ifdef GCWINNT
                      SHORT shooter, /*   who shoots (user or -(monster+1))   */
                      SHORT target,  /*   who is shot at                      */
                      SHORT dir,     /*   direction, 0 to 7                   */
                      SHORT wpn)     /*   weapon, or -(spell+1)               */
#else
                      int shooter, /*   who shoots (user or -(monster+1))   */
                      int target,  /*   who is shot at                      */
                      int dir,     /*   direction, 0 to 7                   */
                      int wpn)     /*   weapon, or -(spell+1)               */
#endif
{
#ifdef GCWINNT
  SHORT done;  /* stays 0: the loop ends by return     */
  SHORT row;   /* the shooter's row                    */
  SHORT col;   /* the shooter's column                 */
  SHORT trow;  /* the target's row                     */
  SHORT tcol;  /* the target's column                  */
  SHORT r;     /* row of the shot                      */
  SHORT c2;    /* column of the shot                   */
  SHORT x;     /* screen column to draw at             */
  SHORT world; /* the world the shooter is in          */
#else
  int done;  /* stays 0: the loop ends by return     */
  int row;   /* the shooter's row                    */
  int col;   /* the shooter's column                 */
  int trow;  /* the target's row                     */
  int tcol;  /* the target's column                  */
  int r;     /* row of the shot                      */
  int c2;    /* column of the shot                   */
  int x;     /* screen column to draw at             */
  int i;
  int world; /* the world the shooter is in          */
#endif
  char ch;   /* the character the shot is drawn with */
#ifdef GCWINNT
  SHORT n;     /* steps taken so far                   */
  SHORT i;
  SHORT y; /* screen row to draw at                */
#else
  int n;     /* steps taken so far                   */
  int y; /* screen row to draw at                */
#endif

  n = 0;
  for (i = 0; i < nterms; i++) {
    if (oltingame(i)) {
      VDAOF(i)->first_sight = 0;
    }
  }
  /* where the shooter stands: row player.map_row, column player.map_col,
     world player.map_world */
  if (shooter >= 0) {
    row = VDAOF(shooter)->plr.map_row;
    col = VDAOF(shooter)->plr.map_col;
    world = VDAOF(shooter)->plr.map_world;
  } else {
    cur_monster = monster_record_by_slot(-(shooter + 1));
    row = cur_monster->map_row;
    col = cur_monster->map_col;
    world = cur_monster->map_world;
  }
  /* where the target stands */
  if (target >= 0) {
    trow = VDAOF(target)->plr.map_row;
    tcol = VDAOF(target)->plr.map_col;
  } else {
    cur_monster = monster_record_by_slot(-(target + 1));
    trow = cur_monster->map_row;
    tcol = cur_monster->map_col;
  }
  r = row;
  c2 = col;
  /* the character: the ammunition of a spell (spell.ammo_num) or of a
     weapon */
  if (wpn < 0) {
    ch = ammo[spell[-(wpn + 1)].ammo_num].symbol;
  } else {
    ch = ammo[weapon[wpn].ammo_num].symbol;
  }
  done = 0;
  while (done == 0) {
    n++;
    switch (dir) {
      case 0:
        r--;
        break;
      case 1:
        c2++;
        break;
      case 2:
        r++;
        break;
      case 3:
        c2--;
        break;
      case 4:
        r--;
        c2++;
        break;
      case 5:
        r++;
        c2++;
        break;
      case 6:
        r++;
        c2--;
        break;
      case 7:
        r--;
        c2--;
        break;
    }
    /* it has reached the target, or flown ten squares */
    if ((trow == r && tcol == c2) || n == 10) {
      return;
    }
    /* draw the shot for everyone who can see it */
    for (i = 0; i < nterms; i++) {
      if (oltingame(i) && oltinarea(i, r, c2, world)) {
        if (VDAOF(i)->music_on != 0 && VDAOF(i)->first_sight == 0) {
          VDAOF(i)->first_sight = 1;
          prfmsg(PROFIR);
          outprf(i);
          clrprf();
        }
        x = r - VDAOF(i)->plr.map_row + 11;
        y = c2 - VDAOF(i)->plr.map_col + 38;
        if (ch == 179 || ch == 196) {
          if (dir == 0 || dir == 2) {
            oltprnchh(i, r, c2, world, x, y, 179);
          } else if (dir == 1 || dir == 3) {
            oltprnchh(i, r, c2, world, x, y, 196);
          } else if (dir == 4 || dir == 6) {
            oltprnchh(i, r, c2, world, x, y, '/');
          } else {
            oltprnchh(i, r, c2, world, x, y, '\\');
          }
        } else {
          oltprnchh(i, r, c2, world, x, y, ch);
        }
      }
    }
    /* and put the map back under it */
    for (i = 0; i < nterms; i++) {
      if (oltingame(i) && oltinarea(i, r, c2, world)) {
        x = r - VDAOF(i)->plr.map_row + 11;
        y = c2 - VDAOF(i)->plr.map_col + 38;
        oltprnmpp(i, world, r, c2, x, y);
      }
    }
  }
}

#ifdef GCWINNT
/*
Counts what a fighter carries: the pack of a player (twenty slots from
player.inventory) or the loot of a monster (twenty slots from monster.carried
in its record, unum negative), the slots that are not empty.
*/
/* Counts what a fighter carries. */
SHORT oltnuminv(          
                     SHORT unum)
#else
/*
Counts what a fighter carries: the pack of a player (twenty slots from
player.inventory) or the loot of a monster (twenty slots from monster.carried
in its record, unum negative), the slots that are not empty.
*/
/* Counts what a fighter carries. */
int EXPORT oltnuminv(          /* number of things carried             */
                     int unum) /*   a user, or -(monster+1)            */
#endif
{
#ifdef GCWINNT
  SHORT i;
  SHORT n;
#else
  int i;
  int n;
#endif

  n = 0;
  if (unum >= 0) {
    for (i = 0; i < 20; i++) {
      if (VDAOF(unum)->plr.inventory[i] != 0) {
        n++;
      }
    }
#ifdef GCWINNT
    return (n);
#endif
  } else {
    cur_monster = monster_record_by_slot(-(unum + 1));
    for (i = 0; i < 20; i++) {
      if (cur_monster->carried[i] != 0) {
        n++;
      }
    }
  }
  return (n);
}

#ifdef GCWINNT
/*
Hands everything a fighter has to a player: each thing in the pack
(player.inventory) or the loot of the monster whose record is in cur_monster
(monster.carried) goes into the receiver's pack (oltinvadd), and then the
twenty counts at player.ammo_qty (ammunition and the like) are added to the
receiver's, from the other player or from the monster's twenty ints at
monster.ammo_qty.
*/
#else
/*
Hands everything a fighter has to a player: each thing in the pack
(player.inventory) or the loot of the monster whose record is in cur_monster
(monster.carried) goes into the receiver's pack (oltinvadd), and then the
twenty counts at player.ammo_qty (ammunition and the like) are added to the
receiver's, from the other player or from the monster's twenty ints at
monster.ammo_qty.
*/
#endif
/* Hands everything a fighter has to a player. */
void EXPORT oltgivinv(          /* give a fighter's goods to a player   */
#ifdef GCWINNT
                      SHORT to,   /*   who receives                       */
                      SHORT from) /*   a user, or -(monster+1)            */
#else
                      int to,   /*   who receives                       */
                      int from) /*   a user, or -(monster+1)            */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  /* the things carried */
  for (i = 0; i < 20; i++) {
    if (from >= 0) {
      if (VDAOF(from)->plr.inventory[i] != 0) {
        oltinvadd(to, VDAOF(from)->plr.inventory[i]);
      }
    } else if (cur_monster->carried[i] != 0) {
      oltinvadd(to, cur_monster->carried[i]);
    }
  }
  /* the counts */
  for (i = 0; i < 20; i++) {
    if (from >= 0) {
      VDAOF(to)->plr.ammo_qty[i] += VDAOF(from)->plr.ammo_qty[i];
    } else {
      VDAOF(to)->plr.ammo_qty[i] += cur_monster->ammo_qty[i];
    }
  }
}

#ifdef GCWINNT
/*
Tells whether there is a port (a gate to another place) on the square.  The
maps of the 21 worlds are kept in three files of seven; the right one
answers.  Returns 0 for a world number outside 0 to 20.
*/
/* Report whether there is a port (a gate to another place) on the square. */
SHORT EXPORT oltisport(           /* is there a port here?                */
                     SHORT row,   /*   map row                            */
                     SHORT col,   /*   map column                         */
                     SHORT world) /*   world number, 0 to 20              */
#else
/*
Tells whether there is a port (a gate to another place) on the square.  The
maps of the 21 worlds are kept in three files of seven; the right one
answers.  Returns 0 for a world number outside 0 to 20.
*/
/* Report whether there is a port (a gate to another place) on the square. */
int EXPORT oltisport(           /* is there a port here?                */
                     int row,   /*   map row                            */
                     int col,   /*   map column                         */
                     int world) /*   world number, 0 to 20              */
#endif
{
  if (world >= 0 && world <= 6) {
    return (port_at_world_0_6(row, col, world));
  }
  if (world >= 7 && world <= 13) {
    return (port_at_world_7_13(row, col, world));
  }
  if (world >= 14 && world <= 20) {
    return (port_at_world_14_20(row, col, world));
  }
  return (0);
}

#ifdef GCWINNT
/*
The player has typed the command to buy: find out what shop he stands in
from the map character under him and start the purchase.  The character
gives the shop in the volatile record (vda.shop): '=' 1 the weapons shop,
'|' 2 the armour shop, '!' 3 the pub, 254 4 the magic shop, '+' 5 the bail
bonds desk, ''' 6 the food store, 127 8 (the hit-point seller), '@' 9
the general store, '*' 10 the king's court; any other square is no shop and
he is told so.  The bail bonds desk and number 8 go straight to the
purchase (oltpuritm); the others get their price list and the shop's name.
*/
#else
/*
The player has typed the command to buy: find out what shop he stands in
from the map character under him and start the purchase.  The character
gives the shop in the volatile record (vda.shop): '=' 1 the weapons shop,
'|' 2 the armour shop, '!' 3 the pub, 254 4 the magic shop, '+' 5 the bail
bonds desk, ''' 6 the food store, 127 8 (the hit-point seller), '@' 9
the general store, '*' 10 the king's court; any other square is no shop and
he is told so.  The bail bonds desk and number 8 go straight to the
purchase (oltpuritm); the others get their price list and the shop's name.
*/
#endif
/* The player has typed the command to buy. */
void EXPORT oltpurgod(void) /* buy: which shop is this?             */
{
  char c; /* the map character under the player  */

  c = map_char_wrapped(VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world);
  /* the shop number from the character; 0 when there is no shop */
  VDA->shop = 0;
  if (c == '=') {
    VDA->shop = 1;
  }
  /* the armour shop, the pub, the magic shop */
  if (c == '|') {
    VDA->shop = 2;
  }
  if (c == '!') {
    VDA->shop = 3;
  }
  if (c == 254) {
    VDA->shop = 4;
  }
  if (c == '+') {
    VDA->shop = 5;
  }
  if (c == '\'') {
    VDA->shop = 6;
  }
  /* number 8, the general store, the king's court */
  if (c == 127) {
    VDA->shop = 8;
  }
  if (c == '@') {
    VDA->shop = 9;
  }
  if (c == '*') {
    VDA->shop = 10;
  }
  /* no shop here */
  if (VDA->shop == 0) {
    oltprnmsg(usrnum,
              "\x1b[31mYou are not in any shops.  "
              "You can not purchase anything here.");
  } else {
    /* a shop: save the character, then the list or the offer */
    oltsavcha();
    if (VDA->shop != 5 && VDA->shop != 8) {
      VDA->panel_up = 1;
      prfmsg(PURCHA);
      oltpurlst(VDA->shop);
      oltpurmsg();
    } else {
      oltpuritm(VDA->shop, 0);
    }
  }
}

#ifdef GCWINNT
/*
The player leaves a shop and comes back to the game: the line under the
map (row 24, from column 18) is cleared, the buffer is shown again and
the state becomes 123 (GAME).
*/
#else
/*
The player leaves a shop and comes back to the game: the line under the
map (row 24, from column 18) is cleared, the buffer is shown again and
the state becomes 123 (GAME).
*/
#endif
/* The player leaves a shop and comes back to the game. */
void EXPORT oltreenter(void) /* back into the game from a shop       */
{
  oltclrlin(usrnum, 18, 24);
  oltprnbuf(usrnum);
  prfmsg(usrptr->substt = GAME);
}

#ifdef GCWINNT
/*
Shows the shop's name and waits for the player's choice: the name of the
shop the player is in (volatile record vda.shop) is built, message
PURGOD (131) is shown with it and kept as the last message (vda.last_msg), the
input mode is set to one character with no echo (btuech off) and a line of
at most five characters (btumil).
*/
#else
/*
Shows the shop's name and waits for the player's choice: the name of the
shop the player is in (volatile record vda.shop) is built, message
PURGOD (131) is shown with it and kept as the last message (vda.last_msg), the
input mode is set to one character with no echo (key_input_on) and a line of
at most five characters (btumil).
*/
#endif
/* Show the shop's name and waits for the player's choice. */
void EXPORT oltpurmsg(void) /* show the shop's name                 */
{
  char name[30]; /* the shop's name                      */

  setmem(name, 30, 0);
  if (VDA->shop == 1) {
    strcpy(name, "The Weapons Shop");
  }
  if (VDA->shop == 2) {
    strcpy(name, "The Armor Shop");
  }
  if (VDA->shop == 3) {
    strcpy(name, "The Pub");
  }
  if (VDA->shop == 4) {
    strcpy(name, "The Magic Shop");
  }
  if (VDA->shop == 5) {
    strcpy(name, "The Bail Bonds Desk");
  }
  if (VDA->shop == 6) {
    strcpy(name, "The Food Store");
  }
  if (VDA->shop == 9) {
    strcpy(name, "The General Store");
  }
  if (VDA->shop == 10) {
    strcpy(name, "The Kings Court");
  }
  prfmsg(VDA->last_msg = PURGOD, name);
  VDA->screen_up = 0;
#ifdef GCWINNT
  line_input_on();
#else
  text_input_on();
#endif
  btumil(usrnum, 5);
}

#ifdef GCWINNT
/*
Shows the shop's price list on the screen.  list says which shop it is:
    1  the weapon shop: the weapons, then the ammunition
    2  the armourer: the armour, then the materials (shields)
    3  the tavern's drinks              4  the spell shop's ingredients
    6  the food stall                   9  the shop for special items
    10 the hit-point seller
The goods on sale are the table rows whose flag is 1 (weapons weapon.for_sale,
ammunition ammo.for_sale, armour armor.for_sale, materials material.for_sale,
items item.for_sale); the drinks, ingredients, food and hit points are all on
sale.  Each goes on the screen as one numbered line (the column and row come
from oltgetlsx and oltgetlsy), sent at once.  The price is the table's price
(weapons weapon.price, ammunition ammo.price, armour armor.price, materials
material.price, drinks, ingredients, food and hit points drink.price, items
item.price) plus a mark-up that depends on the buyer's charisma
(player.charisma): 55 - (charisma - 10) * 56 / 100 per cent, kept in the
volatile record (vda.choice) for the purchase.
*/
/* Show the shop's price list on the screen. list says which shop it is. */
void oltpurlst(          
                      SHORT list)
#else
/*
Shows the shop's price list on the screen.  list says which shop it is:
    1  the weapon shop: the weapons, then the ammunition
    2  the armourer: the armour, then the materials (shields)
    3  the tavern's drinks              4  the spell shop's ingredients
    6  the food stall                   9  the shop for special items
    10 the hit-point seller
The goods on sale are the table rows whose flag is 1 (weapons weapon.for_sale,
ammunition ammo.for_sale, armour armor.for_sale, materials material.for_sale,
items item.for_sale); the drinks, ingredients, food and hit points are all on
sale.  Each goes on the screen as one numbered line (the column and row come
from oltgetlsx and oltgetlsy), sent at once.  The price is the table's price
(weapons weapon.price, ammunition ammo.price, armour armor.price, materials
material.price, drinks, ingredients, food and hit points drink.price, items
item.price) plus a mark-up that depends on the buyer's charisma
(player.charisma): 55 - (charisma - 10) * 56 / 100 per cent, kept in the
volatile record (vda.choice) for the purchase.
*/
/* Show the shop's price list on the screen. list says which shop it is. */
void EXPORT oltpurlst(          /* show a shop's price list             */
                      int list) /*   which shop (see above)             */
#endif
{
#ifdef GCWINNT
  long markup;  /* the mark-up per cent */
  long cost;    /* a row's price with the mark-up */
  SHORT x;       
  SHORT y;       
  SHORT n;
  SHORT i;
#else
  long markup; /* the mark-up per cent                 */
  long cost;   /* a row's price with the mark-up       */
  int i;
  int n;
  int x;       /* column of the line                   */
  int y;       /* row of the line                      */
#endif

#ifdef GCWINNT
  
#else
  /* the line counter starts at 1; the mark-up goes into the record */
#endif
  n = 1;
#ifdef GCWINNT
  markup = 55 - (VDA->plr.charisma * 56 - 560) / 100;
  VDA->choice = (SHORT)markup;
#else
  markup = 55 - ((VDA->plr.charisma - 10) * 56) / 100;
  VDA->choice = (int)markup;
#endif
  switch (list) {
#ifdef GCWINNT
    case 1: 
#else
    case 1: /* weapons for sale, then ammunition */
#endif
      for (i = 0; i < 31; i++) {
        if (weapon[i].for_sale == 1) {
          x = oltgetlsx(n);
          y = oltgetlsy(n);
          cost = weapon[i].price + markup * weapon[i].price / 100;
#ifdef GCWINNT
          prfmsg(PURLST, x, y, "WEPN:", weapon[i].name, (SHORT)cost);
#else
          prfmsg(PURLST, x, y, "WEPN:", weapon[i].name, (int)cost);
#endif
          outprf(usrnum);
          clrprf();
          n++;
        }
      }
      for (i = 0; i < 9; i++) {
        if (ammo[i].for_sale == 1) {
          x = oltgetlsx(n);
          y = oltgetlsy(n);
          cost = ammo[i].price + markup * ammo[i].price / 100;
#ifdef GCWINNT
          prfmsg(PURLST, x, y, "PROJ:", ammo[i].name, (SHORT)cost);
#else
          prfmsg(PURLST, x, y, "PROJ:", ammo[i].name, (int)cost);
#endif
          outprf(usrnum);
          clrprf();
          n++;
        }
      }
      break;
#ifdef GCWINNT
    case 2: 
#else
    case 2: /* armour for sale, then shields (the materials) */
#endif
      for (i = 0; i < 6; i++) {
        if (armor[i].for_sale == 1) {
          x = oltgetlsx(n);
          y = oltgetlsy(n);
          cost = armor[i].price + markup * armor[i].price / 100;
#ifdef GCWINNT
          prfmsg(PURLST, x, y, "ARMR:", armor[i].name, (SHORT)cost);
#else
          prfmsg(PURLST, x, y, "ARMR:", armor[i].name, (int)cost);
#endif
          outprf(usrnum);
          clrprf();
          n++;
        }
      }
      for (i = 0; i < 8; i++) {
        if (material[i].for_sale == 1) {
          x = oltgetlsx(n);
          y = oltgetlsy(n);
          cost = material[i].price + markup * material[i].price / 100;
          prfmsg(PURLST, x, y, "SHLD:", material[i].name, cost);
          outprf(usrnum);
          clrprf();
          n++;
        }
      }
      break;
#ifdef GCWINNT
    case 3: 
#else
    case 3: /* the tavern's five drinks */
#endif
      for (i = 0; i < 5; i++) {
        x = oltgetlsx(n);
        y = oltgetlsy(n);
        cost = drink[i].price + markup * drink[i].price / 100;
#ifdef GCWINNT
        prfmsg(PURLST, x, y, "DRNK:", drink[i].name, (SHORT)cost);
#else
        prfmsg(PURLST, x, y, "DRNK:", drink[i].name, (int)cost);
#endif
        outprf(usrnum);
        clrprf();
        n++;
      }
      break;
#ifdef GCWINNT
    case 4: 
#else
    case 4: /* the eight spell ingredients */
#endif
      for (i = 0; i < 8; i++) {
        x = oltgetlsx(n);
        y = oltgetlsy(n);
        cost = ingredient[i].price + markup * ingredient[i].price / 100;
#ifdef GCWINNT
        prfmsg(PURLST, x, y, "RGNT:", ingredient[i].name, (SHORT)cost);
#else
        prfmsg(PURLST, x, y, "RGNT:", ingredient[i].name, (int)cost);
#endif
        outprf(usrnum);
        clrprf();
        n++;
      }
      break;
#ifdef GCWINNT
    case 6: 
#else
    case 6: /* the six food offers (drinks 5 to 10) */
#endif
      for (i = 0; i < 6; i++) {
        x = oltgetlsx(n);
        y = oltgetlsy(n);
#ifdef GCWINNT
        cost = drink[i + 5].price + markup * drink[i + 5].price / 100;
        prfmsg(PURLST, x, y, "FOOD:", drink[i + 5].name, (SHORT)cost);
#else
        cost = food[i].price + markup * food[i].price / 100;
        prfmsg(PURLST, x, y, "FOOD:", food[i].name, (int)cost);
#endif
        outprf(usrnum);
        clrprf();
        n++;
      }
      break;
#ifdef GCWINNT
    case 9: 
#else
    case 9: /* the special items for sale */
#endif
      for (i = 0; i < 18; i++) {
        if (item[i].for_sale == 1) {
          x = oltgetlsx(n);
          y = oltgetlsy(n);
          cost = item[i].price + markup * item[i].price / 100;
#ifdef GCWINNT
          prfmsg(PURLST, x, y, "ITEM:", item[i].name, (SHORT)cost);
#else
          prfmsg(PURLST, x, y, "ITEM:", item[i].name, (int)cost);
#endif
          outprf(usrnum);
          clrprf();
          n++;
        }
      }
      break;
#ifdef GCWINNT
    case 10: 
#else
    case 10: /* the seven hit-point offers (drinks 11 to 17) */
#endif
      for (i = 0; i < 7; i++) {
        x = oltgetlsx(n);
        y = oltgetlsy(n);
#ifdef GCWINNT
        cost = drink[i + 11].price + markup * drink[i + 11].price / 100;
        prfmsg(PURLST, x, y, "HITS:", drink[i + 11].name, (SHORT)cost);
#else
        cost = healing[i].price + markup * healing[i].price / 100;
        prfmsg(PURLST, x, y, "HITS:", healing[i].name, (int)cost);
#endif
        outprf(usrnum);
        clrprf();
        n++;
      }
  }
}

#ifdef GCWINNT
/*
Works out which row of a shop's price list the buyer chose, and sets up the
offer for the purchase (oltadditm).  list is the shop (as for oltpurlst) and n
the line number the buyer typed, counting from 1 over the rows on sale in the
order oltpurlst shows them.  The volatile record gets the sort of thing
(vda.item_kind, the number oltadditm goes by: 1 weapon, 2 shield, 3 armour, 4
ammunition, 5 ingredient, 6 drink, 7 food, 8 and 9 the two keys, 10 item, 11
hit points), the row in its table (vda.item_num) and the quantity 1
(vda.quantity); vda.stay_open is 1 for the two key offers, which leave the
shop open.  A choice that is not on the list gets the BEEP message and the
shop's menu again.  Ammunition and ingredients ask how many (state HOWMNY);
everything else goes straight to the purchase.
*/
#else
/*
Works out which row of a shop's price list the buyer chose, and sets up the
offer for the purchase (oltadditm).  list is the shop (as for oltpurlst) and n
the line number the buyer typed, counting from 1 over the rows on sale in the
order oltpurlst shows them.  The volatile record gets the sort of thing
(vda.item_kind, the number oltadditm goes by: 1 weapon, 2 shield, 3 armour, 4
ammunition, 5 ingredient, 6 drink, 7 food, 8 and 9 the two keys, 10 item, 11
hit points), the row in its table (vda.item_num) and the quantity 1
(vda.quantity); vda.stay_open is 1 for the two key offers, which leave the
shop open.  A choice that is not on the list gets the BEEP message and the
shop's menu again.  Ammunition and ingredients ask how many (state HOWMNY);
everything else goes straight to the purchase.
*/
#endif
/* Prepare details of the selected shop item before confirmation. */
void EXPORT oltpuritm(          /* set up the chosen offer              */
#ifdef GCWINNT
                      SHORT list, /*   which shop                         */
                      SHORT n)    /*   the line number chosen             */
#else
                      int list, /*   which shop                         */
                      int n)    /*   the line number chosen             */
#endif
{
#ifdef GCWINNT
  SHORT i;
  SHORT sort = 0;   /* the sort of thing chosen             */
  SHORT found = -1; /* its row, -1 = none                   */
  SHORT k = 1;      /* line counter                         */
  SHORT many = 0;   /* 1 = ask how many                     */
#else
  int k;     /* line counter                         */
  int sort;  /* the sort of thing chosen             */
  int found; /* its row, -1 = none                   */
  int many;  /* 1 = ask how many                     */
  int i;

  sort = 0;
  found = -1;
  k = 1;
  many = 0;
#endif

  /* the shop stays closed after the purchase unless a case says so */
  VDA->stay_open = 0;
  switch (list) {
    case 1:
      for (i = 0; i < 31; i++) {
        if (weapon[i].for_sale == 1) {
          if (k == n) {
            sort = 1;
            found = i;
            break;
          }
          k++;
        }
      }
      /* not a weapon: the n-th ammunition for sale, asks how many */
      if (sort == 0) {
        for (i = 0; i < 9; i++) {
          if (ammo[i].for_sale == 1) {
            if (k == n) {
              many = 1;
              sort = 4;
              found = i;
              break;
            }
            k++;
          }
        }
      }
      break;
    case 2:
      for (i = 0; i < 6; i++) {
        if (armor[i].for_sale == 1) {
          if (k == n) {
            sort = 3;
            found = i;
            break;
          }
          k++;
        }
      }
      /* not armour: the n-th shield, by material */
      if (sort == 0) {
        for (i = 0; i < 8; i++) {
          if (material[i].for_sale == 1) {
            if (k == n) {
              sort = 2;
              found = i;
              break;
            }
            k++;
          }
        }
      }
      break;
    case 3: /* a drink, lines 1 to 5 */
      if (n >= 1 && n <= 5) {
        sort = 6;
        found = n - 1;
      }
      break;
    case 4: /* an ingredient, lines 1 to 8, how many */
      if (n >= 1 && n <= 8) {
        many = 1;
        sort = 5;
        found = n - 1;
      }
      break;
    case 5: /* the Jail Key, shop stays open */
      sort = 8;
      found = 0;
      VDA->stay_open = 1;
      break;
    case 6: /* food, lines 1 to 6 */
      if (n >= 1 && n <= 6) {
        sort = 7;
        found = n - 1;
      }
      break;
    case 8: /* the Boat gate key, shop stays open */
      sort = 9;
      found = 0;
      VDA->stay_open = 1;
      break;
    case 9:
      for (i = 0; i < 18; i++) {
        if (item[i].for_sale == 1) {
          if (k == n) {
            sort = 10;
            found = i;
            break;
          }
          k++;
        }
      }
      break;
    case 10: /* hit points, lines 1 to 7 */
      if (n >= 1 && n <= 7) {
        sort = 11;
        found = n - 1;
      }
      break;
  }
  /* nothing chosen: say so, back to the menu; else hand over the offer */
  if (found == -1) {
    prfmsg(BEEP);
    oltpurmsg();
  } else {
    VDA->item_kind = sort;
    VDA->item_num = found;
    VDA->quantity = 1;
    if (many == 1) {
      prfmsg(VDA->last_msg = HOWMNY);
    } else {
      oltprnbwt();
    }
  }
}

#ifdef GCWINNT
/*
A purchase goes through: the shop has set up the offer in the volatile record
(vda.item_num the number of the thing, vda.item_kind what sort of thing it is,
vda.price the price, vda.item_level the level it takes, vda.item_class the
class it takes or -1 for any, vda.quantity a quantity, vda.stay_open whether
the shop stays open, vda.need_dex, vda.need_str, vda.need_con the least
dexterity, strength and constitution it takes).  The buyer must have the gold
(player.gold, a long) and be strong enough (player.level the level,
player.constitution, player.strength, player.dexterity the abilities) and of
the class; each shortfall is told to him and the state (vda.last_msg) goes
back to 135.  Then, by sort:
    1  an item to carry, number plus 2000 (needs room in the pack)
    2  a shield: player.shield_num is set (the material table)
    3  armour: player.armor_num is set (the armour table)
    4  ammunition, number plus 4000 in the pack (a new slot if it is not
       there yet), the quantity added to the count at player.ammo_qty
    5  the quantity added to the count at player.ingredients 6  a drink, its
    food added to the food (player.food); the line below the map
       is cleared and the bar's hint for his world is shown
    7  a unit offer, its food added to the food 8  the Jail Key (item 1);  9
    the Boat gate key (item 2) 10 an item to carry, number as it is 11 a
    hit-point offer: the hit points (player.hit_points) and their maximum
    (player.max_hit_points)
       both rise
The price comes off the gold and the new gold is shown.  If the shop stays
open (vda.stay_open not 0) the state becomes 145 (BOUGHT), otherwise the
player is sent back to the game.
*/
/* A purchase goes through. */
void oltadditm(void)
#else
/*
A purchase goes through: the shop has set up the offer in the volatile record
(vda.item_num the number of the thing, vda.item_kind what sort of thing it is,
vda.price the price, vda.item_level the level it takes, vda.item_class the
class it takes or -1 for any, vda.quantity a quantity, vda.stay_open whether
the shop stays open, vda.need_dex, vda.need_str, vda.need_con the least
dexterity, strength and constitution it takes).  The buyer must have the gold
(player.gold, a long) and be strong enough (player.level the level,
player.constitution, player.strength, player.dexterity the abilities) and of
the class; each shortfall is told to him and the state (vda.last_msg) goes
back to 135.  Then, by sort:
    1  an item to carry, number plus 2000 (needs room in the pack)
    2  a shield: player.shield_num is set (the material table)
    3  armour: player.armor_num is set (the armour table)
    4  ammunition, number plus 4000 in the pack (a new slot if it is not
       there yet), the quantity added to the count at player.ammo_qty
    5  the quantity added to the count at player.ingredients 6  a drink, its
    food added to the food (player.food); the line below the map
       is cleared and the bar's hint for his world is shown
    7  a unit offer, its food added to the food 8  the Jail Key (item 1);  9
    the Boat gate key (item 2) 10 an item to carry, number as it is 11 a
    hit-point offer: the hit points (player.hit_points) and their maximum
    (player.max_hit_points)
       both rise
The price comes off the gold and the new gold is shown.  If the shop stays
open (vda.stay_open not 0) the state becomes 145 (BOUGHT), otherwise the
player is sent back to the game.
*/
/* A purchase goes through. */
void EXPORT oltadditm(void) /* complete a purchase                  */
#endif
{
#ifdef GCWINNT
  SHORT i;
  SHORT k;
  /* Unexecuted references preserve BC5 register priority without reading i. */
  /* (sic) Keep the compiler\'s local/register allocation. */
  if (0) (void)i;
#else
  int i;
  int k;
#endif

#ifdef GCWINNT
  
#else
  /* not enough gold, level, constitution, strength, dexterity or class */
#endif
  if ((long)VDA->price > VDA->plr.gold) {
    prfmsg(NOGOLD);
#ifdef GCWINNT
    VDA->last_msg = LSTDON;
#else
    VDA->last_msg = 135;
#endif
    return;
  }
  if (VDA->item_level > VDA->plr.level) {
    prfmsg(NOLEV, VDA->item_level);
#ifdef GCWINNT
    VDA->last_msg = LSTDON;
#else
    VDA->last_msg = 135;
#endif
    return;
  }
  if (VDA->need_con > VDA->plr.constitution) {
    prfmsg(NOCON, VDA->need_con);
#ifdef GCWINNT
    VDA->last_msg = LSTDON;
#else
    VDA->last_msg = 135;
#endif
    return;
  }
  if (VDA->need_str > VDA->plr.strength) {
    prfmsg(NOSTR, VDA->need_str);
#ifdef GCWINNT
    VDA->last_msg = LSTDON;
#else
    VDA->last_msg = 135;
#endif
    return;
  }
  if (VDA->need_dex > VDA->plr.dexterity) {
    prfmsg(NODEX, VDA->need_dex);
#ifdef GCWINNT
    VDA->last_msg = LSTDON;
#else
    VDA->last_msg = 135;
#endif
    return;
  }
  if (VDA->item_class != -1 && VDA->item_class != VDA->plr.class_num) {
    prfmsg(NOCLASS, pclass[VDA->item_class].name);
#ifdef GCWINNT
    VDA->last_msg = LSTDON;
#else
    VDA->last_msg = 135;
#endif
    return;
  }
#ifdef GCWINNT
  
#else
  /* sort 1: an item to carry, needs room in the pack */
#endif
  if (VDA->item_kind == 1) {
    if (oltinvrom(usrnum) == 0) {
      prfmsg(NOROM);
#ifdef GCWINNT
      VDA->last_msg = LSTDON;
#else
      VDA->last_msg = 135;
#endif
      return;
    }
    oltinvadd(usrnum, VDA->item_num + 2000);
  }
#ifdef GCWINNT
  
#else
  /* sorts 2 and 3: the shield and the armour in use change */
#endif
  if (VDA->item_kind == 2) {
    VDA->plr.shield_num = VDA->item_num;
    prfmsg(UPDSLD, material[VDA->plr.shield_num].name);
  }
  if (VDA->item_kind == 3) {
    VDA->plr.armor_num = VDA->item_num;
    prfmsg(UPDARM, armor[VDA->plr.armor_num].name);
  }
#ifdef GCWINNT
  
#else
  /* sort 4: ammunition, find its slot in the pack or take a new one */
#endif
  if (VDA->item_kind == 4) {
    k = -1;
    for (i = 0; i < 20; i++) {
      if (VDA->plr.inventory[i] == VDA->item_num + 4000) {
        k = i;
        break;
      }
    }
    if (k == -1) {
      if (oltinvrom(usrnum) == 0) {
        prfmsg(NOROM);
#ifdef GCWINNT
        VDA->last_msg = LSTDON;
#else
        VDA->last_msg = 135;
#endif
        return;
      }
#ifdef GCWINNT
      
#else
      /* a new slot for it */
#endif
      oltinvadd(usrnum, VDA->item_num + 4000);
    }
#ifdef GCWINNT
    
#else
    /* the count of this ammunition grows */
#endif
    VDA->plr.ammo_qty[VDA->item_num] += VDA->quantity;
  }
#ifdef GCWINNT
  
#else
  /* sort 5: a quantity added to one of the eight counts at
     player.ingredients */
#endif
  if (VDA->item_kind == 5) {
    VDA->plr.ingredients[VDA->item_num] += VDA->quantity;
  }
#ifdef GCWINNT
  
#else
  /* sort 6: a drink; the food rises, the bar's hint for the world shows */
#endif
  if (VDA->item_kind == 6) {
    VDA->plr.food += drink[VDA->item_num].amount;
    oltclrlin(usrnum, 18, 24);
    for (i = 0; i < 3; i++) {
      if (bar_world[i] == VDA->plr.map_world) {
        prfmsg(BARHINT);
        prfmsg(BAR01 + i * 5 + VDA->item_num);
        break;
      }
    }
    prfmsg(UPDFOD, l2as(VDA->plr.food));
  }
#ifdef GCWINNT
  
#else
  /* sort 7: a unit offer, only the food rises */
#endif
  if (VDA->item_kind == 7) {
#ifdef GCWINNT
    VDA->plr.food += drink[VDA->item_num + 5].amount;
#else
    VDA->plr.food += food[VDA->item_num].amount;
#endif
    prfmsg(UPDFOD, l2as(VDA->plr.food));
  }
#ifdef GCWINNT
  
#else
  /* sorts 8 and 9: the two keys, items 1 and 2 */
#endif
  if (VDA->item_kind == 8) {
    if (oltinvrom(usrnum) == 0) {
      oltprnmsg(usrnum, "You have no room for the Jail Key!");
      prfmsg(GAME);
      VDA->last_msg = 0;
      return;
    }
    oltinvadd(usrnum, 1);
    oltprnmsg(usrnum, "You now have a Jail key, just walk through the door!");
  }
  if (VDA->item_kind == 9) {
    if (oltinvrom(usrnum) == 0) {
      oltprnmsg(usrnum, "You have no room for the Boat gate key!");
      prfmsg(GAME);
      VDA->last_msg = 0;
      return;
    }
    oltinvadd(usrnum, 2);
    oltprnmsg(usrnum,
              "You now have a Boat gate key, "
              "just walk through the boat gate!");
  }
#ifdef GCWINNT
  
#else
  /* sort 10: another item to carry, its number as it stands */
#endif
  if (VDA->item_kind == 10) {
    if (oltinvrom(usrnum) == 0) {
      prfmsg(NOROM);
#ifdef GCWINNT
      VDA->last_msg = LSTDON;
#else
      VDA->last_msg = 135;
#endif
      return;
    }
    oltinvadd(usrnum, VDA->item_num);
  }
#ifdef GCWINNT
  
#else
  /* sort 11: hit points, current and maximum both rise */
#endif
  if (VDA->item_kind == 11) {
#ifdef GCWINNT
    VDA->plr.hit_points += drink[VDA->item_num + 11].amount;
    VDA->plr.max_hit_points += drink[VDA->item_num + 11].amount;
#else
    VDA->plr.hit_points += healing[VDA->item_num].amount;
    VDA->plr.max_hit_points += healing[VDA->item_num].amount;
#endif
    prfmsg(UPDHIT, l2as(VDA->plr.hit_points));
  }
#ifdef GCWINNT
  
#else
  /* pay, show the new gold, then go on shopping or back to the game */
#endif
  VDA->plr.gold -= VDA->price;
  prfmsg(UPDGOL, l2as(VDA->plr.gold));
  if (VDA->stay_open == 0) {
    prfmsg(VDA->last_msg = BOUGHT);
  } else {
    prfmsg(GAME);
    VDA->last_msg = 0;
  }
}

#ifdef GCWINNT
/*
The screen column of a spell-list entry: entries 0 to 7 stand in the first
column (17 and up), the others in the second (10 and up).
*/
SHORT EXPORT oltgetlsx(       /* column of list entry n               */
                     SHORT n) /*   the entry                          */
#else
/*
The screen column of a spell-list entry: entries 0 to 7 stand in the first
column (17 and up), the others in the second (10 and up).
*/
int EXPORT oltgetlsx(       /* column of list entry n               */
                     int n) /*   the entry                          */
#endif
{
  if (n < 8) {
    return (n + 17);
  } else {
    return (n + 10);
  }
}

#ifdef GCWINNT
/*
The screen row of a list entry: 4 for entries 0 to 7, 49 for the others.
*/
SHORT EXPORT oltgetlsy(       /* row of list entry n                  */
                     SHORT n) /*   the entry                          */
#else
/*
The screen row of a list entry: 4 for entries 0 to 7, 49 for the others.
*/
int EXPORT oltgetlsy(       /* row of list entry n                  */
                     int n) /*   the entry                          */
#endif
{
  if (n < 8) {
    return (4);
  }
  return (49);
}

#ifdef GCWINNT
/*
Sets up the purchase of one item in a shop.  The player has picked a row of a
shop's price list: the shop is in vda.item_kind of the volatile record and the
row (the item's number in its table) in vda.item_num, the amount wanted in
vda.quantity.  The routine writes the name of the goods, with the amount, into
the 30-byte text at vda.item_text ("3-WEPN: Dagger"), and copies the item's
figures into the record: the price into vda.price and five more values into
vda.item_level, vda.item_class, vda.need_dex, vda.need_str and vda.need_con
(what the player needs to buy it, or -1 and 0 where the goods have no such
figures).  Then the price is raised by the mark-up per cent that the price
list left in vda.choice, multiplied by the amount, and the player is asked to
confirm (message LSTITM) with the input mode set to one character and no echo.
The shops are: 1 weapons (WEPN), 2 shields (SHLD), 3 armour (ARMR), 4
ammunition (PROJ), 5 spell ingredients (RGNT), 6 drinks (DRNK), 7 food (FOOD),
8 the jail key (BOND), 9 the boat gate key (BOAT), 10 special items (ITEM) and
11 hit points (HITS).
*/
#else
/*
Sets up the purchase of one item in a shop.  The player has picked a row of a
shop's price list: the shop is in vda.item_kind of the volatile record and the
row (the item's number in its table) in vda.item_num, the amount wanted in
vda.quantity.  The routine writes the name of the goods, with the amount, into
the 30-byte text at vda.item_text ("3-WEPN: Dagger"), and copies the item's
figures into the record: the price into vda.price and five more values into
vda.item_level, vda.item_class, vda.need_dex, vda.need_str and vda.need_con
(what the player needs to buy it, or -1 and 0 where the goods have no such
figures).  Then the price is raised by the mark-up per cent that the price
list left in vda.choice, multiplied by the amount, and the player is asked to
confirm (message LSTITM) with the input mode set to one character and no echo.
The shops are: 1 weapons (WEPN), 2 shields (SHLD), 3 armour (ARMR), 4
ammunition (PROJ), 5 spell ingredients (RGNT), 6 drinks (DRNK), 7 food (FOOD),
8 the jail key (BOND), 9 the boat gate key (BOAT), 10 special items (ITEM) and
11 hit points (HITS).
*/
#endif
/* Sets up the purchase of one item in a shop. */
void EXPORT oltprnbwt(void) /* ask the player to confirm a purchase */
{
#ifdef GCWINNT
  SHORT markup; /* the mark-up per cent        */
#else
  int markup; /* the mark-up per cent        */
#endif
  long price; /* the price with the mark-up           */

  markup = VDA->choice;
  VDA->price = 0;
  setmem(VDA->item_text, 30, 0);

  /* 1: a weapon */
  if (VDA->item_kind == 1) {
    sprintf(VDA->item_text, "%d-WEPN: %s", VDA->quantity,
            weapon[VDA->item_num].name);
    VDA->price = weapon[VDA->item_num].price;
    VDA->item_class = weapon[VDA->item_num].class_num;
    VDA->item_level = weapon[VDA->item_num].level;
    VDA->need_dex = weapon[VDA->item_num].need_dex;
    VDA->need_str = weapon[VDA->item_num].need_str;
    VDA->need_con = weapon[VDA->item_num].need_con;
  }

  /* 2: a shield (the materials table) */
  if (VDA->item_kind == 2) {
    sprintf(VDA->item_text, "%d-SHLD: %s", VDA->quantity,
            material[VDA->item_num].name);
    VDA->price = material[VDA->item_num].price;
    VDA->item_class = material[VDA->item_num].class_num;
    VDA->item_level = material[VDA->item_num].level;
    VDA->need_dex = material[VDA->item_num].need_dex;
    VDA->need_str = material[VDA->item_num].need_str;
    VDA->need_con = material[VDA->item_num].need_con;
  }

  /* 3: armour */
  if (VDA->item_kind == 3) {
    sprintf(VDA->item_text, "%d-ARMR: %s", VDA->quantity,
            armor[VDA->item_num].name);
    VDA->price = armor[VDA->item_num].price;
    VDA->item_class = armor[VDA->item_num].class_num;
    VDA->item_level = armor[VDA->item_num].level;
    VDA->need_dex = armor[VDA->item_num].need_dex;
    VDA->need_str = armor[VDA->item_num].need_str;
    VDA->need_con = armor[VDA->item_num].need_con;
  }

  /* 4: ammunition (no requirements) */
  if (VDA->item_kind == 4) {
    sprintf(VDA->item_text, "%d-PROJ: %s", VDA->quantity,
            ammo[VDA->item_num].name);
    VDA->price = ammo[VDA->item_num].price;
    VDA->item_class = -1;
    VDA->item_level = 0;
    VDA->need_dex = 0;
    VDA->need_str = 0;
    VDA->need_con = 0;
  }

  /* 5: a spell ingredient */
  if (VDA->item_kind == 5) {
    sprintf(VDA->item_text, "%d-RGNT: %s", VDA->quantity,
            ingredient[VDA->item_num].name);
    VDA->price = ingredient[VDA->item_num].price;
    VDA->item_class = -1;
    VDA->item_level = 0;
    VDA->need_dex = 0;
    VDA->need_str = 0;
    VDA->need_con = 0;
  }

#ifdef GCWINNT
  /* 6: a tavern drink (the first five rows of the drink table) */
#else
  /* 6: a tavern drink (the drink table) */
#endif
  if (VDA->item_kind == 6) {
    sprintf(VDA->item_text, "%d-DRNK: %s", VDA->quantity,
            drink[VDA->item_num].name);
    VDA->price = drink[VDA->item_num].price;
    VDA->item_class = -1;
    VDA->item_level = 0;
    VDA->need_dex = 0;
    VDA->need_str = 0;
    VDA->need_con = 0;
  }

  /* 7: food (the six rows that follow the drinks) */
  if (VDA->item_kind == 7) {
    sprintf(VDA->item_text, "%d-FOOD: %s", VDA->quantity,
#ifdef GCWINNT
            drink[VDA->item_num + 5].name);
    VDA->price = drink[VDA->item_num + 5].price;
#else
            food[VDA->item_num].name);
    VDA->price = food[VDA->item_num].price;
#endif
    VDA->item_class = -1;
    VDA->item_level = 0;
    VDA->need_dex = 0;
    VDA->need_str = 0;
    VDA->need_con = 0;
  }

  /* 8: the jail key (price kept in the main object's word [1]) */
  if (VDA->item_kind == 8) {
    sprintf(VDA->item_text, "%d-BOND: %s", VDA->quantity, "Jail Key");
    VDA->price = option_words[1];
    VDA->item_class = -1;
    VDA->item_level = 0;
    VDA->need_dex = 0;
    VDA->need_str = 0;
    VDA->need_con = 0;
  }

  /* 9: the boat gate key (price in the main object's word [2]) */
  if (VDA->item_kind == 9) {
    sprintf(VDA->item_text, "%d-BOAT: %s", VDA->quantity, "Boat Gate Key");
    VDA->price = option_words[2];
    VDA->item_class = -1;
    VDA->item_level = 0;
    VDA->need_dex = 0;
    VDA->need_str = 0;
    VDA->need_con = 0;
  }

  /* 10: a special item */
  if (VDA->item_kind == 10) {
    sprintf(VDA->item_text, "%d-ITEM: %s", VDA->quantity,
            item[VDA->item_num].name);
    VDA->price = item[VDA->item_num].price;
    VDA->item_class = item[VDA->item_num].class_num;
    VDA->item_level = item[VDA->item_num].level;
    VDA->need_dex = 0;
    VDA->need_str = 0;
    VDA->need_con = 0;
  }

#ifdef GCWINNT
  /* 11: hit points (the last rows of the drink table) */
#else
  /* 11: hit points (the healing table) */
#endif
  if (VDA->item_kind == 11) {
    sprintf(VDA->item_text, "%d-HITS: %s", VDA->quantity,
#ifdef GCWINNT
            drink[VDA->item_num + 11].name);
    VDA->price = drink[VDA->item_num + 11].price;
#else
            healing[VDA->item_num].name);
    VDA->price = healing[VDA->item_num].price;
#endif
    VDA->item_class = -1;
    VDA->item_level = 0;
    VDA->need_dex = 0;
    VDA->need_str = 0;
    VDA->need_con = 0;
  }

  /* add the mark-up, multiply by the amount and ask for the answer */
  price = VDA->price;
  price = price + (long)markup * price / 100L;
#ifdef GCWINNT
  VDA->price = (SHORT)price * VDA->quantity;
#else
  VDA->price = (int)price * VDA->quantity;
#endif
  prfmsg(VDA->last_msg = LSTITM, VDA->item_text, VDA->price);
  VDA->screen_up = 1;
  btuinj(usrnum, 240);
  key_input_on();
}

#ifdef GCWINNT
/*
Does the player carry the item?  The twenty item numbers of the inventory
(player.inventory of the player record) are searched for the one asked for.
Gives 1 if it is there, 0 if not.
*/
/* Does the player carry the item? */
SHORT EXPORT olthavitm(          /* is the item in the pack?             */
                     SHORT unum, /*   the player                         */
                     SHORT item) /*   the item number                    */
#else
/*
Does the player carry the item?  The twenty item numbers of the inventory
(player.inventory of the player record) are searched for the one asked for.
Gives 1 if it is there, 0 if not.
*/
/* Does the player carry the item? */
int EXPORT olthavitm(          /* is the item in the pack?             */
                     int unum, /*   the player                         */
                     int item) /*   the item number                    */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  for (i = 0; i < 20; i++) {
    if (VDAOF(unum)->plr.inventory[i] == item) {
      return (1);
    }
  }
  return (0);
}

#ifdef GCWINNT
/*
Takes the item out of the player's pack.  The first of the twenty inventory
slots (player.inventory of the player record) that holds the item is emptied
(set to 0); only that one is removed.
*/
#else
/*
Takes the item out of the player's pack.  The first of the twenty inventory
slots (player.inventory of the player record) that holds the item is emptied
(set to 0); only that one is removed.
*/
#endif
/* Takes the item out of the player's pack. */
void EXPORT oltremitm(          /* take one item out of the pack        */
#ifdef GCWINNT
                      SHORT unum, /*   the player                         */
                      SHORT item) /*   the item number                    */
#else
                      int unum, /*   the player                         */
                      int item) /*   the item number                    */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  for (i = 0; i < 20; i++) {
    if (VDAOF(unum)->plr.inventory[i] == item) {
      VDAOF(unum)->plr.inventory[i] = 0;
      break;
    }
  }
}

#ifdef GCWINNT
/*
Which jail cell does the world's jail hold a prisoner in?  The three groups
of worlds (0 to 6, 7 to 13, 14 to 20) have their jail records in three
separate copies of the file handling, so the call goes to the copy for the
world.  Gives the index of the first occupied cell, or -1 if the world number
is outside 0 to 20.
*/
/* Which jail cell does the world's jail hold a prisoner in? */
SHORT EXPORT oltgetjail(           /* first occupied jail cell of a world  */
                      SHORT world) /*   the world number                   */
#else
/*
Which jail cell does the world's jail hold a prisoner in?  The three groups
of worlds (0 to 6, 7 to 13, 14 to 20) have their jail records in three
separate copies of the file handling, so the call goes to the copy for the
world.  Gives the index of the first occupied cell, or -1 if the world number
is outside 0 to 20.
*/
/* Which jail cell does the world's jail hold a prisoner in? */
int EXPORT oltgetjail(           /* first occupied jail cell of a world  */
                      int world) /*   the world number                   */
#endif
{
  if (world >= 0 && world <= 6) {
    return (jail_cell_taken_0_6(world));
  }
  if (world >= 7 && world <= 13) {
    return (jail_cell_taken_7_13(world));
  }
  if (world >= 14 && world <= 20) {
    return (jail_cell_taken_14_20(world));
  }
  return (-1);
}

#ifdef GCWINNT
/*
Marks the jail cell whose door is at the given row and column of a world as
occupied (value 1) or free (value 0).  The three groups of worlds (0 to 6,
7 to 13, 14 to 20) each have their own copy of the jail routine, so the call
goes to the one that matches the world; a world outside 0 to 20 does nothing.
*/
#else
/*
Marks the jail cell whose door is at the given row and column of a world as
occupied (value 1) or free (value 0).  The three groups of worlds (0 to 6,
7 to 13, 14 to 20) each have their own copy of the jail routine, so the call
goes to the one that matches the world; a world outside 0 to 20 does nothing.
*/
#endif
/* Marks the jail cell whose door is at the given row and column of a world
 * as occupied (value 1) or free (value 0). */
void EXPORT oltsetjail(           /* mark a jail cell occupied or free    */
#ifdef GCWINNT
                       SHORT row,   /*   row of the cell door               */
                       SHORT col,   /*   column of the cell door            */
                       SHORT world, /*   the world number                   */
                       SHORT value) /*   1 occupied, 0 free                 */
#else
                       int row,   /*   row of the cell door               */
                       int col,   /*   column of the cell door            */
                       int world, /*   the world number                   */
                       int value) /*   1 occupied, 0 free                 */
#endif
{
  if (world >= 0 && world <= 6) {
    set_jail_cell_0_6(row, col, world, value);
  }
  if (world >= 7 && world <= 13) {
    set_jail_cell_7_13(row, col, world, value);
  }
  if (world >= 14 && world <= 20) {
    set_jail_cell_14_20(row, col, world, value);
  }
}

#ifdef GCWINNT
/*
The arrest.  The player is told off first (BEEP); the reason is shown for how
he was fighting (player.crime of his record: 1 stealing, 2 fighting, 3
vandalism) and the menu note vda.last_msg is set to ARREST.  Every detail line
of the status screen that is in use (vda.detail_num, 1000 means free) is
dropped, every copy of item 1 is taken out of his pack, the fighting state is
cleared, his gold (player.gold) is taken away and he is told ("UPDGOL" shows
the new gold).
*/
#else
/*
The arrest.  The player is told off first (BEEP); the reason is shown for how
he was fighting (player.crime of his record: 1 stealing, 2 fighting, 3
vandalism) and the menu note vda.last_msg is set to ARREST.  Every detail line
of the status screen that is in use (vda.detail_num, 1000 means free) is
dropped, every copy of item 1 is taken out of his pack, the fighting state is
cleared, his gold (player.gold) is taken away and he is told ("UPDGOL" shows
the new gold).
*/
#endif
/* The arrest. */
void EXPORT oltwhyast(          /* arrest a player                      */
#ifdef GCWINNT
                      SHORT unum) /*   the player                         */
#else
                      int unum) /*   the player                         */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  prfmsg(BEEP);
  /* the reason depends on what he was doing */
  switch (VDAOF(unum)->plr.crime) {
    case 1:
      prfmsg(VDAOF(unum)->last_msg = ARREST, "STEALING");
      break;
    case 2:
      prfmsg(VDAOF(unum)->last_msg = ARREST, "FIGHTING");
      break;
    case 3:
      prfmsg(VDAOF(unum)->last_msg = ARREST, "VANDALISM");
      break;
  }
  /* drop every detail line in use */
  for (i = 0; i < 24; i++) {
    if (VDAOF(unum)->detail_num[i] != 1000) {
      oltdeldet(unum, VDAOF(unum)->detail_num[i]);
    }
  }
  /* the guards take item 1 (all copies of it) */
  while (olthavitm(unum, 1)) {
    oltremitm(unum, 1);
  }
  VDAOF(unum)->plr.crime = 0;
  VDAOF(unum)->plr.gold = 0;
  prfmsg(UPDGOL, l2as(VDAOF(unum)->plr.gold));
  outprf(unum);
  clrprf();
}

#ifdef GCWINNT
/*
The steal command, used on the square the thief stands on.  What the map shows
under him decides: on '$' (a gold pile) he steals 1 to 10 gold per world
number plus one (random), tells himself ("You just stole %d gold pieces") and
goes into the fighting state (player.crime is 1); on 0x9D the game is finished
(oltfinish); on '*' the King has him arrested (fighting state 1 and the King's
shout); on a shop door ('=', '|', 0xFE, '+', ''' or '@') the chance is the
class's first value (class table pclass.steal_base) plus 85 per cent of the
level (player.level) less 85, and a roll of 0 to 99 below it lets him steal an
item from the shop (oltstlitm), otherwise the shop owner shouts for the guards
and he is arrested; anywhere else he is told so (STLWCH).
*/
/* The steal command, used on the square the thief stands on. */
void oltsteal(void)
#else
/*
The steal command, used on the square the thief stands on.  What the map shows
under him decides: on '$' (a gold pile) he steals 1 to 10 gold per world
number plus one (random), tells himself ("You just stole %d gold pieces") and
goes into the fighting state (player.crime is 1); on 0x9D the game is finished
(oltfinish); on '*' the King has him arrested (fighting state 1 and the King's
shout); on a shop door ('=', '|', 0xFE, '+', ''' or '@') the chance is the
class's first value (class table pclass.steal_base) plus 85 per cent of the
level (player.level) less 85, and a roll of 0 to 99 below it lets him steal an
item from the shop (oltstlitm), otherwise the shop owner shouts for the guards
and he is arrested; anywhere else he is told so (STLWCH).
*/
/* The steal command, used on the square the thief stands on. */
void EXPORT oltsteal(void) /* steal what is under the player       */
#endif
{
#ifdef GCWINNT
  SHORT n;            
  unsigned char ch;  /* what the map shows here */
  long chance;       /* the chance of a shop steal */
#else
  unsigned char ch; /* what the map shows here              */
  int n;            /* gold stolen                          */
  long chance;      /* the chance of a shop steal           */
#endif

  ch = map_char_wrapped(VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world);
  if (ch == '$') {
#ifdef GCWINNT
    
#else
    /* a gold pile */
#endif
    oltsetpic(VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world, ' ');
#ifdef GCWINNT
    n = (random((VDA->plr.map_world * 10 + 10))) + 1;
#else
    n = (int)((long)rand() * ((VDA->plr.map_world + 1) * 10) / 32768L) + 1;
#endif
    VDA->plr.gold += n;
    prfmsg(UPDGOL, l2as(VDA->plr.gold));
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "You just stole %d gold pieces", n);
    oltprnmsg(usrnum, text_buf);
    prfmsg(GAME);
    VDA->plr.crime = 1;
  } else if (ch == 157) {
    oltfinish();
  } else if (ch == '*') {
#ifdef GCWINNT
    
#else
    /* the King's guards */
#endif
    VDA->plr.crime = 1;
    oltprnmsg(usrnum, "The King screams \"GUARDS! ARREST THIS MAN!\"");
  } else if (ch == '=' || ch == '|' || ch == 254 || ch == '+' || ch == '\'' ||
             ch == '@') {
#ifdef GCWINNT
    
#else
    /* a shop: the class's chance plus 85 per cent of the level */
#endif
    chance =
        pclass[VDA->plr.class_num].steal_base + VDA->plr.level * 85 / 100 - 85;
#ifdef GCWINNT
    if ((random(100)) < chance) {
#else
    if ((int)((long)rand() * 100 / 32768L) < chance) {
#endif
      oltstlitm(ch);
    } else {
      oltprnmsg(usrnum, "The shop owner scream \"GUARDS! ARREST THIS MAN!\"");
      VDA->plr.crime = 1;
    }
  } else {
    prfmsg(VDA->last_msg = STLWCH);
  }
}

#ifdef GCWINNT
/*
The DAMAGE spell: a bolt of damage along the caster's line of sight.  The work
is done by oltkill (caster, his row player.map_row, column player.map_col and
world player.map_world, the direction in vda.choice of the volatile record,
and the spell's kind in vda.spell_num); its result is given back.  If the one
fought is a monster (vda.opponent is below 0) the monster's record is fetched,
the direction is turned two steps (wrapped into 0 to 3) and the caster is
knocked back that way (oltatkbak).  The caster is left in the fighting state
(player.crime is 2).
*/
/* The DAMAGE spell: a bolt of damage along the caster's line of sight. */
SHORT cast_damage(          /* a damaging bolt                      */
                SHORT unum) /*   the caster                         */
#else
/*
The DAMAGE spell: a bolt of damage along the caster's line of sight.  The work
is done by oltkill (caster, his row player.map_row, column player.map_col and
world player.map_world, the direction in vda.choice of the volatile record,
and the spell's kind in vda.spell_num); its result is given back.  If the one
fought is a monster (vda.opponent is below 0) the monster's record is fetched,
the direction is turned two steps (wrapped into 0 to 3) and the caster is
knocked back that way (oltatkbak).  The caster is left in the fighting state
(player.crime is 2).
*/
/* The DAMAGE spell: a bolt of damage along the caster's line of sight. */
int cast_damage(          /* a damaging bolt                      */
                int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT result;
#else
  int result;
#endif

  result = oltkill(unum, VDAOF(unum)->plr.map_row, VDAOF(unum)->plr.map_col,
                   VDAOF(unum)->plr.map_world, VDA->choice, VDA->spell_num);
  if (VDA->opponent < 0) {
    cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
    /* turn the direction two steps, wrapped into 0 to 3 */
    VDA->choice += 2;
    if (VDA->choice > 3) {
      VDA->choice -= 4;
    }
    oltatkbak(usrnum, VDA->choice);
  }
  VDA->plr.crime = 2;
  return (result);
}

#ifdef GCWINNT
/*
The MAGICARROW spell: the same bolt as DAMAGE (oltkill with the caster's
row, column, world, direction and the spell's kind), but the caster is not put
into the fighting state.  If the one fought is a monster the direction is
turned two steps and the caster is knocked back that way.  The bolt's result
is given back.
*/
/* Fire a magical arrow at the selected target. */
SHORT cast_magic_arrow(          /* a magic arrow                        */
                     SHORT unum) /*   the caster                         */
#else
/*
The MAGICARROW spell: the same bolt as DAMAGE (oltkill with the caster's
row, column, world, direction and the spell's kind), but the caster is not put
into the fighting state.  If the one fought is a monster the direction is
turned two steps and the caster is knocked back that way.  The bolt's result
is given back.
*/
/* Fire a magical arrow at the selected target. */
int cast_magic_arrow(          /* a magic arrow                        */
                     int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT result;
#else
  int result;
#endif

  result = oltkill(unum, VDAOF(unum)->plr.map_row, VDAOF(unum)->plr.map_col,
                   VDAOF(unum)->plr.map_world, VDA->choice, VDA->spell_num);
  if (VDA->opponent < 0) {
    cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
    /* turn the direction two steps, wrapped into 0 to 3 */
    VDA->choice += 2;
    if (VDA->choice > 3) {
      VDA->choice -= 4;
    }
    oltatkbak(usrnum, VDA->choice);
  }
  return (result);
}

#ifdef GCWINNT
/*
The BREAKWALL spell.  The direction the caster faces is vda.choice of the
volatile record (0 up, 1 right, 2 down, 3 left, -1 none).  A negative caster
number does nothing; with no direction the spell gives back 3.  Otherwise the
square one step that way from the caster (player.map_row row, player.map_col
column) is looked at: if it holds a wall piece (one of the eleven double-line
box characters 0xCD, 0xBA, 0xCC, 0xB9, 0xCA, 0xCB, 0xBC, 0xC8, 0xBB, 0xC9,
0xCE) the square is cleared to a space (oltsetpic) and the caster is told
"Wall is broken!" and put in state 3 (player.crime); anything else gives
"There are no walls there to break!".
*/
/* The BREAKWALL spell. */
SHORT cast_break_wall(          
                    SHORT unum)
#else
/*
The BREAKWALL spell.  The direction the caster faces is vda.choice of the
volatile record (0 up, 1 right, 2 down, 3 left, -1 none).  A negative caster
number does nothing; with no direction the spell gives back 3.  Otherwise the
square one step that way from the caster (player.map_row row, player.map_col
column) is looked at: if it holds a wall piece (one of the eleven double-line
box characters of code page 437) the square is cleared to a space (oltsetpic) and the caster is told
"Wall is broken!" and put in state 3 (player.crime); anything else gives
"There are no walls there to break!".
*/
/* The BREAKWALL spell. */
int cast_break_wall(          /* break the wall in front of the caster */
                    int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT row; /* map row being examined */
  SHORT col; /* map column being examined */
  SHORT dir; /* direction of movement or view */
#else
  int row; /* map row being examined */
  int col; /* map column being examined */
  int dir; /* direction of movement or view */
#endif
  unsigned char ch; /* map glyph in the square targeted by the spell */

#ifdef GCWINNT
  
  dir = ((struct vda *)vdaptr)->choice;
#else
  /* the direction the caster faces */
  dir = VDA->choice;
#endif
  if (unum >= 0) {
#ifdef GCWINNT
    
#else
    /* no direction chosen: the spell gives back 3 */
#endif
    if (dir == -1) {
      return (3);
    }
    row = VDA->plr.map_row;
    col = VDA->plr.map_col;
#ifdef GCWINNT
    
#else
    /* one step the way the caster faces */
#endif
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
#ifdef GCWINNT
    
#else
    /* what the map shows on that square */
#endif
    ch = map_char_wrapped(row, col, VDA->plr.map_world);
#ifdef GCWINNT
    
#else
    /* not one of the wall pieces */
#endif
    if (ch != 205 && ch != 186 && ch != 204 && ch != 185 && ch != 202 &&
        ch != 203 && ch != 188 && ch != 200 && ch != 187 && ch != 201 &&
        ch != 206) {
      oltprnmsg(usrnum, "There are no walls there to break!");
#ifdef GCWINNT
      return 0;
    }
    {
      
#else
    } else {
      /* a wall piece: clear the square */
#endif
      oltsetpic(row, col, VDA->plr.map_world, ' ');
      oltprnmsg(usrnum, "Wall is broken!");
      VDA->plr.crime = 3;
    }
  }
  return (0);
}

#ifdef GCWINNT
/*
Uses a special item (the item table, 91 bytes a row).  The row's last value
(item.usable) says whether the item can be used at all; if it is 0 the player
is told "What do you want to use that for?".  The level the item needs
(item.level) is checked against the player's level (player.level), and the
class it needs (item.class_num, -1 for any) against the player's class
(player.class_num).  A wrong class is told which class is needed, but, as in
the original, the item is used anyway (the routine at item.routine is called
after the check).  A level that is too low stops the use.  The item number is
left in vda.choice of the volatile record for the item's routine to read.
*/
#else
/*
Uses a special item (the item table, 91 bytes a row).  The row's last value
(item.usable) says whether the item can be used at all; if it is 0 the player
is told "What do you want to use that for?".  The level the item needs
(item.level) is checked against the player's level (player.level), and the
class it needs (item.class_num, -1 for any) against the player's class
(player.class_num).  A wrong class is told which class is needed, but, as in
the original, the item is used anyway (the routine at item.routine is called
after the check).  A level that is too low stops the use.  The item number is
left in vda.choice of the volatile record for the item's routine to read.
*/
#endif
/* Uses a special item (the item table, 91 bytes a row). */
void use_special_item(           /* use a special item                   */
#ifdef GCWINNT
                      SHORT unum,  /*   the player                         */
                      SHORT which) /*   the item number                    */
#else
                      int unum,  /*   the player                         */
                      int which) /*   the item number                    */
#endif
{
  if (item[which].usable == 0) {
    oltprnmsg(unum, "\x1b[31mWhat do you want to use that for?");
    return;
  }
  if (VDAOF(unum)->plr.level < item[which].level) {
    oltprnmsg(unum, "\x1b[31mYour level is too low to use this item!");
    return;
  }
  if (item[which].class_num != -1 &&
      VDAOF(unum)->plr.class_num != item[which].class_num) {
    /* (sic) the wrong class is told but the item still works */
    setmem(text_buf, 100, 0);
    sprintf(text_buf,
            "\x1b[31mYou need to be a \x1b[32m%s \x1b[31mto use that "
            "item!",
            pclass[item[which].class_num].name);
    oltprnmsg(unum, text_buf);
  }
  VDA->choice = which;
  item[which].routine(unum);
}

#ifdef GCWINNT
/*
The porthole clock.  Every call adds one to the counter porthole_clock; when it
reaches 15 the counter is cleared, a line is written to the log and every
world's ports (twenty worlds) are updated: the world's ports are read
(oltgetpor), then each of the twenty ports in state 2 is shown as a blank
(oltsetpic) and goes to state 3, and each in state 3 is drawn again with the
character timewarp_symbol and goes back to state 2; then the world's ports are
written back (oltsavpor).  So the portholes blink on and off.
*/
/* The porthole clock. */
void oltfixpor(void)
#else
/*
The porthole clock.  Every call adds one to the counter porthole_clock; when it
reaches 15 the counter is cleared, a line is written to the log and every
world's ports (twenty worlds) are updated: the world's ports are read
(oltgetpor), then each of the twenty ports in state 2 is shown as a blank
(oltsetpic) and goes to state 3, and each in state 3 is drawn again with the
character timewarp_symbol and goes back to state 2; then the world's ports are
written back (oltsavpor).  So the portholes blink on and off.
*/
/* The porthole clock. */
void EXPORT oltfixpor(void) /* blink the portholes                  */
#endif
{
#ifdef GCWINNT
  SHORT i; 
  SHORT j; 
#else
  int i; /* the world                            */
  int j; /* the port                             */
#endif

  porthole_clock++;
  if (porthole_clock == 15) {
    porthole_clock = 0;
    log_line_to_file("Turning portholes on/off\n");
    for (i = 0; i < 20; i++) {
      oltgetpor(i);
      for (j = 0; j < 20; j++) {
        if (world_ports[j].state == 2) {
          oltsetpic(world_ports[j].row, world_ports[j].col, i, ' ');
          world_ports[j].state = 3;
        } else if (world_ports[j].state == 3) {
          oltsetpic(world_ports[j].row, world_ports[j].col, i, timewarp_symbol);
          world_ports[j].state = 2;
        }
      }
      oltsavpor(i);
    }
  }
}

#ifdef GCWINNT
/*
Reads the ports of a world into the working table world_ports.  The three
groups of worlds (0 to 6, 7 to 13, 14 to 20) have their own copy of the
routine, so the call goes to the one for the world; a world outside 0 to 20
does nothing.
*/
#else
/*
Reads the ports of a world into the working table world_ports.  The three
groups of worlds (0 to 6, 7 to 13, 14 to 20) have their own copy of the
routine, so the call goes to the one for the world; a world outside 0 to 20
does nothing.
*/
#endif
/* Read the ports of a world into the working table world_ports. */
void EXPORT oltgetpor(           /* read the ports of a world            */
#ifdef GCWINNT
                      SHORT world) /*   the world number                   */
#else
                      int world) /*   the world number                   */
#endif
{
  if (world >= 0 && world <= 6) {
    ports_from_world_0_6(world);
  }
  if (world >= 7 && world <= 13) {
    ports_from_world_7_13(world);
  }
  if (world >= 14 && world <= 20) {
    ports_from_world_14_20(world);
  }
}

#ifdef GCWINNT
/*
Writes the working table of ports world_ports back into a world.  The three
groups of worlds (0 to 6, 7 to 13, 14 to 20) have their own copy of the
routine, so the call goes to the one for the world; a world outside 0 to 20
does nothing.
*/
#else
/*
Writes the working table of ports world_ports back into a world.  The three
groups of worlds (0 to 6, 7 to 13, 14 to 20) have their own copy of the
routine, so the call goes to the one for the world; a world outside 0 to 20
does nothing.
*/
#endif
/* Write the working table of ports world_ports back into a world. */
void EXPORT oltsavpor(           /* write the ports of a world           */
#ifdef GCWINNT
                      SHORT world) /*   the world number                   */
#else
                      int world) /*   the world number                   */
#endif
{
  if (world >= 0 && world <= 6) {
    ports_to_world_0_6(world);
  }
  if (world >= 7 && world <= 13) {
    ports_to_world_7_13(world);
  }
  if (world >= 14 && world <= 20) {
    ports_to_world_14_20(world);
  }
}

#ifdef GCWINNT
/*
Is the player standing in the dark?  His world (player.map_world of the
record) is looked up in the list of eight dark worlds.  Gives 1 if it is
there, 0 if not.
*/
/* Is the player standing in the dark? */
SHORT EXPORT oltindark(          /* is the player in a dark place?       */
                     SHORT unum) /*   the player                         */
#else
/*
Is the player standing in the dark?  His world (player.map_world of the
record) is looked up in the list of eight dark worlds.  Gives 1 if it is
there, 0 if not.
*/
/* Is the player standing in the dark? */
int EXPORT oltindark(          /* is the player in a dark place?       */
                     int unum) /*   the player                         */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  for (i = 0; i < 8; i++) {
    if (VDAOF(unum)->plr.map_world == dark_place[i]) {
      return (1);
    }
  }
  return (0);
}

#ifdef GCWINNT
/*
Does the player have light?  Gives 1 if his own light counter
(player.light_time of the record) is above zero, or if another player in the
game, who can see him (oltindet), has one.  Otherwise 0.
*/
/* Does the player have light? */
SHORT EXPORT olthaslit(          /* is there light on the player?        */
                     SHORT unum) /*   the player                         */
#else
/*
Does the player have light?  Gives 1 if his own light counter
(player.light_time of the record) is above zero, or if another player in the
game, who can see him (oltindet), has one.  Otherwise 0.
*/
/* Does the player have light? */
int EXPORT olthaslit(          /* is there light on the player?        */
                     int unum) /*   the player                         */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  if (VDAOF(unum)->plr.light_time > 0) {
    return (1);
  }
  for (i = 0; i < nterms; i++) {
    if (i != unum && oltingame(i) && oltindet(i, unum) &&
        VDAOF(i)->plr.light_time > 0) {
      return (1);
    }
  }
  return (0);
}

#ifdef GCWINNT
/*
The REPELUNDEAD spell: every one of the world's forty monsters that is undead
(oltundead of its kind, monster.kind) and in the caster's area is killed: it
is marked dead (monster.dead is 1), oltdedall is told (monster number minus
(its record number + 1), row monster.map_row, column monster.map_col and world
monster.map_world) and its world is set to -1.  The caster is told the spell
has been cast.
*/
/* Repel undead monsters in the caster's area. */
SHORT cast_repel_undead(          
                      SHORT unum)
#else
/*
The REPELUNDEAD spell: every one of the world's forty monsters that is undead
(oltundead of its kind, monster.kind) and in the caster's area is killed: it
is marked dead (monster.dead is 1), oltdedall is told (monster number minus
(its record number + 1), row monster.map_row, column monster.map_col and world
monster.map_world) and its world is set to -1.  The caster is told the spell
has been cast.
*/
/* Repel undead monsters in the caster's area. */
int cast_repel_undead(          /* kill the undead in the area          */
                      int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT i;
  (void) i;

#else
  int i;
#endif

  for (i = 0; i < 40; i++) {
    cur_monster = monster_record_by_world(VDA->plr.map_world, i);
    if (oltundead(cur_monster->kind) &&
        oltinarea(unum, cur_monster->map_row, cur_monster->map_col,
                  cur_monster->map_world)) {
      cur_monster->dead = 1;
      oltdedall(-(cur_monster->number + 1), cur_monster->map_row,
                cur_monster->map_col, cur_monster->map_world);
      cur_monster->map_world = -1;
    }
  }
  oltprnmsg(unum, "Spell has been cast!");
  return (0);
}

#ifdef GCWINNT
/*
The UNSLEEP spell: wakes the caster and flushes poison out of him.  If neither
the sleeping counter (player.sleep_count of the player record) nor the poison
counter (player.poison_count) is above zero the spell is wasted and the caster
is told so.  Otherwise each counter that is above zero is cleared and the
caster is told ("You are now awake again!", "The poison has been flushed from
your system").
*/
/* The UNSLEEP spell: wakes the caster and flushes poison out of him. */
SHORT cast_unsleep(          
                 SHORT unum)
#else
/*
The UNSLEEP spell: wakes the caster and flushes poison out of him.  If neither
the sleeping counter (player.sleep_count of the player record) nor the poison
counter (player.poison_count) is above zero the spell is wasted and the caster
is told so.  Otherwise each counter that is above zero is cleared and the
caster is told ("You are now awake again!", "The poison has been flushed from
your system").
*/
/* The UNSLEEP spell: wakes the caster and flushes poison out of him. */
int cast_unsleep(          /* cure sleep and poison                */
                 int unum) /*   the caster                         */
#endif
{
  if (VDAOF(unum)->plr.sleep_count == 0 && VDAOF(unum)->plr.poison_count == 0) {
    oltprnmsg(unum, "You just wasted a spell for no reason!");
#ifdef GCWINNT
    return (0);
#endif
  } else {
    if (VDAOF(unum)->plr.sleep_count > 0) {
      VDAOF(unum)->plr.sleep_count = 0;
      oltprnmsg(unum, "You are now awake again!");
    }
    if (VDAOF(unum)->plr.poison_count > 0) {
      VDAOF(unum)->plr.poison_count = 0;
      oltprnmsg(unum, "The poison has been flushed from your system!");
    }
  }
  return (0);
}

#ifdef GCWINNT
/*
The OWLEYES spell: the caster sees everyone around him.  The invisibility word
of his record (player.owl_eyes) is raised to 1 while the map of his world is
drawn, so that nobody is hidden from him, and put back to 0 afterwards.
*/
/* The OWLEYES spell: the caster sees everyone around him. */
SHORT cast_owl_eyes(          /* see the invisible                    */
                  SHORT unum) /*   the caster                         */
#else
/*
The OWLEYES spell: the caster sees everyone around him.  The invisibility word
of his record (player.owl_eyes) is raised to 1 while the map of his world is
drawn, so that nobody is hidden from him, and put back to 0 afterwards.
*/
/* The OWLEYES spell: the caster sees everyone around him. */
int cast_owl_eyes(          /* see the invisible                    */
                  int unum) /*   the caster                         */
#endif
{
  VDAOF(unum)->plr.owl_eyes = 1;
  oltprnmap(VDA->plr.map_world);
  VDAOF(unum)->plr.owl_eyes = 0;
  oltprnmsg(unum, "You can now see everyone around you!");
  return (0);
}

#ifdef GCWINNT
/*
The TOXIC spell: poisons the one being fought.  Cast at a player (vda.opponent
of the volatile record, the user number of the one fought, is not negative)
the victim's poison counter (player.poison_count) rises by 5 to 9 (random),
his hit points (player.hit_points) fall by the spell's value (spell 10, value
5), he is told and his new hit points are shown, and the caster is told "You
just poisoned <name>!".  Cast at a monster (the number is minus the monster
slot, minus 1) only the message to the caster is given.  The caster is left in
fighting state (player.crime is 2).
*/
/* The TOXIC spell: poisons the one being fought. */
SHORT cast_toxic(          
               SHORT unum)
#else
/*
The TOXIC spell: poisons the one being fought.  Cast at a player (vda.opponent
of the volatile record, the user number of the one fought, is not negative)
the victim's poison counter (player.poison_count) rises by 5 to 9 (random),
his hit points (player.hit_points) fall by the spell's value (spell 10, value
5), he is told and his new hit points are shown, and the caster is told "You
just poisoned <name>!".  Cast at a monster (the number is minus the monster
slot, minus 1) only the message to the caster is given.  The caster is left in
fighting state (player.crime is 2).
*/
/* The TOXIC spell: poisons the one being fought. */
int cast_toxic(          /* poison the opponent                  */
               int unum) /*   the caster                         */
#endif
{
  if (VDAOF(unum)->opponent >= 0) {
    VDAOF(VDA->opponent)->plr.poison_count +=
#ifdef GCWINNT
        (random(5)) + 5;
#else
        (int)((long)rand() * 5 / 32768L) + 5;
#endif
    oltprnmsg(VDA->opponent, "You have just been poisoned!");
    VDAOF(VDA->opponent)->plr.hit_points -= spell[10].damage;
    prfmsg(UPDHIT, l2as(VDAOF(VDA->opponent)->plr.hit_points));
    outprf(VDA->opponent);
    clrprf();
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "You just poisoned %s!", VDAOF(VDA->opponent)->plr.name);
#ifdef GCWINNT
    oltprnmsg(unum, text_buf);
#endif
  } else {
    cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "You just poisoned the %s!",
            monster_name[cur_monster->kind]);
#ifdef GCWINNT
    oltprnmsg(unum, text_buf);
#endif
  }
#ifndef GCWINNT
  oltprnmsg(unum, text_buf);
#endif
  VDA->plr.crime = 2;
  return (0);
}

#ifdef GCWINNT
/*
The SLEEP spell: puts the one being fought to sleep.  Cast at a player the
victim is told, and his sleeping counter (player.sleep_count) is set to the
spell word option_words[4]; cast at a monster the monster's
monster.sleep_count takes that value.  The caster is told "<name> is fast
asleep!" or "The <monster> is fast asleep!" and is left in fighting state
(player.crime is 2).
*/
/* The SLEEP spell: puts the one being fought to sleep. */
SHORT cast_sleep(          
               SHORT unum)
#else
/*
The SLEEP spell: puts the one being fought to sleep.  Cast at a player the
victim is told, and his sleeping counter (player.sleep_count) is set to the
spell word option_words[4]; cast at a monster the monster's
monster.sleep_count takes that value.  The caster is told "<name> is fast
asleep!" or "The <monster> is fast asleep!" and is left in fighting state
(player.crime is 2).
*/
/* The SLEEP spell: puts the one being fought to sleep. */
int cast_sleep(          /* put the opponent to sleep            */
               int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  (void)unum; 
#endif
  if (VDA->opponent >= 0) {
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "%s just cast a SLEEP spell at you!", VDA->plr.name);
    oltprnmsg(VDA->opponent, text_buf);
    oltprnmsg(VDA->opponent, "You are feeling very tired!");
    VDAOF(VDA->opponent)->plr.sleep_count = option_words[4];
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "%s is fast asleep!", VDAOF(VDA->opponent)->plr.name);
#ifdef GCWINNT
    oltprnmsg(unum, text_buf);
#endif
  } else {
    cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
    cur_monster->sleep_count = option_words[4];
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "The %s is fast asleep!",
            monster_name[cur_monster->kind]);
#ifdef GCWINNT
    oltprnmsg(unum, text_buf);
#endif
  }
#ifndef GCWINNT
  oltprnmsg(unum, text_buf);
#endif
  VDA->plr.crime = 2;
  return (0);
}

#ifdef GCWINNT
/*
The RESURECT spell (spelt so in the spell table): brings a dead player back.
Cast at a monster (vda.opponent of the volatile record is negative) it says
the monster is not dead.  Cast at a player whose dead flag (player.dead) is 0
it says that user is not dead and the spell was wasted.  Otherwise the
player's hit points (player.hit_points) are set to 150 and his
player.max_hit_points (a long, 200 at creation) to 200, his dead flag is
cleared, he is shown his hit points and told he has been resurrected, and the
caster is told the spell has been cast.
*/
/* The RESURECT spell (spelt so in the spell table): brings a dead player
 * back. */
SHORT cast_resurrect(          
                   SHORT unum)
#else
/*
The RESURECT spell (spelt so in the spell table): brings a dead player back.
Cast at a monster (vda.opponent of the volatile record is negative) it says
the monster is not dead.  Cast at a player whose dead flag (player.dead) is 0
it says that user is not dead and the spell was wasted.  Otherwise the
player's hit points (player.hit_points) are set to 150 and his
player.max_hit_points (a long, 200 at creation) to 200, his dead flag is
cleared, he is shown his hit points and told he has been resurrected, and the
caster is told the spell has been cast.
*/
/* The RESURECT spell (spelt so in the spell table): brings a dead player
 * back. */
int cast_resurrect(          /* raise a dead player                  */
                   int unum) /*   the caster                         */
#endif
{
  if (VDA->opponent < 0) {
    oltprnmsg(unum, "The monster is not dead!");
#ifdef GCWINNT
    return 0;
  } else if (VDAOF(VDA->opponent)->plr.dead == 0) {
#else
    return (0);
  }
  if (VDAOF(VDA->opponent)->plr.dead == 0) {
#endif
    oltprnmsg(unum, "That user is not dead, you just wasted a spell!");
    return (0);
#ifdef GCWINNT
  } else {
    VDAOF(VDA->opponent)->plr.hit_points = 150;
    VDAOF(VDA->opponent)->plr.max_hit_points = 200;
    VDAOF(VDA->opponent)->plr.dead = 0;
    prfmsg(UPDHIT, l2as(VDAOF(VDA->opponent)->plr.hit_points));
    outprf(VDA->opponent);
    clrprf();
    oltprnmsg(VDA->opponent, "You have been resurected from the dead!");
    oltprnmsg(unum, "Spell has been cast!");
#endif
  }
#ifndef GCWINNT
  VDAOF(VDA->opponent)->plr.hit_points = 150;
  VDAOF(VDA->opponent)->plr.max_hit_points = 200;
  VDAOF(VDA->opponent)->plr.dead = 0;
  prfmsg(UPDHIT, l2as(VDAOF(VDA->opponent)->plr.hit_points));
  outprf(VDA->opponent);
  clrprf();
  oltprnmsg(VDA->opponent, "You have been resurected from the dead!");
  oltprnmsg(unum, "Spell has been cast!");
#endif
  return (0);
}

#ifdef GCWINNT
/*
The HELP spell: raises the caster's armour effectiveness (player.armor_boost
of the player record) by one, up to a limit of 10.  At 10 the spell has no
effect.
*/
/* Improve the caster's armour with the Help spell. */
SHORT cast_help(          
              SHORT unum)
#else
/*
The HELP spell: raises the caster's armour effectiveness (player.armor_boost
of the player record) by one, up to a limit of 10.  At 10 the spell has no
effect.
*/
/* Improve the caster's armour with the Help spell. */
int cast_help(          /* improve the caster's armour          */
              int unum) /*   the caster                         */
#endif
{
  if (VDAOF(unum)->plr.armor_boost == 10) {
    oltprnmsg(unum, "This spell has no affect!");
#ifdef GCWINNT
    return (0);
#endif
  } else {
#ifdef GCWINNT
    VDAOF(unum)->plr.armor_boost += 1L;
#else
    VDAOF(unum)->plr.armor_boost++;
#endif
    oltprnmsg(unum, "You have increased your armors effectiveness!");
  }
  return (0);
}

#ifdef GCWINNT
/*
The VODOO spell (spelt so in the spell table): a curse on the one being
fought, lowering his armour effectiveness by one.  Cast at a player (the user
number vda.opponent of the volatile record is not negative) the victim's
player.armor_boost falls by one, down to a limit of -10 (at the limit the
spell has no effect and the routine ends there); the victim is told who cast a
CURSE spell at him.  Cast at a monster its monster.armor_boost falls by one,
and if it has fallen below -10 it is set to 10 (sic: the original wraps to the
top, not to the limit).  The caster is told the foe's armour effectiveness is
decreased and is left in fighting state (player.crime is 2).
*/
/* The VODOO spell (spelt so in the spell table): a curse on the one being
 * fought, lowering his armour effectiveness by one. */
SHORT cast_voodoo(          
                SHORT unum)
#else
/*
The VODOO spell (spelt so in the spell table): a curse on the one being
fought, lowering his armour effectiveness by one.  Cast at a player (the user
number vda.opponent of the volatile record is not negative) the victim's
player.armor_boost falls by one, down to a limit of -10 (at the limit the
spell has no effect and the routine ends there); the victim is told who cast a
CURSE spell at him.  Cast at a monster its monster.armor_boost falls by one,
and if it has fallen below -10 it is set to 10 (sic: the original wraps to the
top, not to the limit).  The caster is told the foe's armour effectiveness is
decreased and is left in fighting state (player.crime is 2).
*/
/* The VODOO spell (spelt so in the spell table): a curse on the one being
 * fought, lowering his armour effectiveness by one. */
int cast_voodoo(          /* curse the opponent's armour          */
                int unum) /*   the caster                         */
#endif
{
  if (VDA->opponent >= 0) {
    if (VDAOF(VDA->opponent)->plr.armor_boost == -10) {
      oltprnmsg(unum, "This spell has no affect!");
      return (0);
    }
#ifdef GCWINNT
    VDAOF(VDA->opponent)->plr.armor_boost -= 1L;
#else
    VDAOF(VDA->opponent)->plr.armor_boost--;
#endif
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "%s just cast a CURSE spell at you!",
            VDAOF(unum)->plr.name);
    oltprnmsg(VDA->opponent, text_buf);
  } else {
    cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
#ifdef GCWINNT
    cur_monster->armor_boost -= 1L;
#else
    cur_monster->armor_boost--;
#endif
    if (cur_monster->armor_boost < -10) {
      cur_monster->armor_boost = 10;
    }
  }
  oltprnmsg(unum, "You have decreased your foes armor effectiveness!");
  VDA->plr.crime = 2;
  return (0);
}

#ifdef GCWINNT
/*
The FIREBALL spell.  It is cast by a player (user number not negative) or
by a monster (the number is minus the monster slot, minus 1).  A player's
fireball is a hit with the spell (vda.spell_num of the volatile record) on the
square in front of the caster (direction vda.choice), through oltkill; if the
one fought is a monster the direction turns two quarters and oltatkbak lets
it strike back.  A monster's fireball is oltkill from the monster's own
place in a direction chosen by oltmoncha, with spell 15; afterwards the
monster record is fetched again for the monster slot.
*/
/* The FIREBALL spell. */
SHORT cast_fireball(          /* fire spell by a player or monster    */
                  SHORT unum) /*   the caster                         */
#else
/*
The FIREBALL spell.  It is cast by a player (user number not negative) or
by a monster (the number is minus the monster slot, minus 1).  A player's
fireball is a hit with the spell (vda.spell_num of the volatile record) on the
square in front of the caster (direction vda.choice), through oltkill; if the
one fought is a monster the direction turns two quarters and oltatkbak lets
it strike back.  A monster's fireball is oltkill from the monster's own
place in a direction chosen by oltmoncha, with spell 15; afterwards the
monster record is fetched again for the monster slot.
*/
/* The FIREBALL spell. */
int cast_fireball(          /* fire spell by a player or monster    */
                  int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT dir; /* the direction the monster picks */
#else
  int dir; /* the direction the monster picks */
#endif

  if (unum >= 0) {
    oltkill(unum, VDAOF(unum)->plr.map_row, VDAOF(unum)->plr.map_col,
            VDAOF(unum)->plr.map_world, VDA->choice, VDA->spell_num);
    if (VDA->opponent < 0) {
      cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
      VDA->choice += 2;
      if (VDA->choice > 3) {
        VDA->choice -= 4;
      }
      oltatkbak(usrnum, VDA->choice);
    }
  } else {
    dir = oltmoncha();
    oltkill(unum, cur_monster->map_row, cur_monster->map_col,
            cur_monster->map_world, dir, 15);
    cur_monster = monster_record_by_slot(-(unum + 1));
  }
  return (0);
}

#ifdef GCWINNT
/*
The GREATLIGHT spell: lights up the whole map.  The caster's player.light_time
(the light he carries) is set to the spell word option_words[5], the map of
his world is drawn again and he is told everything is illuminated.
*/
/* The GREATLIGHT spell: lights up the whole map. */
SHORT cast_great_light(          /* light up the map                     */
                     SHORT unum) /*   the caster                         */
#else
/*
The GREATLIGHT spell: lights up the whole map.  The caster's player.light_time
(the light he carries) is set to the spell word option_words[5], the map of
his world is drawn again and he is told everything is illuminated.
*/
/* The GREATLIGHT spell: lights up the whole map. */
int cast_great_light(          /* light up the map                     */
                     int unum) /*   the caster                         */
#endif
{
  VDA->plr.light_time = option_words[5];
  oltprnmap(VDA->plr.map_world);
  oltprnmsg(unum, "Everything is now illuminated!");
  return (0);
}

#ifdef GCWINNT
/*
The AWAKEALL spell: wakes everyone in the caster's area.  Every other player
in the game who is in the caster's area and is asleep (player.sleep_count not
0) is told who cast an AWAKE spell at him and has the sleeping counter
cleared; every monster of the world in the area that is asleep
(monster.sleep_count not 0) has the counter cleared.  The caster is told the
spell has been cast.  (The area is taken from the caster's world,
player.map_world, for both the players and the monsters.)
*/
/* The AWAKEALL spell: wakes everyone in the caster's area. */
SHORT cast_awake_all(          /* wake everything in the area          */
                   SHORT unum) /*   the caster                         */
#else
/*
The AWAKEALL spell: wakes everyone in the caster's area.  Every other player
in the game who is in the caster's area and is asleep (player.sleep_count not
0) is told who cast an AWAKE spell at him and has the sleeping counter
cleared; every monster of the world in the area that is asleep
(monster.sleep_count not 0) has the counter cleared.  The caster is told the
spell has been cast.  (The area is taken from the caster's world,
player.map_world, for both the players and the monsters.)
*/
/* The AWAKEALL spell: wakes everyone in the caster's area. */
int cast_awake_all(          /* wake everything in the area          */
                   int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT i; /* user number, then monster no. */
#else
  int i; /* user number, then monster no. */
#endif

  for (i = 0; i < nterms; i++) {
    if (oltingame(i) &&
        oltinarea(unum, VDAOF(i)->plr.map_row, VDAOF(i)->plr.map_col,
                  VDA->plr.map_world) &&
        usrnum != i && VDAOF(i)->plr.sleep_count != 0) {
      setmem(text_buf, 100, 0);
      sprintf(text_buf,
              "%s just cast an AWAKE spell at you, "
              "you are now awake!",
              VDA->plr.name);
      oltprnmsg(i, text_buf);
      VDAOF(i)->plr.sleep_count = 0;
    }
  }
  for (i = 0; i < 40; i++) {
    cur_monster = monster_record_by_world(VDA->plr.map_world, i);
    if (oltinarea(unum, cur_monster->map_row, cur_monster->map_col,
                  cur_monster->map_world) &&
        cur_monster->sleep_count != 0) {
      cur_monster->sleep_count = 0;
    }
  }
  oltprnmsg(unum, "Spell has been cast!");
  return (0);
}

#ifdef GCWINNT
/*
The SLEEPALL spell: puts everyone in the caster's area to sleep.  Every other
player in the game who is in the caster's area is told who cast a SLEEP spell
at him and has the sleeping counter (player.sleep_count) set to the spell word
option_words[6]; every monster of the world in the area that is not asleep
already (monster.sleep_count is 0) gets monster.sleep_count set to that value.
The caster is told the spell has been cast.
*/
/* The SLEEPALL spell: puts everyone in the caster's area to sleep. */
SHORT cast_sleep_all(          /* put everything in the area to sleep  */
                   SHORT unum) /*   the caster                         */
#else
/*
The SLEEPALL spell: puts everyone in the caster's area to sleep.  Every other
player in the game who is in the caster's area is told who cast a SLEEP spell
at him and has the sleeping counter (player.sleep_count) set to the spell word
option_words[6]; every monster of the world in the area that is not asleep
already (monster.sleep_count is 0) gets monster.sleep_count set to that value.
The caster is told the spell has been cast.
*/
/* The SLEEPALL spell: puts everyone in the caster's area to sleep. */
int cast_sleep_all(          /* put everything in the area to sleep  */
                   int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT i; /* user number, then monster no. */
#else
  int i; /* user number, then monster no. */
#endif

  for (i = 0; i < nterms; i++) {
    if (oltingame(i) &&
        oltinarea(unum, VDAOF(i)->plr.map_row, VDAOF(i)->plr.map_col,
                  VDA->plr.map_world) &&
        usrnum != i) {
      setmem(text_buf, 100, 0);
      sprintf(text_buf,
              "%s just cast a SLEEP spell at you, "
              "you are very tired!",
              VDA->plr.name);
      oltprnmsg(i, text_buf);
      VDAOF(i)->plr.sleep_count = option_words[6];
    }
  }
  for (i = 0; i < 40; i++) {
    cur_monster = monster_record_by_world(VDA->plr.map_world, i);
    if (oltinarea(unum, cur_monster->map_row, cur_monster->map_col,
                  cur_monster->map_world) &&
        cur_monster->sleep_count == 0) {
      cur_monster->sleep_count = option_words[6];
    }
  }
  oltprnmsg(unum, "Spell has been cast!");
  return (0);
}

#ifdef GCWINNT
/*
The EAGLEEYES spell: a bird's-eye view of the country around the caster.  It
does nothing indoors: the caster's world (player.map_world of the player
record) must be one of the seven outdoor worlds of the table outdoor_world,
otherwise the caster is told the spell has no effect.  Otherwise a window of
23 rows of 80 columns, centred on the caster (row player.map_row, column
player.map_col), is read from the map (wrapping round the map's edges, 48 rows
by 158 columns) into a local buffer: blanks for the characters 0, 13 and 10,
the two special characters 155 and 228 replaced by the characters the main
object keeps in castle_symbol and timewarp_symbol.  Every other player who is
in the game, is in the caster's area, and is not invisible (player.invis_time
is 0) is marked with a 'Z' (90) at his place in the window, and so is every
monster of the world that is in the caster's area and not hidden
(monster.invis_time is 0).  The caster himself is the character the main
object keeps in foot_symbol, or in horse_symbol if the player has the
alternative looks (player.on_horse or player.on_boat not 0).  The window is
then sent row by row with a colour code changed only when the colour changes,
in the same colour scheme as the map of OLTPRNMAP, and the user is put in the
peer state (substt PEER) and shown its prompt.
*/
/* The EAGLEEYES spell: a bird's-eye view of the country around the caster. */
SHORT cast_eagle_eyes(          
                    SHORT unum)
#else
/*
The EAGLEEYES spell: a bird's-eye view of the country around the caster.  It
does nothing indoors: the caster's world (player.map_world of the player
record) must be one of the seven outdoor worlds of the table outdoor_world,
otherwise the caster is told the spell has no effect.  Otherwise a window of
23 rows of 80 columns, centred on the caster (row player.map_row, column
player.map_col), is read from the map (wrapping round the map's edges, 48 rows
by 158 columns) into a local buffer: blanks for the characters 0, 13 and 10,
the two special characters 155 and 228 replaced by the characters the main
object keeps in castle_symbol and timewarp_symbol.  Every other player who is
in the game, is in the caster's area, and is not invisible (player.invis_time
is 0) is marked with a 'Z' (90) at his place in the window, and so is every
monster of the world that is in the caster's area and not hidden
(monster.invis_time is 0).  The caster himself is the character the main
object keeps in foot_symbol, or in horse_symbol if the player has the
alternative looks (player.on_horse or player.on_boat not 0).  The window is
then sent row by row with a colour code changed only when the colour changes,
in the same colour scheme as the map of OLTPRNMAP, and the user is put in the
peer state (substt PEER) and shown its prompt.
*/
/* The EAGLEEYES spell: a bird's-eye view of the country around the caster. */
int cast_eagle_eyes(          /* the spell EAGLEEYES                  */
                    int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT row;              /* the caster's row */
  SHORT col;              /* the caster's column */
  SHORT j;               
  SHORT world;            /* the caster's world */
  char screen[23][80];  /* the window */
  SHORT i;               
  SHORT color;            /* the colour last sent */
  SHORT r;                /* row of a cell on the map */
  SHORT c;               
  SHORT outdoors;         /* the world is an outdoor one */
  SHORT k;               
  unsigned char ch;     /* the character at a cell */
#else
  int row;             /* the caster's row      */
  int col;             /* the caster's column   */
  int i;               /* row in the window            */
  int j;               /* column in the window         */
  int r;               /* row of a cell on the map     */
  int c;               /* column of a cell on the map  */
  int world;           /* the caster's world    */
  int color;           /* the colour last sent         */
  int outdoors;        /* the world is an outdoor one  */
  int k;               /* index in the outdoor list    */
  unsigned char ch;    /* the character at a cell      */
  char screen[23][80]; /* the window                   */
#endif

  oltsavcha();
  row = VDA->plr.map_row;
  col = VDA->plr.map_col;
  world = VDA->plr.map_world;
#ifdef GCWINNT
  
#else
  /* the world must be one of the outdoor ones */
#endif
  outdoors = 0;
  for (k = 0; k < 7; k++) {
    if (outdoor_world[k] == world) {
      outdoors = 1;
    }
  }
  if (!outdoors) {
    oltprnmsg(unum, "That spell has no effect indoors!");
    return (0);
  }
#ifdef GCWINNT
  
#else
  /* read the window from the map, wrapping round the edges */
#endif
  for (i = 0; i < 23; i++) {
    setmem(screen[i], 80, 0);
    for (j = 0; j < 80; j++) {
      r = row + i - 12;
      c = col + j - 40;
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
      if (ch == '\0' || ch == '\r' || ch == '\n') {
        ch = ' ';
      }
      if (ch == 155) {
        ch = castle_symbol;
      }
      if (ch == 228) {
        ch = timewarp_symbol;
      }
      screen[i][j] = ch;
    }
    screen[i][79] = 0;
  }
#ifdef GCWINNT
  
#else
  /* the other players in the caster's area */
#endif
  for (othusn = 0; othusn < nterms; othusn++) {
    if (oltingame(othusn) && othusn != usrnum &&
        oltinarea2(usrnum, VDAOF(othusn)->plr.map_row,
                   VDAOF(othusn)->plr.map_col, VDAOF(othusn)->plr.map_world) &&
        VDAOF(othusn)->plr.invis_time == 0) {
      r = VDAOF(othusn)->plr.map_row - row;
      c = VDAOF(othusn)->plr.map_col - col;
      if (r < -12) {
        r += 48;
      }
      if (r > 11) {
        r -= 48;
      }
      if (c < -40) {
        c += 158;
      }
      if (c > 39) {
        c -= 158;
      }
      r += 12;
      c += 40;
      if (r >= 0 && r <= 22 && c >= 0 && c <= 79) {
        screen[r][c] = 90;
      }
    }
  }
#ifdef GCWINNT
  
#else
  /* the monsters of the world */
#endif
  for (i = 0; i < 40; i++) {
    cur_monster = monster_record_by_world(VDA->plr.map_world, i);
    if (oltinarea2(usrnum, cur_monster->map_row, cur_monster->map_col,
                   cur_monster->map_world) &&
        cur_monster->invis_time == 0) {
      r = cur_monster->map_row - row;
      c = cur_monster->map_col - col;
      if (r < -12) {
        r += 48;
      }
      if (r > 11) {
        r -= 48;
      }
      if (c < -40) {
        c += 158;
      }
      if (c > 39) {
        c -= 158;
      }
      r += 12;
      c += 40;
      if (r >= 0 && r <= 22 && c >= 0 && c <= 79) {
        screen[r][c] = 90;
      }
    }
  }
  prfmsg(CLEAR);
  prfmsg(WHITE);
#ifdef GCWINNT
  
  if ((VDA->plr.on_horse == 0 && VDA->plr.on_boat == 0)) { screen[12][40] = foot_symbol; } else { screen[12][40] = horse_symbol; }
  
#else
  /* the caster is shown as the yorcha or the yorhor character */
  screen[12][40] = (VDA->plr.on_horse == 0 && VDA->plr.on_boat == 0)
                       ? foot_symbol
                       : horse_symbol;
  /* send the window, changing the colour with the character */
#endif
  color = 7;
  for (i = 0; i < 23; i++) {
    prfmsg(PRNMAP2, i);
    for (j = 0; j < 80; j++) {
      ch = screen[i][j];
      if (i == 12 && j == 40) {
        if (color != 6) {
          prf("\x1b[36m");
        }
        color = 6;
      } else if (ch > '@' && ch < '[') {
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
                 ch == 127 || ch == 232 || ch == 234 || ch == 156) {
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
      prf("%c", screen[i][j]);
    }
    outprf(usrnum);
    clrprf();
  }
  prf("\x1b[37m");
  outprf(usrnum);
  clrprf();
  prfmsg(usrptr->substt = PEER);
  outprf(usrnum);
  clrprf();
  return (0);
}

#ifdef GCWINNT
/*
The SUMMON spell: calls up a monster.  A monster number is picked at random, 0
to 24 (rand()*25/32768).  The monsters of the caster's world are searched from
that slot number up to 39 and then from 0 up to the pick, for one that is not
alive (monster.hostile is 0), is not at the map's corner (monster.map_row and
monster.map_col not both 0) and fights nobody (monster.target is -9999).  If
one is found oltconjure is called with the pick (a defect of the original: the
slot found is not what is passed, the pick is).  If there is none the caster
is told that nothing happened.
*/
/* The SUMMON spell: calls up a monster. */
SHORT cast_summon(          
                SHORT unum)
#else
/*
The SUMMON spell: calls up a monster.  A monster number is picked at random, 0
to 24 (rand()*25/32768).  The monsters of the caster's world are searched from
that slot number up to 39 and then from 0 up to the pick, for one that is not
alive (monster.hostile is 0), is not at the map's corner (monster.map_row and
monster.map_col not both 0) and fights nobody (monster.target is -9999).  If
one is found oltconjure is called with the pick (a defect of the original: the
slot found is not what is passed, the pick is).  If there is none the caster
is told that nothing happened.
*/
/* The SUMMON spell: calls up a monster. */
int cast_summon(          /* the spell SUMMON                     */
                int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT n; 
  SHORT i; 
#else
  int n; /* the random monster number    */
  int i; /* the monster slot searched    */
#endif

#ifdef GCWINNT
  n = (random(25));
#else
  n = (int)((long)rand() * 25 / 32768L);
#endif
  for (i = n; i < 40; i++) {
    cur_monster = monster_record_by_world(VDA->plr.map_world, i);
    if (cur_monster->hostile == 0 &&
        (cur_monster->map_row != 0 || cur_monster->map_col != 0) &&
        cur_monster->target == -9999) {
      oltconjure(n);
      return (0);
    }
  }
  for (i = 0; i < n; i++) {
    cur_monster = monster_record_by_world(VDA->plr.map_world, i);
    if (cur_monster->hostile == 0 &&
        (cur_monster->map_row != 0 || cur_monster->map_col != 0) &&
        cur_monster->target == -9999) {
      oltconjure(n);
      return (0);
    }
  }
  oltprnmsg(unum, "Nothing happened!");
  return (0);
}

#ifdef GCWINNT
/*
The DISABLE spell: takes two thirds of the hit points of the one the caster
fights.  If it is a player (vda.opponent is not negative) his hit points
(player.hit_points, a long) are cut to a third, the new hit points are shown
to him and he is told who cast the spell at him.  If it is a monster (minus
the slot, minus 1) its hit points (monster.hit_points, a long) are cut to a
third.  The caster is told how many hit points the spell took.
*/
/* The DISABLE spell: takes two thirds of the hit points of the one the
 * caster fights. */
SHORT cast_disable(          /* the spell DISABLE                    */
                 SHORT unum) /*   the caster                         */
#else
/*
The DISABLE spell: takes two thirds of the hit points of the one the caster
fights.  If it is a player (vda.opponent is not negative) his hit points
(player.hit_points, a long) are cut to a third, the new hit points are shown
to him and he is told who cast the spell at him.  If it is a monster (minus
the slot, minus 1) its hit points (monster.hit_points, a long) are cut to a
third.  The caster is told how many hit points the spell took.
*/
/* The DISABLE spell: takes two thirds of the hit points of the one the
 * caster fights. */
int cast_disable(          /* the spell DISABLE                    */
                 int unum) /*   the caster                         */
#endif
{
  long hp;    /* the hit points before        */
  long taken; /* the hit points taken         */

  if (VDA->opponent >= 0) {
    hp = VDAOF(VDA->opponent)->plr.hit_points;
    VDAOF(VDA->opponent)->plr.hit_points /= 3;
    taken = hp - VDAOF(VDA->opponent)->plr.hit_points;
    prfmsg(UPDHIT, l2as(VDAOF(VDA->opponent)->plr.hit_points));
    outprf(VDA->opponent);
    clrprf();
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "%s just cast a DISABLE spell at you!", VDA->plr.name);
    oltprnmsg(VDA->opponent, text_buf);
  } else {
    cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
    hp = cur_monster->hit_points;
    cur_monster->hit_points /= 3;
    taken = hp - cur_monster->hit_points;
  }
  setmem(text_buf, 100, 0);
  sprintf(text_buf, "Spell has been cast for %s hit points!", l2as(taken));
  oltprnmsg(unum, text_buf);
  return (0);
}

#ifdef GCWINNT
/*
The GREATCURE spell: the hit points (player.hit_points) of the one the caster
fights are set to his top hit points (player.max_hit_points), shown to him,
and he is told he feels a lot better.  The caster is told the spell is cast.
(sic) Unlike CURE the original does not test that the one fought is a player:
a negative vda.opponent (a monster) reaches the player records unchecked.
*/
/* Apply the Great Cure healing spell. */
SHORT cast_great_cure(          /* the spell GREATCURE                  */
                    SHORT unum) /*   the caster                         */
#else
/*
The GREATCURE spell: the hit points (player.hit_points) of the one the caster
fights are set to his top hit points (player.max_hit_points), shown to him,
and he is told he feels a lot better.  The caster is told the spell is cast.
(sic) Unlike CURE the original does not test that the one fought is a player:
a negative vda.opponent (a monster) reaches the player records unchecked.
*/
/* Apply the Great Cure healing spell. */
int cast_great_cure(          /* the spell GREATCURE                  */
                    int unum) /*   the caster                         */
#endif
{
  VDAOF(VDA->opponent)->plr.hit_points =
      VDAOF(VDA->opponent)->plr.max_hit_points;
  prfmsg(UPDHIT, l2as(VDAOF(VDA->opponent)->plr.hit_points));
  outprf(VDA->opponent);
  clrprf();
  oltprnmsg(VDA->opponent, "\x1b[35mYou feel a lot better now.");
  oltprnmsg(unum, "Spell is cast!");
  return (0);
}

#ifdef GCWINNT
/*
The UNSEEN spell: the caster becomes invisible.  His player word
player.invis_time is set to the option word option_words[7], the other
players' views are updated for the spot he stands on (oltupdoth with the same
place as old and new), he is told he vanished and sent the message INVIS.
*/
/* The UNSEEN spell: the caster becomes invisible. */
SHORT cast_unseen(          /* the spell UNSEEN                     */
                SHORT unum) /*   the caster                         */
#else
/*
The UNSEEN spell: the caster becomes invisible.  His player word
player.invis_time is set to the option word option_words[7], the other
players' views are updated for the spot he stands on (oltupdoth with the same
place as old and new), he is told he vanished and sent the message INVIS.
*/
/* The UNSEEN spell: the caster becomes invisible. */
int cast_unseen(          /* the spell UNSEEN                     */
                int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  unum = unum; /* (keeps the user number in SI) */
#endif
  VDA->plr.invis_time = option_words[7];
  oltupdoth(VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_row,
            VDA->plr.map_col, VDA->plr.map_world);
  oltprnmsg(unum, "You just vanished from everyones sight!");
  prfmsg(INVIS);
  outprf(unum);
  clrprf();
  return (0);
}

#ifdef GCWINNT
/*
The XRAY spell: for a caster (the number is not negative) the player word
player.xray_time is set to the option word option_words[8] and the map of his
world is redrawn.  The caster is told he can see through the walls.
*/
/* Apply the X-Ray visibility effect to the caster. */
SHORT cast_xray(          /* the spell XRAY                       */
              SHORT unum) /*   the caster                         */
#else
/*
The XRAY spell: for a caster (the number is not negative) the player word
player.xray_time is set to the option word option_words[8] and the map of his
world is redrawn.  The caster is told he can see through the walls.
*/
/* Apply the X-Ray visibility effect to the caster. */
int cast_xray(          /* the spell XRAY                       */
              int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  unum = unum; /* (keeps the user number in SI) */
#endif
  if (unum >= 0) {
    VDA->plr.xray_time = option_words[8];
    oltprnmap(VDA->plr.map_world);
  }
  oltprnmsg(unum, "You can now see through the walls!");
  return (0);
}

#ifdef GCWINNT
/*
The NEGATEMAGIC spell: strips the magic from the one being fought.  Cast at a
player (vda.opponent of the volatile record is not negative) the victim's word
player.magic_power is cleared, he is told his powers have drained away and the
caster is told "You just negated <name>'s magic!".  Cast at a monster
(vda.opponent is minus its slot, minus 1) the monster's monster.nospell_time
is set to 2 and the caster is told "You just negated the <monster>'s magic!".
The caster is left in fighting state (player.crime is 2).
*/
/* The NEGATEMAGIC spell: strips the magic from the one being fought. */
SHORT cast_negate_magic(          
                      SHORT unum)
#else
/*
The NEGATEMAGIC spell: strips the magic from the one being fought.  Cast at a
player (vda.opponent of the volatile record is not negative) the victim's word
player.magic_power is cleared, he is told his powers have drained away and the
caster is told "You just negated <name>'s magic!".  Cast at a monster
(vda.opponent is minus its slot, minus 1) the monster's monster.nospell_time
is set to 2 and the caster is told "You just negated the <monster>'s magic!".
The caster is left in fighting state (player.crime is 2).
*/
/* The NEGATEMAGIC spell: strips the magic from the one being fought. */
int cast_negate_magic(          /* take away the opponent's magic       */
                      int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  (void)unum; 
#endif
  if (VDA->opponent >= 0) {
    VDAOF(VDA->opponent)->plr.magic_power = 0;
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "%s just cast a NEGATEMAGIC spell at you!",
            VDA->plr.name);
    oltprnmsg(VDA->opponent, text_buf);
    oltprnmsg(VDA->opponent,
              "You suddenly feel drained of your magical powers!");
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "You just negated %s's magic!",
            VDAOF(VDA->opponent)->plr.name);
#ifdef GCWINNT
    oltprnmsg(unum, text_buf);
#endif
  } else {
    cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "You just negated the %s's magic!",
            monster_name[cur_monster->kind]);
    cur_monster->nospell_time = 2;
#ifdef GCWINNT
    oltprnmsg(unum, text_buf);
#endif
  }
#ifndef GCWINNT
  oltprnmsg(unum, text_buf);
#endif
  VDA->plr.crime = 2;
  return (0);
}

#ifdef GCWINNT
/*
The EXPLODE spell (the message says EXPLOSION): hurts everything in the
caster's area.  Everyone on line is told who cast it.  Every other player in
the game who is in the caster's area (oltinarea) loses 1 to 20 hit points
(player.hit_points, a long), is told his new hit points, the message and, when
his hit points have fallen to zero or below, that he has died (player.dead set
to 1).  Then the same blow, 1 to 20, is dealt to each of the forty monsters of
the world that are in the area; one whose hit points (monster.hit_points, a
long) fall to zero or below is removed from its place (monster.map_world
becomes -1, monster.dead is 1) and the map is updated.  The caster is told the
ground shakes and is left in fighting state (player.crime is 2).
*/
/* The EXPLODE spell (the message says EXPLOSION): hurts everything in the
 * caster's area. */
SHORT cast_explode(          
                 SHORT unum)
#else
/*
The EXPLODE spell (the message says EXPLOSION): hurts everything in the
caster's area.  Everyone on line is told who cast it.  Every other player in
the game who is in the caster's area (oltinarea) loses 1 to 20 hit points
(player.hit_points, a long), is told his new hit points, the message and, when
his hit points have fallen to zero or below, that he has died (player.dead set
to 1).  Then the same blow, 1 to 20, is dealt to each of the forty monsters of
the world that are in the area; one whose hit points (monster.hit_points, a
long) fall to zero or below is removed from its place (monster.map_world
becomes -1, monster.dead is 1) and the map is updated.  The caster is told the
ground shakes and is left in fighting state (player.crime is 2).
*/
/* The EXPLODE spell (the message says EXPLOSION): hurts everything in the
 * caster's area. */
int cast_explode(          /* damage everything in the area        */
                 int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

#ifdef GCWINNT
  
#else
  /* the message everyone on line is shown */
#endif
  setmem(text_buf, 100, 0);
  sprintf(text_buf, "%s just cast an EXPLOSION spell at everyone",
          VDA->plr.name);
  for (i = 0; i < nterms; i++) {
    if (oltingame(i)) {
      if (i != usrnum) {
#ifdef GCWINNT
        
#else
        /* the player is in the caster's area */
#endif
        if (oltinarea(unum, VDAOF(i)->plr.map_row, VDAOF(i)->plr.map_col,
                      VDAOF(i)->plr.map_world)) {
#ifdef GCWINNT
          
          VDAOF(i)->plr.hit_points -= (random(20)) + 1;
#else
          /* a blow of 1 to 20 hit points */
          VDAOF(i)->plr.hit_points -= (int)((long)rand() * 20 / 32768L) + 1;
#endif
          prfmsg(UPDHIT, l2as(VDAOF(i)->plr.hit_points));
          outprf(i);
          clrprf();
          oltprnmsg(i, text_buf);
          oltprnmsg(i, "The ground shakes furiously beneath you!");
#ifdef GCWINNT
          
#else
          /* no hit points left: the player dies */
#endif
          if (VDAOF(i)->plr.hit_points <= 0) {
            VDAOF(i)->plr.dead = 1;
            oltprnmsg(i, "You have just died!");
          }
        }
      }
    }
  }
#ifdef GCWINNT
  
#else
  /* the same blow for each monster of the world that is in the area */
#endif
  for (i = 0; i < 40; i++) {
    cur_monster = monster_record_by_world(VDA->plr.map_world, i);
    if (oltinarea(unum, cur_monster->map_row, cur_monster->map_col,
                  cur_monster->map_world)) {
#ifdef GCWINNT
      cur_monster->hit_points -= (random(20)) + 1;
      
#else
      cur_monster->hit_points -= (int)((long)rand() * 20 / 32768L) + 1;
      /* the monster dies: take it off the map */
#endif
      if (cur_monster->hit_points <= 0) {
        cur_monster->map_world = -1;
        cur_monster->dead = 1;
        oltupdmon(cur_monster->map_row, cur_monster->map_col,
                  cur_monster->map_row, cur_monster->map_col,
                  cur_monster->map_world, cur_monster->number);
      }
    }
  }
#ifdef GCWINNT
  
#else
  /* the caster is told, then left fighting */
#endif
  oltprnmsg(unum, "The ground shakes furiously beneath you!");
  VDA->plr.crime = 2;
  return (0);
}

#ifdef GCWINNT
/*
The INVISIBLE spell: the caster's invisibility word (player.invis_time) is set
to the spell word option_words[9], the others around him are told he has moved
off the screen (oltupdoth with the same place as old and new), he is told he
has vanished, the message INVIS is sent and the redraw flag (vda.invis_shown)
is set.
*/
/* Make the caster temporarily invisible. */
SHORT cast_invisible(          /* vanish from sight                    */
                   SHORT unum) /*   the caster                         */
#else
/*
The INVISIBLE spell: the caster's invisibility word (player.invis_time) is set
to the spell word option_words[9], the others around him are told he has moved
off the screen (oltupdoth with the same place as old and new), he is told he
has vanished, the message INVIS is sent and the redraw flag (vda.invis_shown)
is set.
*/
/* Make the caster temporarily invisible. */
int cast_invisible(          /* vanish from sight                    */
                   int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  unum = unum; /* (keeps the user number in SI) */
#endif
  VDA->plr.invis_time = option_words[9];
  oltupdoth(VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_row,
            VDA->plr.map_col, VDA->plr.map_world);
  oltprnmsg(unum, "You just vanished from everyones sight!");
  prfmsg(INVIS);
  outprf(unum);
  clrprf();
  VDA->invis_shown = 1;
  return (0);
}

#ifdef GCWINNT
/*
The BOLT spell: the same as FIREBALL with spell number 28 for a monster.  A
player's bolt is a hit with the spell (vda.spell_num of the volatile record)
on the square in front of the caster (direction vda.choice), through oltkill;
if the one fought is a monster the direction turns two quarters and oltatkbak
lets it strike back, and the player is left in fighting state (player.crime is
2).  A monster's bolt is oltkill from the monster's own place in a direction
chosen by oltmoncha, with spell 28; afterwards the monster record is fetched
again for the monster slot.
*/
/* The BOLT spell: the same as FIREBALL with spell number 28 for a monster. */
SHORT cast_bolt(          /* bolt cast by a player or monster     */
              SHORT unum) /*   the caster                         */
#else
/*
The BOLT spell: the same as FIREBALL with spell number 28 for a monster.  A
player's bolt is a hit with the spell (vda.spell_num of the volatile record)
on the square in front of the caster (direction vda.choice), through oltkill;
if the one fought is a monster the direction turns two quarters and oltatkbak
lets it strike back, and the player is left in fighting state (player.crime is
2).  A monster's bolt is oltkill from the monster's own place in a direction
chosen by oltmoncha, with spell 28; afterwards the monster record is fetched
again for the monster slot.
*/
/* The BOLT spell: the same as FIREBALL with spell number 28 for a monster. */
int cast_bolt(          /* bolt cast by a player or monster     */
              int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT dir; /* the direction the monster picks */
#else
  int dir; /* the direction the monster picks */
#endif

  if (unum >= 0) {
    oltkill(unum, VDAOF(unum)->plr.map_row, VDAOF(unum)->plr.map_col,
            VDAOF(unum)->plr.map_world, VDA->choice, VDA->spell_num);
    if (VDA->opponent < 0) {
      cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
      VDA->choice += 2;
      if (VDA->choice > 3) {
        VDA->choice -= 4;
      }
      oltatkbak(usrnum, VDA->choice);
    }
    VDA->plr.crime = 2;
  } else {
    dir = oltmoncha();
    oltkill(unum, cur_monster->map_row, cur_monster->map_col,
            cur_monster->map_world, dir, 28);
    cur_monster = monster_record_by_slot(-(unum + 1));
  }
  return (0);
}

#ifdef GCWINNT
/*
The PARALYZE spell.  Cast by a player at a player, the victim's word
player.paralyze_time is set to the spell word option_words[10], he is told who
cast it and the caster is told "You just paralyzed <name>."  Cast by a player
at a monster the monster's monster.paralyze_time takes the spell word and the
caster is told "You just paralyzed the <monster>.", and the caster is left in
fighting state (player.crime is 2).  Cast by a monster (user number negative)
at a player (monster.target not negative) the player's player.paralyze_time is
set and he is told "The <monster> just cast a PARALYZE spell at you!"; at
another monster the target's monster.paralyze_time is set and the monster
record is fetched again for the caster.
*/
/* The PARALYZE spell. */
SHORT cast_paralyze(          
                  SHORT unum)
#else
/*
The PARALYZE spell.  Cast by a player at a player, the victim's word
player.paralyze_time is set to the spell word option_words[10], he is told who
cast it and the caster is told "You just paralyzed <name>."  Cast by a player
at a monster the monster's monster.paralyze_time takes the spell word and the
caster is told "You just paralyzed the <monster>.", and the caster is left in
fighting state (player.crime is 2).  Cast by a monster (user number negative)
at a player (monster.target not negative) the player's player.paralyze_time is
set and he is told "The <monster> just cast a PARALYZE spell at you!"; at
another monster the target's monster.paralyze_time is set and the monster
record is fetched again for the caster.
*/
/* The PARALYZE spell. */
int cast_paralyze(          /* freeze the opponent                  */
                  int unum) /*   the caster                         */
#endif
{
  if (unum >= 0) {
#ifdef GCWINNT
    
#else
    /* a player is casting: at a player or at a monster */
#endif
    if (VDA->opponent >= 0) {
#ifdef GCWINNT
      
#else
      /* the victim is paralyzed and told who did it */
#endif
      VDAOF(VDA->opponent)->plr.paralyze_time = option_words[10];
      setmem(text_buf, 100, 0);
      sprintf(text_buf, "%s just cast a PARALYZE spell at you!", VDA->plr.name);
      oltprnmsg(VDA->opponent, text_buf);
      setmem(text_buf, 100, 0);
      sprintf(text_buf, "You just paralyzed %s.",
              VDAOF(VDA->opponent)->plr.name);
#ifdef GCWINNT
      oltprnmsg(unum, text_buf);
#endif
    } else {
#ifdef GCWINNT
      
#else
      /* the monster fought is paralyzed */
#endif
      cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
      cur_monster->paralyze_time = option_words[10];
      setmem(text_buf, 100, 0);
      sprintf(text_buf, "You just paralyzed the %s.",
              monster_name[cur_monster->kind]);
#ifdef GCWINNT
      oltprnmsg(unum, text_buf);
#endif
    }
#ifndef GCWINNT
    /* the caster hears what he did and is left fighting */
    oltprnmsg(unum, text_buf);
#endif
    VDA->plr.crime = 2;
  } else {
#ifdef GCWINNT
    
#else
    /* a monster is casting; its target is the monster's monster.target
     */
#endif
    if (cur_monster->target >= 0) {
      VDAOF(cur_monster->target)->plr.paralyze_time = option_words[10];
      setmem(text_buf, 100, 0);
      sprintf(text_buf, "The %s just cast a PARALYZE spell at you!",
              monster_name[cur_monster->kind]);
      oltprnmsg(cur_monster->target, text_buf);
    } else {
#ifdef GCWINNT
      
#else
      /* the target is a monster: paralyze it, then fetch the
         caster's own record again */
#endif
      cur_monster = monster_record_by_slot(-(cur_monster->target + 1));
      cur_monster->paralyze_time = option_words[10];
      cur_monster = monster_record_by_slot(-(unum + 1));
    }
  }
  return (0);
}

#ifdef GCWINNT
/*
The STEAL spell: only when it is cast with a negative user number (the number
of a monster) the volatile record's player.crime of the current user is set to
1; for a player nothing happens here, the real stealing is done by the
stealing routines.
*/
/* Resolve the Steal spell. */
SHORT cast_steal(          
               SHORT unum)
#else
/*
The STEAL spell: only when it is cast with a negative user number (the number
of a monster) the volatile record's player.crime of the current user is set to
1; for a player nothing happens here, the real stealing is done by the
stealing routines.
*/
/* Resolve the Steal spell. */
int cast_steal(          /* ready the caster to steal            */
               int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  if (unum >= 0) return 0;
  {
#else
  if (unum < 0) {
#endif
    VDA->plr.crime = 1;
  }
  return (0);
}

#ifdef GCWINNT
/*
The DISCLOSE spell: the flag vda.see_hidden of the volatile record is raised
while the map of the caster's world is drawn (so that the hidden are shown)
and put back to 0 afterwards; the caster is told the spell has been cast.
*/
/* Reveal hidden features with the Disclose spell. */
SHORT cast_disclose(          /* show what is hidden                  */
                  SHORT unum) /*   the caster                         */
#else
/*
The DISCLOSE spell: the flag vda.see_hidden of the volatile record is raised
while the map of the caster's world is drawn (so that the hidden are shown)
and put back to 0 afterwards; the caster is told the spell has been cast.
*/
/* Reveal hidden features with the Disclose spell. */
int cast_disclose(          /* show what is hidden                  */
                  int unum) /*   the caster                         */
#endif
{
  VDA->see_hidden = 1;
  oltprnmap(VDA->plr.map_world);
  VDA->see_hidden = 0;
  oltprnmsg(unum, "Spell has been cast!");
  return (0);
}

#ifdef GCWINNT
/*
The CHARM spell: makes the monster being fought good.  Against a player the
caster is only told that the target is already a good character.  Against a
monster its monster.hostile (alive/evil) is set to 0 and its target
monster.target to -9999 (nobody), and the caster is told "You just changed the
<monster>'s allignment to GOOD!".
*/
/* The CHARM spell: makes the monster being fought good. */
SHORT cast_charm(          
               SHORT unum)
#else
/*
The CHARM spell: makes the monster being fought good.  Against a player the
caster is only told that the target is already a good character.  Against a
monster its monster.hostile (alive/evil) is set to 0 and its target
monster.target to -9999 (nobody), and the caster is told "You just changed the
<monster>'s allignment to GOOD!".
*/
/* The CHARM spell: makes the monster being fought good. */
int cast_charm(          /* turn a monster good                  */
               int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  unum = unum; 
#endif
  if (VDA->opponent >= 0) {
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "%s is already a good character, you wasted a spell!",
            VDAOF(VDA->opponent)->plr.name);
#ifdef GCWINNT
    oltprnmsg(unum, text_buf);
#endif
  } else {
    cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
    cur_monster->hostile = 0;
    cur_monster->target = -9999;
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "You just changed the %s's allignment to GOOD!",
            monster_name[cur_monster->kind]);
#ifdef GCWINNT
    oltprnmsg(unum, text_buf);
#endif
  }
#ifndef GCWINNT
  oltprnmsg(unum, text_buf);
#endif
  return (0);
}

#ifdef GCWINNT
/*
The SEEN spell (the message says VISIBLE): makes the caster, or the monster
casting it, visible again.  Everyone who is in the game, is invisible
(player.invis_time not 0) and is not the caster has his invisibility word
cleared, is sent the message UNINVIS and is told who cast it.  Then the hidden
word (monster.invis_time) of each of the forty monsters of the world is
cleared.  A player caster has the map of his world redrawn and is told the
spell has been cast; a monster caster has its record fetched again for its
slot.
*/
/* The SEEN spell (the message says VISIBLE): makes the caster, or the
 * monster casting it, visible again. */
SHORT cast_seen(          /* make everybody visible               */
              SHORT unum) /*   the caster                         */
#else
/*
The SEEN spell (the message says VISIBLE): makes the caster, or the monster
casting it, visible again.  Everyone who is in the game, is invisible
(player.invis_time not 0) and is not the caster has his invisibility word
cleared, is sent the message UNINVIS and is told who cast it.  Then the hidden
word (monster.invis_time) of each of the forty monsters of the world is
cleared.  A player caster has the map of his world redrawn and is told the
spell has been cast; a monster caster has its record fetched again for its
slot.
*/
/* The SEEN spell (the message says VISIBLE): makes the caster, or the
 * monster casting it, visible again. */
int cast_seen(          /* make everybody visible               */
              int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT i;
  SHORT world; /* the world the caster is in */
#else
  int i;
  int world; /* the world the caster is in */
#endif

  /* the message each invisible player is shown */
  setmem(text_buf, 100, 0);
  if (unum >= 0) {
    sprintf(text_buf, "%s just cast a VISIBLE spell, you can now be seen!",
            VDA->plr.name);
  } else {
    sprintf(text_buf, "The %s just cast a VISIBLE spell, you can now be seen!",
            monster_name[cur_monster->kind]);
  }
  /* tell every invisible player but the caster that he can be seen */
  for (i = 0; i < nterms; i++) {
    if (oltingame(i) && VDAOF(i)->plr.invis_time != 0 && i != unum) {
      VDAOF(i)->plr.invis_time = 0;
      prfmsg(UNINVIS);
      outprf(i);
      clrprf();
      oltprnmsg(i, text_buf);
    }
  }
  /* the monsters of the caster's world are no longer hidden */
  world = (unum < 0) ? cur_monster->map_world : VDA->plr.map_world;
  for (i = 0; i < 40; i++) {
    cur_monster = monster_record_by_world(world, i);
    if (cur_monster->invis_time != 0) {
      cur_monster->invis_time = 0;
    }
  }
  /* a monster caster gets its own record back; a player sees the map */
  if (unum < 0) {
    cur_monster = monster_record_by_slot(-(unum + 1));
  } else {
    oltprnmap(VDA->plr.map_world);
    oltprnmsg(unum, "Spell has been cast!");
  }
  return (0);
}

#ifdef GCWINNT
/*
The CRAZY spell.  Cast at a player (vda.opponent of the volatile record, the
user number of the one fought, is not negative) it does nothing and says so.
Cast at a monster (the number is minus the monster slot, minus 1) the
monster's monster.confuse_time takes the value of the spell word
option_words[11] ("confused") and the caster is told.
*/
/* The CRAZY spell. */
SHORT cast_crazy(          
               SHORT unum)
#else
/*
The CRAZY spell.  Cast at a player (vda.opponent of the volatile record, the
user number of the one fought, is not negative) it does nothing and says so.
Cast at a monster (the number is minus the monster slot, minus 1) the
monster's monster.confuse_time takes the value of the spell word
option_words[11] ("confused") and the caster is told.
*/
/* The CRAZY spell. */
int cast_crazy(          /* confuse the monster being fought     */
               int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  unum = unum; 
#endif
  if (VDA->opponent >= 0) {
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "That spell has no affect on %s!",
            VDAOF(VDA->opponent)->plr.name);
#ifdef GCWINNT
    oltprnmsg(unum, text_buf);
#endif
  } else {
    cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
    cur_monster->confuse_time = option_words[11];
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "You just confused the %s",
            monster_name[cur_monster->kind]);
#ifdef GCWINNT
    oltprnmsg(unum, text_buf);
#endif
  }
#ifndef GCWINNT
  oltprnmsg(unum, text_buf);
#endif
  return (0);
}

#ifdef GCWINNT
/*
The FIRESTORM spell: a hit with the spell (vda.spell_num of the volatile
record) on the square in front of the caster (direction vda.choice), through
oltkill.  If the one fought is a monster the direction turns two quarters (the
monster hits back from the other side) and oltatkbak lets it strike back.  The
player is left in fighting state (player.crime is 2).
*/
/* Cast Firestorm across the area in front of the caster. */
SHORT cast_firestorm(          /* fire spell at what is ahead          */
                   SHORT unum) /*   the caster                         */
#else
/*
The FIRESTORM spell: a hit with the spell (vda.spell_num of the volatile
record) on the square in front of the caster (direction vda.choice), through
oltkill.  If the one fought is a monster the direction turns two quarters (the
monster hits back from the other side) and oltatkbak lets it strike back.  The
player is left in fighting state (player.crime is 2).
*/
/* Cast Firestorm across the area in front of the caster. */
int cast_firestorm(          /* fire spell at what is ahead          */
                   int unum) /*   the caster                         */
#endif
{
  oltkill(unum, VDAOF(unum)->plr.map_row, VDAOF(unum)->plr.map_col,
          VDAOF(unum)->plr.map_world, VDA->choice, VDA->spell_num);
  if (VDA->opponent < 0) {
    cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
    VDA->choice += 2;
    if (VDA->choice > 3) {
      VDA->choice -= 4;
    }
    oltatkbak(usrnum, VDA->choice);
  }
  VDA->plr.crime = 2;
  return (0);
}

#ifdef GCWINNT
/*
The BLIZZARD spell: the same as FIRESTORM, only the spell number
(vda.spell_num) differs.
*/
SHORT cast_blizzard(          /* ice spell at what is ahead           */
                  SHORT unum) /*   the caster                         */
#else
/*
The BLIZZARD spell: the same as FIRESTORM, only the spell number
(vda.spell_num) differs.
*/
int cast_blizzard(          /* ice spell at what is ahead           */
                  int unum) /*   the caster                         */
#endif
{
  oltkill(unum, VDAOF(unum)->plr.map_row, VDAOF(unum)->plr.map_col,
          VDAOF(unum)->plr.map_world, VDA->choice, VDA->spell_num);
  if (VDA->opponent < 0) {
    cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
    VDA->choice += 2;
    if (VDA->choice > 3) {
      VDA->choice -= 4;
    }
    oltatkbak(usrnum, VDA->choice);
  }
  VDA->plr.crime = 2;
  return (0);
}

#ifdef GCWINNT
/*
The MASSPROTECT spell (spell table entry SAVEALL).  Everyone on line is told
who cast it.  Every player in the caster's area (and the caster himself) whose
armour boost (player.armor_boost) is not yet 10 gets it raised by one and is
told his armour is more protective.  Then the same is done for the forty
monsters of the world: those in the area get their monster.armor_boost raised,
up to 10.
*/
/* The MASSPROTECT spell (spell table entry SAVEALL). */
SHORT cast_save_all(          
                  SHORT unum)
#else
/*
The MASSPROTECT spell (spell table entry SAVEALL).  Everyone on line is told
who cast it.  Every player in the caster's area (and the caster himself) whose
armour boost (player.armor_boost) is not yet 10 gets it raised by one and is
told his armour is more protective.  Then the same is done for the forty
monsters of the world: those in the area get their monster.armor_boost raised,
up to 10.
*/
/* The MASSPROTECT spell (spell table entry SAVEALL). */
int cast_save_all(          /* raise the armour of all in the area  */
                  int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  setmem(text_buf, 100, 0);
  sprintf(text_buf, "%s just cast a MASSPROTECT spell at everyone!",
          VDA->plr.name);
  for (i = 0; i < nterms; i++) {
    if (oltingame(i)) {
      if (oltinarea(unum, VDAOF(i)->plr.map_row, VDAOF(i)->plr.map_col,
                    VDAOF(i)->plr.map_world) ||
          i == unum) {
        if (VDAOF(i)->plr.armor_boost != 10) {
#ifdef GCWINNT
          VDAOF(i)->plr.armor_boost += 1L;
#else
          VDAOF(i)->plr.armor_boost++;
#endif
          oltprnmsg(i, text_buf);
          oltprnmsg(i, "Your armor is now more protective");
        }
      }
    }
  }
  for (i = 0; i < 40; i++) {
    cur_monster = monster_record_by_world(VDA->plr.map_world, i);
    if (oltinarea(unum, cur_monster->map_row, cur_monster->map_col,
                  cur_monster->map_world)) {
      if (cur_monster->armor_boost != 10) {
#ifdef GCWINNT
        cur_monster->armor_boost += 1L;
#else
        cur_monster->armor_boost++;
#endif
      }
    }
  }
  oltprnmsg(unum, "Spell has been cast!");
  return (0);
}

#ifdef GCWINNT
/*
The HURRICANE spell: the same as FIRESTORM with its own spell number.
*/
SHORT cast_hurricane(          /* wind spell at what is ahead          */
                   SHORT unum) /*   the caster                         */
#else
/*
The HURRICANE spell: the same as FIRESTORM with its own spell number.
*/
int cast_hurricane(          /* wind spell at what is ahead          */
                   int unum) /*   the caster                         */
#endif
{
  oltkill(unum, VDAOF(unum)->plr.map_row, VDAOF(unum)->plr.map_col,
          VDAOF(unum)->plr.map_world, VDA->choice, VDA->spell_num);
  if (VDA->opponent < 0) {
    cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
    VDA->choice += 2;
    if (VDA->choice > 3) {
      VDA->choice -= 4;
    }
    oltatkbak(usrnum, VDA->choice);
  }
  VDA->plr.crime = 2;
  return (0);
}

#ifdef GCWINNT
/*
The SCARE spell.  It does nothing to a player.  A monster that is alive
(monster.hostile is 1; "evil") is killed on the spot: monster.dead (dead)
becomes 1, oltdedall removes it from the screens and its world number
(monster.map_world) becomes -1.  Any other monster is "not evil".
*/
/* The SCARE spell. */
SHORT cast_scare(          /* make an evil monster vanish          */
               SHORT unum) /*   the caster                         */
#else
/*
The SCARE spell.  It does nothing to a player.  A monster that is alive
(monster.hostile is 1; "evil") is killed on the spot: monster.dead (dead)
becomes 1, oltdedall removes it from the screens and its world number
(monster.map_world) becomes -1.  Any other monster is "not evil".
*/
/* The SCARE spell. */
int cast_scare(          /* make an evil monster vanish          */
               int unum) /*   the caster                         */
#endif
{
  if (VDA->opponent >= 0) {
    setmem(text_buf, 100, 0);
    sprintf(text_buf, "That spell has no affect on %s",
            VDAOF(VDA->opponent)->plr.name);
    oltprnmsg(unum, text_buf);
  } else {
    cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
    if (cur_monster->hostile == 1) {
      cur_monster->dead = 1;
      oltdedall(VDA->opponent, cur_monster->map_row, cur_monster->map_col,
                cur_monster->map_world);
      cur_monster->map_world = -1;
      oltprnmsg(unum, "Monster has vanished!");
    } else {
      oltprnmsg(unum, "That monster is not evil!");
    }
  }
  return (0);
}

#ifdef GCWINNT
/*
The TELEPORT spell: the caster is moved to the nearest port of his world
(the distance is the square root of the sum of the squares of the row and
column differences; ports with no row or no column are skipped, and a port
less than 9999 away is taken).  The other players are told of the
move (oltupdoth), the detail list and the map are redrawn.
*/
/* Move the caster to the nearest port. */
SHORT cast_teleport(          /* jump to the nearest port             */
                  SHORT unum) /*   the caster                         */
#else
/*
The TELEPORT spell: the caster is moved to the nearest port of his world
(the distance is the square root of the sum of the squares of the row and
column differences; ports with no row or no column are skipped, and a port
less than 9999 away is taken).  The other players are told of the
move (oltupdoth), the detail list and the map are redrawn.
*/
/* Move the caster to the nearest port. */
int cast_teleport(          /* jump to the nearest port             */
                  int unum) /*   the caster                         */
#endif
{
#ifndef GCWINNT
  int i;
#endif
  float dist; /* distance to the candidate destination */
  float best; /* shortest port distance found so far */
#ifdef GCWINNT
  SHORT bi; /* index of the closest port found so far */
  SHORT orow; /* row before teleporting */
  SHORT ocol; /* column before teleporting */
  SHORT i;
#else
  int bi; /* index of the closest port found so far */
  int orow; /* row before teleporting */
  int ocol; /* column before teleporting */
#endif

  /* load the ports of his world (world player.map_world, row
     player.map_row, column player.map_col) */
  oltgetpor(VDA->plr.map_world);
  bi = -1;
  best = 9999;
  for (i = 0; i < 20; i++) {
    if (world_ports[i].row != 0 && world_ports[i].col != 0) {
      dist = sqrt((world_ports[i].row - VDA->plr.map_row) *
                      (world_ports[i].row - VDA->plr.map_row) +
                  (world_ports[i].col - VDA->plr.map_col) *
                      (world_ports[i].col - VDA->plr.map_col));
      if (dist < best) {
        best = dist;
        bi = i;
      }
    }
  }
  /* go to the nearest port and tell the others where he was and is */
  orow = VDA->plr.map_row;
  ocol = VDA->plr.map_col;
  VDA->plr.map_row = world_ports[bi].row;
  VDA->plr.map_col = world_ports[bi].col;
  oltupdoth(orow, ocol, VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world);
  /* redraw his detail list and the map */
  oltsetdet();
  oltprnmap(VDA->plr.map_world);
  oltprnmsg(unum, "You feel kind of disoriented!");
  return (0);
}

#ifdef GCWINNT
/*
The KILL spell: the same as FIRESTORM with its own spell number.
*/
SHORT cast_kill(          /* death spell at what is ahead         */
              SHORT unum) /*   the caster                         */
#else
/*
The KILL spell: the same as FIRESTORM with its own spell number.
*/
int cast_kill(          /* death spell at what is ahead         */
              int unum) /*   the caster                         */
#endif
{
  oltkill(unum, VDAOF(unum)->plr.map_row, VDAOF(unum)->plr.map_col,
          VDAOF(unum)->plr.map_world, VDA->choice, VDA->spell_num);
  if (VDA->opponent < 0) {
    cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
    VDA->choice += 2;
    if (VDA->choice > 3) {
      VDA->choice -= 4;
    }
    oltatkbak(usrnum, VDA->choice);
  }
  VDA->plr.crime = 2;
  return (0);
}

#ifdef GCWINNT
/*
The HIDEALL spell (spell table entry 42, "INVISIBLE" in the messages).
Everyone in the caster's area, the caster included, who is not already
invisible (player.invis_time of the player record is 0) is made invisible:
player.invis_time becomes the value the main object keeps in option_words[12].
Anybody else in the area is told who cast it (the text is built in text_buf
first), and everyone made invisible is told they have vanished.  Every player
on line then has the made-invisible player taken off his map: his detail
number is dropped from the viewer's list and the map square is redrawn
(oltprnmpp).  The same is done for the forty monsters of the world that are in
the area and not yet hidden (monster.invis_time is 0): monster.invis_time is
set from the same word, and every player who has the monster in his detail
list (the detail number is -(monster.number + 1)) loses it and has the map
square redrawn.  Finally the caster's flag vda.invis_shown is set (the screen
needs a redraw) and the INVIS message is shown.
*/
/* The HIDEALL spell (spell table entry 42, "INVISIBLE" in the messages). */
SHORT cast_hide_all(          /* make everybody in the area invisible */
                  SHORT unum) /*   the caster                         */
#else
/*
The HIDEALL spell (spell table entry 42, "INVISIBLE" in the messages).
Everyone in the caster's area, the caster included, who is not already
invisible (player.invis_time of the player record is 0) is made invisible:
player.invis_time becomes the value the main object keeps in option_words[12].
Anybody else in the area is told who cast it (the text is built in text_buf
first), and everyone made invisible is told they have vanished.  Every player
on line then has the made-invisible player taken off his map: his detail
number is dropped from the viewer's list and the map square is redrawn
(oltprnmpp).  The same is done for the forty monsters of the world that are in
the area and not yet hidden (monster.invis_time is 0): monster.invis_time is
set from the same word, and every player who has the monster in his detail
list (the detail number is -(monster.number + 1)) loses it and has the map
square redrawn.  Finally the caster's flag vda.invis_shown is set (the screen
needs a redraw) and the INVIS message is shown.
*/
/* The HIDEALL spell (spell table entry 42, "INVISIBLE" in the messages). */
int cast_hide_all(          /* make everybody in the area invisible */
                  int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT i; /* user, then monster number            */
  SHORT j; /* user whose map is redrawn            */
  SHORT x; /* screen row of the square to redraw   */
  SHORT y; /* screen column of the square          */
#else
  int i; /* user, then monster number            */
  int j; /* user whose map is redrawn            */
  int x; /* screen row of the square to redraw   */
  int y; /* screen column of the square          */
#endif

  setmem(text_buf, 100, 0);
  sprintf(text_buf, "%s just cast an INVISIBLE spell at everyone!",
          VDA->plr.name);
  /* the players in the area */
  for (i = 0; i < nterms; i++) {
    if (oltingame(i)) {
      if (oltinarea(unum, VDAOF(i)->plr.map_row, VDAOF(i)->plr.map_col,
                    VDAOF(i)->plr.map_world) ||
          i == unum) {
        if (VDAOF(i)->plr.invis_time == 0) {
          VDAOF(i)->plr.invis_time = option_words[12];
          if (i != unum) {
            oltprnmsg(i, text_buf);
          }
          oltprnmsg(i, "You have just vanished from everyones sight!");
          /* take him off every player's map */
          for (j = 0; j < nterms; j++) {
            if (oltingame(j)) {
              if (oltindet(j, i)) {
                oltdeldet(j, i);
              }
              x = VDAOF(i)->plr.map_row - VDAOF(j)->plr.map_row + 11;
              y = VDAOF(i)->plr.map_col - VDAOF(j)->plr.map_col + 38;
              oltprnmpp(j, VDAOF(i)->plr.map_world, VDAOF(i)->plr.map_row,
                        VDAOF(i)->plr.map_col, x, y);
            }
          }
        }
      }
    }
  }
  /* the monsters of the world in the area */
  for (i = 0; i < 40; i++) {
    cur_monster = monster_record_by_world(VDA->plr.map_world, i);
    if (oltinarea(unum, cur_monster->map_row, cur_monster->map_col,
                  cur_monster->map_world)) {
      if (cur_monster->invis_time == 0) {
        cur_monster->invis_time = option_words[12];
        for (j = 0; j < nterms; j++) {
          if (oltingame(j)) {
            if (oltindet(j, -(cur_monster->number + 1))) {
              oltdeldet(j, -(cur_monster->number + 1));
              x = cur_monster->map_row - VDAOF(j)->plr.map_row + 11;
              y = cur_monster->map_col - VDAOF(j)->plr.map_col + 38;
              oltprnmpp(j, cur_monster->map_world, cur_monster->map_row,
                        cur_monster->map_col, x, y);
            }
          }
        }
      }
    }
  }
  VDA->invis_shown = 1;
  prfmsg(INVIS);
  outprf(unum);
  clrprf();
  return (0);
}

#ifdef GCWINNT
/*
The SWEARALL spell (spell table entry 43, "CURSE" in the messages).  Everyone
on line is told who cast it.  Every player in the area (the caster is not
singled out here) is told, and his armour boost (player.armor_boost of the
player record) goes down by one unless it is already at -10, where he is told
it has no effect.  Then the monsters of the world in the area lose one point
of their monster.armor_boost the same way, down to -10.  The caster is told
the spell was cast.
*/
/* The SWEARALL spell (spell table entry 43, "CURSE" in the messages). */
SHORT cast_swear_all(          
                   SHORT unum)
#else
/*
The SWEARALL spell (spell table entry 43, "CURSE" in the messages).  Everyone
on line is told who cast it.  Every player in the area (the caster is not
singled out here) is told, and his armour boost (player.armor_boost of the
player record) goes down by one unless it is already at -10, where he is told
it has no effect.  Then the monsters of the world in the area lose one point
of their monster.armor_boost the same way, down to -10.  The caster is told
the spell was cast.
*/
/* The SWEARALL spell (spell table entry 43, "CURSE" in the messages). */
int cast_swear_all(          /* curse everybody in the area          */
                   int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT i; 
#else
  int i; /* user, then monster number            */
#endif

  setmem(text_buf, 100, 0);
  sprintf(text_buf, "%s just cast a CURSE spell at everyone!", VDA->plr.name);
#ifdef GCWINNT
  
#else
  /* the players in the area */
#endif
  for (i = 0; i < nterms; i++) {
    if (oltingame(i)) {
      if (oltinarea(unum, VDAOF(i)->plr.map_row, VDAOF(i)->plr.map_col,
                    VDAOF(i)->plr.map_world)) {
        oltprnmsg(i, text_buf);
        if (VDAOF(i)->plr.armor_boost == -10) {
          oltprnmsg(i, "This has no effect on you!");
        } else {
#ifdef GCWINNT
          VDAOF(i)->plr.armor_boost -= 1L;
#else
          VDAOF(i)->plr.armor_boost--;
#endif
          oltprnmsg(i, "Your armor effectivness has been reduced!");
        }
      }
    }
  }
#ifdef GCWINNT
  
#else
  /* the monsters of the world in the area */
#endif
  for (i = 0; i < 40; i++) {
    cur_monster = monster_record_by_world(VDA->plr.map_world, i);
    if (oltinarea(unum, cur_monster->map_row, cur_monster->map_col,
                  cur_monster->map_world)) {
      if (cur_monster->armor_boost != -10) {
#ifdef GCWINNT
        cur_monster->armor_boost -= 1L;
#else
        cur_monster->armor_boost--;
#endif
      }
    }
  }
  oltprnmsg(unum, "Spell has been cast!");
  return (0);
}

#ifdef GCWINNT
/*
The WIZARDEYE spell: the caster gets the x-ray word (player.xray_time of the
player record) set to 999, so that he sees through walls, and his map is
redrawn.
*/
/* Give the caster the ability to see through walls. */
SHORT cast_wizard_eye(          /* see through walls                    */
                    SHORT unum) /*   the caster                         */
#else
/*
The WIZARDEYE spell: the caster gets the x-ray word (player.xray_time of the
player record) set to 999, so that he sees through walls, and his map is
redrawn.
*/
/* Give the caster the ability to see through walls. */
int cast_wizard_eye(          /* see through walls                    */
                    int unum) /*   the caster                         */
#endif
{
  VDA->plr.xray_time = 999;
  oltprnmap(VDA->plr.map_world);
  oltprnmsg(unum, "You can now see through walls forever!");
  return (0);
}

#ifdef GCWINNT
/*
The TORNADO spell: the same as BLIZZARD, with its own spell number.
*/
SHORT cast_tornado(          /* wind spell at what is ahead          */
                 SHORT unum) /*   the caster                         */
#else
/*
The TORNADO spell: the same as BLIZZARD, with its own spell number.
*/
int cast_tornado(          /* wind spell at what is ahead          */
                 int unum) /*   the caster                         */
#endif
{
  oltkill(unum, VDAOF(unum)->plr.map_row, VDAOF(unum)->plr.map_col,
          VDAOF(unum)->plr.map_world, VDA->choice, VDA->spell_num);
  if (VDA->opponent < 0) {
    cur_monster = monster_record_by_slot(-(VDA->opponent + 1));
    VDA->choice += 2;
    if (VDA->choice > 3) {
      VDA->choice -= 4;
    }
    oltatkbak(usrnum, VDA->choice);
  }
  VDA->plr.crime = 2;
  return (0);
}

#ifdef GCWINNT
/*
The CHARMALL spell: every live ("evil", monster.hostile is 1) monster of the
world in the caster's area is made good: monster.hostile becomes 0 and who it
fights (monster.target) becomes -9999 (nobody).
*/
/* Charm hostile monsters in the surrounding area. */
SHORT cast_charm_all(          /* make evil monsters in area good      */
                   SHORT unum) /*   the caster                         */
#else
/*
The CHARMALL spell: every live ("evil", monster.hostile is 1) monster of the
world in the caster's area is made good: monster.hostile becomes 0 and who it
fights (monster.target) becomes -9999 (nobody).
*/
/* Charm hostile monsters in the surrounding area. */
int cast_charm_all(          /* make evil monsters in area good      */
                   int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT i; /* monster number                       */
#else
  int i; /* monster number                       */
#endif

  for (i = 0; i < 40; i++) {
    cur_monster = monster_record_by_world(VDA->plr.map_world, i);
    if (oltinarea(unum, cur_monster->map_row, cur_monster->map_col,
                  cur_monster->map_world) &&
        cur_monster->hostile == 1) {
      cur_monster->hostile = 0;
      cur_monster->target = -9999;
    }
  }
  oltprnmsg(unum, "All Evil in the area are now good!");
  return (0);
}

#ifdef GCWINNT
/*
The CRAZYALL spell: every monster of the world in the caster's area gets its
monster.confuse_time set from the main object's word option_words[11] (the
crazy state).  The caster goes into the fighting state (player.crime is 2).
*/
/* Confuse monsters in the surrounding area. */
SHORT cast_crazy_all(          /* drive monsters in the area crazy     */
                   SHORT unum) /*   the caster                         */
#else
/*
The CRAZYALL spell: every monster of the world in the caster's area gets its
monster.confuse_time set from the main object's word option_words[11] (the
crazy state).  The caster goes into the fighting state (player.crime is 2).
*/
/* Confuse monsters in the surrounding area. */
int cast_crazy_all(          /* drive monsters in the area crazy     */
                   int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT i; /* monster number                       */
#else
  int i; /* monster number                       */
#endif

  for (i = 0; i < 40; i++) {
    cur_monster = monster_record_by_world(VDA->plr.map_world, i);
    if (oltinarea(unum, cur_monster->map_row, cur_monster->map_col,
                  cur_monster->map_world)) {
      cur_monster->confuse_time = option_words[11];
    }
  }
  oltprnmsg(unum, "Spell has been cast!");
  VDA->plr.crime = 2;
  return (0);
}

#ifdef GCWINNT
/*
The BRIGHTLIGHT spell: the caster's light word (player.light_time of the
player record) is set to 999, so that he sees everything around him, and his
map is redrawn.
*/
/* Illuminate the area around the caster. */
SHORT cast_bright_light(          /* see everything around forever        */
                      SHORT unum) /*   the caster                         */
#else
/*
The BRIGHTLIGHT spell: the caster's light word (player.light_time of the
player record) is set to 999, so that he sees everything around him, and his
map is redrawn.
*/
/* Illuminate the area around the caster. */
int cast_bright_light(          /* see everything around forever        */
                      int unum) /*   the caster                         */
#endif
{
  VDAOF(unum)->plr.light_time = 999;
  oltprnmap(VDA->plr.map_world);
  oltprnmsg(unum, "You can now see everthing around forever!");
  return (0);
}

#ifdef GCWINNT
/*
The SLIME spell: every live ("evil", monster.hostile is 1) monster of the
world in the caster's area is turned into slime (kind 50, with the six ability
scores 9, 7, 10, 7, 7 and 11).  Every player who has that monster in his
detail list gets the list line rewritten with the new name ("%c %-14.14s",
mark 254) and shown again.
*/
/* Turn hostile monsters in the caster's area into slime. */
SHORT cast_slime(          
               SHORT unum)
#else
/*
The SLIME spell: every live ("evil", monster.hostile is 1) monster of the
world in the caster's area is turned into slime (kind 50, with the six ability
scores 9, 7, 10, 7, 7 and 11).  Every player who has that monster in his
detail list gets the list line rewritten with the new name ("%c %-14.14s",
mark 254) and shown again.
*/
/* Turn hostile monsters in the caster's area into slime. */
int cast_slime(          /* turn the evil monsters into slime    */
               int unum) /*   the caster                         */
#endif
{
#ifdef GCWINNT
  SHORT i;    
  SHORT j;    
  /* (sic) Force the original reload and register lifetime. */
  volatile SHORT slot;  /* the monster's line in a user's list */
#else
  int i;    /* monster number                       */
  int j;    /* user number                          */
  int slot; /* the monster's line in a user's list  */
#endif

#ifdef GCWINNT
  i = 0; do {
#else
  for (i = 0; i < 40; i++) {
#endif
    cur_monster = monster_record_by_world(VDA->plr.map_world, i);
    if (oltinarea(unum, cur_monster->map_row, cur_monster->map_col,
                  cur_monster->map_world) &&
        cur_monster->hostile == 1) {
      cur_monster->kind = 50;
      cur_monster->abilities[0] = 9;
      cur_monster->abilities[1] = 7;
      cur_monster->abilities[2] = 10;
      cur_monster->abilities[3] = 7;
      cur_monster->abilities[4] = 7;
      cur_monster->abilities[5] = 11;
      for (j = 0; j < nterms; j++) {
        if (oltingame(j) && oltindet(j, -(cur_monster->number + 1))) {
          slot = oltdetpos(j, -(cur_monster->number + 1));
          setmem(VDAOF(j)->detail_text[slot], 18, 0);
          sprintf(VDAOF(j)->detail_text[slot], "%c %-14.14s", 254,
                  monster_name[cur_monster->kind]);
          oltprndet(j, slot);
        }
      }
    }
#ifdef GCWINNT
    i++;
  } while (i < 40);
#else
  }
#endif
  oltprnmsg(unum, "Spell has been cast!  All evil are now SLIME!");
  VDA->plr.crime = 2;
  return (0);
}

#ifdef GCWINNT
/*
Tells whether a place is inside the window of the caster-centred map
that player unum sees: 23 rows (12 above to 11 below) by 80 columns (40 to
the left, 39 to the right) round his position, on his world.  The map wraps
round at its edges (48 rows, 158 columns), so a place that falls outside the
window is moved by one map size in each direction in which the window runs
over an edge and tested again.  Returns 1 when the place is in the window,
0 when it is not or is on another world.
*/
/* Report whether a place is inside the window of the caster-centred map
 * that player unum sees. */
SHORT oltinarea2(           
                      SHORT unum,  
                      SHORT row,   
                      SHORT col,   
                      SHORT world)
#else
/*
Tells whether a place is inside the window of the caster-centred map
that player unum sees: 23 rows (12 above to 11 below) by 80 columns (40 to
the left, 39 to the right) round his position, on his world.  The map wraps
round at its edges (48 rows, 158 columns), so a place that falls outside the
window is moved by one map size in each direction in which the window runs
over an edge and tested again.  Returns 1 when the place is in the window,
0 when it is not or is on another world.
*/
/* Report whether a place is inside the window of the caster-centred map
 * that player unum sees. */
int EXPORT oltinarea2(           /* is a place in a player's window?     */
                      int unum,  /*   the player whose window it is      */
                      int row,   /*   map row of the place               */
                      int col,   /*   map column of the place            */
                      int world) /*   world of the place                 */
#endif
{
#ifdef GCWINNT
  SHORT prow;     /* the player's row */
  SHORT pcol;     /* the player's column */
  SHORT pworld;   /* the player's world */
  SHORT rowlo;    /* top row of the window */
  SHORT rowhi;    /* bottom row of the window */
  SHORT collo;    /* left column of the window */
  SHORT colhi;    /* right column of the window */
  SHORT wrapped;  /* the window runs over a map edge */
#else
  int prow;    /* the player's row              */
  int pcol;    /* the player's column           */
  int pworld;  /* the player's world            */
  int rowlo;   /* top row of the window                */
  int rowhi;   /* bottom row of the window             */
  int collo;   /* left column of the window            */
  int colhi;   /* right column of the window           */
  int wrapped; /* the window runs over a map edge      */
#endif

  wrapped = 0;
  prow = VDAOF(unum)->plr.map_row;
  pcol = VDAOF(unum)->plr.map_col;
  pworld = VDAOF(unum)->plr.map_world;
#ifdef GCWINNT
  if (world != pworld) return (0);
  {
#else
  if (world == pworld) {
#endif
    rowlo = prow - 12;
    rowhi = prow + 11;
    collo = pcol - 40;
    colhi = pcol + 39;
    if (row >= rowlo && row <= rowhi && col >= collo && col <= colhi) {
      return (1);
    }
    if (rowlo < 0) {
      wrapped = 1;
      row -= 48;
    } else if (rowhi > 47) {
      wrapped = 1;
      row += 48;
    }
    if (collo < 0) {
      wrapped = 1;
      col -= 158;
    } else if (colhi > 157) {
      wrapped = 1;
      col += 158;
    }
#ifdef GCWINNT
    if (wrapped == 0) {return (0);} else if (row >= rowlo && row <= rowhi && col >= collo &&
#else
    if (wrapped && row >= rowlo && row <= rowhi && col >= collo &&
#endif
        col <= colhi) {
      return (1);
    }
  }
  return (0);
}

#ifdef GCWINNT
/*
Tells whether a monster kind is an undead one: kinds 8, 11, 20, 21, 39 and 48
(index into the table of monster names).  Returns 1 or 0.
*/
SHORT EXPORT oltundead(          /* is this monster kind undead?         */
                     SHORT kind) /*   the monster kind                   */
#else
/*
Tells whether a monster kind is an undead one: kinds 8, 11, 20, 21, 39 and 48
(index into the table of monster names).  Returns 1 or 0.
*/
int EXPORT oltundead(          /* is this monster kind undead?         */
                     int kind) /*   the monster kind                   */
#endif
{
  if (kind == 8 || kind == 11 || kind == 20 || kind == 21 || kind == 39 ||
      kind == 48) {
    return (1);
  }
  return (0);
}

#ifdef GCWINNT
/*
Tells whether any player on line is on a world.  Returns 1 when one is,
0 when none is.
*/
SHORT EXPORT oltonworld(           /* is a player on this world?           */
                      SHORT world) /*   the world number                   */
#else
/*
Tells whether any player on line is on a world.  Returns 1 when one is,
0 when none is.
*/
int EXPORT oltonworld(           /* is a player on this world?           */
                      int world) /*   the world number                   */
#endif
{
#ifdef GCWINNT
  SHORT i; /* user number                          */
#else
  int i; /* user number                          */
#endif

  for (i = 0; i < nterms; i++) {
    if (oltingame(i) && VDAOF(i)->plr.map_world == world) {
      return (1);
    }
  }
  return (0);
}

#ifdef GCWINNT
/*
Steps the "world slot" cooldowns and picks the next world to look at.  The
twenty counters world_wait (one per world) each lose one if they are above
zero.  The cursor world_cursor (-1 = not started) then walks round the twenty
worlds from where it stopped: first it looks for a world that has a player on
it (oltonworld) and whose counter is zero; failing that for one whose counter
is zero; if there is none the cursor goes back to -1.  The walk ends when the
cursor is back where it started.
*/
/* Steps the "world slot" cooldowns and picks the next world to look at. */
void oltworldf(void)
#else
/*
Steps the "world slot" cooldowns and picks the next world to look at.  The
twenty counters world_wait (one per world) each lose one if they are above
zero.  The cursor world_cursor (-1 = not started) then walks round the twenty
worlds from where it stopped: first it looks for a world that has a player on
it (oltonworld) and whose counter is zero; failing that for one whose counter
is zero; if there is none the cursor goes back to -1.  The walk ends when the
cursor is back where it started.
*/
/* Steps the "world slot" cooldowns and picks the next world to look at. */
void EXPORT oltworldf(void) /* pick the next world to work on       */
#endif
{
#ifdef GCWINNT
  SHORT i;
  SHORT j; 
#else
  int w; /* the world                            */
  int i; /* where the walk began                 */
#endif

#ifdef GCWINNT
  
  for (j = 0; j < 20; j++) {
    if (world_wait[j]) {
      world_wait[j] = world_wait[j] - 1;
#else
  /* every counter above zero loses one */
  for (w = 0; w < 20; w++) {
    if (world_wait[w]) {
      world_wait[w] = world_wait[w] - 1;
#endif
    }
  }
#ifdef GCWINNT
  
#else
  /* start the walk at the cursor, or at world 0 the first time */
#endif
  if (world_cursor == -1) {
    world_cursor = 0;
  }
#ifdef GCWINNT
  
#else
  /* i remembers where the walk began; step to the next world */
#endif
  i = world_cursor++;
  if (world_cursor >= 20) {
    world_cursor = 0;
  }
#ifdef GCWINNT
  
#else
  /* first choice: a world with players and a zero counter */
#endif
  if (oltonworld(world_cursor) && world_wait[world_cursor] == 0) {
    return;
  }
#ifdef GCWINNT
  
#else
  /* go round until the cursor is back where it began */
#endif
  while (world_cursor != i) {
    world_cursor++;
    if (world_cursor >= 20) {
      world_cursor = 0;
    }
    if (oltonworld(world_cursor) && world_wait[world_cursor] == 0) {
      return;
    }
  }
#ifdef GCWINNT
  
#else
  /* second choice: any world with a zero counter */
#endif
  world_cursor = i;
  world_cursor++;
  if (world_cursor >= 20) {
    world_cursor = 0;
  }
  if (world_wait[world_cursor] == 0) {
    return;
  }
  while (world_cursor != i) {
    world_cursor++;
    if (world_cursor >= 20) {
      world_cursor = 0;
    }
    if (world_wait[world_cursor] == 0) {
      return;
    }
  }
#ifdef GCWINNT
  
#else
  /* no world is free: the walk starts afresh next time */
#endif
  world_cursor = -1;
}

#ifdef GCWINNT
/*
A monster is conjured: the monster record whose number is given (in the
player's world) is moved to the player's own square (player.map_row row,
player.map_col column), the old square is redrawn (oltupdmon with the
monster's old row and column, monster.map_row and monster.map_col, and the
monster's number as -(number+1)), and the monster is set to fight the player
(its monster.target takes vda.opponent of the volatile record, the one
fought).  The player is told what was conjured.
*/
#else
/*
A monster is conjured: the monster record whose number is given (in the
player's world) is moved to the player's own square (player.map_row row,
player.map_col column), the old square is redrawn (oltupdmon with the
monster's old row and column, monster.map_row and monster.map_col, and the
monster's number as -(number+1)), and the monster is set to fight the player
(its monster.target takes vda.opponent of the volatile record, the one
fought).  The player is told what was conjured.
*/
#endif
/* Bring a conjured monster to the caster's location. */
void EXPORT oltconjure(          /* conjure a monster to the caster      */
#ifdef GCWINNT
                       SHORT slot) /*   the monster record to fetch        */
#else
                       int slot) /*   the monster record to fetch        */
#endif
{
  cur_monster = monster_record_by_world(VDA->plr.map_world, slot);
  oltupdmon(cur_monster->map_row, cur_monster->map_col, VDA->plr.map_row,
            VDA->plr.map_col, VDA->plr.map_world, -(cur_monster->number + 1));
  cur_monster->map_row = VDA->plr.map_row;
  cur_monster->map_col = VDA->plr.map_col;
  cur_monster->target = VDA->opponent;
  setmem(text_buf, 100, 0);
  sprintf(text_buf, "You just conjured a %s", monster_name[cur_monster->kind]);
  oltprnmsg(usrnum, text_buf);
}

#ifdef GCWINNT
/*
Using a torch (item table entry 7): the torch (the thing being used is
vda.choice of the volatile record) is taken out of the pack, the player's
torch counter (player.light_time) rises by 900 (about 15 minutes) and the map
is drawn again for the player's world.
*/
#else
/*
Using a torch (item table entry 7): the torch (the thing being used is
vda.choice of the volatile record) is taken out of the pack, the player's
torch counter (player.light_time) rises by 900 (about 15 minutes) and the map
is drawn again for the player's world.
*/
#endif
/* Using a torch (item table entry 7). */
void use_torch(          /* light a torch                        */
#ifdef GCWINNT
               SHORT unum) /*   the player                         */
#else
               int unum) /*   the player                         */
#endif
{
  oltdelinv(unum, VDA->choice);
  VDA->plr.light_time += 900;
  oltprnmap(VDA->plr.map_world);
  oltprnmsg(unum, "You can now see for about 15 minutes!");
}

#ifdef GCWINNT
/*
Takes one thing out of a pack: looks through the twenty slots of the player
for the first one that holds the thing and deletes it.
*/
#else
/*
Takes one thing out of a pack: looks through the twenty slots of the player
for the first one that holds the thing and deletes it.
*/
#endif
/* Takes one thing out of a pack. */
void EXPORT oltdelinv(           /* remove one thing from the pack       */
#ifdef GCWINNT
                      SHORT unum,  /*   whose pack                         */
                      SHORT thing) /*   the item number to remove          */
#else
                      int unum,  /*   whose pack                         */
                      int thing) /*   the item number to remove          */
#endif
{
#ifdef GCWINNT
  SHORT slot; /* index of the selected record or inventory entry */
#else
  int slot; /* index of the selected record or inventory entry */
#endif

  for (slot = 0; slot < 20; slot++) {
    if (oltinvpic(unum, slot) == thing) {
      oltinvdel(unum, slot);
      break;
    }
  }
}

#ifdef GCWINNT
/*
The player asks to sell something back.  The map character under him tells
the shop: '=' and '|' and '!' and 0xFE and '+' and '\'' and 0x7F and '@'
and '*' are shops (the shop number vda.shop of the volatile record is 1 for
them, 0 elsewhere).  Out of a shop he is told so.  Only the weapon shop ('='),
the armour shop ('|') and the magic shop ('@') buy back, and not the others.
The weapon and magic shops show the pack (oltinvent); the choice is then
SELWEP (110), SELWCH (113) or SELITM (114), kept as the last message
(vda.last_msg).
*/
#else
/*
The player asks to sell something back.  The map character under him tells
the shop: '=' and '|' and '!' and 0xFE and '+' and '\'' and 0x7F and '@'
and '*' are shops (the shop number vda.shop of the volatile record is 1 for
them, 0 elsewhere).  Out of a shop he is told so.  Only the weapon shop ('='),
the armour shop ('|') and the magic shop ('@') buy back, and not the others.
The weapon and magic shops show the pack (oltinvent); the choice is then
SELWEP (110), SELWCH (113) or SELITM (114), kept as the last message
(vda.last_msg).
*/
#endif
/* The player asks to sell something back. */
void EXPORT oltselgod(void) /* sell something back to a shop        */
{
  char c; /* the map character under the player   */

  c = map_char_wrapped(VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world);
  /* which of the shop symbols is it?  (shop number 0 = none) */
  VDA->shop = 0;
  if (c == '=' || c == '|' || c == '!' || c == 0xFE || c == '+' || c == '\'' ||
      c == 0x7F || c == '@' || c == '*') {
    VDA->shop = 1;
  }
  if (VDA->shop == 0) {
    oltprnmsg(usrnum,
              "\x1b[31mYou are not in any shops.  You can not "
              "sell anything here.");
    return;
  }
  if (c != '=' && c != '|' && c != '@') {
    oltprnmsg(usrnum,
              "You may not sell any items back here, they are "
              "NON-REFUNDABLE!");
    return;
  }
  /* the weapon shop and the magic shop show the pack first */
  if (c == '=') {
    VDA->panel_up = 0;
    oltinvent(usrnum, usrnum);
    prfmsg(VDA->last_msg = SELWEP);
  } else if (c == '|') {
    prfmsg(VDA->last_msg = SELWCH);
  } else if (c == '@') {
    VDA->panel_up = 0;
    oltinvent(usrnum, usrnum);
    prfmsg(VDA->last_msg = SELITM);
  }
}

#ifdef GCWINNT
/*
Using a healing potion (item table entry 11): the potion (vda.choice of the
volatile record) leaves the pack and the player's hit points
(player.hit_points) rise by half the way to the top (player.max_hit_points).
The new hit points are shown.
*/
#else
/*
Using a healing potion (item table entry 11): the potion (vda.choice of the
volatile record) leaves the pack and the player's hit points
(player.hit_points) rise by half the way to the top (player.max_hit_points).
The new hit points are shown.
*/
#endif
/* Using a healing potion (item table entry 11). */
void use_healing_potion(          /* drink a healing potion               */
#ifdef GCWINNT
                        SHORT unum) /*   the player                         */
#else
                        int unum) /*   the player                         */
#endif
{
  oltdelinv(unum, VDA->choice);
  VDA->plr.hit_points += (VDA->plr.max_hit_points - VDA->plr.hit_points) / 2;
  prfmsg(UPDHIT, l2as(VDA->plr.hit_points));
  outprf(usrnum);
  clrprf();
  oltprnmsg(unum, "You feel much better now!");
}

#ifdef GCWINNT
/*
Using a great potion: the potion leaves the pack and the player's hit points
(player.hit_points) are set to the top (player.max_hit_points).  The new hit
points are shown.
*/
#else
/*
Using a great potion: the potion leaves the pack and the player's hit points
(player.hit_points) are set to the top (player.max_hit_points).  The new hit
points are shown.
*/
#endif
/* Consume a great healing potion and apply its healing effect. */
void use_great_potion(          /* drink a great healing potion         */
#ifdef GCWINNT
                      SHORT unum) /*   the player                         */
#else
                      int unum) /*   the player                         */
#endif
{
  oltdelinv(unum, VDA->choice);
  VDA->plr.hit_points = VDA->plr.max_hit_points;
  prfmsg(UPDHIT, l2as(VDA->plr.hit_points));
  outprf(usrnum);
  clrprf();
  oltprnmsg(unum, "Your health is completely regained!");
}

#ifdef GCWINNT
/*
The player is in a bank when the map character under him is 0xD0.  He is shown
how much he has put in (the long at player.bank_gold) and asked what to do
(WHTTRN, kept as the last message vda.last_msg).  Anywhere else he is told he
is not in a bank.
*/
#else
/*
The player is in a bank when the map character under him is 0xD0.  He is shown
how much he has put in (the long at player.bank_gold) and asked what to do
(WHTTRN, kept as the last message vda.last_msg).  Anywhere else he is told he
is not in a bank.
*/
#endif
/* The player is in a bank when the map character under him is 0xD0. */
void EXPORT oltbankin(void) /* enter the bank                       */
{
  char c; /* the map character under the player   */

  c = map_char_wrapped(VDA->plr.map_row, VDA->plr.map_col, VDA->plr.map_world);
  if (c != 208) {
    oltprnmsg(usrnum, "You are not in a bank!");
  } else {
    prfmsg(VDA->last_msg = WHTTRN, l2as(VDA->plr.bank_gold));
  }
}

#ifdef GCWINNT
/*
The player has solved the game: he is told, the sysop is told (shocst) and
he is put back at the start, row 16, column 37 of world 0, and the map drawn.
*/
void oltfinish(void)
#else
/*
The player has solved the game: he is told, the sysop is told (shocst) and
he is put back at the start, row 16, column 37 of world 0, and the map drawn.
*/
void EXPORT oltfinish(void) /* the game has been solved             */
#endif
{
  oltprnmsg(usrnum, "You Solved the game, the Sysop has been notified!");
  shocst("Oltima 2000", "%s solved the game!", usaptr->userid);
  VDA->plr.map_row = 16;
  VDA->plr.map_col = 37;
  VDA->plr.map_world = 0;
#ifdef GCWINNT
  oltprnmap(VDA->plr.map_world);
#else
  oltprnmap(0);
#endif
}

#ifdef GCWINNT
/*
The thing a player steals (the argument is the map character of the square
he stole from) is chosen at random and put in his pack: '=' a weapon (of the
weapons the weapon shop sells), '|' a piece of armour (taken only when it is
at least as good as the one worn), 0xFE one of eight ingredients, '+' the
jail key, '\'' some food and '@' a magic item (of those the magic shop
sells).  Anything but '\'' and 0xFE needs a free pack slot.  The result is
told to the player (oltprnmsg).
*/
/* Choose and award stolen goods according to the shop tile. */
void oltstlitm(         
                      SHORT sym)
#else
/*
The thing a player steals (the argument is the map character of the square
he stole from) is chosen at random and put in his pack: '=' a weapon (of the
weapons the weapon shop sells), '|' a piece of armour (taken only when it is
at least as good as the one worn), 0xFE one of eight ingredients, '+' the
jail key, '\'' some food and '@' a magic item (of those the magic shop
sells).  Anything but '\'' and 0xFE needs a free pack slot.  The result is
told to the player (oltprnmsg).
*/
/* Choose and award stolen goods according to the shop tile. */
void EXPORT oltstlitm(         /* what was stolen                      */
                      int sym) /*   the map character of the shop      */
#endif
{
#ifdef GCWINNT
  SHORT n; 
  SHORT i;
#else
  int n; /* how many there are, then the pick    */
  int i;
#endif

  if (sym != 0xFE && sym != '\'' && oltinvrom(usrnum) == 0) {
    oltprnmsg(usrnum, "You have no room for the item you stole!");
    return;
  }
#ifdef GCWINNT
  
#else
  /* the message about the theft is built in the shared line buffer */
#endif
  n = 0;
  setmem(text_buf, 100, 0);
  switch (sym) {
    case '=':
#ifdef GCWINNT
      
#else
      /* count the weapons that are for sale, pick one, take it */
#endif
      for (i = 0; i < 31; i++) {
        if (weapon[i].for_sale == 1) {
          n++;
        }
      }
#ifdef GCWINNT
      n = (random(n)) + 1;
#else
      n = (int)((long)rand() * n / 32768L) + 1;
#endif
      for (i = 0; i < 31; i++) {
        if (weapon[i].for_sale == 1) {
          n--;
          if (n == 0) {
            n = i;
            break;
          }
        }
      }
      oltinvadd(usrnum, n + 2000);
      sprintf(text_buf, "You just stole a %s!", weapon[n].name);
      break;
    case '|':
#ifdef GCWINNT
      
#else
      /* the same with the armour kinds (flag armor.for_sale) */
#endif
      for (i = 0; i < 6; i++) {
        if (armor[i].for_sale == 1) {
          n++;
        }
      }
#ifdef GCWINNT
      n = (random(n)) + 1;
#else
      n = (int)((long)rand() * n / 32768L) + 1;
#endif
      for (i = 0; i < 6; i++) {
        if (armor[i].for_sale == 1) {
          n--;
          if (n == 0) {
            n = i;
            break;
          }
        }
      }
      if (armor[n].rating < armor[VDA->plr.armor_num].rating) {
        oltprnmsg(usrnum, "The armor you stole is worthless to you!");
        return;
      }
#ifdef GCWINNT
      
#else
      /* he wears it now (player.armor_num, the armour worn) */
#endif
      VDA->plr.armor_num = n;
#ifdef GCWINNT
      
#else
      /* the armour worn is read back: it is the one just taken */
#endif
      sprintf(text_buf, "You just stole some %s armor!",
              armor[VDA->plr.armor_num].name);
      prfmsg(UPDARM, armor[VDA->plr.armor_num].name);
      outprf(usrnum);
      clrprf();
      break;
    case 254:
#ifdef GCWINNT
      
      n = (random(8));
#else
      /* one of the eight ingredients; the player's count
         (player.ingredients) rises */
      n = (int)((long)rand() * 8 / 32768L);
#endif
      VDA->plr.ingredients[n]++;
      sprintf(text_buf, "You just stole a %s!", ingredient[n].name);
      break;
    case '+':
      oltinvadd(usrnum, 1);
      sprintf(text_buf, "You just stole a jail key!");
      break;
    case '\'':
#ifdef GCWINNT
      
      n = (random(6L));
      VDA->plr.food += drink[n + 5].amount;
      sprintf(text_buf, "You just stole %d food!", drink[n + 5].amount);
#else
      /* one of the six foods; its amount (food[n].amount) is added
         to the player's food, player.food */
      n = (int)((long)rand() * 6L / 32768L);
      VDA->plr.food += food[n].amount;
      sprintf(text_buf, "You just stole %d food!", food[n].amount);
#endif
      break;
    case '@':
#ifdef GCWINNT
      
#else
      /* the magic items that are for sale (flag item.for_sale) */
#endif
      for (i = 0; i < 18; i++) {
        if (item[i].for_sale == 1) {
          n++;
        }
      }
#ifdef GCWINNT
      n = (random(n)) + 1;
#else
      n = (int)((long)rand() * n / 32768L) + 1;
#endif
      for (i = 0; i < 18; i++) {
        if (item[i].for_sale == 1) {
          n--;
          if (n == 0) {
            n = i;
            break;
          }
        }
      }
      oltinvadd(usrnum, n);
      sprintf(text_buf, "You just stole a %s!", item[n].name);
      break;
  }
  oltprnmsg(usrnum, text_buf);
}

#ifdef GCWINNT
/*
The steal attempt.  The thief looks in the direction he is pressing: an arrow
key or one of the digits 9, 3, 1 and 7 for the four diagonals gives a
direction 0 to 7 (up, right, down, left, up-right, down-right, down-left,
up-left); with no key pressed the direction keeps whatever the register held,
as in the original.  The target square is the thief's own (player.map_row the
row, player.map_col the column) moved one step that way and wrapped round the
map (48 rows, 158 columns).  The chance of success is the class's first value
(class table row pclass.steal_base, the player's class is player.class_num)
plus 85 per cent of the level (player.level) less 100, to be beaten by a roll
of 0 to 99.

If the pack is full the thief is told so (he may still take the thing, as the
original goes on).  If a monster stands on the square (oltchekonm), the roll
must succeed and the monster's kind (monster.kind) be below 61; the thief
takes one of the things it carries at random (its monster.carried list, 20
slots) with oltinvadd, ammunition (4000 up) adds the monster's count
(monster.ammo_qty[kind-4000]) to his own (player.ammo_qty[kind-4000]), a
weapon (2000 to 2999) makes the monster hold weapon 2 (its
monster.weapon_num), the thief is told what he stole (oltprnstl) and the
monster's slot is cleared.  A failed roll turns the monster on the thief
(vda.opponent here, monster.target there) and knocks the thief back two steps
(oltatkbak).  If another player stands on the square (oltchekon, then the
search through the players for the one whose row, column and world match) the
same is done with that player's pack (player.inventory, 20 slots) and the
victim is told.
*/
/* The steal attempt. */
void steal_from_square_ahead(void)
#else
/*
The steal attempt.  The thief looks in the direction he is pressing: an arrow
key or one of the digits 9, 3, 1 and 7 for the four diagonals gives a
direction 0 to 7 (up, right, down, left, up-right, down-right, down-left,
up-left); with no key pressed the direction keeps whatever the register held,
as in the original.  The target square is the thief's own (player.map_row the
row, player.map_col the column) moved one step that way and wrapped round the
map (48 rows, 158 columns).  The chance of success is the class's first value
(class table row pclass.steal_base, the player's class is player.class_num)
plus 85 per cent of the level (player.level) less 100, to be beaten by a roll
of 0 to 99.

If the pack is full the thief is told so (he may still take the thing, as the
original goes on).  If a monster stands on the square (oltchekonm), the roll
must succeed and the monster's kind (monster.kind) be below 61; the thief
takes one of the things it carries at random (its monster.carried list, 20
slots) with oltinvadd, ammunition (4000 up) adds the monster's count
(monster.ammo_qty[kind-4000]) to his own (player.ammo_qty[kind-4000]), a
weapon (2000 to 2999) makes the monster hold weapon 2 (its
monster.weapon_num), the thief is told what he stole (oltprnstl) and the
monster's slot is cleared.  A failed roll turns the monster on the thief
(vda.opponent here, monster.target there) and knocks the thief back two steps
(oltatkbak).  If another player stands on the square (oltchekon, then the
search through the players for the one whose row, column and world match) the
same is done with that player's pack (player.inventory, 20 slots) and the
victim is told.
*/
/* The steal attempt. */
void steal_from_square_ahead(void) /* try to steal from the square ahead   */
#endif
{
#ifdef GCWINNT
  SHORT row; /* map row being examined */
  SHORT col; /* map column being examined */
  SHORT chance; /* chance of successfully stealing from the target */
  SHORT who; /* character occupying the square ahead */
  SHORT n;
  SHORT dir; /* direction of movement or view */
#else
  int dir; /* direction of movement or view */
  int row; /* map row being examined */
  int col; /* map column being examined */
  int chance; /* chance of successfully stealing from the target */
  int i;
  int n;
  int who; /* character occupying the square ahead */
#endif

#ifdef GCWINNT
  
#else
  /* which way is the thief looking? */
#endif
  if (oltuparr()) {
    dir = 0;
  }
  if (oltriarr()) {
    dir = 1;
  }
  if (oltdnarr()) {
    dir = 2;
  }
  if (oltlfarr()) {
    dir = 3;
  }
  if (samcar('9')) {
    dir = 4;
  }
  if (samcar('3')) {
    dir = 5;
  }
  if (samcar('1')) {
    dir = 6;
  }
  if (samcar('7')) {
    dir = 7;
  }
#ifdef GCWINNT
  
#else
  /* the square ahead: one step from the thief (player.map_row row,
     player.map_col column) */
#endif
  row = VDA->plr.map_row;
  col = VDA->plr.map_col;
#ifdef GCWINNT
  
#else
  /* one step: rows go up with the arrows' up, columns with right */
#endif
  switch (dir) {
    case 0:
      row--;
      break;
    case 1:
      col++;
      break;
    case 2:
      row++;
      break;
    case 3:
      col--;
      break;
    case 4:
      row--;
      col++;
      break;
    case 5:
      row++;
      col++;
      break;
    case 6:
      row++;
      col--;
      break;
    case 7:
      row--;
      col--;
      break;
  }
#ifdef GCWINNT
  
#else
  /* wrap round the edges of the map */
#endif
  if (row < 0) {
    row += 48;
  }
  if (col < 0) {
    col += 158;
  }
  if (row > 47) {
    row -= 48;
  }
  if (col > 157) {
    col -= 157;
  }
#ifdef GCWINNT
  
#else
  /* the chance: class value + 85% of the level (player.level) - 100 */
#endif
  chance =
      pclass[VDA->plr.class_num].steal_base + VDA->plr.level * 85 / 100 - 100;
  n = 0;
#ifdef GCWINNT
  
#else
  /* a full pack is told but does not stop the attempt */
#endif
  if (!oltinvrom(usrnum)) {
    oltprnmsg(usrnum, "You have no room for any objects!");
  }
  if (oltchekonm(row, col, VDA->plr.map_world)) {
#ifdef GCWINNT
    
#else
    /* a monster stands there: its slot is -(who+1) */
#endif
    who = oltmonnum(row, col, VDA->plr.map_world);
    cur_monster = monster_record_by_slot(-(who + 1));
#ifdef GCWINNT
    if ((random(100)) < chance && cur_monster->kind < 61) {
      
      for (dir = 0; dir < 20; dir++) {
        if (cur_monster->carried[dir]) {
#else
    if ((int)((long)rand() * 100 / 32768L) < chance && cur_monster->kind < 61) {
      /* count what the monster carries (monster.carried, 20 slots) */
      for (i = 0; i < 20; i++) {
        if (cur_monster->carried[i]) {
#endif
          n++;
        }
      }
      if (n == 0) {
        oltprnmsg(usrnum, "Monster has nothing to steal!");
        return;
      }
#ifdef GCWINNT
      
      n = (random(n)) + 1;
      for (dir = 0; dir < 20; dir++) {
        if (cur_monster->carried[dir]) {
#else
      /* pick the n-th thing it carries at random */
      n = (int)((long)rand() * n / 32768L) + 1;
      for (i = 0; i < 20; i++) {
        if (cur_monster->carried[i]) {
#endif
          n--;
          if (n == 0) {
#ifdef GCWINNT
            n = dir;
#else
            n = i;
#endif
            break;
          }
        }
      }
#ifdef GCWINNT
      
#else
      /* give it to the thief; shots bring their count along */
#endif
      oltinvadd(usrnum, cur_monster->carried[n]);
      if (cur_monster->carried[n] > 4000) {
        VDA->plr.ammo_qty[cur_monster->carried[n] - 4000] +=
            cur_monster->ammo_qty[cur_monster->carried[n] - 4000];
      }
      if (cur_monster->carried[n] > 1999 && cur_monster->carried[n] < 3000) {
        cur_monster->weapon_num = 2;
      }
#ifdef GCWINNT
      
#else
      /* tell the thief and empty the monster's slot */
#endif
      oltprnstl(cur_monster->carried[n], -1);
      cur_monster->carried[n] = 0;
    } else {
#ifdef GCWINNT
      
#else
      /* failed: the monster turns on the thief (vda.opponent here,
         monster.target there) and he is knocked back two steps */
#endif
      oltprnmsg(usrnum, "Steal attempt unsuccesful!");
      VDA->opponent = -(cur_monster->number + 1);
      cur_monster->target = usrnum;
      if (dir < 4) {
        dir += 2;
        if (dir > 3) {
          dir -= 4;
        }
      } else {
        dir += 2;
        if (dir > 7) {
          dir -= 4;
        }
      }
      oltatkbak(usrnum, dir);
    }
  } else if (oltchekon(usrnum, row, col, VDA->plr.map_world)) {
#ifdef GCWINNT
    
    for (dir = 0; dir < nterms; dir++) {
      if (oltingame(dir) && VDAOF(dir)->plr.map_row == row &&
          VDAOF(dir)->plr.map_col == col &&
          VDAOF(dir)->plr.map_world == VDA->plr.map_world) {
        who = dir;
#else
    /* a player stands there: find him (same row, column, world) */
    for (i = 0; i < nterms; i++) {
      if (oltingame(i) && VDAOF(i)->plr.map_row == row &&
          VDAOF(i)->plr.map_col == col &&
          VDAOF(i)->plr.map_world == VDA->plr.map_world) {
        who = i;
#endif
        break;
      }
    }
#ifdef GCWINNT
    
    if ((random(100)) < chance) {
      
      for (dir = 0; dir < 20; dir++) {
        if (VDAOF(who)->plr.inventory[dir]) {
#else
    /* the roll, 0 to 99, must be below the chance */
    if ((int)((long)rand() * 100 / 32768L) < chance) {
      /* count what the victim carries (player.inventory, 20 slots) */
      for (i = 0; i < 20; i++) {
        if (VDAOF(who)->plr.inventory[i]) {
#endif
          n++;
        }
      }
      if (n == 0) {
        oltprnmsg(usrnum, "User has nothing to steal!");
        return;
      }
#ifdef GCWINNT
      
      n = (random(n)) + 1;
      for (dir = 0; dir < 20; dir++) {
        if (VDAOF(who)->plr.inventory[dir]) {
#else
      /* pick the n-th thing the victim carries at random */
      n = (int)((long)rand() * n / 32768L) + 1;
      for (i = 0; i < 20; i++) {
        if (VDAOF(who)->plr.inventory[i]) {
#endif
          n--;
          if (n == 0) {
#ifdef GCWINNT
            n = dir;
#else
            n = i;
#endif
            break;
          }
        }
      }
#ifdef GCWINNT
      
#else
      /* give it to the thief; a weapon taken leaves the victim's
         hand empty (player.weapon_num) */
#endif
      oltinvadd(usrnum, VDAOF(who)->plr.inventory[n]);
      if (VDAOF(who)->plr.inventory[n] > 4000) {
        VDA->plr.ammo_qty[VDAOF(who)->plr.inventory[n] - 4000] +=
            VDAOF(who)->plr.ammo_qty[VDAOF(who)->plr.inventory[n] - 4000];
      }
      if (VDAOF(who)->plr.inventory[n] > 1999 &&
          VDAOF(who)->plr.inventory[n] < 3000) {
        VDAOF(who)->plr.weapon_num = 0;
      }
#ifdef GCWINNT
      
#else
      /* tell both players and empty the victim's slot */
#endif
      oltprnstl(VDAOF(who)->plr.inventory[n], who);
      VDAOF(who)->plr.inventory[n] = 0;
    } else {
      oltprnmsg(usrnum, "Steal attempt unsuccesful!");
      oltprnmsg(who, "Someone tried to steal something from you!");
    }
  } else {
    oltprnmsg(usrnum, "There is nobody there!");
  }
}

#ifdef GCWINNT
/*
Tell the thief what he stole and, when the victim is a player (not -1), tell
the victim.  The thing is a number: below 1000 a special item (item table,
91 bytes a row), 2000 to 2999 a weapon (2000 up in the weapon table), above
4000 ammunition (4000 up in the ammunition table).  The text goes through
the 100-byte message buffer text_buf.
*/
#else
/*
Tell the thief what he stole and, when the victim is a player (not -1), tell
the victim.  The thing is a number: below 1000 a special item (item table,
91 bytes a row), 2000 to 2999 a weapon (2000 up in the weapon table), above
4000 ammunition (4000 up in the ammunition table).  The text goes through
the 100-byte message buffer text_buf.
*/
#endif
/* Tell the thief what he stole and, when the victim is a player (not -1),
 * tell the victim. */
void EXPORT oltprnstl(            /* report a theft                       */
#ifdef GCWINNT
                      SHORT thing,  /*   what was stolen                    */
                      SHORT victim) /*   the victim's user number, or -1    */
#else
                      int thing,  /*   what was stolen                    */
                      int victim) /*   the victim's user number, or -1    */
#endif
{
  setmem(text_buf, 100, 0);
  if (thing < 1000) {
    sprintf(text_buf, "You just stole a %s!", item[thing].name);
  } else if (thing > 1999 && thing < 3000) {
    sprintf(text_buf, "You just stole a %s!", weapon[thing - 2000].name);
  } else if (thing > 4000) {
    sprintf(text_buf, "You just stole some %s's!", ammo[thing - 4000].name);
  }
  oltprnmsg(usrnum, text_buf);
  if (victim == -1) {
    return;
  }
  setmem(text_buf, 100, 0);
  if (thing < 1000) {
    sprintf(text_buf, "Someone just stole your %s!", item[thing].name);
  } else if (thing > 1999 && thing < 3000) {
    sprintf(text_buf, "Some just stole your %s!", weapon[thing - 2000].name);
  } else if (thing > 4000) {
    sprintf(text_buf, "Someone just stole your %s's!", ammo[thing - 4000].name);
  }
  oltprnmsg(victim, text_buf);
}

#ifdef GCWINNT
/*
Write a line to the log file OLTIMA.LOG, when logging is on (the word
log_on, set from the options).  The text is also sent to the sysop's
screen: it goes through prf and outprf (to the user number in log_user),
then the output buffer is cleared and the text appended to the file.
*/
/* Write a line to the log file OLTIMA.LOG, when logging is on (the word
 * log_on, set from the options). */
void log_line_to_file(            
                      char* text)
#else
/*
Write a line to the log file OLTIMA.LOG, when logging is on (the word
log_on, set from the options).  The text is also sent to the sysop's
screen: it goes through prf and outprf (to the user number in log_user),
then the output buffer is cleared and the text appended to the file.
*/
/* Write a line to the log file OLTIMA.LOG, when logging is on (the word
 * log_on, set from the options). */
void log_line_to_file(            /* log a line                           */
                      char* text) /*   the line                           */
#endif
{
  FILE* fp; /* open stream for this operation */
#ifdef GCWINNT
  (void) text;
  (void) fp;

#endif

  if (log_on) {
    prf("%s", text);
    outprf(log_user);
    clrprf();
    if ((fp = fopen("OLTIMA.LOG", "at")) != NULL) {
      fprintf(fp, "%s", text);
      fclose(fp);
    }
  }
}

#ifdef GCWINNT
/*
Prints the high-score tables.  With the argument 1 it prints the fighters,
wizards and bards (the title message HIHTIT at columns 1, 9 and 17 of the
screen), otherwise the cavaliers, thieves and clerics.  For each class the
record of DIAOLTHI.DAT whose key is the class number is read (if there is
none the buffer stays empty), then its five lines are printed: a line with a
name shows the name, the user-id, the level and the experience (HIHSCO), an
empty one a blank (HIHBLN).  The six tables are written out one after the
other, as the original did.
*/
#else
/*
Prints the high-score tables.  With the argument 1 it prints the fighters,
wizards and bards (the title message HIHTIT at columns 1, 9 and 17 of the
screen), otherwise the cavaliers, thieves and clerics.  For each class the
record of DIAOLTHI.DAT whose key is the class number is read (if there is
none the buffer stays empty), then its five lines are printed: a line with a
name shows the name, the user-id, the level and the experience (HIHSCO), an
empty one a blank (HIHBLN).  The six tables are written out one after the
other, as the original did.
*/
#endif
/* Prints the high-score tables. */
void EXPORT oltprnhih(           /* print three high-score tables        */
#ifdef GCWINNT
                      SHORT which) /*   1 first three classes, else last   */
#else
                      int which) /*   1 first three classes, else last   */
#endif
{
#ifdef GCWINNT
  SHORT cls; /* the class, the key of the record     */
  SHORT i;   /* the line of the table                */
#else
  int i;   /* the line of the table                */
  int cls; /* the class, the key of the record     */
#endif

  setbtv(hiscore_btv);
  if (which == 1) {
    /* class 0, the fighters, in the column at 1 */
    cls = 0;
    setmem(&hiscore_rec, sizeof(struct hiscore), 0);
    prfmsg(HIHTIT, 1, 41, "FIGHTERS");
    /* read the class's record; no record leaves the buffer empty */
    if (qrybtv(&cls, 0, 55)) {
#ifdef GCWINNT
      gabbtv(&hiscore_rec, absbtv(), 0);
#else
      gcrbtv(&hiscore_rec, 0);
#endif
    }
    /* the five lines, each sent at once */
    for (i = 0; i < 5; i++) {
      if (hiscore_rec.best[i].char_name[0]) {
        prfmsg(HIHSCO, i + 2, hiscore_rec.best[i].char_name, /* name  */
               hiscore_rec.best[i].userid,                   /* user-id */
               hiscore_rec.best[i].level,                    /* level */
               l2as(hiscore_rec.best[i].experience));
        outprf(usrnum);
        clrprf();
      } else {
        prfmsg(HIHBLN, i + 2);
      }
    }
    /* class 1, the wizards, in the column at 9 */
    cls = 1;
    setmem(&hiscore_rec, sizeof(struct hiscore), 0);
    prfmsg(HIHTIT, 9, 41, "WIZARDS");
    /* read the class's record; no record leaves the buffer empty */
    if (qrybtv(&cls, 0, 55)) {
#ifdef GCWINNT
      gabbtv(&hiscore_rec, absbtv(), 0);
#else
      gcrbtv(&hiscore_rec, 0);
#endif
    }
    /* the five lines, each sent at once */
    for (i = 0; i < 5; i++) {
      if (hiscore_rec.best[i].char_name[0]) {
        prfmsg(HIHSCO, i + 10, hiscore_rec.best[i].char_name, /* name  */
               hiscore_rec.best[i].userid,                    /* user-id */
               hiscore_rec.best[i].level,                     /* level */
               l2as(hiscore_rec.best[i].experience));
        outprf(usrnum);
        clrprf();
      } else {
        prfmsg(HIHBLN, i + 10);
      }
    }
    /* class 2, the bards, in the column at 17 */
    cls = 2;
    setmem(&hiscore_rec, sizeof(struct hiscore), 0);
    prfmsg(HIHTIT, 17, 41, "BARDS");
    /* read the class's record; no record leaves the buffer empty */
    if (qrybtv(&cls, 0, 55)) {
#ifdef GCWINNT
      gabbtv(&hiscore_rec, absbtv(), 0);
#else
      gcrbtv(&hiscore_rec, 0);
#endif
    }
    /* the five lines, each sent at once */
    for (i = 0; i < 5; i++) {
      if (hiscore_rec.best[i].char_name[0]) {
        prfmsg(HIHSCO, i + 18, hiscore_rec.best[i].char_name, /* name  */
               hiscore_rec.best[i].userid,                    /* user-id */
               hiscore_rec.best[i].level,                     /* level */
               l2as(hiscore_rec.best[i].experience));
        outprf(usrnum);
        clrprf();
      } else {
        prfmsg(HIHBLN, i + 18);
      }
    }
  } else {
    /* class 3, the cavaliers, in the column at 1 */
    cls = 3;
    setmem(&hiscore_rec, sizeof(struct hiscore), 0);
    prfmsg(HIHTIT, 1, 41, "CAVALIERS");
    /* read the class's record; no record leaves the buffer empty */
    if (qrybtv(&cls, 0, 55)) {
#ifdef GCWINNT
      gabbtv(&hiscore_rec, absbtv(), 0);
#else
      gcrbtv(&hiscore_rec, 0);
#endif
    }
    /* the five lines, each sent at once */
    for (i = 0; i < 5; i++) {
      if (hiscore_rec.best[i].char_name[0]) {
        prfmsg(HIHSCO, i + 2, hiscore_rec.best[i].char_name, /* name  */
               hiscore_rec.best[i].userid,                   /* user-id */
               hiscore_rec.best[i].level,                    /* level */
               l2as(hiscore_rec.best[i].experience));
        outprf(usrnum);
        clrprf();
      } else {
        prfmsg(HIHBLN, i + 2);
      }
    }
    /* class 4, the thiefs, in the column at 9 */
    cls = 4;
    setmem(&hiscore_rec, sizeof(struct hiscore), 0);
    prfmsg(HIHTIT, 9, 41, "THIEFS");
    /* read the class's record; no record leaves the buffer empty */
    if (qrybtv(&cls, 0, 55)) {
#ifdef GCWINNT
      gabbtv(&hiscore_rec, absbtv(), 0);
#else
      gcrbtv(&hiscore_rec, 0);
#endif
    }
    /* the five lines, each sent at once */
    for (i = 0; i < 5; i++) {
      if (hiscore_rec.best[i].char_name[0]) {
        prfmsg(HIHSCO, i + 10, hiscore_rec.best[i].char_name, /* name  */
               hiscore_rec.best[i].userid,                    /* user-id */
               hiscore_rec.best[i].level,                     /* level */
               l2as(hiscore_rec.best[i].experience));
        outprf(usrnum);
        clrprf();
      } else {
        prfmsg(HIHBLN, i + 10);
      }
    }
    /* class 5, the clerics, in the column at 17 */
    cls = 5;
    setmem(&hiscore_rec, sizeof(struct hiscore), 0);
    prfmsg(HIHTIT, 17, 41, "CLERICS");
    /* read the class's record; no record leaves the buffer empty */
    if (qrybtv(&cls, 0, 55)) {
#ifdef GCWINNT
      gabbtv(&hiscore_rec, absbtv(), 0);
#else
      gcrbtv(&hiscore_rec, 0);
#endif
    }
    /* the five lines, each sent at once */
    for (i = 0; i < 5; i++) {
      if (hiscore_rec.best[i].char_name[0]) {
        prfmsg(HIHSCO, i + 18, hiscore_rec.best[i].char_name, /* name  */
               hiscore_rec.best[i].userid,                    /* user-id */
               hiscore_rec.best[i].level,                     /* level */
               l2as(hiscore_rec.best[i].experience));
        outprf(usrnum);
        clrprf();
      } else {
        prfmsg(HIHBLN, i + 18);
      }
    }
  }
  rstbtv();
}

#ifdef GCWINNT
/*
Enters the player in the high-score record of his class (DIAOLTHI.DAT, key the
class player.class_num).  If the class has no record yet, one is made with the
player as the first line.  Otherwise, if his name and user-id are in the
table, his level (player.level) and experience (player.experience) are
updated; if not, he replaces the fifth line when his experience beats it.  The
table is then put in order (oltarnhih) and the record written back.
*/
#else
/*
Enters the player in the high-score record of his class (DIAOLTHI.DAT, key the
class player.class_num).  If the class has no record yet, one is made with the
player as the first line.  Otherwise, if his name and user-id are in the
table, his level (player.level) and experience (player.experience) are
updated; if not, he replaces the fifth line when his experience beats it.  The
table is then put in order (oltarnhih) and the record written back.
*/
#endif
/* Enters the player in the high-score record of his class (DIAOLTHI.DAT,
 * key the class player.class_num). */
void EXPORT oltupdhih(void) {
#ifdef GCWINNT
  SHORT i;
#else
  int i;
#endif

  /* find the record of the player's class (key 0 is the class) */
  setbtv(hiscore_btv);
  if (qeqbtv(&VDA->plr.class_num, 0)) {
#ifdef GCWINNT
    gabbtv(&hiscore_rec, absbtv(), 0);
#else
    gcrbtv(&hiscore_rec, 0);
#endif
    /* already in the table: update his level and experience */
    for (i = 0; i < 5; i++) {
      if (sameas(hiscore_rec.best[i].char_name, VDA->plr.name) &&
          sameas(hiscore_rec.best[i].userid, usaptr->userid)) {
        hiscore_rec.best[i].level = VDA->plr.level;
        hiscore_rec.best[i].experience = VDA->plr.experience;
        oltarnhih();
        updbtv(&hiscore_rec);
        return;
      }
    }
    /* not in the table: he takes the fifth place if he beats it */
    if (VDA->plr.experience > hiscore_rec.best[4].experience) {
      setmem(&hiscore_rec.best[4], sizeof(struct hientry), 0);
      strcpy(hiscore_rec.best[4].char_name, VDA->plr.name);
      strcpy(hiscore_rec.best[4].userid, usaptr->userid);
      hiscore_rec.best[4].level = VDA->plr.level;
      hiscore_rec.best[4].experience = VDA->plr.experience;
      oltarnhih();
      updbtv(&hiscore_rec);
      return;
    }
  } else {
    /* the class has no record yet: start one with this player first */
    setmem(&hiscore_rec, sizeof(struct hiscore), 0);
    hiscore_rec.class_num = VDA->plr.class_num;
    strcpy(hiscore_rec.best[0].char_name, VDA->plr.name);
    strcpy(hiscore_rec.best[0].userid, usaptr->userid);
    hiscore_rec.best[0].level = VDA->plr.level;
    hiscore_rec.best[0].experience = VDA->plr.experience;
    /* (sic) only lines 1 to 3 are cleared; the fifth was set to zero
       by setmem and the loop stops one short of it */
    for (i = 1; i < 4; i++) {
      hiscore_rec.best[i].level = 0;
      hiscore_rec.best[i].experience = 0;
    }
    insbtv(&hiscore_rec);
  }
  rstbtv();
}

#ifdef GCWINNT
/*
Puts the table in order after a change: one pass from the bottom up swaps each
line with the one above it when it has more experience (hientry.experience),
so a new or raised line rises as far as it deserves.
*/
/* Puts the table in order after a change. */
void oltarnhih(void)
{
  SHORT i;
#else
/*
Puts the table in order after a change: one pass from the bottom up swaps each
line with the one above it when it has more experience (hientry.experience),
so a new or raised line rises as far as it deserves.
*/
/* Puts the table in order after a change. */
void EXPORT oltarnhih(void) {
  int i;
#endif
  struct hientry tmp;

  for (i = 4; i > 0; i--) {
#ifdef GCWINNT
    if (hiscore_rec.best[i].experience > hiscore_rec.best[i - 1].experience) {
      
#else
    if (hiscore_rec.best[i - 1].experience < hiscore_rec.best[i].experience) {
      /* swap the two lines through tmp */
#endif
      memcpy(&tmp, &hiscore_rec.best[i], sizeof(struct hientry));
      memcpy(&hiscore_rec.best[i], &hiscore_rec.best[i - 1],
             sizeof(struct hientry));
      memcpy(&hiscore_rec.best[i - 1], &tmp, sizeof(struct hientry));
    }
  }
}

#ifdef GCWINNT
/*
Tells a player that someone gave him a thing, with the message
"<giver> just gave you a/some <thing>."  The thing's number tells what it is:
below 1000 an item (the table of special items), from 2000 to 2900 a weapon
(number minus 2000), anything else is taken as ammunition (number minus
4000).  The message is put in the general buffer and shown through oltprnmsg.
*/
#else
/*
Tells a player that someone gave him a thing, with the message
"<giver> just gave you a/some <thing>."  The thing's number tells what it is:
below 1000 an item (the table of special items), from 2000 to 2900 a weapon
(number minus 2000), anything else is taken as ammunition (number minus
4000).  The message is put in the general buffer and shown through oltprnmsg.
*/
#endif
/* Notify the recipient when another player gives them an item. */
void EXPORT oltprngiv(           /* tell a player of a gift              */
#ifdef GCWINNT
                      SHORT giver, /*   user number of the giver           */
                      SHORT taker, /*   user number who is told            */
                      SHORT what)  /*   the thing: item, weapon or ammo    */
#else
                      int giver, /*   user number of the giver           */
                      int taker, /*   user number who is told            */
                      int what)  /*   the thing: item, weapon or ammo    */
#endif
{
  setmem(text_buf, 100, 0);
  if (what < 1000) {
    /* an item of the table of special items */
    sprintf(text_buf, "%s just gave you a %s.", VDAOF(giver)->plr.name,
            item[what].name);
  } else if (what > 2000 && what < 2900) {
    /* a weapon */
    sprintf(text_buf, "%s just gave you a %s.", VDAOF(giver)->plr.name,
            weapon[what - 2000].name);
  } else {
    /* ammunition */
    sprintf(text_buf, "%s just gave you some %ss.", VDAOF(giver)->plr.name,
            ammo[what - 4000].name);
  }
  oltprnmsg(taker, text_buf);
}

#ifdef GCWINNT
/*
Works out the experience for a kill, as a random 75 to 99 (r) scaled by the
monster in hand (cur_monster): its monster.level plus 10 divided by 11, times
its monster.exp_pct, times r, divided by 100.  Called with a negative number,
the monster's case; for a player (0 or more) the experience variable is never
set and the function returns whatever the stack held (sic).
*/
/* Works out the experience for a kill, as a random 75 to 99 (r) scaled by
 * the monster in hand (cur_monster). */
SHORT oltgetexp(          
                     SHORT unum)
#else
/*
Works out the experience for a kill, as a random 75 to 99 (r) scaled by the
monster in hand (cur_monster): its monster.level plus 10 divided by 11, times
its monster.exp_pct, times r, divided by 100.  Called with a negative number,
the monster's case; for a player (0 or more) the experience variable is never
set and the function returns whatever the stack held (sic).
*/
/* Works out the experience for a kill, as a random 75 to 99 (r) scaled by
 * the monster in hand (cur_monster). */
int EXPORT oltgetexp(          /* experience of a kill                 */
                     int unum) /*   negative: a monster              */
#endif
{
#ifdef GCWINNT
  SHORT r;     /* random 75 to 99 */
  long exp;  /* the experience (not set for a user) */
  float f;   /* the monster's level plus 10, over 11 */
#else
  int r;    /* random 75 to 99                      */
  long exp; /* the experience (not set for a user)  */
  float f;  /* the monster's level plus 10, over 11 */
#endif

#ifdef GCWINNT
  
  r = random(25) + 75;
  
#else
  /* the random factor: rand() is 0 to 32767 */
  r = (int)((long)rand() * 25 / 32768L) + 75;
  /* a monster: scale its strength values by the factor */
#endif
  if (unum < 0) {
    f = (cur_monster->level + 10) / 11;
    exp = (long)(cur_monster->exp_pct * f * r / 100);
  }
#ifdef GCWINNT
  return ((SHORT)exp);
#else
  return ((int)exp);
#endif
}

#ifdef GCWINNT
/*
Looks through the monsters of the player's world (the forty slots of
monster_record_by_world) for one that fights this user (monster.target).  The
current monster cur_monster is set back to the slot given in either case.  It
answers 0 when one is found (the slot is then the one the caller wants) and 1
when none is.
*/
/* Report whether any monster is currently fighting the player. */
SHORT EXPORT oltnotcha(          /* 1 if no monster is fighting him      */
                     SHORT unum, /*   the user number                    */
                     SHORT slot) /*   the monster slot to restore        */
#else
/*
Looks through the monsters of the player's world (the forty slots of
monster_record_by_world) for one that fights this user (monster.target).  The
current monster cur_monster is set back to the slot given in either case.  It
answers 0 when one is found (the slot is then the one the caller wants) and 1
when none is.
*/
/* Report whether any monster is currently fighting the player. */
int EXPORT oltnotcha(          /* 1 if no monster is fighting him      */
                     int unum, /*   the user number                    */
                     int slot) /*   the monster slot to restore        */
#endif
{
#ifdef GCWINNT
  SHORT i; /* the monster number in the world      */
#else
  int i; /* the monster number in the world      */
#endif

  /* look at each of the forty monsters of his world (player.map_world) */
  for (i = 0; i < 40; i++) {
    cur_monster = monster_record_by_world(VDAOF(unum)->plr.map_world, i);
    if (cur_monster->target == unum) {
      /* found: go back to the caller's monster and say no */
      cur_monster = monster_record_by_slot(slot);
      return (0);
    }
  }
  /* none found: go back to the caller's monster and say yes */
  cur_monster = monster_record_by_slot(slot);
  return (1);
}

#ifdef GCWINNT
/*
Clears the help area of the user's screen: sets the colours with the ANSI
code ESC[40m and then clears rows 1 to 23 from column 16 to the line end,
sending each row at once.
*/
#else
/*
Clears the help area of the user's screen: sets the colours with the ANSI
code ESC[40m and then clears rows 1 to 23 from column 16 to the line end,
sending each row at once.
*/
#endif
/* Clears the help area of the user's screen. */
void EXPORT oltclrhlp(void) /* clear the help text area             */
{
#ifdef GCWINNT
  SHORT i; /* the screen row                       */
#else
  int i; /* the screen row                       */
#endif

  /* black background */
  prf("\x1b[40m");
  /* clear each row from column 16 */
  for (i = 1; i < 24; i++) {
    prf("\x1b[%d;16H\x1b[K", i);
    outprf(usrnum);
    clrprf();
  }
}
