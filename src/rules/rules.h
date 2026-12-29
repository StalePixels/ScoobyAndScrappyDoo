/* The rules of the game: what a pass does to the hero and the things. docs/map.md has them in words.
 * They change the state here and nothing else. The view and the sound read it.
 *
 * A pass is 3 frames of 50 Hz. Positions are pixels of the play window's picture, which starts 8
 * pixels to the right of the screen's edge and 8 lines down. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* --- the player's file -----------------------------------------------------
 *
 * The rules read a page that machine.c fills from the file and maps at 0x6000. */
#ifdef RULES_HOST
extern uint8_t level_map[2048], facts[0xB09], low_5b[256], low_5f[256];
#else
#define level_map ((uint8_t *)0x6000)   /* 8 rows of 256 tiles */
#define facts     ((uint8_t *)0x6800)   /* the original's 0x8540 to 0x9048 */
#define low_5b    ((uint8_t *)0x7400)   /* 0x5B00 to 0x5BFF */
#define low_5f    ((uint8_t *)0x7500)   /* 0x5F00 to 0x5FFF */
#endif
#define FACTS_FIRST 0x8540
#define FACTS_SIZE  0xB09
#define FACT(a) (facts[(uint16_t)((a) - FACTS_FIRST)])

/* --- the things ------------------------------------------------------------*/

/* flags */
#define F_ON      0x01
#define F_DIRECT  0x02      /* `look` is a picture, not a table of two or four */
#define F_WALKS   0x04      /* the frame goes on, and there are two pictures */
#define F_LEFT    0x10
#define F_FOUR    0x20      /* four pictures */
#define F_NARROW  0x40      /* stands on the tiles under its middle, as the hero */
#define F_GHOST   0x80      /* touches nobody */

/* state */
#define S_RISE    0x01      /* hero: in a jump, going up */
#define S_FALL    0x02      /* hero: in a jump, going down. A step: it falls to pieces */
#define S_CARPET  0x04      /* hero: on the carpet. A walker: jumps now */
#define S_PUNCH   0x08      /* hero. A walker: jumps at an edge */
#define S_RIDE    0x10      /* hero: stands on a thing. A walker: turns at an edge */
#define S_SCRIPT  0x20      /* moves by its script */
#define S_WALL_L  0x40      /* hero: a thing is in the way. A scripted thing: keeps its way */
#define S_WALL_R  0x80      /* hero. A thing: is a wall */

/* traits */
#define T_STEP    0x01      /* a thing to stand on. Hero: the punch is full */
#define T_HIDDEN  0x02      /* waits for a punch, not to be seen. Hero: is dying */
#define T_PRIZE   0x04      /* Hero: stands on a tile, so this place is safe */
#define T_FREE    0x08      /* goes through walls. Hero: dies at the end of the step */
#define T_SNACK   0x10
#define T_500     0x20      /* 500 points and not 250 */

/* motion */
#define M_RISE    0x01
#define M_FALL    0x02
#define M_LANDED  0x04
#define M_CRUMBLE 0x08
#define M_POINTS  0x10      /* a prize that was taken, and shows its points */

typedef struct {
    uint8_t flags;
    uint8_t width;
    uint8_t height;
    uint16_t x;             /* in the level */
    uint8_t wx;             /* in the window */
    uint8_t y_new, y;       /* 0xF0 and up is above the window */
    uint8_t frame;
    uint16_t look;          /* an address of the original */
    uint8_t state, traits, motion;
    uint8_t arc;            /* place in the table of a jump */
    uint16_t place;         /* its record in the level's list */
    uint8_t timer, loops;
    uint8_t count;          /* hero: passes in which nothing hurts. A step: time to the next crumb */
    uint16_t script;
    uint8_t way;            /* 1 right, 2 left, 4 down, 8 up */
    uint8_t speed;
    uint8_t power;          /* punches it takes. Hero: what the punch takes away */
    uint8_t shown;          /* the view draws it: set in each step */
} thing_t;

#define THINGS 15
extern thing_t hero, things[THINGS];
extern thing_t fist;        /* the glove in front of the hero: F_ON while it hits */

#define ATTR_RIGHT 0x01
#define JOY_RIGHT 0x01
#define JOY_LEFT  0x02
#define JOY_DOWN  0x04
#define JOY_UP    0x08
#define JOY_FIRE  0x10

/* --- the game --------------------------------------------------------------*/

#define HERO_WX     0x60    /* the hero's place in the window: the level moves */
#define LEVEL_END   0x0F28
#define WINDOW_W    0xE0
#define NOISE_STEP_UP 1     /* a jump, a fall: its pitch is the hero's height */
#define NOISE_TAKE    2
#define NOISE_PUNCH   3
#define NOISE_FEET    4

typedef struct {
    uint8_t score[3];       /* BCD, the high digits first */
    uint8_t snacks;         /* BCD: 15 give a life */
    uint8_t level;          /* 0 to 3 */
    uint8_t lives;
    uint8_t forever;        /* lives do not go away */
    uint16_t scroll;        /* the left edge of the window in the level */
    int8_t dx;              /* what the last pass added to it */
    uint8_t safe_y;
    uint16_t safe_scroll;
    uint8_t noise;          /* what to hear in this pass, or 0 */
    uint8_t bar;            /* 0 to 4: the strength of the punch, on the panel */
    uint8_t passes;         /* counts */
    uint8_t moved;          /* the hero came back at another place: do not glide there */
} game_t;
extern game_t game;

enum { PASS_ON, PASS_DONE, PASS_OVER };

void rules_new(void);               /* a new game */
void rules_level(void);             /* game.level from its start; level_map has it */
uint8_t rules_pass(uint8_t joy);    /* one pass: PASS_ */
void rules_chase(void);             /* the ghost of the scene before a level */
void rules_chase_pass(void);
void rules_chase_end(void);
void rules_unpack(const uint8_t *from);     /* a level's packed map to level_map */

#endif
