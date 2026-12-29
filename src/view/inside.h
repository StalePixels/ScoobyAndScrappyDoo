/* What the files of bank view share. MMU3 has the rules' page between two calls, so a function that
 * maps something else there puts PAGE_RULES back. MMU2 is free here. */
#ifndef INSIDE_H
#define INSIDE_H

#include <stdint.h>
#include <arch/zxn.h>

#include "spooge.h"
#include "rules/rules.h"
#include "game/machine.h"
#include "game/pages.h"
#include "view/view.h"

#define CLEAR PIC_TRANSPARENT
#define PANEL_Y 136
#define WINDOW_BOTTOM 135
#define AT3(offset) ((uint8_t *)(0x6000 | (offset)))

/* A place of Layer 2, with its page in MMU2: good to the end of the 32 lines it is in. */
uint8_t *place(uint8_t x, uint8_t y);

/* blit.asm. Rows go 256 bytes further in Layer 2. */
void half_copy(const uint8_t *from, uint8_t *to) __z88dk_callee;    /* 16 x 8 */
void half_over(const uint8_t *from, uint8_t *to) __z88dk_callee;    /* and CLEAR leaves what is there */
void row_dissolve(uint8_t *at, uint8_t seed) __z88dk_callee;        /* 256 pixels: half of them go */
void pattern_send(const uint8_t *from, uint8_t slot) __z88dk_callee;
void attributes_send(const uint8_t *from, uint16_t n) __z88dk_callee;    /* from sprite 0 on */
void attributes_go(const uint8_t *from, uint16_t n) __z88dk_callee;      /* and those after them */

/* WORKAROUND(z88dk #3217): the plain form is  static type name[size];  z80asm warns "integer range"
 * where the code takes the high byte of the address of an array in a bank. Through a pointer it
 * does not. BANK_TABLE is for the same with values: after  static const type name_room[] = {...}; */
#define BANK_ARRAY(type, name, size) \
    static type name##_room[size]; \
    static type *name = name##_room
#define BANK_TABLE(type, name) static const type *name = name##_room

/* tiles.c */
void level_draw(void);              /* all of the window at game.scroll */
void level_columns(void);           /* the columns that came in */
void backdrop(uint8_t n);

/* text.c */
void font_get(void);
void text_print(uint16_t at);
void letters(uint8_t column, uint8_t row, const uint8_t *text, uint8_t n, uint8_t ink, uint8_t paper);

/* things.c */
void things_start(void);
void things_new(void);              /* nothing to glide from */
void things_pass(void);
void things_picture(uint8_t part);
void things_show(void);
void things_off(void);
void things_clip(uint8_t left, uint8_t right, uint8_t top, uint8_t bottom);
extern int8_t glide[19][17];        /* [part][way + 8] */
extern uint8_t chase_on;            /* places are those of the screen */

/* scenes.c */
void lines_clear(void);             /* Layer 2 above the panel */
void picture_put(uint8_t n, uint8_t x, uint8_t y);
void panel_all(void);
void panel_numbers(uint8_t all);
void dissolve(uint8_t step);
void chase_start(void);
void chase_step(uint8_t n);
void end_draw(void);

#endif
