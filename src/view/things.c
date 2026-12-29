/* The hero and the things as sprites of 16 x 16 pixels, 8 bits a pixel.
 *
 * At the start each picture is cut into patterns, and they stay in RAM. The 64 patterns of the
 * hardware are a store: a pattern that a picture of the screen needs keeps its place, and one that
 * is not there takes the place of one that the picture does not need. */
#include <string.h>

#include "view/inside.h"

#define FIRST PIC_HERO_RUN1
#define PICTURES (PIC_THINGS_PILLAR - PIC_HERO_RUN1 + 1)
#define PLANK  (PIC_THINGS_PLANK - FIRST)
#define LEDGE  (PIC_THINGS_LEDGE - FIRST)
#define CRUMBS PICTURES             /* plank and ledge with 4 and with 2 lines */
#define NONE 255
#define SLOTS 64
#define LIST 100

static uint8_t parts[PICTURES + 4][4];      /* left and right, then the two below: patterns */
BANK_ARRAY(uint16_t, offset, PICTURES);     /* of each picture in the original, from 0x4000 */
static uint8_t patterns;                    /* how many there are */

BANK_ARRAY(uint8_t, slot_of, 160);          /* the slot of each pattern, or NONE */
BANK_ARRAY(uint8_t, owner, SLOTS);          /* and the pattern of each slot */
static uint8_t now, hand;
BANK_ARRAY(uint8_t, needed, SLOTS);          /* the picture that needed the slot last */
BANK_ARRAY(uint8_t, to_send, SLOTS);        /* slots with a pattern that things_show has to send */
static uint8_t sends;
BANK_ARRAY(uint8_t, list, LIST * 4);       /* the attributes of the next picture */
static uint8_t *put_at;                     /* their end. `list`: they are shown */
static uint8_t sprites, sprites_before;

int8_t glide[19][17];
uint8_t chase_on;

typedef struct {
    uint8_t on;
    uint8_t picture;
    uint8_t left;
    uint16_t x;             /* before the last pass, and how far it went since */
    int16_t y;
    int8_t dx, dy;
    uint16_t x_now;
    int16_t y_now;
    uint16_t place;
    uint16_t seen;          /* the address of `picture` */
} spot_t;
BANK_ARRAY(spot_t, spots, THINGS + 1);      /* the hero is the last */
static uint16_t scroll_from;
static int8_t scroll_by;
static uint8_t fresh;

/* --- patterns --------------------------------------------------------------*/

BANK_ARRAY(uint8_t, tile, 256);

static uint8_t cut(const uint8_t *from, uint8_t wide, uint8_t lines)
{
    uint8_t y, x, some = 0, *to = tile;

    memset(tile, CLEAR, 256);
    for (y = 0; y != lines; ++y, from += 24, to += 16)
        for (x = 0; x != wide; ++x)
            if ((to[x] = from[x]) != CLEAR)
                some = 1;
    if (!some)
        return NONE;
    ZXN_WRITE_MMU2(PAGE_CUT + (patterns >> 5));
    memcpy((uint8_t *)(0x4000 | (uint16_t)(patterns & 31) << 8), tile, 256);
    return patterns++;
}

static void cut_picture(uint8_t n, const pic_t *pic, uint8_t lines)
{
    const uint8_t *from = AT3(pic->off);
    uint8_t *p = parts[n], first = lines > 16 ? 16 : lines;

    ZXN_WRITE_MMU3(pic->page);
    p[0] = cut(from, 16, first);
    p[1] = cut(from + 16, 8, first);
    p[2] = p[3] = NONE;
    if (lines > 16) {
        from += 16 * 24;
        p[2] = cut(from, 16, lines - 16);
        p[3] = cut(from + 16, 8, lines - 16);
    }
}

void things_start(void)
{
    pic_t pic;
    uint8_t n, i;
    int8_t way;

    for (n = 0; n != PICTURES; ++n) {
        pic_get(FIRST + n, &pic);
        offset[n] = pic.src;
        cut_picture(n, &pic, (uint8_t)pic.h);
        if (n == PLANK || n == LEDGE) {
            i = n == PLANK ? CRUMBS : CRUMBS + 2;
            cut_picture(i, &pic, 4);
            cut_picture(i + 1, &pic, 2);
        }
    }
    ZXN_WRITE_MMU3(PAGE_RULES);
    memset(slot_of, NONE, 160);
    memset(owner, NONE, SLOTS);
    for (n = 0; n != 19; ++n)
        for (way = -8; way != 9; ++way)
            glide[n][way + 8] = (int8_t)((way * n + 8 * 18) / 18 - 8);      /* always down */
    memset(list, 0, 256);           /* no sprite at all */
    attributes_send(list, 256);
    attributes_go(list, 256);
    put_at = list;                  /* nothing to show yet */
}

static uint8_t slot_for(uint8_t pattern)
{
    uint8_t s = slot_of[pattern];

    if (s == NONE) {
        if (sends == SLOTS)
            return NONE;
        for (s = SLOTS; s; --s) {
            hand = (hand + 1) & (SLOTS - 1);
            if (needed[hand] != now)
                break;
        }
        if (!s)
            return NONE;
        s = hand;
        if (owner[s] != NONE)
            slot_of[owner[s]] = NONE;
        owner[s] = pattern;
        slot_of[pattern] = s;
        to_send[sends++] = s;
    }
    needed[s] = now;
    return s;
}

/* --- after a pass ----------------------------------------------------------*/

static uint16_t look_address(const thing_t *t)
{
    uint16_t at = t->look;

    if (t->flags & F_DIRECT)
        return at;
    if (t->flags & F_FOUR)
        at += (t->frame & 12) >> 1;
    else if (t->flags & F_WALKS)
        at += (t->frame & 4) >> 1;
    return FACT(at) | (uint16_t)FACT(at + 1) << 8;
}

static void spot_set(spot_t *s, const thing_t *t, uint8_t n)
{
    uint16_t at, x = t->x;
    int16_t y = t->y, d;
    uint8_t was = s->on && s->place == t->place && !fresh;

    s->on = t->shown;
    if (!s->on)
        return;
    at = look_address(t);
    if (at != s->seen) {
        s->seen = at;
        at -= 0x4000;
        for (s->picture = 0; s->picture != PICTURES - 1 && offset[s->picture] != at; ++s->picture)
            ;
    }
    if (y >= 0xC0)
        y -= 256;
    s->left = 0;
    if (t->flags & F_LEFT) {
        s->left = 1;
        if (!(t->flags & (F_DIRECT | F_FOUR)))
            s->left = 2;
    }
    s->x = x;
    s->y = y;
    s->dx = s->dy = 0;
    if (was && n != THINGS) {
        d = x - s->x_now;
        if (d >= -8 && d <= 8) {
            s->x = s->x_now;
            s->dx = (int8_t)d;
        }
    }
    if (was) {
        d = y - s->y_now;
        if (d >= -8 && d <= 8) {
            s->y = s->y_now;
            s->dy = (int8_t)d;
        }
    }
    s->x_now = x;
    s->y_now = y;
    s->place = t->place;
}

void things_new(void)
{
    fresh = 1;
}

void things_pass(void)
{
    uint8_t n;
    int16_t d;

    if (game.moved)
        fresh = 1;
    d = game.scroll - (scroll_from + scroll_by);
    if (fresh || d < -8 || d > 8) {
        scroll_from = game.scroll;
        scroll_by = 0;
    } else {
        scroll_from += scroll_by;
        scroll_by = (int8_t)d;
    }
    for (n = 0; n != THINGS; ++n)
        spot_set(&spots[n], &things[n], n);
    spot_set(&spots[THINGS], &hero, THINGS);
    fresh = 0;
}

/* --- a picture -------------------------------------------------------------*/

static void put(uint8_t pattern, int16_t x, uint8_t y, uint8_t left)
{
    uint8_t s;

    if (pattern == NONE || (uint16_t)(x - 17) > 302 || sprites == LIST)
        return;
    s = slot_for(pattern);
    if (s == NONE)
        return;
    *put_at++ = (uint8_t)x;
    *put_at++ = y;
    *put_at++ = left ? 8 | (uint8_t)((uint16_t)x >> 8) : (uint8_t)((uint16_t)x >> 8);
    *put_at++ = 0x80 | s;
    ++sprites;
}

void things_picture(uint8_t part)
{
    const int8_t *g = glide[part] + 8;
    uint16_t scroll = scroll_from + g[scroll_by];
    int16_t x, y, edge = 40;
    uint8_t n = THINGS, i;
    const uint8_t *p;
    spot_t *s;

    ++now;
    if (!now)
        memset(needed, 0, SLOTS), now = 1;
    sprites = 0;
    put_at = list;
    if (chase_on)
        edge = 32;
    else {
        show_scroll = (uint8_t)scroll - 8;
        show_far = (scroll >> 2) % 320;
    }
    /* The last thing is in front, and the hero is behind all. */
    do {
        i = n ? n - 1 : THINGS;
        s = &spots[i];
        if (!s->on)
            continue;
        if (i == THINGS)
            x = HERO_WX;
        else
            x = s->x + g[s->dx] - scroll;
        x += edge;
        y = s->y + g[s->dy] + edge;
        p = parts[s->picture];
        if (i != THINGS && things[i].height < 5) {
            if (s->picture == PLANK)
                p = parts[CRUMBS + (things[i].height < 3)];
            else if (s->picture == LEDGE)
                p = parts[CRUMBS + 2 + (things[i].height < 3)];
        }
        if (s->left) {
            if (s->left == 2)
                x -= 4;
            put(p[0], x + 8, (uint8_t)y, 1);
            put(p[1], x - 8, (uint8_t)y, 1);
            put(p[2], x + 8, (uint8_t)y + 16, 1);
            put(p[3], x - 8, (uint8_t)y + 16, 1);
        } else {
            put(p[0], x, (uint8_t)y, 0);
            put(p[1], x + 16, (uint8_t)y, 0);
            put(p[2], x, (uint8_t)y + 16, 0);
            put(p[3], x + 16, (uint8_t)y + 16, 0);
        }
    } while (n--);
    n = sprites;
    while (n < sprites_before) {            /* those of the last picture go */
        *put_at++ = 0;
        *put_at++ = 0;
        *put_at++ = 0;
        *put_at++ = 0;
        ++n;
    }
    sprites_before = sprites;
}

void things_show(void)
{
    uint8_t n, s, p;

    for (n = 0; n != sends; ++n) {
        s = to_send[n];
        p = owner[s];
        ZXN_WRITE_MMU2(PAGE_CUT + (p >> 5));
        pattern_send((const uint8_t *)(0x4000 | (uint16_t)(p & 31) << 8), s);
    }
    sends = 0;
    if (put_at != list)
        attributes_send(list, (uint16_t)(put_at - list));
    put_at = list;
    ++pictures;
}

void things_off(void)
{
    uint8_t n;

    for (n = 0; n != THINGS + 1; ++n)
        spots[n].on = 0;
    fresh = 1;
    things_picture(0);
    things_show();
}

void things_clip(uint8_t left, uint8_t right, uint8_t top, uint8_t bottom)
{
    ZXN_NEXTREG(0x1C, 0x02);
    ZXN_NEXTREGA(0x19, left);
    ZXN_NEXTREGA(0x19, right);
    ZXN_NEXTREGA(0x19, top);
    ZXN_NEXTREGA(0x19, bottom);
    /* The tilemap counts from 32 pixels outside, and in pairs of pixels. */
    ZXN_NEXTREG(0x1C, 0x08);
    ZXN_NEXTREGA(0x1B, (left >> 1) + 16);
    ZXN_NEXTREGA(0x1B, (right >> 1) + 16);
    ZXN_NEXTREGA(0x1B, top + 32);
    ZXN_NEXTREGA(0x1B, bottom + 32);
}
