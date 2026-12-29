/* Bank view: all that can be seen. main memory calls it with view_do(V_..., n).
 *
 * Layer 2 has the level as a ring of 256 pixels, and below line 136 the panel. The tilemap has what
 * is far behind, and shows where Layer 2 is transparent. The hero and the things are sprites. */
#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>

enum {
    V_START,        /* once: sprites, colours, the panel */
    V_CLEAR,        /* nothing above the panel but backdrop n */
    V_TEXT,         /* prints the text of the original at view_text */
    V_LINE,         /* n characters of view_line at view_column, view_row, in view_ink */
    V_PANEL,        /* score, lives, snacks and bar, where they changed. n: all of it */
    V_LEVEL,        /* the level at its start */
    V_PASS,         /* after a pass of the rules */
    V_PICTURE,      /* makes the next picture ready: n of 18 parts of the way to the last pass */
    V_SHOW,         /* shows it. Right after the frame interrupt */
    V_OFF,          /* no things */
    V_DISSOLVE,     /* one step of eight */
    V_CHASE,        /* the scene before a level */
    V_CHASE_STEP,   /* and n frames of it */
    V_END           /* the last picture */
};

/* In main memory: two banks use them. */
extern uint16_t view_text;
extern uint8_t view_line[12], view_column, view_row, view_ink;

#endif
