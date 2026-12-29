; The speaker, by a row of waits.

SECTION code_user

PUBLIC _speaker_play

; void speaker_play(const uint8_t *waits) __z88dk_fastcall
; {
;     uint8_t b, level = 0;
;     while (*waits) {
;         level ^= 0x10;
;         z80_outp(0xFE, level);
;         for (b = *waits++; b; --b)
;             ;                       (13 T-states)
;     }
;     z80_outp(0xFE, 0);
; }
; Keeps BC but for B, DE but for D, IX and IY. A turn takes 45 T-states and 13 for each count.
_speaker_play:
    ld d,0
turn:
    ld a,(hl)
    or a
    jr z,quiet
    ld b,a
    ld a,d
    xor 0x10
    ld d,a
    out (0xFE),a
wait:
    djnz wait
    inc hl
    jr turn
quiet:
    out (0xFE),a
    ret
