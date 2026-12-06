/* DMG CH3: fixed-rate 32-sample blocks with PSP SFX mixing.
 * Output the prepared block first, then prepare the next block to avoid
 * mixer-dependent trigger jitter. The bank shadow is never changed here. */
#include <gb/gb.h>
#include <gb/isr.h>
#include "pcm.h"
#include "pcm_data.h"
#if PCM_END_ADDR != 0x4050u || PCM_END_BANK != 405u || PCM_FIRST_BANK != 80u || PCM_BANK_END != 0x7c00u
#error Update assembly PCM cursor constants for new audio layout
#endif
uint8_t pcm_mode;
volatile uint8_t pcm_no_vram;
uint16_t pcm_bank, pcm_gain_addr, fx_gain_addr;
uint8_t pcm_gain;
uint8_t fx_bank,fx_priority,ready;
uint16_t pcm_addr,fx_addr,fx_left;
static uint8_t mixed[16];
static uint8_t scale_page;
static uint16_t pcm_saved_sp;
/* Packed nibble average, round half up. Both streams share the headroom.
 * (music | effect) - (((music ^ effect) & 0xee)>>1)
 * Each nibble stays in 0..15, with no carry between samples. */
/* Fixed-size ROM stream reads using POP. The real stack is saved/restored;
 * interrupts are disabled throughout, and no CALL/PUSH occurs while SP points
 * into ROM. Used exclusively inside the timer ISR. */
static void mix_effect(void) __naked {
    __asm
        ld hl,#_fx_addr
        ld a,(hl+)
        ld h,(hl)
        ld l,a
        ld (_pcm_saved_sp),sp
        ld sp,hl
        ld hl,#_mixed
        pop de
        ld a,e
        xor a,(hl)
        and a,#0xee
        rrca
        ld b,a
        ld a,e
        or a,(hl)
        sub a,b
        ld (hl+),a
        ld a,d
        xor a,(hl)
        and a,#0xee
        rrca
        ld b,a
        ld a,d
        or a,(hl)
        sub a,b
        ld (hl+),a
        pop de
        ld a,e
        xor a,(hl)
        and a,#0xee
        rrca
        ld b,a
        ld a,e
        or a,(hl)
        sub a,b
        ld (hl+),a
        ld a,d
        xor a,(hl)
        and a,#0xee
        rrca
        ld b,a
        ld a,d
        or a,(hl)
        sub a,b
        ld (hl+),a
        pop de
        ld a,e
        xor a,(hl)
        and a,#0xee
        rrca
        ld b,a
        ld a,e
        or a,(hl)
        sub a,b
        ld (hl+),a
        ld a,d
        xor a,(hl)
        and a,#0xee
        rrca
        ld b,a
        ld a,d
        or a,(hl)
        sub a,b
        ld (hl+),a
        pop de
        ld a,e
        xor a,(hl)
        and a,#0xee
        rrca
        ld b,a
        ld a,e
        or a,(hl)
        sub a,b
        ld (hl+),a
        ld a,d
        xor a,(hl)
        and a,#0xee
        rrca
        ld b,a
        ld a,d
        or a,(hl)
        sub a,b
        ld (hl+),a
        pop de
        ld a,e
        xor a,(hl)
        and a,#0xee
        rrca
        ld b,a
        ld a,e
        or a,(hl)
        sub a,b
        ld (hl+),a
        ld a,d
        xor a,(hl)
        and a,#0xee
        rrca
        ld b,a
        ld a,d
        or a,(hl)
        sub a,b
        ld (hl+),a
        pop de
        ld a,e
        xor a,(hl)
        and a,#0xee
        rrca
        ld b,a
        ld a,e
        or a,(hl)
        sub a,b
        ld (hl+),a
        ld a,d
        xor a,(hl)
        and a,#0xee
        rrca
        ld b,a
        ld a,d
        or a,(hl)
        sub a,b
        ld (hl+),a
        pop de
        ld a,e
        xor a,(hl)
        and a,#0xee
        rrca
        ld b,a
        ld a,e
        or a,(hl)
        sub a,b
        ld (hl+),a
        ld a,d
        xor a,(hl)
        and a,#0xee
        rrca
        ld b,a
        ld a,d
        or a,(hl)
        sub a,b
        ld (hl+),a
        pop de
        ld a,e
        xor a,(hl)
        and a,#0xee
        rrca
        ld b,a
        ld a,e
        or a,(hl)
        sub a,b
        ld (hl+),a
        ld a,d
        xor a,(hl)
        and a,#0xee
        rrca
        ld b,a
        ld a,d
        or a,(hl)
        sub a,b
        ld (hl+),a
        ld hl,#_pcm_saved_sp
        ld a,(hl+)
        ld h,(hl)
        ld l,a
        ld sp,hl
        ret
    __endasm;
}

/* SDCC call(1): destination DE, source BC. Fixed 16-byte copy. */
static void copy16(uint8_t *dst, const uint8_t *src) __naked __sdcccall(1) {
    (void)dst; (void)src;
    __asm
        ld (_pcm_saved_sp),sp
        ld h,b
        ld l,c
        ld sp,hl
        ld h,d
        ld l,e
        pop de
        ld a,e
        ld (hl+),a
        ld a,d
        ld (hl+),a
        pop de
        ld a,e
        ld (hl+),a
        ld a,d
        ld (hl+),a
        pop de
        ld a,e
        ld (hl+),a
        ld a,d
        ld (hl+),a
        pop de
        ld a,e
        ld (hl+),a
        ld a,d
        ld (hl+),a
        pop de
        ld a,e
        ld (hl+),a
        ld a,d
        ld (hl+),a
        pop de
        ld a,e
        ld (hl+),a
        ld a,d
        ld (hl+),a
        pop de
        ld a,e
        ld (hl+),a
        ld a,d
        ld (hl+),a
        pop de
        ld a,e
        ld (hl+),a
        ld a,d
        ld (hl+),a
        ld hl,#_pcm_saved_sp
        ld a,(hl+)
        ld h,(hl)
        ld l,a
        ld sp,hl
        ret
    __endasm;
}

/* Gain lookup table in bank 79: scale music only when it is quieter. */
static void rescale(void) __naked {
    __asm
        ld hl,#_mixed
        ld a,(_scale_page)
        ld d,a
        ld e,(hl)
        ld a,(de)
        ld (hl+),a
        ld e,(hl)
        ld a,(de)
        ld (hl+),a
        ld e,(hl)
        ld a,(de)
        ld (hl+),a
        ld e,(hl)
        ld a,(de)
        ld (hl+),a
        ld e,(hl)
        ld a,(de)
        ld (hl+),a
        ld e,(hl)
        ld a,(de)
        ld (hl+),a
        ld e,(hl)
        ld a,(de)
        ld (hl+),a
        ld e,(hl)
        ld a,(de)
        ld (hl+),a
        ld e,(hl)
        ld a,(de)
        ld (hl+),a
        ld e,(hl)
        ld a,(de)
        ld (hl+),a
        ld e,(hl)
        ld a,(de)
        ld (hl+),a
        ld e,(hl)
        ld a,(de)
        ld (hl+),a
        ld e,(hl)
        ld a,(de)
        ld (hl+),a
        ld e,(hl)
        ld a,(de)
        ld (hl+),a
        ld e,(hl)
        ld a,(de)
        ld (hl+),a
        ld e,(hl)
        ld a,(de)
        ld (hl+),a
        ret
    __endasm;
}

/* Keep the DMG DAC disabled only while wave RAM is being overwritten.
 * 16 sequential LD A,(HL+) + LDH (n),A pairs: 320 clocks.
 * All pointer/branch setup occurs before shutting the DAC off. */
static void output_block(void) __naked {
    __asm
        ld hl,#_mixed
        xor a,a
        ldh (0x1a),a
        ld a,(_pcm_gain)
        ldh (0x24),a
        ld a,(hl+)
        ldh (0x30),a
        ld a,(hl+)
        ldh (0x31),a
        ld a,(hl+)
        ldh (0x32),a
        ld a,(hl+)
        ldh (0x33),a
        ld a,(hl+)
        ldh (0x34),a
        ld a,(hl+)
        ldh (0x35),a
        ld a,(hl+)
        ldh (0x36),a
        ld a,(hl+)
        ldh (0x37),a
        ld a,(hl+)
        ldh (0x38),a
        ld a,(hl+)
        ldh (0x39),a
        ld a,(hl+)
        ldh (0x3a),a
        ld a,(hl+)
        ldh (0x3b),a
        ld a,(hl+)
        ldh (0x3c),a
        ld a,(hl+)
        ldh (0x3d),a
        ld a,(hl+)
        ldh (0x3e),a
        ld a,(hl+)
        ldh (0x3f),a
        ld a,#0x80
        ldh (0x1a),a
        ld a,#0x87
        ldh (0x1e),a
        ret
    __endasm;
}
/* All foreground registers are saved once. The whole timer runs in the fixed
 * bank, and directly restores the foreground bank shadow before returning.
 * The sound data, gain mapping, mix rounding and output cadence are unchanged. */
void pcm_timer(void) __naked __interrupt {
    __asm
        push af
        push bc
        push de
        push hl
        ld a,(_ready)
        or a,a
        jr z,00801$
        call _output_block
        jr 00802$
    00801$:
        xor a,a
        ldh (0x1a),a
        ld a,(_pcm_mode)
        or a,a
        jr nz,00802$
        ld hl,#_fx_left
        ld a,(hl+)
        or a,(hl)
        jr nz,00802$
        ldh (0x07),a
    00802$:
        ld a,(_pcm_mode)
        or a,a
        jp z,00820$
        ld (_ready),a
        ld hl,#_pcm_bank
        ld a,(hl+)
        ld (0x2000),a
        ld a,(hl)
        ld (0x3000),a
        ld hl,#_pcm_addr
        ld a,(hl+)
        ld c,a
        ld b,(hl)
        ld de,#_mixed
        call _copy16
        ld hl,#_pcm_gain_addr
        ld a,(hl+)
        ld c,a
        ld b,(hl)
        ld a,(bc)
        ld c,a
        dec hl
        inc (hl)
        jr nz,00803$
        inc hl
        inc (hl)
    00803$:
        ld hl,#_pcm_addr
        ld a,(hl)
        add a,#0x10
        ld (hl+),a
        jr nc,00805$
        inc (hl)
        ld a,(hl)
        cp a,#0x7c
        jr nz,00806$
        ld (hl),#0x40
        ld hl,#_pcm_gain_addr
        xor a,a
        ld (hl+),a
        ld (hl),#0x7c
        ld hl,#_pcm_bank
        inc (hl)
        jr nz,00806$
        inc hl
        inc (hl)
        jr 00806$
    00805$:
        ; End of the soundtrack is five blocks into bank 405.
        ; The common path checks only the low byte of the cursor.
        cp a,#0x50
        jr nz,00806$
        ld a,(hl)
        cp a,#0x40
        jr nz,00806$
        ld hl,#_pcm_bank
        ld a,(hl+)
        cp a,#0x95
        jr nz,00806$
        ld a,(hl)
        cp a,#0x01
        jr nz,00806$
        ld (hl),#0
        dec hl
        ld (hl),#80
        ld hl,#_pcm_addr
        xor a,a
        ld (hl+),a
        ld (hl),#0x40
        ld hl,#_pcm_gain_addr
        ld (hl+),a
        ld (hl),#0x7c
    00806$:
        ld hl,#_fx_left
        ld a,(hl+)
        or a,(hl)
        jp z,00840$
        call 00850$
        ; C = music gain, B = effect gain. Only one needs normalization.
        ld a,c
        cp a,b
        jr z,00809$
        jr nc,00808$
        add a,a
        add a,a
        add a,a
        add a,#0x40
        add a,b
        ld (_scale_page),a
        ld a,#79
        ld (0x2000),a
        ld c,b
        call _rescale
        ld a,(_fx_bank)
        ld (0x2000),a
        jr 00809$
    00808$:
        ; Effect quieter: use a pre-scaled variant in banks 406..482.
        ld a,#1
        ld (0x3000),a
        ld a,c
        dec a
        ld b,a
        add a,a
        add a,b
        add a,a
        add a,a
        sub a,b
        add a,#86
        ld b,a
        ld a,(_fx_bank)
        add a,b
        ld (0x2000),a
    00809$:
        ld a,c
        swap a
        or a,c
        ld (_pcm_gain),a
        call _mix_effect
        jr 00830$
    00820$:
        ld hl,#_fx_left
        ld a,(hl+)
        or a,(hl)
        jr nz,00821$
        ld (_ready),a
        jr 00841$
    00821$:
        ld a,#1
        ld (_ready),a
        call 00850$
        ld a,b
        swap a
        or a,b
        ld (_pcm_gain),a
        ld hl,#_fx_addr
        ld a,(hl+)
        ld c,a
        ld b,(hl)
        ld de,#_mixed
        call _copy16
    00830$:
        ld hl,#_fx_addr
        ld a,(hl)
        add a,#0x10
        ld (hl+),a
        jr nc,00831$
        inc (hl)
        ld a,(hl)
        cp a,#0x7c
        jr nz,00831$
        ld (hl),#0x40
        ld hl,#_fx_gain_addr
        xor a,a
        ld (hl+),a
        ld (hl),#0x7c
        ld hl,#_fx_bank
        inc (hl)
    00831$:
        ld hl,#_fx_left
        ld a,(hl)
        sub a,#1
        ld (hl+),a
        jr nc,00832$
        dec (hl)
    00832$:
        or a,(hl)
        jr nz,00841$
        ld (_fx_priority),a
        jr 00841$
    00840$:
        ld a,c
        swap a
        or a,c
        ld (_pcm_gain),a
    00841$:
        xor a,a
        ld (0x3000),a
        ldh a,(__current_bank)
        ld (0x2000),a
        ; Keep the exact V5.3.1/V5.6 VRAM safety policy.
        ld a,(_pcm_no_vram)
        or a,a
        jr nz,00844$
        ldh a,(0x40)
        rlca
        jr nc,00844$
    00842$:
        ldh a,(0x41)
        bit 1,a
        jr nz,00843$
        ldh a,(0x44)
        cp a,#0x90
        jr c,00842$
        cp a,#0x99
        jr nc,00842$
        jr 00844$
    00843$:
        ldh a,(0x41)
        bit 1,a
        jr nz,00843$
    00844$:
        pop hl
        pop de
        pop bc
        pop af
        reti
    00850$:
        ; Select original effect bank and read/advance its gain cursor.
        ; Preserves C, returns effect gain in B.
        xor a,a
        ld (0x3000),a
        ld a,(_fx_bank)
        ld (0x2000),a
        ld hl,#_fx_gain_addr
        ld a,(hl+)
        ld e,a
        ld d,(hl)
        ld a,(de)
        ld b,a
        dec hl
        inc (hl)
        jr nz,00851$
        inc hl
        inc (hl)
    00851$:
        ret
    __endasm;
}
ISR_VECTOR(VECTOR_TIMER,pcm_timer)
