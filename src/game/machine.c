#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "rules/rules.h"
#include "game/machine.h"
#include "game/pages.h"

volatile uint8_t frames;
uint8_t frame_units;
uint8_t controls[8];
volatile uint8_t show_scroll, show_left, show_right = 255;
volatile uint16_t show_far;
volatile uint16_t pictures, frames_late, passes_done;

/* What the flow gives to the view. */
uint16_t view_text;
uint8_t view_line[12], view_column, view_row, view_ink;

/* --- the interrupt ---------------------------------------------------------*/

static uint8_t vectors[63];         /* 32 of them, on a multiple of 32 */

/* The picture above the panel starts. The copper puts the scroll and the edges back for the panel. */
static void frame(void)
{
    ++frames;
    ZXN_NEXTREGA(0x16, show_scroll);
    ZXN_NEXTREG(0x1C, 0x01);
    ZXN_NEXTREGA(0x18, show_left);
    ZXN_NEXTREGA(0x18, show_right);
    ZXN_NEXTREG(0x18, 0);
    ZXN_NEXTREG(0x18, 191);
    ZXN_NEXTREGA(0x2F, (uint8_t)(show_far >> 8));
    ZXN_NEXTREGA(0x30, (uint8_t)show_far);
}

void machine_on(void)
{
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame);
    frame_units = sp_video_is_60hz() ? 5 : UNITS_50;
}

void frame_wait(void)
{
    uint8_t n = frames;

    while (n == frames)
        ;
}

/* --- the controls ----------------------------------------------------------*/

/* A code has the half row in bits 0 to 2, from SPACE to CAPS SHIFT, and in bits 3 to 5 the place
 * from the middle of the keyboard to its edge. */
static const uint8_t rows[8] = { 0x7F, 0xBF, 0xDF, 0xEF, 0xF7, 0xFB, 0xFD, 0xFE };

static uint8_t row_read(uint8_t n)
{
    return ~z80_inp((uint16_t)rows[n] << 8 | 0xFE) & 0x1F;
}

uint8_t key_down(uint8_t code)
{
    return row_read(code & 7) & (0x10 >> (code >> 3));
}

uint8_t key_scan(void)
{
    uint8_t n, b, bits, found = KEY_NONE;

    for (n = 0; n != 8; ++n) {
        bits = row_read(n);
        for (b = 0; b != 5; ++b)
            if (bits & (0x10 >> b)) {
                if (found != KEY_NONE)
                    return KEY_NONE;
                found = b << 3 | n;
            }
    }
    return found;
}

uint8_t joy_read(void)
{
    uint8_t r = 0;

    if (controls[2])
        return z80_inp(0x1F) & 0x1F;
    if (key_down(controls[3]))
        r = JOY_LEFT;
    else if (key_down(controls[4]))
        r = JOY_RIGHT;
    if (key_down(controls[5]))
        r |= JOY_UP;
    else if (key_down(controls[6]))
        r |= JOY_DOWN;
    if (key_down(controls[7]))
        r |= JOY_FIRE;
    return r;
}

/* --- the speaker -----------------------------------------------------------*/

/* A sound is a row of waits. After each the speaker turns over. The waits of the original count in
 * 13 T-states of 3.5 MHz, and so do these: the CPU goes at that speed while one plays. */
static uint8_t waits[65];           /* 0 ends it */
void speaker_play(const uint8_t *waits) __z88dk_fastcall;

void noise_play(uint8_t noise, uint8_t y)
{
    uint8_t n, i, b, refresh = frames;

    n = noise == NOISE_STEP_UP ? 10 : noise == NOISE_FEET ? 32 : 64;
    if (noise == NOISE_FEET && game.level == 2)
        return;                     /* no feet on the carpet */
    for (i = 0; i != n; ++i) {
        if (noise == NOISE_STEP_UP)
            b = y + 0x40 - 1;
        else if (noise == NOISE_TAKE)
            b = n - i;
        else {                      /* the refresh register counts the instructions of the loop */
            b = (refresh & 0x7C) >> 2;
            refresh += 12 + b;
            b = b ? b + 1 : 255;    /* 0 is 256 there, and the end here */
        }
        waits[i] = b;
    }
    waits[n] = 0;
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0);
    speaker_play(waits);
    ZXN_NEXTREG(REG_TURBO_MODE, 3);
    intrinsic_ei();
}

/* --- the banks -------------------------------------------------------------*/

void view_do(uint8_t what, uint8_t n)
{
    sp_far16_ptr(view_run, (void *)((uint16_t)n << 8 | what), SP_BANK16(BANK_VIEW));
}

void orig_copy(uint16_t from, void *to, uint16_t n)
{
    uint8_t old = ZXN_READ_MMU2();

    ZXN_WRITE_MMU2(ORIG_PAGE(from));
    memcpy(to, ORIG_AT2(from), n);
    ZXN_WRITE_MMU2(old);
}
