#include <stdint.h>
#include <string.h>

#include "rules.h"


/* tiles */
#define TILE_RIGHT  0x01    /* stops what goes right */
#define TILE_LEFT   0x02
#define TILE_FLOOR  0x04
#define TILE_ROOF   0x08
#define TILE_SPRING 0x10
#define TILE_HURTS  0x20

#define OUT_OF_WINDOW 0x80  /* the first line below the window */
#define GONE          0x90  /* from here to 0xBF or 0xEF a thing fell out of the level */

#define PICTURE_PUNCH      0x9289
#define PICTURE_BIG_PUNCH  0x9319
#define PICTURE_CARPET_HIT 0x9439
#define PICTURE_CAUGHT     0x94C9
#define LOOK_RUN           0x8540
#define LOOK_CARPET        0x8548
#define LOOK_POINTS_250    0x85E8
#define LOOK_POINTS_500    0x85F0
#define SCRIPT_THROWN      0x8679   /* up and then down, out of the window */
#define TYPES              0x8F89
#define SCRIPTS_5F         0xB1     /* in low_5f */
#define CARPET_LEVEL       2

static uint8_t found;       /* the bits of the tiles that the last test found */
static uint8_t held;        /* passes with fire down, 0 to 7 */
static uint8_t latched;     /* fire is still down from the last punch */
static uint8_t drop;        /* lines in a pass of a fall: 4, or 8 after a spring */
static uint8_t spring;      /* this jump goes twice as high */

static void noise(uint8_t n)
{
    if (!game.noise)
        game.noise = n;
}

/* --- tests of the tiles ----------------------------------------------------*/

static uint8_t tile_bits(uint8_t row, uint8_t column)
{
    return low_5b[level_map[(uint16_t)row << 8 | column]];
}

static uint8_t column_of(uint16_t x)
{
    return (uint8_t)((uint16_t)(x - 8) >> 4);
}

/* The two tiles at a row of the picture that hold t up or stop its head. */
static void row_test(const thing_t *t, uint8_t y)
{
    uint8_t column = column_of(t->x), row = y >> 4, part = (uint8_t)t->x & 15;
    uint8_t first = tile_bits(row, column), second = tile_bits(row, (uint8_t)(column + 1));

    if (!(t->flags & F_NARROW) && t->state & (S_CARPET | S_PUNCH | S_RIDE)) {
        found = part == 12 ? 0 : first;
        if (part)
            found |= second;
    } else {
        found = part == 4 ? 0 : first;
        found |= second;
    }
}

static uint8_t floor_at(const thing_t *t, uint8_t feet)
{
    found = 0;
    if (feet >= OUT_OF_WINDOW || feet & 15)
        return 0;
    row_test(t, feet);
    return found & TILE_FLOOR;
}

static uint8_t on_floor(const thing_t *t)
{
    return floor_at(t, t->y + t->height);
}

static uint8_t under_roof(const thing_t *t)
{
    uint8_t y = t->y - 4;

    found = 0;
    if (y & 0x80)
        return 0;
    row_test(t, y);
    return found & TILE_ROOF;
}

/* The tiles beside t, from its head to its feet. */
static uint8_t side_test(const thing_t *t, uint16_t x, uint8_t stops)
{
    uint8_t column = column_of(x), row = t->y >> 4;
    uint8_t n = (uint8_t)((t->y & 15) + t->height - 1) >> 4;

    found = 0;
    do {
        if (!(row & 8))
            found |= tile_bits(row, column);
        row = (row + 1) & 15;
    } while (n--);
    if ((found & 15) == 15)
        found &= ~TILE_HURTS;       /* a wall hides what hurts behind it */
    return found & stops;
}

static uint8_t wall_right(const thing_t *t)
{
    return side_test(t, t->x + t->width, TILE_RIGHT);
}

static uint8_t wall_left(const thing_t *t)
{
    return side_test(t, t->x, TILE_LEFT);
}

/* --- scripts ---------------------------------------------------------------*/

/* One pass of the script of t. Returns 1 when it says that t goes away. */
static uint8_t script_pass(thing_t *t)
{
    uint16_t at = t->script;
    uint8_t op;

    if (t->timer) {
        --t->timer;
        return 0;
    }
    for (;;) {
        op = FACT(at);
        ++at;
        switch (op) {
        case 0x10:                      /* go one way for some passes */
            t->timer = FACT(at) - 1;
            op = FACT(at + 1);
            at += 2;
            break;
        case 0x20:                      /* back */
            at -= FACT(at);
            continue;
        case 0x30:                      /* back, some times */
            if (!t->loops)
                t->loops = FACT(at);
            else if (!--t->loops) {
                at += 2;
                continue;
            }
            ++at;
            at -= FACT(at);
            continue;
        case 0x40:
            t->speed = FACT(at);
            ++at;
            continue;
        case 0x50:
            t->look = FACT(at) | (uint16_t)FACT(at + 1) << 8;
            t->flags = (t->flags & 0xF8) | FACT(at + 2);
            at += 3;
            continue;
        case 0x60:
            t->flags ^= F_LEFT;
            continue;
        case 0x80:
            return 1;
        }
        t->way = op;                    /* any other code is a way, for this pass */
        t->script = at;
        return 0;
    }
}

/* --- the hero --------------------------------------------------------------*/

static void hero_caught(void)
{
    hero.flags = F_ON | F_DIRECT | F_NARROW | F_GHOST;
    hero.look = PICTURE_CAUGHT;
    fist.flags = 0;
    hero.state = game.level == CARPET_LEVEL ? S_CARPET : 0;
    hero.traits = T_HIDDEN;
    hero.script = SCRIPT_THROWN;
}

/* What the last test found can hurt. */
static void hurt_test(void)
{
    if (!hero.count && found & TILE_HURTS)
        hero.traits |= T_FREE;
}

/* A quick press is a punch. A press of eight passes fills the bar, and the punch comes when fire
 * goes up. `left_over` is what a jump from a thing takes for the bits of a tile, below. */
static uint8_t left_over;

static void punch_test(uint8_t joy)
{
    if (joy & JOY_FIRE) {
        left_over = TILE_SPRING;
        if (game.bar <= held >> 1)
            game.bar = (held >> 1) + 1;
        if (hero.traits & T_STEP)
            return;
        held = (held + 1) & 7;
        if (!held) {
            hero.traits |= T_STEP;
            hero.power = 4;
            return;
        }
        if (latched)
            return;
        latched = 1;
        hero.power = 1;
        hero.look = PICTURE_PUNCH;
    } else if (hero.traits & T_STEP) {
        hero.traits &= ~T_STEP;
        hero.look = PICTURE_BIG_PUNCH;
    } else {
        held = 0;
        game.bar = 0;
        latched = 0;
        return;
    }
    if (hero.state & S_CARPET)
        hero.look = PICTURE_CARPET_HIT;
    hero.state |= S_PUNCH;
    hero.timer = 2;
    hero.flags = (hero.flags | F_DIRECT) & ~F_WALKS;
    fist.flags = F_ON;
    held = 0;
    game.bar = 0;
    left_over = 0;
    noise(NOISE_PUNCH);
}

static void hero_moves(int8_t by, uint8_t *feet)
{
    game.dx = by;
    *feet = 2;
    game.scroll += by;
    hero.x = game.scroll + HERO_WX;
    left_over = 0;
}

/* The hero goes up or down by some lines. */
static void hero_climbs(uint8_t by, uint8_t *feet)
{
    *feet = 0;
    noise(NOISE_STEP_UP);
    hero.y_new += by;
    if (hero.y_new < OUT_OF_WINDOW || hero.y_new >= 0xF0)
        hero.y = hero.y_new;
    else if (hero.y_new < GONE)
        hero_caught();
}

/* The lines of the jump at its place, the table of the original. */
static uint8_t arc_lines(void)
{
    uint8_t n = low_5b[hero.arc];

    return spring ? n << 1 : n;
}

static void hero_height(uint8_t joy, uint8_t *feet)
{
    if (hero.state & S_CARPET) {
        if (joy & JOY_UP) {
            uint8_t roof = under_roof(&hero);

            hurt_test();
            if (!roof) {
                if (hero.y_new < 0xE8 || hero.y_new >= 0xF0)
                    hero_climbs((uint8_t)-4, feet);
                return;
            }
        }
        if (on_floor(&hero)) {
            hurt_test();
            hero.traits |= T_PRIZE;
        } else {
            hurt_test();
            hero_climbs(2, feet);
        }
        return;
    }
    if (hero.state & S_RISE) {
rises:
        if (joy & JOY_UP) {
            uint8_t roof = under_roof(&hero);

            hurt_test();
            if (!roof && hero.arc != 0xFF) {
                ++hero.arc;
                hero_climbs(arc_lines(), feet);
                return;
            }
        }
        hero.state = (hero.state & ~S_RISE) | S_FALL;
    }
    if (hero.state & S_FALL) {
        uint8_t floor = on_floor(&hero);

        hurt_test();
        if (floor || hero.state & S_RIDE) {
            hero.state &= ~S_FALL;
            return;
        }
        if (hero.arc != 0xF4) {
            uint8_t lines = -low_5b[hero.arc];

            if (spring)
                lines <<= 1;
            --hero.arc;
            hero_climbs(lines, feet);
            return;
        }
        --hero.arc;
        hero.state &= ~S_FALL;
    }
    if (!(hero.state & S_RIDE)) {
        uint8_t floor = on_floor(&hero);

        hurt_test();
        if (!floor) {
            hero_climbs(drop, feet);
            return;
        }
        left_over = found;
        hero.traits |= T_PRIZE;
    }
    drop = 4;
    if (!(joy & JOY_UP))
        return;
    hero.state |= S_RISE;
    hero.arc = 0xF4;
    hero.frame = 8;
    /* A fault of the original: on a thing it does not look at a tile here, but at what another
     * test left. So a jump from a thing goes twice as high while fire is down and he stands still. */
    spring = 0;
    if (left_over & TILE_SPRING) {
        spring = 1;
        drop = 8;
    }
    goto rises;                         /* the jump starts in this pass */
}

/* Thrown up and down out of the window; then a life goes, and the hero is back at the last safe
 * place. Returns 0 while he is in the air, 1 when he is back, 2 when it was the last life. */
static uint8_t hero_dying(void)
{
    uint8_t y = hero.y;

    script_pass(&hero);
    if (hero.way & 4)
        y += hero.speed;
    else if (hero.way & 8)
        y -= hero.speed;
    else
        return 0;
    hero.y_new = hero.y = y;
    if (y < OUT_OF_WINDOW || y >= GONE)
        return 0;
    if (!game.forever && !--game.lives)
        return 2;
    hero.flags = F_ON | F_WALKS | F_FOUR | F_NARROW;
    hero.look = game.level == CARPET_LEVEL ? LOOK_CARPET : LOOK_RUN;
    hero.count = 32;
    hero.speed = 0;
    hero.traits &= ~T_HIDDEN;
    game.scroll = game.safe_scroll;
    hero.x = game.scroll + HERO_WX;
    hero.y_new = hero.y = game.safe_y;
    game.moved = 1;
    return 1;
}

static uint8_t hero_pass(uint8_t joy)
{
    uint8_t feet = 0;

    game.dx = 0;
    if (hero.count && !--hero.count) {
        uint8_t y = hero.y + hero.height;

        if (!(y & 15))
            y -= 16;
        floor_at(&hero, y & 0xF0);
        if (found & TILE_HURTS)
            hero.traits |= T_FREE;
    }
    hero.traits &= ~T_PRIZE;
    if (hero.traits & T_HIDDEN) {
        uint8_t r = hero_dying();

        if (r == 2)
            return PASS_OVER;
        if (!r)
            return PASS_ON;
    }

    left_over = 0;
    if (!(hero.state & S_PUNCH))
        punch_test(joy);
    else if (!--hero.timer) {
        hero.state &= ~S_PUNCH;
        hero.look = hero.state & S_CARPET ? LOOK_CARPET : LOOK_RUN;
        hero.flags = (hero.flags | F_WALKS) & ~F_DIRECT;
        fist.flags = 0;
    }

    if (joy & JOY_RIGHT) {
        if (game.scroll == LEVEL_END) {
            if (hero.y == 0x48)
                feet = 0x80;            /* the end of the level */
        } else {
            hero.flags &= ~F_LEFT;
            if (!(hero.state & S_WALL_R)) {
                uint8_t wall = wall_right(&hero);

                left_over = found;
                hurt_test();
                if (!wall)
                    hero_moves(4, &feet);
            }
        }
    } else if (joy & JOY_LEFT && game.scroll) {
        hero.flags |= F_LEFT;
        if (!(hero.state & S_WALL_L)) {
            uint8_t wall = wall_left(&hero);

            left_over = found;
            hurt_test();
            if (!wall)
                hero_moves(-4, &feet);
        }
    }
    {
        uint8_t done = feet & 0x80;

        feet &= 0x7F;
        hero_height(joy, &feet);
        hero.frame = (hero.frame + feet) & 14;
        if (feet && !(hero.frame & 7))
            noise(NOISE_FEET);
        hero.state &= S_RISE | S_FALL | S_CARPET | S_PUNCH | S_SCRIPT;
        if (hero.traits & T_FREE)
            hero_caught();
        fist.wx = hero.wx + (hero.flags & F_LEFT ? -12 : 24);
        fist.y = hero.y + 8;
        return done ? PASS_DONE : PASS_ON;
    }
}

/* --- a thing comes ---------------------------------------------------------*/

static uint16_t list_of_level(void)
{
    uint8_t at = 0xC6 + game.level * 5;

    return low_5b[at] | (uint16_t)low_5b[(uint8_t)(at + 1)] << 8;
}

static void thing_starts(thing_t *t, uint16_t at, uint8_t right)
{
    uint16_t type;
    uint8_t n;

    t->place = at;
    FACT(at + 1) |= 1;
    t->state = FACT(at + 1);
    t->y = t->y_new = FACT(at + 2);
    type = TYPES + FACT(at + 3);
    t->flags = FACT(type);
    if (right && !(t->state & S_WALL_R))
        t->flags |= F_LEFT;
    t->width = FACT(type + 2);
    t->height = FACT(type + 3);
    t->look = FACT(type + 4) | (uint16_t)FACT(type + 5) << 8;
    t->traits = FACT(type + 6);
    if (t->traits & T_PRIZE)
        t->flags &= ~F_LEFT;
    t->power = FACT(type + 7);
    n = SCRIPTS_5F + FACT(at + 4);
    t->script = low_5f[n] | (uint16_t)low_5f[(uint8_t)(n + 1)] << 8;
    t->x = game.scroll + (right ? WINDOW_W : 0);
    t->way = right ? 2 : 1;
    t->speed = 4;
    t->motion = 0;
    t->timer = 0;
    t->loops = 0;
}

/* The records of the column that came into the window, while there is room for them. */
static void things_come(void)
{
    uint8_t right = game.dx > 0, column, c, n = 0;
    uint16_t at;

    column = (uint8_t)(game.scroll >> 4);
    if (right)
        column += 14;
    for (at = list_of_level(); (c = FACT(at)) <= column; at += 5) {
        if (c != column)
            continue;
        if (c == 0xFF)
            return;
        if (FACT(at + 1) & 1)
            continue;
        while (things[n].flags & F_ON)
            if (++n == THINGS)
                return;
        thing_starts(&things[n], at, right);
    }
}

/* --- a pass of a thing -----------------------------------------------------*/

static uint8_t bcd_add(uint8_t a, uint8_t b, uint8_t *carry)
{
    uint8_t low = (a & 15) + (b & 15) + *carry, high = (a >> 4) + (b >> 4);

    *carry = 0;
    if (low > 9) {
        low -= 10;
        ++high;
    }
    if (high > 9) {
        high -= 10;
        *carry = 1;
    }
    return high << 4 | low;
}

static void score_add(uint8_t hundreds, uint8_t rest)
{
    uint8_t carry = 0;

    game.score[2] = bcd_add(game.score[2], rest, &carry);
    game.score[1] = bcd_add(game.score[1], hundreds, &carry);
    game.score[0] = bcd_add(game.score[0], 0, &carry);
}

static void thing_leaves(thing_t *t)        /* and can come again */
{
    FACT(t->place + 1) &= ~1;
    t->flags = 0;
}

static void turn(thing_t *t)
{
    t->way ^= 3;
    t->flags ^= F_LEFT;
}

static uint8_t arc_5f(const thing_t *t)
{
    return low_5f[t->arc];
}

/* A walker goes along the floor; at an edge it falls, turns or jumps. `down` gets the lines it
 * moves. Returns 0 when it has no way to go sideways in this pass. */
enum { W_GOES, W_LIFTS, W_DROPS };

static uint8_t walker(thing_t *t, uint8_t *lines)
{
    if (!(t->motion & (M_RISE | M_FALL))) {
again:
        if (on_floor(t))
            return W_GOES;
        if (!(t->state & S_CARPET)) {
            if (!(t->state & S_PUNCH)) {
                if (t->state & S_RIDE) {
                    turn(t);
                    return W_GOES;
                }
                return W_DROPS;
            }
            if (t->motion & M_LANDED)
                return W_DROPS;
        }
        t->state &= ~S_CARPET;
        t->motion |= M_RISE;
        t->arc = 0xF7;
    }
    if (t->motion & M_RISE) {
        if (!under_roof(t) && t->arc != 0xFF) {
            ++t->arc;
            *lines = arc_5f(t);
            return W_LIFTS;
        }
        t->motion = (t->motion & ~M_RISE) | M_FALL;
    }
    if (on_floor(t)) {
        t->motion &= ~M_FALL;
        return W_GOES;
    }
    *lines = -arc_5f(t);
    if (--t->arc != 0xF6)
        return W_LIFTS;
    t->motion = (t->motion & ~M_FALL) | M_LANDED;
    goto again;
}

/* The hero or the glove against t: 1 when they touch. A wall only says where it is. */
static uint8_t touches(thing_t *t, thing_t *o)
{
    uint8_t oy, oh, ty, th;

    if (t->flags & F_GHOST || (o->flags & (F_ON | F_GHOST)) != F_ON)
        return 0;
    if (t->wx < o->wx) {
        if ((uint8_t)(t->wx + t->width) <= o->wx)
            return 0;
    } else if ((uint8_t)(o->wx + o->width) <= t->wx)
        return 0;
    oy = o->y;
    oh = o->height;
    if (oy & 0x80) {
        oh += oy;
        if (oh & 0x80)
            return 0;
        oy = 0;
    }
    ty = t->y;
    th = t->height;
    if (ty & 0x80) {
        th += ty;
        if (th & 0x80)
            return 0;
        ty = 0;
    }
    if (ty < oy) {
        if ((uint8_t)(ty + th) < oy)
            return 0;
    } else if ((uint8_t)(oy + oh) < ty)
        return 0;
    if (o->state & S_SCRIPT)            /* the glove */
        return 1;
    if (t->state & S_WALL_R) {
        o->state |= o->wx < t->wx ? S_WALL_R : S_WALL_L;
        return 0;
    }
    if (t->traits & T_STEP)             /* only from above, and not on the way up */
        return (uint8_t)(oy + oh) == t->y && !(o->state & S_RISE);
    return 1;
}

static void prize_taken(thing_t *t)
{
    if (t->traits & T_SNACK) {
        uint8_t carry = 1;

        game.snacks = bcd_add(game.snacks, 0, &carry);
        if (game.snacks == 0x15) {
            game.snacks = 0;
            if (game.lives != 9)
                ++game.lives;
        }
    }
    t->flags = F_ON | F_GHOST;
    t->motion |= M_POINTS;
    t->timer = 16;
    t->height = 12;
    if (t->traits & T_500) {
        t->look = LOOK_POINTS_500;
        score_add(0x05, 0x00);
    } else {
        t->look = LOOK_POINTS_250;
        score_add(0x02, 0x50);
    }
    noise(NOISE_TAKE);
}

static void punched(thing_t *t)
{
    uint8_t power = hero.power;

    t->traits &= ~T_HIDDEN;
    hero.power = 0;                     /* a punch counts once */
    if (!t->power)
        return;
    if (power < t->power) {
        t->power -= power;
        return;
    }
    t->power -= power;
    t->flags = (t->flags | F_GHOST) & ~F_WALKS;
    t->state = (t->state | S_SCRIPT) & ~S_WALL_L;
    t->script = SCRIPT_THROWN;
    score_add(0x01, 0x50);
}

static void thing_pass(thing_t *t)
{
    uint8_t lines = 0, r, tries;

    t->shown = 0;
    if (t->motion & M_POINTS) {
        if (!--t->timer) {
            t->flags = 0;
            return;
        }
        goto placed;
    }
    if (t->traits & T_HIDDEN)
        goto placed;
    if (t->motion & M_CRUMBLE) {
        t->count = (t->count + 1) & 3;
        if (!t->count) {
            t->height -= 2;
            if (!t->height) {
                thing_leaves(t);
                return;
            }
        }
    }
    if (t->state & S_SCRIPT) {
        uint8_t way = t->state & S_WALL_L ? t->way & 3 : 0;

        if (script_pass(t)) {
            thing_leaves(t);
            return;
        }
        t->way |= way;
        r = W_LIFTS;
        if (t->way & 4)
            lines = t->speed;
        else if (t->way & 8)
            lines = -t->speed;
        else
            r = W_GOES;
    } else
        r = walker(t, &lines);
    if (r == W_DROPS) {
        t->y_new = t->y += 4;
        if (t->y >= GONE) {
            t->flags = 0;
            return;
        }
        goto placed;
    }
    if (r == W_LIFTS) {
        t->y_new = t->y += lines;
        if (t->y >= GONE && t->y < 0xC0) {
            t->flags = 0;               /* out of the level: it does not come again */
            return;
        }
    }
    t->motion &= ~M_LANDED;
    for (tries = 3; tries; --tries) {   /* a wall turns it, and it goes the other way at once */
        if (t->way & 1) {
            if (t->traits & T_FREE || !wall_right(t)) {
                t->x += 4;
                break;
            }
        } else if (t->way & 2) {
            if (t->traits & T_FREE || !wall_left(t)) {
                t->x -= 4;
                break;
            }
        } else
            break;
        turn(t);
    }

placed:
    {
        uint16_t wx = t->x - game.scroll;

        if (wx >= WINDOW_W) {
            if ((uint16_t)(wx + 0x80) >= 0x200)
                thing_leaves(t);
            return;
        }
        t->wx = (uint8_t)wx;
    }
    if (!(t->traits & T_HIDDEN) && touches(t, &hero)) {
        if (t->traits & T_PRIZE) {
            prize_taken(t);
            t->shown = 1;
            return;
        }
        if (t->traits & T_STEP) {
            hero.state |= S_RIDE;
            if (t->state & S_FALL)
                t->motion |= M_CRUMBLE;
        } else if (!hero.count)
            hero_caught();
    }
    if (touches(t, &fist))
        punched(t);
    if (t->traits & T_HIDDEN)
        return;
    if (t->flags & F_WALKS)
        t->frame = (t->frame + 1) & 15;
    t->shown = 1;
}

static void things_pass(void)
{
    uint8_t n;

    for (n = 0; n != THINGS; ++n)
        if (things[n].flags & F_ON)
            thing_pass(&things[n]);
        else
            things[n].shown = 0;
}

/* --- the game --------------------------------------------------------------*/

void rules_unpack(const uint8_t *from)
{
    uint8_t *to = level_map, *end = level_map + 2048, c, n;

    while (to != end) {
        c = *from++;
        if (c && !(c & 0x80)) {
            *to++ = c;
            continue;
        }
        n = *from++;                    /* 0 is 256 */
        c &= 0x7F;
        do
            *to++ = c;
        while (--n && to != end);
    }
}

void rules_new(void)
{
    memset(game.score, 0, sizeof game.score);
    game.snacks = 0;
    game.level = 0;
    game.lives = 3;
    if (!drop)
        drop = 4;
}

/* The hero's first bytes and the ghost's are in the file at 0x5F8D and 0x5F99. */
static void hero_from_file(void)
{
    memset(&hero, 0, sizeof hero);
    hero.flags = low_5f[0x8D];
    hero.x = low_5f[0x8F] | (uint16_t)low_5f[0x90] << 8;
    hero.wx = low_5f[0x91];
    hero.width = low_5f[0x92];
    hero.y_new = low_5f[0x93];
    hero.y = low_5f[0x94];
    hero.height = low_5f[0x95];
    hero.look = LOOK_RUN;
    if (game.level == CARPET_LEVEL) {
        hero.state = S_CARPET;
        hero.look = LOOK_CARPET;
    }
}

void rules_chase(void)
{
    thing_t *t = things;

    memset(things, 0, sizeof things);
    fist.flags = 0;
    fist.width = low_5f[0x85];
    fist.height = low_5f[0x88];
    fist.state = low_5f[0x8C];
    game.scroll = 0;
    game.noise = 0;
    hero_from_file();
    t->flags = low_5f[0x99];
    t->x = low_5f[0x9B] | (uint16_t)low_5f[0x9C] << 8;
    t->wx = low_5f[0x9D];
    t->width = low_5f[0x9E];
    t->y_new = low_5f[0x9F];
    t->y = low_5f[0xA0];
    t->height = low_5f[0xA1];
    t->look = low_5f[0xA3] | (uint16_t)low_5f[0xA4] << 8;
    t->state = low_5f[0xA5];
    t->script = low_5f[0xAF] | (uint16_t)low_5f[0xB0] << 8;
}

void rules_chase_pass(void)
{
    things_pass();
}

void rules_chase_end(void)
{
    uint8_t way = things[0].way, speed = things[0].speed;

    memset(things, 0, sizeof things[0]);
    things[0].way = way;
    things[0].speed = speed;
}

void rules_level(void)
{
    uint16_t at;

    for (at = list_of_level(); FACT(at) != 0xFF; at += 5)
        FACT(at + 1) &= ~1;
    game.scroll = 0;
    game.safe_scroll = 0;
    game.safe_y = hero.y;
    game.dx = 0;
    game.moved = 1;
}

uint8_t rules_pass(uint8_t joy)
{
    uint8_t r;

    game.moved = 0;
    game.noise = 0;
    ++game.passes;
    r = hero_pass(joy);
    if (r == PASS_OVER)
        return r;
    if (hero.traits & T_PRIZE) {
        game.safe_scroll = game.scroll;
        game.safe_y = hero.y;
    }
    if (game.dx && !(game.scroll & 15))
        things_come();
    hero.shown = !(hero.count & 1);
    things_pass();
    return r;
}
