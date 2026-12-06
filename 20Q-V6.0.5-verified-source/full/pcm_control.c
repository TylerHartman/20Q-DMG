#pragma bank 63
#include <gb/gb.h>
#include <gb/cgb.h>
#include "pcm.h"
#include "pcm_data.h"
#include "sfx_data.h"
extern uint16_t pcm_bank,pcm_gain_addr,fx_gain_addr;
extern uint8_t pcm_gain;
extern uint8_t fx_bank,fx_priority,ready;
extern uint16_t pcm_addr,fx_addr,fx_left;
extern uint8_t gbc_mode;
/* Switch before audio starts. CGB palette zero preserves the DMG look. */
void hardware_init(void) BANKED {
    gbc_mode=DEVICE_SUPPORTS_COLOR;
    if(gbc_mode){
        cpu_fast();
        DISPLAY_OFF;
        BCPS_REG=0x80u;
        BCPD_REG=0xff; BCPD_REG=0x7f;
        BCPD_REG=0xb5; BCPD_REG=0x56;
        BCPD_REG=0x4a; BCPD_REG=0x29;
        BCPD_REG=0; BCPD_REG=0;
        VBK_REG=VBK_ATTRIBUTES;
        for(volatile uint8_t *p=(volatile uint8_t *)0x9800u; p!=(volatile uint8_t *)0xa000u; ++p)*p=0;
        VBK_REG=VBK_TILES;
        DISPLAY_ON;
    }
}
/* Call with interrupts disabled; reset the block pipeline and choose cadence. */
static void pcm_rate(void){
    TAC_REG=0;
    NR30_REG=0;ready=0;pcm_gain=0x77;NR50_REG=0x77;
    uint8_t fast=gbc_mode && (KEY1_REG & 0x80u);
    /* CH3 pitch is independent of CGB CPU speed. */
    NR33_REG=fast?0xc4:0xc7;
    /* Timer source is 65536 Hz on DMG, 131072 Hz on fast GBC. */
    TIMA_REG=fast?128u:192u;TMA_REG=TIMA_REG;
    IF_REG &= (uint8_t)~TIM_IFLAG;IE_REG |= TIM_IFLAG;
    if(pcm_mode!=PCM_OFF || fx_left)TAC_REG=0x06;
}
void pcm_start(void) BANKED {
    disable_interrupts();TAC_REG=0;
    pcm_bank=PCM_FIRST_BANK;pcm_addr=0x4000u;pcm_gain_addr=PCM_GAIN_START;fx_left=0;fx_priority=ready=0;
    NR52_REG=0x80; NR51_REG=0x44; NR50_REG=0x77;
    NR30_REG=0; NR31_REG=0; NR32_REG=0x20;
    NR34_REG=0x07;
    pcm_mode=PCM_ADAPT;
    pcm_rate();enable_interrupts();
}
void pcm_toggle(uint8_t right) BANKED {
    disable_interrupts();
    (void)right;pcm_mode=pcm_mode?PCM_OFF:PCM_ADAPT;
    /* Restart at loop start, so PCM reads start bank-aligned.
       Drop any pending selection effect on mode change. */
    pcm_bank=PCM_FIRST_BANK;pcm_addr=0x4000u;pcm_gain_addr=PCM_GAIN_START;fx_left=0;fx_priority=0;
    pcm_rate();enable_interrupts();
}
void sfx_play(uint8_t id) BANKED {
    uint8_t priority=(id>=SFX_WIN)?2:1;
    if(id>=4)return;
    disable_interrupts();
    if(priority>=fx_priority){fx_bank=sfx_banks[id];fx_addr=0x4000u;fx_gain_addr=PCM_GAIN_START;fx_left=sfx_blocks[id];fx_priority=priority;}
    if(!(TAC_REG&4u))pcm_rate();
    enable_interrupts();
}
