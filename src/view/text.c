/* Texts. The letters are those of the ROM, each drawn twice, one pixel apart, as in the original.
 * The texts themselves are in the player's file. */
#include <string.h>

#include "tilemap/tilemap.h"
#include "view/inside.h"

static uint8_t font[768];           /* codes 32 to 127 */

void font_get(void)
{
    ZXN_WRITE_MMU2(PAGE_L2);        /* the function writes from 256 bytes further */
    sp_font_rom_copy((void *)0x4000);
    memcpy(font, (const uint8_t *)0x4100, 768);
}

/* The ramp of each colour of the Spectrum: tools/art/palette.py. */
static const uint8_t ramps_room[8] = { 0, 22 * 8, 7 * 8, 12 * 8, 8 * 8, 14 * 8, 10 * 8, 0 };
BANK_TABLE(uint8_t, ramps);

static uint8_t put_x, put_y, tall, ink_top, ink_low, paper_now;

static void letter(const uint8_t *bits)
{
    uint8_t y = put_y, n, k, b, x, colour, *to;

    for (n = 0; n != 8; ++n) {
        b = bits[n];
        b |= b << 1;
        for (k = 0; k <= tall; ++k, ++y) {
            if (tall)
                colour = n < 4 ? ink_top + 7 - n : ink_low + 9 - n;
            else
                colour = ink_top + 7 - (n >> 1);
            to = place(put_x, y);
            for (x = 0x80; x; x >>= 1)
                *to++ = b & x ? colour : paper_now;
        }
    }
    put_x += 8;
}

void letters(uint8_t column, uint8_t row, const uint8_t *text, uint8_t n, uint8_t ink, uint8_t paper)
{
    put_x = column << 3;
    put_y = row << 3;
    tall = 0;
    ink_top = ink_low = ramps[ink & 7];
    paper_now = paper;
    for (; n; --n)
        letter(font + ((uint16_t)(*text++ - 32) << 3));
}

void text_print(uint16_t at)
{
    uint8_t text[255], *p = text, c, glyph[8];
    uint16_t shapes = 0;

    orig_copy(at, text, 255);
    tall = 0;
    ink_top = ink_low = 0;
    paper_now = CLEAR;
    do {
        c = *p++;
        switch (c) {
        case 0:
            put_x = *p++ << 3;
            put_y = *p++ << 3;
            break;
        case 1:
            ink_top = ramps[*p++ & 7];
            tall = 0;
            break;
        case 2:
            ink_top = ramps[*p++ & 7];
            ink_low = ramps[*p++ & 7];
            tall = 1;
            break;
        case 3:
            tall = 0;
            ink_top = 0;
            break;
        case 4:                     /* the parts of the frame, or the ROM's letters again */
            shapes = p[0] | (uint16_t)p[1] << 8;
            if (shapes == 0x3C00)
                shapes = 0;
            else
                ink_top = 10 * 8;
            p += 2;
            break;
        default:
            if (shapes) {
                orig_copy(shapes + ((uint16_t)(c & 0x7F) << 3), glyph, 8);
                letter(glyph);
            } else
                letter(font + ((uint16_t)((c & 0x7F) - 32) << 3));
        }
        if (p > text + 240) {       /* the menu is longer than the buffer */
            at += (uint8_t)(p - text);
            orig_copy(at, text, 255);
            p = text;
        }
    } while (!(c & 0x80));
}
