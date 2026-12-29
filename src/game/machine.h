/* Main memory: the interrupt, the keys, the speaker, and the ways into the banks. */
#ifndef MACHINE_H
#define MACHINE_H

#include <stdint.h>

/* --- time ------------------------------------------------------------------*/
#define PASS_UNITS 18               /* a pass of the rules: 3 frames of 50 Hz, in 1/300 s */
#define UNITS_50   6
extern volatile uint8_t frames;     /* counts the frames of the screen */
extern uint8_t frame_units;         /* 6 at 50 Hz, 5 at 60 Hz */
void machine_on(void);              /* starts the interrupt */
void frame_wait(void);              /* to the start of the next one */

/* What the interrupt gives to the hardware for the next picture. */
extern volatile uint8_t show_scroll;        /* Layer 2, above the panel */
extern volatile uint16_t show_far;          /* the backdrop, 0 to 319 */
extern volatile uint8_t show_left, show_right;      /* the edges of Layer 2, above the panel */

/* --- the controls ----------------------------------------------------------*/
extern uint8_t controls[8];         /* as the original has them: 2 bytes for the menu's line, 1 for
                                       Kempston, 5 keys: left, right, up, down, fire */
uint8_t joy_read(void);             /* JOY_ of rules.h */
uint8_t key_down(uint8_t code);     /* a key by the original's code, 0 to 39 */
#define KEY_NONE 0xFF
uint8_t key_scan(void);             /* the code of the one key that is down, or KEY_NONE */

/* --- the speaker -----------------------------------------------------------*/
void noise_play(uint8_t noise, uint8_t y);  /* NOISE_ of rules.h. It takes up to 8 ms, as the original */

/* --- the banks -------------------------------------------------------------*/
void view_do(uint8_t what, uint8_t n);      /* V_ of view.h */
void *view_run(void *what);
void *flow_run(void);

/* Copies n bytes of the original's memory. `to` is not in 0x4000 to 0x5FFF, and the bytes are in one page. */
void orig_copy(uint16_t from, void *to, uint16_t n);

/* For the tests. */
extern volatile uint16_t pictures, frames_late, passes_done;

#endif
