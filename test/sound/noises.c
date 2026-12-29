/* Plays the four sounds of the original in a small Z80 and those of src/game/machine.c, and compares
 * how often the speaker turns over and how long the sound takes.
 *   noises TAPE */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int turned;
#include "../rules/z80.h"
static u8 port_in(u16 p) { return 0xFF; }
static int refresh;
static u8 read_r(void) { return refresh & 127; }

#define __z88dk_fastcall
#define __z88dk_callee
#define __preserves_regs(...)
#include "../../src/rules/rules.h"
uint8_t level_map[2048], facts[0xB09], low_5b[256], low_5f[256];
#undef r
#include "../../src/game/machine.c"
unsigned char z80_inp(unsigned short port) { return 0xFF; }
static long our_turns, our_time;
void speaker_play(const uint8_t *w) { for (our_turns = our_time = 0; *w; ++w) { ++our_turns; our_time += 45 + 13 * *w; } }
void *sp_far16_ptr(sp_far16_ptr_fn_t fn, void *data, uint8_t page) { return 0; }
void *view_run(void *what) { return 0; }
uint8_t sp_irq_im2_on(void *table, sp_irq_handler_t handler) { return 0; }
uint8_t sp_video_is_60hz(void) { return 0; }

int main(int argc, char **argv)
{
    static const u16 at[] = { 0, 0xED1A, 0xED2E, 0xED3C, 0xED52 };
    static u8 tape[65536];
    FILE *f = fopen(argv[1], "rb");
    int n, y, bad = 0;
    if (!f || fread(tape, 1, sizeof tape, f) < 47000) return 2;
    for (n = 1; n < 5; ++n)
        for (y = n == 1 ? 0 : 0x58; y < 0x80; y += n == 1 ? 0x18 : 0x80) {
            long long start, time;
            int k, times = n > 2 ? 128 : 1;
            long ot = 0, tt = 0, on = 0;
            for (k = 0; k < times; ++k) {               /* noise: many of them, for the mean */
                memcpy(M + 0x4000, tape + 110, 47757);
                M[0x5D87] = y; M[0x5B94] = 0;
                Z.sp = 0xEDFF; push(0x1234); Z.pc = at[n]; turned = 0; refresh = k; start = clock_t;
                while (Z.pc != 0x1234) { turned += M[Z.pc] == 0xD3 && M[Z.pc + 1] == 0xFE; refresh += 1 + (M[Z.pc] == 0xED); step(0xEFEF); }
                time = clock_t - start; tt += time; on += turned;
                frames = refresh = k;
                frames = k; noise_play(n, y); ot += our_time;
                if (our_turns != turned) { printf("sound %d: %ld turns, the original has %d\n", n, our_turns, turned); bad = 1; }
            }
            printf("sound %d at line %d: %ld turns, %ld T-states, the original %ld\n", n, y, our_turns, ot / times, tt / times);
            if (labs(ot - tt) > tt / 12) { puts("  too far from it"); bad = 1; }
        }
    return bad;
}
