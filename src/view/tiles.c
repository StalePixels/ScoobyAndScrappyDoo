/* The level in Layer 2, and what is far behind it in the tilemap. */
#include <string.h>

#include "view/inside.h"

#define PAGE_TILES 54               /* the group `tiles`: 256 bytes each, from tile 0 on */

uint8_t *place(uint8_t x, uint8_t y)
{
    ZXN_WRITE_MMU2(PAGE_L2 + (y >> 5));
    return (uint8_t *)(0x4000 | (uint16_t)(y & 31) << 8 | x);
}

/* The tile behind a tile that stands free is that of the wall beside it. */
static const uint8_t walls[][2] = {
    { 0x09, 0x09 }, { 0x0C, 0x0C }, { 0x2F, 0x0C }, { 0x30, 0x0C }, { 0x49, 0x0C }, { 0x4B, 0x0C },
    { 0x54, 0x54 }, { 0x69, 0x54 }, { 0x6A, 0x54 }, { 0x6B, 0x54 }, { 0x27, 0x28 }, { 0x28, 0x28 }
};
static const uint8_t stands_free[] = {
    0x0B, 0x0D, 0x0E, 0x11, 0x12, 0x1E, 0x1F, 0x22, 0x23, 0x25, 0x26, 0x3F, 0x40, 0x42, 0x44, 0x53, 0x5C, 0x5D,
    0x63, 0x64, 0x65, 0x6C, 0x6D, 0x74, 0x77, 0x7E, 0x7F
};
BANK_ARRAY(uint8_t, wall_of, 128);
BANK_ARRAY(uint8_t, is_free, 128);
BANK_ARRAY(uint8_t, columns, 16);   /* the column of the level at each place of the ring */

static void tables(void)
{
    uint8_t n;

    for (n = 0; n != sizeof walls / 2; ++n)
        wall_of[walls[n][0]] = walls[n][1];
    for (n = 0; n != sizeof stands_free; ++n)
        is_free[stands_free[n]] = 1;
}

static uint8_t behind(const uint8_t *at, uint8_t row, uint8_t column)
{
    uint8_t w;

    if (column && (w = wall_of[at[-1]]))
        return w;
    if (column != 255 && (w = wall_of[at[1]]))
        return w;
    if (row && (w = wall_of[at[-256]]))
        return w;
    return row != 7 ? wall_of[at[256]] : 0;
}

static void tile_put(uint8_t t, uint8_t x, uint8_t y, uint8_t over)
{
    const uint8_t *from = AT3((uint16_t)(t & 31) << 8);

    ZXN_WRITE_MMU3(PAGE_TILES + (t >> 5));
    if (over) {
        half_over(from, place(x, y));
        half_over(from + 128, place(x, y + 8));
    } else {
        half_copy(from, place(x, y));
        half_copy(from + 128, place(x, y + 8));
    }
}

static void column_draw(uint8_t column)
{
    uint8_t row, x = column << 4, y = 8, t[8], b[8];
    const uint8_t *at = level_map + column;

    for (row = 0; row != 8; ++row, at += 256) {
        t[row] = *at;
        b[row] = is_free[*at] ? behind(at, row, column) : 0;
    }
    for (row = 0; row != 8; ++row, y += 16) {
        if (b[row])
            tile_put(b[row], x, y, 0);
        tile_put(t[row], x, y, b[row]);
    }
    ZXN_WRITE_MMU3(PAGE_RULES);
    columns[column & 15] = column;
}

void level_columns(void)
{
    uint8_t c = (uint8_t)((game.scroll + 8) >> 4), n;

    for (n = 0; n != 15; ++n, ++c)
        if (columns[c & 15] != c)
            column_draw(c);
}

void level_draw(void)
{
    uint8_t c = (uint8_t)((game.scroll + 8) >> 4), n;

    if (!wall_of[0x0C])
        tables();
    for (n = 0; n != 15; ++n, ++c)
        column_draw(c);
}

/* A file of a backdrop: 40 x 18 tile numbers, 16 colours, the tiles. */
void backdrop(uint8_t n)
{
    const uint8_t *from = (const uint8_t *)0x4000;
    uint8_t i;

    ZXN_WRITE_MMU2(PAGE_FAR + n);
    ZXN_WRITE_MMU3(PAGE_TILEMAP);
    ZXN_NEXTREG(0x6B, 0x20);
    memset(AT3(0), from[0], 1280);
    memcpy(AT3(4 * 40), from, 720);
    memcpy(AT3(0x500), from + 752, 6400);
    ZXN_WRITE_MMU3(PAGE_RULES);
    ZXN_NEXTREG(0x43, 0x30);        /* the first palette of the tilemap */
    ZXN_NEXTREG(0x40, 0);
    from += 720;
    for (i = 32; i; --i)
        ZXN_NEXTREGA(0x44, *from++);
    ZXN_NEXTREG(0x43, 0);
    ZXN_NEXTREG(0x6E, 0x20);        /* the map at 0x6000, the tiles at 0x6500 */
    ZXN_NEXTREG(0x6F, 0x25);
    ZXN_NEXTREG(0x6C, 0);
    ZXN_NEXTREG(0x4C, 15);
    ZXN_NEXTREG(0x31, 0);
    ZXN_NEXTREG(0x6B, 0xA0);
}
