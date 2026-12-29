/* The way into the bank, and the hardware at the start. */
#include "copper/copper.h"
#include "view/inside.h"

/* The ramps of the walls: tools/art/palette.py. Level 3 has the walls of a hall. */
#define RAMP_CASTLE (16 * 8)
#define RAMP_HALL   (18 * 8)
static uint8_t wall_colours[2][16];

static const uint16_t panel_list[] = {
    SP_COPPER_WAIT(PANEL_Y - 1, 40),
    SP_COPPER_MOVE(0x16, 0),
    SP_COPPER_MOVE(0x1C, 1),
    SP_COPPER_MOVE(0x18, 0),
    SP_COPPER_MOVE(0x18, 255),
    SP_COPPER_MOVE(0x18, 0),
    SP_COPPER_MOVE(0x18, 191),
    SP_COPPER_HALT
};

static void colours_read(uint8_t first, uint8_t *to)
{
    uint8_t n;

    ZXN_NEXTREG(0x43, 0x10);        /* Layer 2, the first palette */
    for (n = 0; n != 8; ++n) {
        ZXN_NEXTREGA(0x40, first + n);
        *to++ = ZXN_READ_REG(0x41);
        *to++ = ZXN_READ_REG(0x44);
    }
}

static void walls_colour(uint8_t hall)
{
    const uint8_t *from = wall_colours[hall];
    uint8_t n;

    ZXN_NEXTREG(0x43, 0x10);
    ZXN_NEXTREGA(0x40, RAMP_CASTLE);
    for (n = 16; n; --n)
        ZXN_NEXTREGA(0x44, *from++);
}

static void start(void)
{
    font_get();
    colours_read(RAMP_CASTLE, wall_colours[0]);
    colours_read(RAMP_HALL, wall_colours[1]);
    ZXN_NEXTREG(0x15, 0x40);        /* sprites, Layer 2, tilemap from the front. The first sprite is on top */
    ZXN_NEXTREGA(0x4B, CLEAR);
    ZXN_NEXTREG(0x14, 0xE3);
    ZXN_NEXTREG(0x4A, 0);
    things_start();
    lines_clear();
    panel_all();
    sp_copper_load(0, panel_list, sizeof panel_list / 2);
    sp_copper_mode(SP_COPPER_FRAME);
    ZXN_NEXTREG(0x15, 0x41);
}

void *view_run(void *what)
{
    uint8_t n = (uint8_t)((uint16_t)what >> 8);

    switch ((uint8_t)(uint16_t)what) {
    case V_START:
        start();
        break;
    case V_CLEAR:
        chase_on = 0;
        show_scroll = show_left = 0;
        show_right = 255;
        lines_clear();
        backdrop(n);
        things_clip(0, 255, 0, WINDOW_BOTTOM);
        break;
    case V_TEXT:
        text_print(view_text);
        break;
    case V_LINE:
        letters(view_column, view_row, view_line, n, view_ink, CLEAR);
        break;
    case V_PANEL:
        panel_numbers(n);
        break;
    case V_LEVEL:
        chase_on = 0;
        things_clip(16, 231, 8, WINDOW_BOTTOM);     /* first, so that nobody sees the drawing outside */
        show_left = 16;
        show_right = 231;
        frame_wait();
        lines_clear();
        backdrop(game.level < 2 ? game.level : game.level == 2 ? 0 : 2);
        walls_colour(game.level == 2);
        level_draw();
        panel_numbers(1);
        things_new();
        things_pass();
        things_picture(18);
        break;
    case V_PASS:
        level_columns();
        panel_numbers(0);
        things_pass();
        break;
    case V_PICTURE:
        things_picture(n);
        break;
    case V_SHOW:
        things_show();
        break;
    case V_OFF:
        things_off();
        break;
    case V_DISSOLVE:
        dissolve(n);
        break;
    case V_CHASE:
        things_clip(64, 191, 8, 103);
        backdrop(0);
        chase_start();
        break;
    case V_CHASE_STEP:
        chase_step(n);
        break;
    case V_END:
        end_draw();
        break;
    }
    return 0;
}
