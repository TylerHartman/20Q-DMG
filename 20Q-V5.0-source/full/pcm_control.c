#pragma bank 63
#include <gb/gb.h>
#include "pcm.h"
#include "pcm_data.h"
#include "sfx_data.h"
extern uint8_t pcm_bank,fx_bank,fx_priority,ready;
extern uint16_t pcm_addr,fx_addr,fx_left;
void pcm_start(void) BANKED {
    disable_interrupts();TAC_REG=0;
    pcm_bank=PCM_FIRST_BANK;pcm_addr=0x4000u;fx_left=0;fx_priority=ready=0;
    NR52_REG=0x80; NR51_REG=0x44; NR50_REG=0x77;
    NR30_REG=0; NR31_REG=0; NR32_REG=0x20;
    NR33_REG=0x88;NR34_REG=0x07;
    TIMA_REG=128u;TMA_REG=128u;
    IF_REG &= (uint8_t)~TIM_IFLAG;IE_REG |= TIM_IFLAG;
    pcm_enabled=1;TAC_REG=0x06;enable_interrupts();
}
void pcm_toggle(void) BANKED {
    disable_interrupts();pcm_enabled^=1;
    if(pcm_enabled){pcm_bank=PCM_FIRST_BANK;pcm_addr=0x4000u;}
    if(!pcm_enabled && !fx_left){NR30_REG=0;ready=0;}
    enable_interrupts();
}
void sfx_play(uint8_t id) BANKED {
    uint8_t priority=(id>=SFX_WIN)?2:1;
    if(id>=4)return;
    disable_interrupts();
    if(priority>=fx_priority){fx_bank=sfx_banks[id];fx_addr=0x4000u;fx_left=sfx_blocks[id];fx_priority=priority;}
    enable_interrupts();
}
