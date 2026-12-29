/* The panel, the scene before a level, the texts' ground, and the end. */
#include <string.h>

#include "dma/dma.h"
#include "view/inside.h"

#define PAGE_STRIP 73               /* 16 lines of 256 pixels: the ground of the runners */
#define TEXT_FRAME 0xD8CA

void lines_clear(void)
{
    uint8_t y;

    for (y = 0; y != 128; y += 32)
        sp_dma_fill(place(0, y), 0x2000, CLEAR);
    sp_dma_fill(place(0, 128), 0x800, CLEAR);
}

void picture_put(uint8_t n, uint8_t x, uint8_t y)
{
    pic_t pic;
    uint8_t lines;
    uint16_t at;

    pic_get(n, &pic);
    at = pic.off;
    for (lines = (uint8_t)pic.h; lines; --lines, ++y, at += pic.w) {
        ZXN_WRITE_MMU3(pic.page + (uint8_t)(at >> 13));
        memcpy(place(x, y), AT3(at & 0x1FFF), pic.w);
    }
    ZXN_WRITE_MMU3(PAGE_RULES);
}

/* --- the panel -------------------------------------------------------------*/

static uint8_t score_was[3], lives_was, snacks_was, bar_was;

/* The part of the strength bar from 0, the lowest: as the picture has it, or dark. */
static void bar_part(uint8_t n, uint8_t on)
{
    pic_t pic;                      /* on the stack: pic_get cannot write to 0xE000 and up */
    uint8_t y = 168 - (n << 3), end = y + 8, x, c, *to;
    const uint8_t *from;
    uint16_t at;

    pic_get(PIC_BIG_PANEL, &pic);
    for (; y != end; ++y) {
        at = pic.off + ((uint16_t)(y - PANEL_Y) << 8) + 200;
        ZXN_WRITE_MMU3(pic.page + (uint8_t)(at >> 13));
        from = AT3(at & 0x1FFF);
        to = place(200, y);
        for (x = 8; x; --x) {
            c = *from++;
            *to++ = on || c < 8 ? c : (c & 0xF8) | 1;
        }
    }
    ZXN_WRITE_MMU3(PAGE_RULES);
}

static void number(uint8_t column, uint8_t row, const uint8_t *bcd, uint8_t n)
{
    uint8_t text[6], *p = text, i;

    for (i = 0; i != n; ++i, ++bcd) {
        *p++ = '0' + (*bcd >> 4);
        *p++ = '0' + (*bcd & 15);
    }
    letters(column, row, text, n << 1, 6, 0);
}

void panel_numbers(uint8_t all)
{
    uint8_t n, c;

    if (all || memcmp(score_was, game.score, 3)) {
        memcpy(score_was, game.score, 3);
        number(15, 19, game.score, 3);
    }
    if (all || lives_was != game.lives) {
        lives_was = game.lives;
        c = '0' + game.lives;
        letters(16, 22, &c, 1, 6, 0);
    }
    if (all || snacks_was != game.snacks) {
        snacks_was = game.snacks;
        number(18, 22, &game.snacks, 1);
    }
    for (n = 0; n != 4; ++n)
        if (all || (n < bar_was) != (n < game.bar))
            bar_part(n, n < game.bar);
    bar_was = game.bar;
}

void panel_all(void)
{
    picture_put(PIC_BIG_PANEL, 0, PANEL_Y);
    panel_numbers(1);
}

/* --- after a level ---------------------------------------------------------*/

void dissolve(uint8_t step)
{
    uint8_t y, seed = step * 37;

    for (y = 8; y != PANEL_Y; ++y) {
        seed = seed * 5 + 113;
        row_dissolve(place(0, y), seed);
    }
}

/* --- the scene before a level ----------------------------------------------*/

static uint8_t roll, count, runners;

static void ground(void)
{
    uint8_t y;

    ZXN_WRITE_MMU3(PAGE_STRIP);
    for (y = 0; y != 16; ++y)
        memcpy(place(64, 88 + y), AT3((uint16_t)y << 8 | roll), 128);
    ZXN_WRITE_MMU3(PAGE_RULES);
}

static void runners_draw(void)
{
    static const uint8_t man[4] = { PIC_CHASE_SHAGGY1, PIC_CHASE_SHAGGY2, PIC_CHASE_SHAGGY1, PIC_CHASE_SHAGGY2 };

    runners = count >> 2 & 3;
    picture_put(PIC_CHASE_SCOOBY1 + runners, 112, 50);
    picture_put(man[runners], 136, 14);
}

void chase_start(void)
{
    pic_t pic;
    uint8_t y, x, *to;
    const uint8_t *from;

    lines_clear();
    show_scroll = show_left = 0;
    show_right = 255;
    show_far = 0;
    pic_get(PIC_TILES_T01, &pic);
    for (y = 0; y != 16; ++y) {
        ZXN_WRITE_MMU3(pic.page);
        ZXN_WRITE_MMU2(PAGE_STRIP);
        from = AT3(pic.off + (y << 4));
        to = (uint8_t *)(0x4000 | (uint16_t)y << 8);
        for (x = 0; x != 9; ++x, to += 16)
            memcpy(to, from, 16);
    }
    ZXN_WRITE_MMU3(PAGE_RULES);
    text_print(TEXT_FRAME);
    count = roll = 0;
    ground();
    runners_draw();
    chase_on = 1;
    things_new();
}

/* The frame interrupt was just now. */
void chase_step(uint8_t n)
{
    things_show();
    if (n) {
        count = (count + n) & 15;
        roll = (roll + (n << 2)) & 15;
        show_far += n;
        if (show_far >= 320)
            show_far -= 320;
        ground();
        if ((count >> 2 & 3) != runners)
            runners_draw();
        things_pass();
    }
    things_picture(18);
}

void end_draw(void)
{
    picture_put(PIC_BIG_END1, 72, 0);
    picture_put(PIC_BIG_END2, 72, 48);
}
