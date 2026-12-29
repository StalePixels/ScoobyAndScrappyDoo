; Copies to Layer 2 and to the sprites.

SECTION BANK_17

PUBLIC _half_copy
PUBLIC _half_over
PUBLIC _row_dissolve
PUBLIC _pattern_send
PUBLIC _attributes_send
PUBLIC _attributes_go

defc CLEAR = 0xE3

; void half_copy(const uint8_t *from, uint8_t *to) __z88dk_callee
; {
;     uint8_t y;
;     for (y = 8; y; --y, from += 16, to += 256)
;         memcpy(to, from, 16);
; }
; Keeps IX and IY.
_half_copy:
    pop bc
    pop hl
    pop de
    push bc
    ld a,8
copy_row:
    REPT 16
    ldi
    ENDR
    add de,240
    dec a
    jr nz,copy_row
    ret

; void half_over(const uint8_t *from, uint8_t *to) __z88dk_callee
; {
;     uint8_t y, x;
;     for (y = 8; y; --y, to += 240)
;         for (x = 16; x; --x, ++from, ++to)
;             if (*from != CLEAR) *to = *from;
; }
; Keeps IX and IY.
_half_over:
    pop bc
    pop hl
    pop de
    push bc
    ld bc,16 * 8
    ld a,CLEAR
over_row:
    REPT 16
    ldix
    ENDR
    add de,240
    inc c
    dec c
    jr nz,over_row
    ret

; void row_dissolve(uint8_t *at, uint8_t seed) __z88dk_callee
; {
;     do {
;         seed = seed * 5 + 77;       (the bits come from its top)
;         for (n = 8; n; --n, bits <<= 1) if (bits & 128) *at++ = CLEAR; else ++at;
;     } while (at & 255);
; }
; Keeps IX and IY.
_row_dissolve:
    pop bc
    pop hl
    dec sp
    pop af                      ; A is the seed
    push bc
    ld e,CLEAR
    ld c,a
dissolve_next:
    ld a,c
    add a,a
    add a,a
    add a,c
    add a,77
    ld c,a
    ld d,a
    rrca
    rrca
    rrca
    xor d
    ld b,8
dissolve_bit:
    rlca
    jr nc,dissolve_keep
    ld (hl),e
dissolve_keep:
    inc l
    djnz dissolve_bit
    jr nz,dissolve_next
    ret

; void pattern_send(const uint8_t *from, uint8_t slot) __z88dk_callee
; {
;     z80_outp(0x303B, slot);
;     z80_otir(from, 0x5B, 256);
; }
; Keeps IX and IY.
_pattern_send:
    pop de
    pop hl
    dec sp
    pop af
    push de
    ld bc,0x303B
    out (c),a
    ld bc,0x005B
    otir
    ret

; void attributes_send(const uint8_t *from, uint16_t n) __z88dk_callee
; {
;     z80_outp(0x303B, 0);
;     while (n--) z80_outp(0x57, *from++);
; }
; Keeps IX and IY.
_attributes_send:
    pop bc
    pop hl
    pop de
    push bc
    ld bc,0x303B
    xor a
    out (c),a
attribute_port:
    ld c,0x57
attribute:
    outi
    dec de
    ld a,d
    or e
    jr nz,attribute
    ret

; void attributes_go(const uint8_t *from, uint16_t n) __z88dk_callee
; {
;     while (n--) z80_outp(0x57, *from++);
; }
; Keeps IX and IY.
_attributes_go:
    pop bc
    pop hl
    pop de
    push bc
    jr attribute_port
