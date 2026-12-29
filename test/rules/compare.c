/* Runs the original's code and src/rules side by side with the same keys, and compares the whole
 * state after each pass.
 *
 *   compare TAPE SEED PASSES LEVEL MODE
 *
 * MODE 0: keys at random, with a lean to the right. 1: the hero is put at a place at random every
 * 150 passes. 2: as 1, and he cannot be hurt, so that he goes far. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"
#include "../../src/rules/rules.h"

uint8_t level_map[2048], facts[0xB09], low_5b[256], low_5f[256];
static uint32_t seed;
static uint32_t rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static u8 read_r(void) { return rnd(); }
static u8 joy;
/* The keys of the original's own start: O, P, Q, A and SPACE. */
static u8 port_in(u16 p)
{
    u8 h = p >> 8, v = 0xFF;
    if (h == 0x7F && joy & 16) v &= ~1;
    if (h == 0xFB && joy & 8) v &= ~1;
    if (h == 0xFD && joy & 4) v &= ~1;
    if (h == 0xDF) v &= ~((joy & 1) | (joy & 2));
    return v;
}

static long pass, bad;
static void same(const char *who, const char *name, int ours, int theirs)
{
    if (ours != theirs) { printf("pass %ld scroll %x y %x: %s.%s is %x, the original has %x\n", pass, game.scroll, hero.y, who, name, ours, theirs); ++bad; }
}

static void body(const char *who, thing_t *t, u16 at)
{
    const u8 *o = M + at;
#define F(f, v) same(who, #f, t->f, v)
    F(flags, o[0]);
    if (!(t->flags & 1) && t != &hero) return;
    F(x, rd16(at + 2)); F(wx, o[4]); F(width, o[5]); F(y_new, o[6]); F(y, o[7]); F(height, o[8]); F(frame, o[9]);
    F(look, rd16(at + 10)); F(state, o[12]); F(traits, o[13]); F(motion, o[14]); F(arc, o[15]);
    if (t != &hero) F(place, rd16(at + 16));
    F(timer, o[19]); F(loops, o[20]); F(count, o[21]); F(script, rd16(at + 22)); F(way, o[24]); F(speed, o[25]); F(power, o[26]);
}

static int run_to(u16 stop, u16 stop2)
{
    long n = 0;
    do { step(0xEFEF); if (++n > 40000000) { printf("pass %ld lost at %x, waiting for %x, sp %x iff %d halted %d\n", pass, Z.pc, stop, Z.sp, iff, Z.halted); exit(1); } }
    while (Z.pc != stop && Z.pc != stop2);
    return Z.pc == stop2;
}

static void place_hero(int far)
{
    u16 s = (rnd() % 0xF2) * 16;
    int i;
    wr16(0x5B97, s); M[0x5B99] = s >> 4; M[0x5B96] = 0; wr16(0x5D82, s + 0x60);
    M[0x5D86] = M[0x5D87] = 8 * (rnd() % 12);
    M[0x5D8C] &= 4; M[0x5D8D] = 0; M[0x5D95] = far ? 255 : 40;
    M[0x5D80] = 0x65; wr16(0x5D8A, M[0x5B94] == 10 ? 0x8548 : 0x8540); M[0x5F80] = 0;
    for (i = 0; i < 15; ++i) M[0x5DA0 + 32 * i] = 0;
    for (i = rd16(0xE2C7); M[i] != 255; i += 5) M[i + 1] &= ~1;
    wr16(0x5BA1, 0x7C00 + (s >> 4)); wr16(0x5BA3, s); M[0x5BA5] = 0; M[0x5BA6] = M[0x5D87];
    M[0x5B95] = 9;
    push(0xDAC0); Z.pc = 0xDD50;            /* the original's store of moved tiles, for the new place */
    run_to(0xDAC0, 0);
    game.scroll = game.safe_scroll = s; hero.x = s + 0x60; hero.y = hero.y_new = game.safe_y = M[0x5D87];
    hero.state &= 4; hero.traits = 0; hero.count = M[0x5D95]; hero.flags = 0x65; hero.look = rd16(0x5D8A); fist.flags = 0;
    for (i = 0; i < 15; ++i) things[i].flags = 0;
    for (i = 0; i < 0xB09; ++i) facts[i] = M[0x8540 + i];
    game.lives = 9;
}

int main(int argc, char **argv)
{
    static u8 tape[65536];
    FILE *f = fopen(argv[1], "rb");
    long passes = atol(argv[3]), t = 0, most = 0, taken = 0, deaths = 0, steps = 0, kills = 0, far = 0;
    int level = atoi(argv[4]), mode = atoi(argv[5]), i, over, r = 0, last = 0, was;
    static int used[256];
    if (!f || fread(tape, 1, sizeof tape, f) < 47000) return 2;
    seed = atol(argv[2]) * 7919 + 77;
    memcpy(M + 0x4000, tape + 110, 47757);
    memcpy(facts, M + 0x8540, sizeof facts); memcpy(low_5b, M + 0x5B00, 256); memcpy(low_5f, M + 0x5F00, 256);
    Z.pc = 0xD974; Z.sp = 0xEDFF;
    rules_new();
    run_to(0xD986, 0);
    M[0x5B94] = level * 5; game.level = level;
    run_to(0xDA05, 0);
    rules_chase();
    for (i = 0; i < 300; ++i) {                 /* the scene before the level */
        run_to(0xDA17, 0);
        rules_chase_pass();
        pass = -300 + i;
        body("ghost", &things[0], 0x5DA0); body("chase hero", &hero, 0x5D80);
        if (bad) return 1;
    }
    joy = 16;
    run_to(0xDA4B, 0);
    joy = 0;
    run_to(0xDAC0, 0);
    rules_chase_end();
    rules_unpack(M + rd16(0x5BC8 + 5 * level));
    if (memcmp(level_map, M + 0x7C00, 2048)) { puts("the map is not the same"); return 1; }
    rules_level();
    for (pass = 0; pass < passes && !bad; ++pass) {
        if (mode && pass % 150 == 0) place_hero(mode == 2);
        if (pass >= t) {
            static const u8 some[] = { 1, 1, 1, 9, 9, 17, 25, 1, 16, 0, 2, 10, 8, 18, 26, 0, 24, 4 };
            joy = some[rnd() % sizeof some];
            t = pass + 1 + rnd() % (rnd() & 1 ? 4 : 24);
        }
        if (mode == 2) { M[0x5D95] = hero.count = M[0x5D95] ? 255 - (pass & 1) : 0; }
        if (Z.pc == 0xDAC0) step(0xEFEF);
        was = hero.traits & 2;
        over = run_to(0xDB0F, 0xDB6B);
        r = rules_pass(joy);
        if (over || r == PASS_OVER) { same("game", "over", r == PASS_OVER, over); if (bad) break; printf("over at pass %ld; ", pass); break; }
        if (argc > 6 && pass > atol(argv[6])) printf("%ld joy %x x %x y %x state %x traits %x arc %x drop %x jump %x flags %x\n", pass, joy, hero.x, M[0x5D87], hero.state, hero.traits, hero.arc, M[0xE0B0], rd16(0xE103), hero.flags);
        body("hero", &hero, 0x5D80);
        same("fist", "flags", fist.flags, M[0x5F80]); same("fist", "wx", fist.wx, M[0x5F84]); same("fist", "y", fist.y, M[0x5F87]);
        for (i = 0, last = 0; i < 15; ++i) {
            char name[20]; sprintf(name, "thing %d", i); body(name, &things[i], 0x5DA0 + 32 * i);
            last += things[i].flags & 1; taken += things[i].motion & 16 && things[i].timer == 16; steps += !!(hero.state & 16);
            kills += things[i].script == 0x867C && things[i].flags & 1;
            if (things[i].flags & 1) used[FACT(things[i].place + 3)]++;
        }
        if (last > most) most = last;
        deaths += !was && hero.traits & 2;
        if (game.scroll > far) far = game.scroll;
        same("game", "scroll", game.scroll, rd16(0x5B97)); same("game", "phase", game.scroll & 15, M[0x5B96]);
        for (i = 0; i < 3; ++i) same("game", "score", game.score[i], M[0x5B90 + i]);
        same("game", "snacks", game.snacks, M[0x5B93]); same("game", "lives", game.lives, M[0x5B95]);
        same("game", "noise", game.noise, M[0x5BA7]); same("game", "done", r == PASS_DONE, M[0x5BA0]);
        for (i = 0x5B00; i < 0x5B80; ++i) if (M[i] != low_5b[i & 255]) { puts("tile bits changed"); break; }
        if (r == PASS_DONE) { printf("done at pass %ld; ", pass); break; }
        if (!bad) run_to(0xDAC0, 0);
    }
    printf("level %d mode %d seed %s: %ld passes, %ld bad, most things %ld, prizes %ld, deaths %ld, thrown %ld, far %lx, on steps %ld, types", level, mode, argv[2], pass, bad, most, taken, deaths, kills, far, steps);
    for (i = 0; i < 256; ++i) if (used[i]) printf(" %x", i);
    puts("");
    return !!bad;
}
