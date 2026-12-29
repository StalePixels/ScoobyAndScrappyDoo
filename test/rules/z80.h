/* A small Z80, enough to run a game's rules: all documented instructions, with their time and the interrupt.
 * Contention of the screen's memory is not in it. */
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef int8_t s8;
static u8 M[65536];
static struct { u8 r[8]; u8 alt[8]; u16 ix, iy, sp, pc; int halted; } Z;   /* r: b c d e h l f a */
static u8 port_in(u16 p); static u8 read_r(void);
#ifndef PORT_OUT
#define PORT_OUT(p, v)
#endif
enum { B, C, D, E, H, L, F, A };
#define FC 1
#define FN 2
#define FP 4
#define FH 16
#define FZ 64
#define FS 128
#define r Z.r
static u16 rd16(u16 a) { return M[a] | M[(u16)(a + 1)] << 8; }
static void wr16(u16 a, u16 v) { M[a] = v; M[(u16)(a + 1)] = v >> 8; }
static void push(u16 v) { Z.sp -= 2; wr16(Z.sp, v); }
static u16 pop(void) { u16 v = rd16(Z.sp); Z.sp += 2; return v; }
static u16 pair(int n) { return r[n * 2] << 8 | r[n * 2 + 1]; }
static void setp(int n, u16 v) { r[n * 2] = v >> 8; r[n * 2 + 1] = v; }
static int par(u8 v) { v ^= v >> 4; v ^= v >> 2; v ^= v >> 1; return v & 1 ? 0 : FP; }
static u8 sz(u8 v) { return (v & 128) | (v ? 0 : FZ); }
static void alu(int op, u8 v)
{
    int a = r[A], t, c = r[F] & 1;
    switch (op) {
    case 0: case 1: t = a + v + (op == 1 ? c : 0);
        r[F] = sz(t) | (t > 255) | ((a ^ v ^ t) & 16) | ((~(a ^ v) & (a ^ t) & 128) >> 5); r[A] = t; break;
    case 2: case 3: case 7: t = a - v - (op == 3 ? c : 0);
        r[F] = sz(t) | FN | (t < 0) | ((a ^ v ^ t) & 16) | (((a ^ v) & (a ^ t) & 128) >> 5); if (op != 7) r[A] = t; break;
    case 4: r[A] &= v; r[F] = sz(r[A]) | FH | par(r[A]); break;
    case 5: r[A] ^= v; r[F] = sz(r[A]) | par(r[A]); break;
    case 6: r[A] |= v; r[F] = sz(r[A]) | par(r[A]); break;
    }
}
static u8 rot(int op, u8 v)
{
    int c = r[F] & 1, o;
    switch (op) {
    case 0: o = v >> 7; v = v << 1 | o; break;
    case 1: o = v & 1; v = v >> 1 | o << 7; break;
    case 2: o = v >> 7; v = v << 1 | c; break;
    case 3: o = v & 1; v = v >> 1 | c << 7; break;
    case 4: o = v >> 7; v <<= 1; break;
    case 5: o = v & 1; v = v >> 1 | (v & 128); break;
    case 6: o = v >> 7; v = v << 1 | 1; break;
    default: o = v & 1; v >>= 1;
    }
    r[F] = sz(v) | par(v) | o;
    return v;
}
static int cond(int n)
{
    static const u8 m[4] = { FZ, FC, FP, FS };
    return !!(r[F] & m[n >> 1]) == (n & 1);
}
static void step1(void)
{
    u8 op = M[Z.pc++]; u16 *ix = 0, mem; int x, y, z, t; u8 v;
    if (op == 0xDD || op == 0xFD) { ix = op == 0xDD ? &Z.ix : &Z.iy; op = M[Z.pc++]; }
    x = op >> 6; y = op >> 3 & 7; z = op & 7;
#define HLV (ix ? *ix : pair(2))
#define SETHL(q) do { if (ix) *ix = (q); else setp(2, q); } while (0)
#define ADR() (mem = ix ? *ix + (s8)M[Z.pc++] : pair(2))
#define GET(n) ((n) == 6 ? M[ADR()] : ix && ((n) == 4 || (n) == 5) ? ((n) == 4 ? *ix >> 8 : *ix & 255) : r[(n) == 7 ? A : (n)])
#define PUT(n, q) do { u8 w_ = (q); if (ix && (n) == 4) *ix = (*ix & 255) | w_ << 8; else if (ix && (n) == 5) *ix = (*ix & 0xFF00) | w_; else r[(n) == 7 ? A : (n)] = w_; } while (0)
    if (op == 0xCB) {
        mem = pair(2);
        if (ix) mem = *ix + (s8)M[Z.pc++];
        op = M[Z.pc++]; x = op >> 6; y = op >> 3 & 7; z = op & 7;
        v = ix || z == 6 ? M[mem] : r[z == 7 ? A : z];
        if (x == 1) { r[F] = (r[F] & 1) | FH | (v & 1 << y ? (y == 7 ? 128 : 0) : FZ | FP); return; }
        v = x == 0 ? rot(y, v) : x == 2 ? v & ~(1 << y) : v | 1 << y;
        if (ix || z == 6) M[mem] = v;
        if (z != 6) r[z == 7 ? A : z] = v;
        return;
    }
    if (op == 0xED) {
        op = M[Z.pc++]; y = op >> 3 & 7; z = op & 7;
        if (op >= 0x40 && op < 0x80) switch (z) {
        case 0: v = port_in(pair(0)); if (y != 6) r[y == 7 ? A : y] = v; r[F] = (r[F] & 1) | sz(v) | par(v); return;
        case 1: PORT_OUT(pair(0), y == 6 ? 0 : r[y == 7 ? A : y]); return;
        case 2: { int a = pair(2), b = (y >> 1) == 3 ? Z.sp : pair(y >> 1); t = y & 1 ? a + b + (r[F] & 1) : a - b - (r[F] & 1);
            r[F] = ((t >> 8) & 128) | ((t & 65535) ? 0 : FZ) | (t < 0 || t > 65535) | (y & 1 ? 0 : FN)
                 | ((y & 1 ? ~(a ^ b) & (a ^ t) : (a ^ b) & (a ^ t)) & 32768 ? FP : 0); setp(2, t); return; }
        case 3: mem = rd16(Z.pc); Z.pc += 2;
            if (y & 1) { if ((y >> 1) == 3) Z.sp = rd16(mem); else setp(y >> 1, rd16(mem)); }
            else wr16(mem, (y >> 1) == 3 ? Z.sp : pair(y >> 1)); return;
        case 4: v = r[A]; r[A] = 0; alu(2, v); return;
        case 5: Z.pc = pop(); return;
        case 6: return;
        case 7: if (y == 3) { r[A] = read_r(); r[F] = (r[F] & 1) | sz(r[A]); } return;
        }
        if (op >= 0xA0 && z < 2) {
            int d = y & 1 ? -1 : 1;
            do {
                if (z == 0) { M[pair(1)] = M[pair(2)]; setp(1, pair(1) + d); }
                else { u8 c = r[F] & 1; alu(7, M[pair(2)]); r[F] = (r[F] & ~1) | c; }
                setp(2, pair(2) + d); setp(0, pair(0) - 1);
                if (z == 0) r[F] = (r[F] & (FS | FZ | FC)) | (pair(0) ? FP : 0);
                else r[F] = (r[F] & ~FP) | (pair(0) ? FP : 0);
            } while (y >= 6 && pair(0) && !(z == 1 && r[F] & FZ));
        }
        return;
    }
    switch (x) {
    case 0: switch (z) {
        case 0:
            if (y == 1) { v = r[A]; r[A] = Z.alt[A]; Z.alt[A] = v; v = r[F]; r[F] = Z.alt[F]; Z.alt[F] = v; }
            else if (y > 1) { s8 d = M[Z.pc++]; if (y == 2 ? --r[B] != 0 : y == 3 || cond(y - 4)) Z.pc += d; }
            return;
        case 1:
            if (y & 1) { int a = HLV, b = (y >> 1) == 3 ? Z.sp : (y >> 1) == 2 ? HLV : pair(y >> 1); t = a + b; r[F] = (r[F] & (FS | FZ | FP)) | t >> 16; SETHL(t); }
            else { u16 w = rd16(Z.pc); Z.pc += 2; if ((y >> 1) == 3) Z.sp = w; else if ((y >> 1) == 2) SETHL(w); else setp(y >> 1, w); }
            return;
        case 2:
            if (y < 4) { mem = pair(y >> 1); if (y & 1) r[A] = M[mem]; else M[mem] = r[A]; return; }
            mem = rd16(Z.pc); Z.pc += 2;
            if (y == 4) wr16(mem, HLV); else if (y == 5) SETHL(rd16(mem)); else if (y == 6) M[mem] = r[A]; else r[A] = M[mem];
            return;
        case 3: t = y & 1 ? -1 : 1; if ((y >> 1) == 3) Z.sp += t; else if ((y >> 1) == 2) SETHL(HLV + t); else setp(y >> 1, pair(y >> 1) + t); return;
        case 4: case 5: {
            v = GET(y); t = z == 4 ? v + 1 : v - 1;
            r[F] = (r[F] & 1) | sz(t) | (z == 4 ? ((v & 15) == 15 ? FH : 0) | (v == 127 ? FP : 0) : FN | ((v & 15) ? 0 : FH) | (v == 128 ? FP : 0));
            if (y == 6) M[mem] = t; else PUT(y, t); return; }
        case 6: if (y == 6) { ADR(); M[mem] = M[Z.pc++]; } else { v = M[Z.pc++]; PUT(y, v); } return;
        case 7: switch (y) {
            case 0: case 1: case 2: case 3: v = r[F]; r[A] = rot(y, r[A]); r[F] = (v & (FS | FZ | FP)) | (r[F] & 1); return;
            case 4: { u8 a = r[A], add = 0, c = r[F] & 1;
                if ((r[F] & FH) || (a & 15) > 9) add = 6;
                if (c || a > 0x99) { add |= 0x60; c = 1; }
                a = r[F] & FN ? a - add : a + add;
                r[F] = sz(a) | par(a) | (r[F] & FN) | ((a ^ r[A]) & 16) | c; r[A] = a; return; }
            case 5: r[A] = ~r[A]; r[F] |= FH | FN; return;
            case 6: r[F] = (r[F] & (FS | FZ | FP)) | 1; return;
            case 7: r[F] = (r[F] & (FS | FZ | FP)) | (r[F] & 1 ? FH : 1); return;
            } return;
        } return;
    case 1:
        if (op == 0x76) { Z.halted = 1; return; }
        if (y == 6) { ADR(); M[mem] = r[z == 7 ? A : z]; }
        else if (z == 6) { ADR(); r[y == 7 ? A : y] = M[mem]; }
        else { v = GET(z); PUT(y, v); }
        return;
    case 2: v = GET(z); alu(y, v); return;
    default: switch (z) {
        case 0: if (cond(y)) Z.pc = pop(); return;
        case 1:
            if (!(y & 1)) { u16 w = pop(); if (y == 4) SETHL(w); else if (y == 6) { r[A] = w >> 8; r[F] = w; } else setp(y >> 1, w); }
            else if (y == 1) Z.pc = pop();
            else if (y == 3) { int i; for (i = 0; i < 6; ++i) { v = r[i]; r[i] = Z.alt[i]; Z.alt[i] = v; } }
            else if (y == 5) Z.pc = HLV; else Z.sp = HLV;
            return;
        case 2: mem = rd16(Z.pc); Z.pc += 2; if (cond(y)) Z.pc = mem; return;
        case 3: switch (y) {
            case 0: Z.pc = rd16(Z.pc); return;
            case 2: ++Z.pc; return;
            case 3: v = M[Z.pc++]; r[A] = port_in(r[A] << 8 | v); return;
            case 4: { u16 w = rd16(Z.sp); wr16(Z.sp, HLV); SETHL(w); return; }
            case 5: { u16 w = pair(1); setp(1, pair(2)); setp(2, w); return; }
            } return;
        case 4: mem = rd16(Z.pc); Z.pc += 2; if (cond(y)) { push(Z.pc); Z.pc = mem; } return;
        case 5:
            if (y & 1) { mem = rd16(Z.pc); push(Z.pc + 2); Z.pc = mem; }
            else push(y == 4 ? HLV : y == 6 ? r[A] << 8 | r[F] : pair(y >> 1));
            return;
        case 6: v = M[Z.pc++]; alu(y, v); return;
        default: push(Z.pc); Z.pc = y * 8; return;
        }
    }
}
#undef r

/* --- time, interrupts and halt ---------------------------------------------*/

static long long clock_t;       /* T-states since the start */
static int iff;
#define FRAME 69888

static const u8 time_main[256] = {
     4,10, 7, 6, 4, 4, 7, 4, 4,11, 7, 6, 4, 4, 7, 4,  8,10, 7, 6, 4, 4, 7, 4,12,11, 7, 6, 4, 4, 7, 4,
     7,10,16, 6, 4, 4, 7, 4, 7,11,16, 6, 4, 4, 7, 4,  7,10,13, 6,11,11,10, 4, 7,11,13, 6, 4, 4, 7, 4,
     4, 4, 4, 4, 4, 4, 7, 4, 4, 4, 4, 4, 4, 4, 7, 4,  4, 4, 4, 4, 4, 4, 7, 4, 4, 4, 4, 4, 4, 4, 7, 4,
     4, 4, 4, 4, 4, 4, 7, 4, 4, 4, 4, 4, 4, 4, 7, 4,  7, 7, 7, 7, 7, 7, 4, 7, 4, 4, 4, 4, 4, 4, 7, 4,
     4, 4, 4, 4, 4, 4, 7, 4, 4, 4, 4, 4, 4, 4, 7, 4,  4, 4, 4, 4, 4, 4, 7, 4, 4, 4, 4, 4, 4, 4, 7, 4,
     4, 4, 4, 4, 4, 4, 7, 4, 4, 4, 4, 4, 4, 4, 7, 4,  4, 4, 4, 4, 4, 4, 7, 4, 4, 4, 4, 4, 4, 4, 7, 4,
     5,10,10,10,10,11, 7,11, 5,10,10, 0,10,17, 7,11,  5,10,10,11,10,11, 7,11, 5, 4,10,11,10, 0, 7,11,
     5,10,10,19,10,11, 7,11, 5, 4,10, 4,10, 0, 7,11,  5,10,10, 4,10,11, 7,11, 5, 6,10, 4,10, 0, 7,11 };

static int time_of(u16 pc)
{
    u8 op = M[pc], o;
    int ix = 0;
    if (op == 0xDD || op == 0xFD) { ix = 4; op = M[++pc]; }
    if (op == 0xCB) {
        o = M[pc + 1 + (ix ? 1 : 0)];
        if (ix) return (o >> 6) == 1 ? 20 : 23;
        return (o & 7) != 6 ? 8 : (o >> 6) == 1 ? 12 : 15;
    }
    if (op == 0xED) {
        o = M[pc + 1];
        if (o >= 0xA0) return 16;                       /* a repeat is added after the step */
        switch (o & 7) { case 0: case 1: return 12; case 2: return 15; case 3: return 20; case 5: return 14; case 7: return (o & 0x20) ? 18 : 9; default: return 8; }
    }
    if (ix) {
        if (op == 0x36) return 19;
        if (op == 0x34 || op == 0x35) return 23;
        if (((op & 0xC7) == 0x46 || (op & 0xF8) == 0x70 || (op & 0xC7) == 0x86) && op != 0x76) return 19;
    }
    return time_main[op] + ix;
}

/* One instruction, with its time. Takes the interrupt at each frame of 50 Hz. */
static void step(u16 vector)
{
    u16 pc = Z.pc, bc = pair(0);
    u8 op = M[pc], o2 = M[(u16)(pc + 1)];
    long long before = clock_t;
    clock_t += time_of(pc);
    if (op == 0xF3) iff = 0;
    if (op == 0xFB) iff = 1;
    step1();
    if (op == 0xED && o2 >= 0xB0) clock_t += 21 * (u16)(bc - pair(0) - 1);
    else if (op == 0x10 || op == 0x20 || op == 0x28 || op == 0x30 || op == 0x38) { if (Z.pc != (u16)(pc + 2)) clock_t += 5; }
    else if ((op & 0xC7) == 0xC4) { if (Z.pc != (u16)(pc + 3)) clock_t += 7; }
    else if ((op & 0xC7) == 0xC0) { if (Z.pc != (u16)(pc + 1)) clock_t += 6; }
    if (Z.halted) { Z.halted = 0; clock_t = (clock_t / FRAME + 1) * FRAME; }
    if (iff && op != 0xFB && clock_t / FRAME != before / FRAME) { iff = 0; push(Z.pc); Z.pc = vector; clock_t += 19; }
}
