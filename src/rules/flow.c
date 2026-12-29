/* The order of the game: the menu, the runners, the levels and the ends. It is in the bank of the rules. */
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "game/machine.h"
#include "game/pages.h"
#include "rules/rules.h"
#include "view/view.h"

/* The texts and tables of the original. */
#define TEXT_OVER     0xD86B
#define TEXT_COMPLETE 0xD87D
#define TEXT_WON      0xD894
#define TEXT_MENU     0xF162
#define TEXT_KEYS     0xF267
#define MENU_LINES    0xF18E        /* the letters of lines 2 to 4 of the menu, 14 bytes each */
#define MENU_LETTERS  11
#define KEY_NAMES     0xF005
#define CONTROLS      0xF02D        /* keys to choose, Kempston, Sinclair: 8 bytes each */
#define SCREEN_COLOURS 0x5800

#define KEY_1 36
#define KEY_2 28
#define KEY_3 20
#define KEY_4 12
#define KEY_F 14
#define KEY_H 1
#define KEY_E 21
#define KEY_L 25
#define KEY_P 34

#define DISSOLVE_FRAMES 3

static void text(uint16_t at)
{
    view_text = at;
    view_do(V_TEXT, 0);
}

static void wait_fire(void)
{
    do
        frame_wait();
    while (!(joy_read() & JOY_FIRE));
}

static uint8_t any_key(void)
{
    return ~z80_inp(0x00FE) & 0x1F;
}

/* --- the menu --------------------------------------------------------------*/

static void line_colour(uint8_t ink)
{
    uint16_t at = (controls[0] | (uint16_t)controls[1] << 8) - SCREEN_COLOURS;

    view_row = (uint8_t)(at >> 5);
    view_column = (uint8_t)at & 31;
    view_ink = ink;
    orig_copy(MENU_LINES + (view_row - 4) * 14, view_line, MENU_LETTERS);
    view_do(V_LINE, MENU_LETTERS);
}

static void keys_ask(void)
{
    uint8_t n, i, code;

    text(TEXT_KEYS);
    while (any_key())
        ;
    view_ink = 7;
    view_column = 17;
    for (n = 0; n != 5; ++n) {
        do {
            frame_wait();
            code = key_scan();
            for (i = 0; i != n; ++i)
                if (controls[3 + i] == code)
                    code = KEY_NONE;
        } while (code == KEY_NONE);
        controls[3 + n] = code;
        orig_copy(KEY_NAMES + code, view_line, 1);
        view_row = 3 + n;
        view_do(V_LINE, 1);
    }
    while (any_key())
        ;
}

static void menu_draw(void)
{
    view_do(V_CLEAR, 0);
    text(TEXT_MENU);
}

static void menu(void)
{
    uint8_t ink = 7, down = 1, count = 0, n;

    menu_draw();
    for (;;) {
        frame_wait();
        if (key_down(KEY_H) && key_down(KEY_E) && key_down(KEY_L) && key_down(KEY_P)) {
            game.forever = 1;
            z80_outp(0xFE, 7);
            frame_wait();
            z80_outp(0xFE, 0);
        }
        if (!(++count & 3)) {           /* the chosen line goes from white to black and back */
            if (down)
                down = --ink != 0;
            else
                down = ++ink == 7;
            line_colour(ink ? ink : 8);
        }
        if (key_down(KEY_1))
            return;
        n = 0;
        if (key_down(KEY_2))
            n = 1;
        else if (key_down(KEY_3))
            n = 2;
        else if (key_down(KEY_4))
            n = 3;
        else if (joy_read() & JOY_FIRE)
            return;
        if (!n || (n == 2 && z80_inp(0x1F)))
            continue;
        line_colour(7);
        orig_copy(CONTROLS + (n - 1) * 8, controls, 8);
        if (n == 1) {
            keys_ask();
            menu_draw();
        }
    }
}

/* --- before a level --------------------------------------------------------*/

static void chase(void)
{
    uint8_t units = 0, n;

    rules_chase();
    view_do(V_CHASE, 0);
    do {
        frame_wait();
        units += frame_units;
        for (n = 0; units >= UNITS_50; ++n) {
            units -= UNITS_50;
            rules_chase_pass();
        }
        view_do(V_CHASE_STEP, n);
    } while (!(joy_read() & JOY_FIRE));
    rules_chase_end();
    view_do(V_OFF, 0);
}

/* --- a level ---------------------------------------------------------------*/

static void level_ready(void)
{
    uint8_t at = 0xC8 + game.level * 5;
    uint16_t map = low_5b[at] | (uint16_t)low_5b[(uint8_t)(at + 1)] << 8;
    uint8_t old = ZXN_READ_MMU2();

    ZXN_WRITE_MMU2(ORIG_PAGE(map));
    rules_unpack(ORIG_AT2(map));
    ZXN_WRITE_MMU2(old);
    rules_level();
}

static uint8_t play(void)
{
    uint8_t units = PASS_UNITS, r = PASS_ON, n, last;

    level_ready();
    frame_wait();
    view_do(V_LEVEL, 0);
    last = frames;
    for (;;) {
        n = frames - last;              /* 1, or more when the last picture took too long */
        last += n;
        if (n > 1)
            frames_late += n - 1;
        if (!n)
            n = 1;
        else if (n > 3)
            n = 3;
        for (; n; --n)
            units += frame_units;
        while (units > PASS_UNITS) {
            units -= PASS_UNITS;
            if (r != PASS_ON)
                return r;
            if (key_down(KEY_F)) {
                wait_fire();
                last = frames;
            }
            r = rules_pass(joy_read());
            ++passes_done;
            view_do(V_PASS, 0);
        }
        view_do(V_PICTURE, units);
        frame_wait();
        view_do(V_SHOW, 0);
        if (game.noise) {
            noise_play(game.noise, hero.y);
            game.noise = 0;
        }
    }
}

/* The window goes, in eight steps, and a text comes. */
static void window_ends(uint16_t at)
{
    uint8_t n, k;

    view_do(V_OFF, 0);
    for (n = 0; n != 8; ++n) {
        for (k = DISSOLVE_FRAMES; k; --k)
            frame_wait();
        view_do(V_DISSOLVE, n);
    }
    view_do(V_CLEAR, game.level == 3 ? 2 : game.level & 1);
    text(at);
}

static void start(void)
{
    /* The rules' page: tables of the original. */
    ZXN_WRITE_MMU3(PAGE_RULES);
    orig_copy(FACTS_FIRST, facts, FACTS_SIZE);
    orig_copy(0x5B00, low_5b, 256);
    orig_copy(0x5F00, low_5f, 256);
    memcpy(controls, low_5b + 0xA8, 8);
    machine_on();
    rules_new();
    view_do(V_START, 0);
}

void *flow_run(void)
{
    start();
    menu();
    for (;;) {
        rules_new();
        for (;;) {
            view_do(V_PANEL, 1);
            chase();
            if (play() == PASS_OVER) {
                window_ends(TEXT_OVER);
                wait_fire();
                break;
            }
            window_ends(TEXT_COMPLETE);
            wait_fire();
            if (++game.level == 4) {
                view_do(V_CLEAR, 0);
                view_do(V_END, 0);
                text(TEXT_WON);
                /* The original looks at fire here to wait until it is up, but its jump goes nowhere,
                 * and the picture is gone at once. Here it waits. */
                while (joy_read() & JOY_FIRE)
                    frame_wait();
                wait_fire();
                break;
            }
        }
    }
}
