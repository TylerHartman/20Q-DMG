/* DMG CH3: fixed-rate 32-sample blocks with PSP SFX mixing.
 * Output the prepared block first, then prepare the next block to avoid
 * mixer-dependent trigger jitter. The bank shadow is never changed here. */
#include <gb/gb.h>
#include <gb/isr.h>
#include "pcm.h"
#include "pcm_data.h"
uint8_t pcm_enabled;
uint8_t pcm_bank,fx_bank,fx_priority,ready;
uint16_t pcm_addr,fx_addr,fx_left;
static uint8_t mixed[16];
/* Packed nibble average, round half up. Both streams share the headroom.
 * ((music & 0xee)>>1) + ((effect & 0xee)>>1) + ((music | effect)&0x11)
 * Each nibble stays in 0..15, with no carry between samples. */
static void mix_effect(void) __naked {
    __asm
        push af
        push bc
        push de
        push hl
        ld hl,#_fx_addr
        ld a,(hl+)
        ld c,a
        ld b,(hl)
        ld de,#_mixed
    00991$:
        ld a,(bc)
        ld l,a
        ld a,(de)
        ld h,a
        or a,l
        and a,#0x11
        ld l,a
        ld a,h
        and a,#0xee
        rrca
        add a,l
        ld h,a
        ld a,(bc)
        inc bc
        and a,#0xee
        rrca
        add a,h
        ld (de),a
        inc de
        ld a,e
        cp a,#<(_mixed+16)
        jr nz,00991$
        pop hl
        pop de
        pop bc
        pop af
        ret
    __endasm;
}
static void copy_block(const uint8_t *p) {
    mixed[0]=*p++;mixed[1]=*p++;mixed[2]=*p++;mixed[3]=*p++;
    mixed[4]=*p++;mixed[5]=*p++;mixed[6]=*p++;mixed[7]=*p++;
    mixed[8]=*p++;mixed[9]=*p++;mixed[10]=*p++;mixed[11]=*p++;
    mixed[12]=*p++;mixed[13]=*p++;mixed[14]=*p++;mixed[15]=*p++;
}
void pcm_timer(void) __critical __interrupt {
    uint8_t saved = CURRENT_BANK;
    NR30_REG=0;
    if(ready){
        volatile uint8_t *wave=(volatile uint8_t *)0xFF30u;
        wave[0]=mixed[0];wave[1]=mixed[1];wave[2]=mixed[2];wave[3]=mixed[3];
        wave[4]=mixed[4];wave[5]=mixed[5];wave[6]=mixed[6];wave[7]=mixed[7];
        wave[8]=mixed[8];wave[9]=mixed[9];wave[10]=mixed[10];wave[11]=mixed[11];
        wave[12]=mixed[12];wave[13]=mixed[13];wave[14]=mixed[14];wave[15]=mixed[15];
        NR30_REG=0x80;NR34_REG=0x87;
    }
    ready=pcm_enabled || fx_left;
    if(pcm_enabled){
        rROMB0=pcm_bank;copy_block((const uint8_t *)pcm_addr);
        pcm_addr+=16;
        if(pcm_addr==0x8000u){pcm_addr=0x4000u;++pcm_bank;}
        if(pcm_bank==PCM_END_BANK && pcm_addr==PCM_END_ADDR){pcm_bank=PCM_FIRST_BANK;pcm_addr=0x4000u;}
    }
    if(fx_left){
        rROMB0=fx_bank;
        if(pcm_enabled)mix_effect();else copy_block((const uint8_t *)fx_addr);
        fx_addr+=16;
        if(fx_addr==0x8000u){fx_addr=0x4000u;++fx_bank;}
        if(!--fx_left)fx_priority=0;
    }
    rROMB0=saved;
    while(STAT_REG & 2u) {}
}
ISR_VECTOR(VECTOR_TIMER,pcm_timer)
