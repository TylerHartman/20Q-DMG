/* Host test of the actual control source, with hardware register stubs. */
#include <assert.h>
#include <stdio.h>
#include "../full/pcm_control.c"
uint8_t TAC_REG, NR30_REG, KEY1_REG, NR33_REG, TIMA_REG, TMA_REG, IF_REG, IE_REG, NR52_REG, NR51_REG, NR50_REG, NR31_REG, NR32_REG, NR34_REG, BCPS_REG, BCPD_REG, VBK_REG;
uint8_t pcm_mode, fx_bank, fx_priority, ready, gbc_mode;
uint16_t pcm_bank, pcm_addr, fx_addr, fx_left, pcm_gain_addr, fx_gain_addr;
uint8_t pcm_gain;
int main(void){
    unsigned n=0;
    for(unsigned fast=0;fast<2;fast++){
        gbc_mode=fast;KEY1_REG=fast?128:0;
        pcm_start();assert(pcm_mode==PCM_ADAPT && TAC_REG==6 && TMA_REG==(fast?128:192));
        pcm_toggle(0);assert(pcm_mode==PCM_OFF && !TAC_REG && !NR30_REG && !ready);
        pcm_toggle(1);assert(pcm_mode==PCM_ADAPT && TAC_REG==6 && pcm_addr==0x4000u && pcm_bank==PCM_FIRST_BANK && pcm_gain_addr==PCM_GAIN_START);
        pcm_toggle(1);assert(pcm_mode==PCM_OFF && !TAC_REG);
        pcm_toggle(0);assert(pcm_mode==PCM_ADAPT && TAC_REG==6);
        for(unsigned mode=0;mode<2;mode++){
            pcm_mode=mode;fx_left=fx_priority=0;pcm_rate();
            assert((TAC_REG!=0)==(mode!=PCM_OFF));
            for(unsigned id=0;id<4;id++){
                fx_left=fx_priority=0;pcm_rate();sfx_play(id);
                assert(fx_bank==sfx_banks[id]);
                assert(fx_left==sfx_blocks[id] && fx_gain_addr==PCM_GAIN_START);
                assert(TAC_REG==6 && TIMA_REG==TMA_REG);
                assert(TMA_REG==(fast?128:192));
                assert(NR33_REG==(fast?0xc4:0xc7));
                n++;
            }
        }
    }
    printf("PASS: %u hardware/mode/effect combinations, idle Off timer and correct rate/data selection\n",n);
}
